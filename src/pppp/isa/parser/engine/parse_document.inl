#include "pppp/beatmap.h"
#include "pppp/beatmap/slider/geometry.h"
#include "pppp/config.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/csharp/parse.h"
#include "pppp/utils/csharp/trim.h"
#include "pppp/utils/math/precision.h"
#include "pppp/utils/osu/parse.h"
#include "pppp/utils/vector2.h"

#include "nonstd/string_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <vector>

#if defined(PPPP_ENGINE_SSE2)
#include <emmintrin.h>
#endif
#if defined(PPPP_ENGINE_SSSE3)
#include <tmmintrin.h>
#endif
#if defined(PPPP_ENGINE_AVX2)
#include <immintrin.h>
#include <cstdlib>
#endif
#if defined(PPPP_ENGINE_NEON)
#if defined(_MSC_VER)
#include <arm64_neon.h>
#else
#include <arm_neon.h>
#endif
#include <cstdlib>
#endif

namespace pppp { namespace isa { namespace parser { namespace PPPP_ENGINE_NS {
    using pppp::internal::legacy_curve_type;

#include "primitives/vector_ops.inl"
#include "primitives/byte_scan.inl"
#include "primitives/packed_digits.inl"
#include "primitives/digit_groups.inl"
#include "parsing/lines.inl"
#include "parsing/string_lookup.inl"
#include "parsing/key_value.inl"
#include "parsing/sample_sets.inl"
#include "parsing/section_names.inl"
#include "sections/difficulty.inl"
#include "sections/general.inl"
#include "sections/metadata.inl"
#include "sections/editor.inl"
#include "sections/colours.inl"
#include "sections/events.inl"
#include "timing_points/beat_length.inl"
#include "timing_points/point.inl"
#include "sections/timing_points.inl"
#include "hit_objects/samples.inl"
#include "hit_objects/object_types.inl"
#include "hit_objects/common_fields.inl"
#include "sections/hit_objects.inl"
#include "hit_objects/slider.inl"
    // the values each client gives fields a map omits, where they differ
    inline void apply_stable_defaults(pppp::Beatmap& beatmap) {
        beatmap.countdown = 1; // countdown normal
        beatmap.beatmap_id = 0;
    }

    inline void apply_lazer_defaults(pppp::Beatmap& beatmap) {
        beatmap.countdown = 0; // countdown none
        beatmap.beatmap_id = -1;
    }

    // both clients read the version as the whole integer after the header's
    // last 'v' ("osu file format v5v4" is version 4) and refuse a map whose
    // integer doesn't parse
    // - stable reads it with Int32.Parse from a line that only needs to start
    // with "osu file format"
    // - lazer reads it with ParseInt
    inline bool parse_format_version(pppp::Beatmap& beatmap, nonstd::string_view line,
                                     pppp::Client::Value client) {
        const nonstd::string_view magic = client == pppp::Client::STABLE
                                              ? nonstd::string_view("osu file format")
                                              : nonstd::string_view("osu file format v");
        if (!line.starts_with(magic)) return true;

        // without a 'v' stable parses the whole line, which fails
        const size_t last_v = line.rfind('v');
        const char* number = last_v == nonstd::string_view::npos ? line.data() : line.data() + last_v + 1;
        const char* end = line.data() + line.size();
        pppp_int64 value;
        const char* next;
        if (client == pppp::Client::STABLE) {
            const char* first = utils::skip_numeric_space(number, end);
            const char* digits_end = utils::parse_i64(first, end, value);
            if (digits_end == first || value < (std::numeric_limits<int>::min)() ||
                value > (std::numeric_limits<int>::max)())
                return false;

            next = utils::skip_numeric_space(digits_end, end);
        } else {
            next = utils::parse_osu_int(number, end, value);
            if (next == number) return false;
        }

        if (next != end) return false;

        beatmap.format_version = static_cast<int>(value);

        return true;
    }

    inline const char* skip_bom(const char* p, const char* end) {
        if (end - p >= 3 && static_cast<unsigned char>(p[0]) == 0xEF &&
            static_cast<unsigned char>(p[1]) == 0xBB && static_cast<unsigned char>(p[2]) == 0xBF) {
            p += 3;
        }

        return p;
    }

    // the 1-based number of the line starting at `line`, like .NET's StreamReader,
    // "\r\n", "\n" and a lone "\r" each end a line
    inline unsigned line_number(const char* begin, const char* line) {
        unsigned number = 1;
        for (const char* p = begin; p < line; ++p) {
            const bool crlf = *p == '\r' && p + 1 < line && p[1] == '\n';
            if (*p == '\n' || (*p == '\r' && !crlf)) ++number;
        }

        return number;
    }

    // stable reads General, Metadata, Difficulty and TimingPoints with a
    // separate header reader that never leaves [HitObjects] once it enters it
    inline bool read_by_stable_header_reader(Section::Value section) {
        return section == Section::GENERAL || section == Section::METADATA ||
               section == Section::DIFFICULTY || section == Section::TIMING_POINTS;
    }

    // where the sections start, and the section in effect before the first
    // header
    struct Preamble {
        const char* body;
        Section::Value section;
        bool ok;

        Preamble()
            : body(0),
              section(Section::UNKNOWN),
              ok(false) {}

        Preamble(const char* b, Section::Value s, bool o)
            : body(b),
              section(s),
              ok(o) {}
    };

    // stable takes the version from the first line only, whatever it is, a
    // header there starts the section for the object reader alone, lazer reads
    // it from the first non-blank line and reads every line before the first
    // header as [General]
    inline Preamble parse_preamble(pppp::Beatmap& beatmap, const char* begin, const char* end,
                                   pppp::Client::Value client) {
        const char* p = skip_bom(begin, end);
        if (client == pppp::Client::STABLE) {
            const Line first = read_line(p, end);
            if (!parse_format_version(beatmap, first.text, client))
                return Preamble(end, Section::UNKNOWN, false);

            Section::Value section = Section::UNKNOWN;
            if (section_header_line(first.text.data(), first.text.data() + first.text.size(), client)) {
                section = match_section(first.text, section, client);
                if (read_by_stable_header_reader(section)) section = Section::UNKNOWN;
            }

            return Preamble(first.next, section, true);
        }

        for (const char* q = p; q < end;) {
            const Line line = read_line(q, end);
            if (ignored_line(q, q + line.text.size())) {
                q = line.next;
                continue;
            }
            const nonstd::string_view text = trim(q, q + line.text.size());
            if (!parse_format_version(beatmap, text, client)) return Preamble(end, Section::UNKNOWN, false);
            break;
        }

        // the version line itself has no key, so it reads as no General field
        return Preamble(p, Section::GENERAL, true);
    }

    // parses every section with the map's format rules and the target client's
    // behaviour fixed at compile time, each section consumes the body and
    // returns the next header or EOF, framing and scalar fallbacks stay inside
    // the section
    Status parse_sections(const char* data, const Preamble& preamble, const char* end, pppp::Beatmap& out,
                          pppp::Client::Value client, bool defer_sliders, bool& retry) {
        // below v5 timestamps are 24 ms later
        const int time_offset = out.format_version < 5 ? 24 : 0;
        // v128+ lazer keeps unrounded coordinates, every other case truncates
        const bool lazer_format = client == pppp::Client::LAZER && out.format_version >= 128;
        // one spinner flag for the whole document, across repeated [HitObjects]
        bool preceding_was_spinner = false;
        const char* unloadable_line = 0;
        double approach_rate = 0.0;
        bool approach_rate_seen = false;
        bool velocity_presets_seen = false;
        size_t velocity_preset_count = 0;
        ComboColourSlots colour_slots;
        Section::Value section = preamble.section;
        bool hit_objects_seen = false;
        const char* p = preamble.body;

        while (true) {
            switch (section) {
                case Section::GENERAL: p = parse_general_section(out, p, end, client); break;
                case Section::EDITOR:
                    p = parse_editor_section(out, velocity_preset_count, velocity_presets_seen, p, end,
                                             lazer_format, client);
                    break;
                case Section::METADATA: p = parse_metadata_section(out, p, end, client); break;
                case Section::DIFFICULTY:
                    p = parse_difficulty_section(out, approach_rate, approach_rate_seen, p, end, client);
                    break;
                case Section::EVENTS: p = parse_events_section(out, p, end, time_offset, client); break;
                case Section::TIMING_POINTS:
                    p = parse_timing_points_section(out, p, end, time_offset, client);
                    break;
                case Section::COLOURS: p = parse_colours_section(out, colour_slots, p, end, client); break;
                case Section::HIT_OBJECTS:
                    p = parse_hitobjects_section(out, p, end, time_offset, lazer_format,
                                                 preceding_was_spinner, client, &unloadable_line,
                                                 defer_sliders, retry);
                    break;
                default: p = skip_section(p, end, client); break;
            }
            if (retry) return Status(StatusCode::OK);
            if (p >= end) break;

            const Line header = read_line(p, end);
            p = header.next;
            section = match_section(header.text, section, client);
            if (client == pppp::Client::STABLE) {
                if (hit_objects_seen && read_by_stable_header_reader(section)) section = Section::UNKNOWN;
                hit_objects_seen = hit_objects_seen || section == Section::HIT_OBJECTS;
            }
        }

        if (unloadable_line)
            return Status(StatusCode::UNLOADABLE, static_cast<int>(line_number(data, unloadable_line)));

        // an omitted or invalid AR inherits the final OD across sections
        out.difficulty.approach_rate =
            approach_rate_seen ? static_cast<float>(approach_rate) : out.difficulty.overall_difficulty;
        // lazer General may follow Difficulty or repeat, CS depends on the final mode
        if (client == pppp::Client::LAZER) {
            out.difficulty.circle_size = out.mode == 3
                                             ? utils::clamp(out.difficulty.circle_size, 1.0f, 18.0f)
                                             : utils::clamp(out.difficulty.circle_size, 0.0f, 10.0f);
        }
        if (!velocity_presets_seen) velocity_preset_count = set_default_velocity_presets(out);
        if (client == pppp::Client::STABLE) list_stable_combo_colours(out, colour_slots);

        return Status(StatusCode::OK);
    }

    Status parse_document_as(const char* data, size_t size, pppp::Client::Value client, pppp::Beatmap& out) {
        const char* const end = data + size;
        for (int attempt = 0; attempt < 2; ++attempt) {
            out.clear();
            if (client == pppp::Client::STABLE) apply_stable_defaults(out);
            else apply_lazer_defaults(out);
            if (size) {
                out.hit_objects.reserve(size / 20 + 1);
                out.sliders.reserve(size / 96 + 1);
                out.timing_points.reserve(size / 96 + 1);
            }

            const Preamble preamble = parse_preamble(out, data, end, client);
            if (!preamble.ok) return Status(StatusCode::PARSE);

            bool retry = false;
            const Status status = parse_sections(data, preamble, end, out, client, attempt == 0, retry);
            if (!retry) return status;
        }

        return Status(StatusCode::INTERNAL);
    }

    // compiled once per engine ISA, the client selects the parse
    Status parse_document(const char* data, size_t size, pppp::Client::Value client, pppp::Beatmap& out) {
#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_SSSE3) || defined(PPPP_ENGINE_NEON)
        // the SIMD paths read up to 128 bytes past the input, so AVX2, SSSE3 and NEON
        // copy the document into a zero-padded buffer, scalar and SSE2 parse
        // the caller's buffer directly
        const size_t padded_size = size + BUFFER_PADDING;
        if (size && padded_size <= 64 * 1024) {
            char local[64 * 1024];
            std::memcpy(local, data, size);
            std::memset(local + size, 0, BUFFER_PADDING);
            return parse_document_as(local, size, client, out);
        }
        std::vector<char> padded;
        if (size) {
            // assign + resize, not resize + memcpy, avoids a bogus -Wrestrict report
            padded.assign(data, data + size);
            padded.resize(padded_size); // trailing zeros
            data = &padded[0];
        }
#endif
        return parse_document_as(data, size, client, out);
    }

}}}} // namespace pppp::isa::parser::PPPP_ENGINE_NS
