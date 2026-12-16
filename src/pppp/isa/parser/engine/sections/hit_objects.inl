// defined in hit_objects/slider.inl, included after this file
inline float coordinate_limit(pppp::Client::Value client);

struct HitObjectPrefix {
    pppp::HitObject object;
    const char* rest; // after hitSound, empty or starting with ','
};

inline bool parse_hitobject_prefix(const char* p, const char* line_end, bool lazer_format,
                                   pppp::Client::Value client, HitObjectPrefix& out) {
    float x;
    const char* next = utils::parse_osu_float(p, line_end, x, coordinate_limit(client));
    if (next == p || next >= line_end || *next != ',') return false;
    p = next + 1;

    float y;
    next = utils::parse_osu_float(p, line_end, y, coordinate_limit(client));
    if (next == p || next >= line_end || *next != ',') return false;
    p = next + 1;

    double time;
    next = utils::parse_osu_double(p, line_end, time);
    if (next == p || next >= line_end || *next != ',') return false;
    p = next + 1;

    pppp_int64 type;
    next = utils::parse_osu_int(p, line_end, type);
    if (next == p || next >= line_end || *next != ',') return false;
    p = next + 1;

    pppp_int64 hitsound;
    next = utils::parse_osu_int(p, line_end, hitsound);
    if (next == p || (next < line_end && *next != ',')) return false;

    if (client == pppp::Client::STABLE) {
        time = ::trunc(time);
        x = utils::clamp(x, 0.0f, 512.0f);
        y = utils::clamp(y, 0.0f, 512.0f);
    }

    if (!lazer_format) {
        x = static_cast<float>(static_cast<int>(x));
        y = static_cast<float>(static_cast<int>(y));
    }

    out.object.position.x = x;
    out.object.position.y = y;
    out.object.type = static_cast<unsigned>(type);
    out.object.hitsound = static_cast<unsigned>(hitsound);
    out.object.start_time = time;
    out.object.end_time = 0;
    out.object.duration = 0;
    out.object.slider = -1;
    out.object.new_combo = false;
    out.object.combo_offset = 0;
    out.rest = next;

    return true;
}

// after the prefix, slider params, spinner/hold end times or a trailing hit
// sample, slider lines go to parse_slider_as and publish the Slider
inline bool parse_slider_as(pppp::Beatmap& beatmap, pppp::HitObject& object, const char* p, const char* end,
                            bool lazer_format, pppp::Client::Value client);

inline bool parse_hitobject_details(pppp::Beatmap& beatmap, pppp::HitObject& object, const char* p,
                                    const char* end, bool lazer_format, pppp::Client::Value client) {
    switch (classify_hitobject_kind(object.type)) {
        case HitObjectKind::CIRCLE: {
            const nonstd::optional<CircleDetails> details = parse_circle_details(p, end);
            if (!details) return false;
            object.end_time = 0;
            return true;
        }

        case HitObjectKind::SLIDER:
            return p < end && *p == ',' && parse_slider_as(beatmap, object, p + 1, end, lazer_format, client);

        case HitObjectKind::SPINNER: {
            const nonstd::optional<TimedHitObjectDetails> details = parse_spinner_details(p, end, client);
            if (!details) return false;
            object.end_time = details->end_time;
            return true;
        }

        case HitObjectKind::HOLD: {
            const nonstd::optional<TimedHitObjectDetails> details =
                parse_hold_details(object.start_time, p, end, client);
            if (!details) return false;
            object.end_time = details->end_time;

            return true;
        }

        case HitObjectKind::INVALID: return false;
    }

    return false;
}

// a circle is created once the prefix parses, a spinner once the end time
// parses, a line rejected only for the sample still counts as the previous
// object when the next one decides a new combo, rest follows hitSound
inline bool preceding_spinner_after_rejection(unsigned type, bool preceding_was_spinner, const char* rest,
                                              const char* line_end) {
    switch (classify_hitobject_kind(type)) {
        case HitObjectKind::CIRCLE: return false;
        case HitObjectKind::SPINNER: {
            if (rest == line_end || *rest != ',') return preceding_was_spinner;
            double end_time;
            const char* next = utils::parse_osu_double(rest + 1, line_end, end_time);
            return (next != rest + 1 && (next == line_end || *next == ',')) || preceding_was_spinner;
        }
        default: return preceding_was_spinner;
    }
}

// skips a line and tracks the spinner-for-combo state, stable marks a
// malformed line unloadable
inline void reject_hitobject(bool& preceding_was_spinner, unsigned type, const char* rest,
                             const char* line_end) {
    preceding_was_spinner = preceding_spinner_after_rejection(type, preceding_was_spinner, rest, line_end);
}

// an unparseable prefix leaves the combo state untouched
inline void reject_hitobject_line(bool& preceding_was_spinner, const char* p, const char* line_end,
                                  bool lazer_format, pppp::Client::Value client) {
    HitObjectPrefix prefix;
    if (parse_hitobject_prefix(p, line_end, lazer_format, client, prefix))
        reject_hitobject(preceding_was_spinner, prefix.object.type, prefix.rest, line_end);
}

// a decoded record, prefix then details, a slider publishes the Slider
// through parse_slider before this returns, the object is published by the
// section functor
struct HitObjectParseResult {
    enum Value { OK, INVALID_KIND, MALFORMED };
};

inline HitObjectParseResult::Value parse_hitobject_line_scalar(pppp::Beatmap& beatmap, const char* p,
                                                               const char* line_end, bool lazer_format,
                                                               pppp::Client::Value client,
                                                               pppp::HitObject& out) {
    HitObjectPrefix prefix;
    if (!parse_hitobject_prefix(p, line_end, lazer_format, client, prefix))
        return HitObjectParseResult::MALFORMED;
    if (classify_hitobject_kind(prefix.object.type) == HitObjectKind::INVALID)
        return HitObjectParseResult::INVALID_KIND;
    if (!parse_hitobject_details(beatmap, prefix.object, prefix.rest, line_end, lazer_format, client))
        return HitObjectParseResult::MALFORMED;
    out = prefix.object;

    return HitObjectParseResult::OK;
}

// interpret a decoded record before publishing, the raw end time arrives
// unshifted, every published time applies the pre-v5 offset here
inline pppp::HitObject normalize_hitobject(pppp::HitObject object, HitObjectKind::Value kind,
                                           size_t preceding_count, bool preceding_was_spinner, int offset) {
    const bool explicit_combo = (object.type & 4) != 0;
    object.start_time += offset;
    object.new_combo = false;
    object.combo_offset = 0;
    if (kind == HitObjectKind::CIRCLE || kind == HitObjectKind::SLIDER) {
        object.new_combo = !preceding_count || explicit_combo || preceding_was_spinner;
        object.combo_offset = explicit_combo ? static_cast<int>((object.type >> 4) & 7) : 0;
        object.end_time = kind == HitObjectKind::CIRCLE ? object.start_time : 0;
        object.duration = 0;
    } else if (kind == HitObjectKind::SPINNER) {
        object.new_combo = explicit_combo;
        object.position.x = 256;
        object.position.y = 192;
        // lazer publishes EndTime as StartTime + Duration, not always the parsed end
        object.duration = std::max(0.0, object.end_time + offset - object.start_time);
        object.end_time = object.start_time + object.duration;
    } else {
        // a hold's duration clamps against the offset start before offsetting the end
        object.duration = std::max(object.start_time, object.end_time) + offset - object.start_time;
        object.end_time = object.start_time + object.duration;
    }

    return object;
}

#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
struct DeferredSlider {
    const char* line_start;
    const char* p;
    const char* line_end;
    size_t object_index;
};

struct DeferredSliders {
    std::vector<DeferredSlider> entries;
    size_t cursor;
    DeferredSliders()
        : entries(),
          cursor(0) {}
};

// publish a prefix-decoded record through classify/normalize/reject, the
// hit sample is discarded as everywhere in pppp
inline void accept_hitobject(pppp::Beatmap& beatmap, bool& preceding_was_spinner, pppp::HitObject object,
                             const char* line_start, const char* rest, const char* line_end,
                             bool lazer_format, int time_offset, pppp::Client::Value client,
                             const char** unloadable, DeferredSliders* deferred) {
    const HitObjectKind::Value kind = classify_hitobject_kind(object.type);
    const size_t rest_length = static_cast<size_t>(line_end - rest);
    if (kind == HitObjectKind::INVALID) {
        reject_hitobject(preceding_was_spinner, object.type, rest, line_end);
        return;
    }
    if (kind == HitObjectKind::SLIDER && deferred && rest_length && *rest == ',') {
        const size_t index = beatmap.hit_objects.size();
        beatmap.hit_objects.push_back(
            normalize_hitobject(object, kind, index, preceding_was_spinner, time_offset));
        DeferredSlider entry;
        entry.line_start = line_start;
        entry.p = rest + 1;
        entry.line_end = line_end;
        entry.object_index = index;
        deferred->entries.push_back(entry);
        preceding_was_spinner = false;
        return;
    }
    // most objects are circles with no sample or the editor's "0:0:0:0:"
    if (kind == HitObjectKind::CIRCLE && (rest_length == 0 || (rest_length == 9 && short_sample(rest + 1)))) {
        // no sample field in the model
    } else if (!(kind == HitObjectKind::SLIDER
                     ? (rest_length &&
                        parse_slider_as(beatmap, object, rest + 1, line_end, lazer_format, client))
                     : parse_hitobject_details(beatmap, object, rest, line_end, lazer_format, client))) {
        if (client == pppp::Client::STABLE) {
            if (unloadable && !*unloadable) *unloadable = line_start;
        } else {
            reject_hitobject(preceding_was_spinner, object.type, rest, line_end);
        }
        return;
    }
    const size_t preceding_count = beatmap.hit_objects.size();
    beatmap.hit_objects.push_back(
        normalize_hitobject(object, kind, preceding_count, preceding_was_spinner, time_offset));
    preceding_was_spinner = kind == HitObjectKind::SPINNER;
}

// the time field width of a line's first eight comma-keyed bytes, 0 when the
// first three commas are missing or the time is wider than the fixed passes
inline unsigned hitobject_time_digits(const char* p, const HitObjectParseConstants& constants,
                                      Bytes32& ascii_out, unsigned& commas_out) {
    ascii_out = load32(p);
    commas_out = equal_mask32(ascii_out, constants.comma);
    unsigned commas = commas_out;
    const unsigned x_end = trailing_zeros(commas);
    if (x_end >= 32) return 0;

    commas &= commas - 1;
    const unsigned y_end = trailing_zeros(commas);
    if (y_end >= 32) return 0;

    commas &= commas - 1;
    const unsigned time_end = trailing_zeros(commas);
    if (time_end >= 32) return 0;

    const unsigned digits = time_end - y_end - 1;
    return digits >= 1 && digits <= 7 ? digits : 0;
}

// parse lines whose time has TimeDigits digits, with 1-3 digit x/y, 1-3
// digit type and 1-2 digit hitSound, times only grow so one width covers a
// long run, returns at the first other line, the time combine is SSE2 only
template <unsigned TimeDigits>
inline const char* parse_hitobjects_fixed_time(
    pppp::Beatmap& beatmap, const HitObjectParseConstants& constants, bool& preceding_was_spinner_ref,
    const char* p, const char* file_end, bool lazer_format, int time_offset, pppp::Client::Value client,
    const char** unloadable, DeferredSliders* deferred, const Bytes32& first_ascii, unsigned first_commas) {
    bool preceding_was_spinner = preceding_was_spinner_ref;
    bool use_first = true;
    while (p < file_end) {
        const char* line_start = p;
        Bytes32 ascii;
        unsigned commas;
        if (use_first) {
            ascii = first_ascii;
            commas = first_commas;
            use_first = false;
        } else {
            ascii = load32(p);
            commas = equal_mask32(ascii, constants.comma);
        }
        const unsigned nondigits = nondigit_mask32(ascii);

        const PrefixLayout& layout = PREFIX_LAYOUTS<TimeDigits>()[commas & 0xff];
        unsigned prefix_end = layout.common_end;
        unsigned mask_index = layout.common_index;
        const unsigned common = (2u << prefix_end) - 1; // through the byte after
        if ((nondigits & common) != layout.common_delimiters ||
            (commas & layout.common_delimiters & (common >> 1)) !=
                (layout.common_delimiters & (common >> 1))) {
            // longer type or hitSound, measure both digit runs
            const unsigned type_at = layout.x + layout.y + TimeDigits + 3;
            const unsigned type_digits = trailing_zeros(nondigits >> type_at);
            if (!layout.x || type_digits - 1 > 2) break;
            const unsigned sound_at = type_at + type_digits + 1;
            const unsigned sound_digits = trailing_zeros(nondigits >> sound_at);
            if (sound_digits - 1 > 1) break;
            prefix_end = sound_at + sound_digits;
            const unsigned delimiters = (1u << layout.x) | (1u << (layout.x + layout.y + 1)) |
                                        (1u << (type_at - 1)) | (1u << (type_at + type_digits));
            if ((nondigits & ((1u << prefix_end) - 1)) != delimiters || (commas & delimiters) != delimiters)
                break;
            mask_index += (type_digits - 1) * 2 + sound_digits - 1;
        }
        // a NUL is padding only at the end of the input
        const char after = p[prefix_end];
        if (after != ',' && after != '\r' && after != '\n' && (after != '\0' || p + prefix_end != file_end))
            break;

        unsigned fields[4];
        double time;
#if defined(PPPP_ENGINE_AVX2)
        const LaneMasks& masks = LANE_MASKS[mask_index];
        const __m256i placed = _mm256_shuffle_epi8(
            _mm256_permutevar8x32_epi32(_mm256_sub_epi8(ascii, constants.zero),
                                        _mm256_load_si256(reinterpret_cast<const __m256i*>(masks.perm))),
            _mm256_load_si256(reinterpret_cast<const __m256i*>(masks.shuf)));
        const __m256i values = _mm256_madd_epi16(
            _mm256_maddubs_epi16(placed,
                                 _mm256_setr_epi8(0, 100, 10, 1, 0, 100, 10, 1, 0, 100, 10, 1, 0, 0, 10, 1, 0,
                                                  0, 10, 1, 0, 0, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1)),
            _mm256_setr_epi16(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 100, 1, 100, 1));
        const __m128i time_groups = _mm256_extracti128_si256(values, 1);
        __m128i field_values = _mm_add_epi32(_mm256_castsi256_si128(values), _mm_slli_si128(time_groups, 12));
        if (client == pppp::Client::STABLE)
            field_values = _mm_min_epu32(field_values, _mm_setr_epi32(512, 512, -1, -1));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(fields), field_values);
        const unsigned time_high = static_cast<unsigned>(_mm_cvtsi128_si32(_mm_srli_si128(time_groups, 8)));
        const unsigned time_low = static_cast<unsigned>(_mm_cvtsi128_si32(_mm_srli_si128(time_groups, 12)));
        time = static_cast<double>(time_high * 10000u + time_low);
#elif defined(PPPP_ENGINE_SSSE3)
        Bytes32 digits;
        digits.low = _mm_sub_epi8(ascii.low, constants.zero);
        digits.high = _mm_sub_epi8(ascii.high, constants.zero);
        const PrefixShuffle& masks = PREFIX_SHUFFLES[mask_index];
        const __m128i low =
            _mm_shuffle_epi8(digits.low, _mm_load_si128(reinterpret_cast<const __m128i*>(masks.bytes)));
        const __m128i high =
            _mm_shuffle_epi8(digits.high, _mm_load_si128(reinterpret_cast<const __m128i*>(masks.high)));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(fields), decimal_groups(_mm_or_si128(low, high)));
        const __m128i time_groups = decimal_groups(
            _mm_shuffle_epi8(digits.low, _mm_load_si128(reinterpret_cast<const __m128i*>(masks.bytes + 16))));
        const unsigned time_high = static_cast<unsigned>(_mm_cvtsi128_si32(_mm_srli_si128(time_groups, 8)));
        const unsigned time_low = static_cast<unsigned>(_mm_cvtsi128_si32(_mm_srli_si128(time_groups, 12)));
        time = static_cast<double>(time_high * 10000u + time_low);
#elif defined(PPPP_ENGINE_NEON)
        // vqtbl2q_u8 indexes both halves, one shuffle for x/y/type/hitSound and one
        // for time, the time combine adds the 10000 and 1 groups as u64
        Bytes32 digits;
        digits.val[0] = vsubq_u8(ascii.val[0], constants.zero);
        digits.val[1] = vsubq_u8(ascii.val[1], constants.zero);
        const PrefixShuffle& masks = PREFIX_SHUFFLES[mask_index];
        vst1q_u32(fields, decimal_groups(vqtbl2q_u8(digits, vld1q_u8(masks.bytes))));
        const uint32x4_t time_groups = decimal_groups(vqtbl2q_u8(digits, vld1q_u8(masks.bytes + 16)));
        const unsigned weights[2] = {10000, 1};
        const uint32x2_t terms = vmul_u32(vget_high_u32(time_groups), vld1_u32(weights));
        time = vgetq_lane_f64(vcvtq_f64_u64(vmovl_u32(vpadd_u32(terms, terms))), 0);
#endif

        const unsigned first_ending = first_line_end32(ascii);
        const char* line_end = first_ending < 32 ? p + first_ending : find_line_end(p + 32, file_end);

#if !defined(PPPP_ENGINE_AVX2)
        if (client == pppp::Client::STABLE) {
            fields[0] = fields[0] > 512u ? 512u : fields[0];
            fields[1] = fields[1] > 512u ? 512u : fields[1];
        }
#endif

        pppp::HitObject object;
        object.position.x = static_cast<float>(fields[0]);
        object.position.y = static_cast<float>(fields[1]);
        object.start_time = time;
        object.type = fields[2];
        object.hitsound = fields[3];
        object.end_time = 0;
        object.duration = 0;
        object.slider = -1;
        object.new_combo = false;
        object.combo_offset = 0;
        // integral x/y, pre-v128 truncation is a no-op
        accept_hitobject(beatmap, preceding_was_spinner, object, line_start, p + prefix_end, line_end,
                         lazer_format, time_offset, client, unloadable, deferred);
        if (client == pppp::Client::STABLE && unloadable && *unloadable) {
            preceding_was_spinner_ref = preceding_was_spinner;
            return file_end;
        }

        p = after_line_ending(line_end, file_end);
    }
    preceding_was_spinner_ref = preceding_was_spinner;

    return p;
}
#endif // PPPP_ENGINE_AVX2 || PPPP_ENGINE_NEON

struct HitObjectsSectionLine {
    pppp::Beatmap* beatmap;
    int time_offset;
    bool lazer_format;
    pppp::Client::Value client;
    // whether the previous object in source order is a spinner, a rejected line
    // counts too
    bool preceding_was_spinner;
    const char** unloadable;
    void operator()(nonstd::string_view line) {
        if (unloadable && *unloadable) return;
        // stable skips lines starting with a space or '_', lazer parses them
        if (client == pppp::Client::STABLE && !line.empty() && (line[0] == ' ' || line[0] == '_')) return;
        const char* p = line.data();
        const char* line_end = p + line.size();
        pppp::HitObject object;
        const HitObjectParseResult::Value result =
            parse_hitobject_line_scalar(*beatmap, p, line_end, lazer_format, client, object);
        if (result == HitObjectParseResult::OK) {
            const HitObjectKind::Value kind = classify_hitobject_kind(object.type);
            const size_t preceding_count = beatmap->hit_objects.size();
            beatmap->hit_objects.push_back(
                normalize_hitobject(object, kind, preceding_count, preceding_was_spinner, time_offset));
            preceding_was_spinner = kind == HitObjectKind::SPINNER;
        } else if (client == pppp::Client::STABLE && result == HitObjectParseResult::MALFORMED) {
            if (unloadable) *unloadable = p;
        } else {
            reject_hitobject_line(preceding_was_spinner, p, line_end, lazer_format, client);
        }
    }
};

#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
// parse deferred slider bodies in source order, stopping at the first stable
// unloadable line or signalling a retry without deferral when lazer rejects one
inline bool parse_deferred_sliders(pppp::Beatmap& beatmap, DeferredSliders& deferred, bool lazer_format,
                                   pppp::Client::Value client, const char** unloadable, bool* retry) {
    while (deferred.cursor < deferred.entries.size()) {
        const DeferredSlider& entry = deferred.entries[deferred.cursor];
#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_SSSE3)
        if (deferred.cursor + 1 < deferred.entries.size())
            _mm_prefetch(deferred.entries[deferred.cursor + 1].p, _MM_HINT_T0);
#endif
        if (client == pppp::Client::STABLE && unloadable && *unloadable && entry.line_start >= *unloadable)
            return false;

        pppp::HitObject& object = beatmap.hit_objects[entry.object_index];
        if (!parse_slider_as(beatmap, object, entry.p, entry.line_end, lazer_format, client)) {
            if (client == pppp::Client::STABLE) {
                if (unloadable && (!*unloadable || entry.line_start < *unloadable))
                    *unloadable = entry.line_start;
            } else if (retry) {
                *retry = true;
            }

            return false;
        }
        ++deferred.cursor;
    }

    return true;
}
#endif

// parse one [HitObjects] section and publish accepted objects, the
// preceding-was-spinner flag persists across repeated sections
inline const char* parse_hitobjects_section(pppp::Beatmap& beatmap, const char* p, const char* end,
                                            int time_offset, bool lazer_format, bool& preceding_was_spinner,
                                            pppp::Client::Value client, const char** unloadable,
                                            bool defer_sliders, bool& retry) {
#if defined(PPPP_ENGINE_AVX2) || defined(PPPP_ENGINE_NEON) || defined(PPPP_ENGINE_SSSE3)
    {
        // each line's comma layout picks the one fixed-time pass for its width,
        // a run of that width drains in the pass, any other line falls through
        // to the scalar body, same as for_each_section_line
        const HitObjectParseConstants constants;
        DeferredSliders deferred;
        while (p < end) {
            while (p < end) {
                const char* start = p;
                Bytes32 ascii;
                unsigned commas;
                const unsigned digits = hitobject_time_digits(p, constants, ascii, commas);
                if (!digits) break;

                DeferredSliders* queue = defer_sliders ? &deferred : 0;
                switch (digits) {
                    case 1:
                        p = parse_hitobjects_fixed_time<1>(beatmap, constants, preceding_was_spinner, p, end,
                                                           lazer_format, time_offset, client, unloadable,
                                                           queue, ascii, commas);
                        break;
                    case 2:
                        p = parse_hitobjects_fixed_time<2>(beatmap, constants, preceding_was_spinner, p, end,
                                                           lazer_format, time_offset, client, unloadable,
                                                           queue, ascii, commas);
                        break;
                    case 3:
                        p = parse_hitobjects_fixed_time<3>(beatmap, constants, preceding_was_spinner, p, end,
                                                           lazer_format, time_offset, client, unloadable,
                                                           queue, ascii, commas);
                        break;
                    case 4:
                        p = parse_hitobjects_fixed_time<4>(beatmap, constants, preceding_was_spinner, p, end,
                                                           lazer_format, time_offset, client, unloadable,
                                                           queue, ascii, commas);
                        break;
                    case 5:
                        p = parse_hitobjects_fixed_time<5>(beatmap, constants, preceding_was_spinner, p, end,
                                                           lazer_format, time_offset, client, unloadable,
                                                           queue, ascii, commas);
                        break;
                    case 6:
                        p = parse_hitobjects_fixed_time<6>(beatmap, constants, preceding_was_spinner, p, end,
                                                           lazer_format, time_offset, client, unloadable,
                                                           queue, ascii, commas);
                        break;
                    default:
                        p = parse_hitobjects_fixed_time<7>(beatmap, constants, preceding_was_spinner, p, end,
                                                           lazer_format, time_offset, client, unloadable,
                                                           queue, ascii, commas);
                        break;
                }
                if (p == start) break;
                if (client == pppp::Client::STABLE && unloadable && *unloadable) break;
            }
            if (client == pppp::Client::STABLE && unloadable && *unloadable) break;
            if (p >= end) break;
            const char c = *p;
            if (c == '\r' || c == '\n') {
                ++p;
                continue;
            }
            const char* line_end = find_line_end(p, end);
            if (c == '[' && section_header_line(p, line_end, client)) break;
            // stable skips indented lines, lazer parses them
            if (client == pppp::Client::STABLE && (c == ' ' || c == '_')) {
                p = after_line_ending(line_end, end);
                continue;
            }
            if (!ignored_line(p, line_end)) {
                if (defer_sliders && deferred.cursor < deferred.entries.size() &&
                    !parse_deferred_sliders(beatmap, deferred, lazer_format, client, unloadable, &retry))
                    return end;

                pppp::HitObject object;
                const HitObjectParseResult::Value result =
                    parse_hitobject_line_scalar(beatmap, p, line_end, lazer_format, client, object);
                if (result == HitObjectParseResult::OK) {
                    const HitObjectKind::Value kind = classify_hitobject_kind(object.type);
                    const size_t preceding_count = beatmap.hit_objects.size();
                    beatmap.hit_objects.push_back(normalize_hitobject(object, kind, preceding_count,
                                                                      preceding_was_spinner, time_offset));
                    preceding_was_spinner = kind == HitObjectKind::SPINNER;
                } else if (client == pppp::Client::STABLE && result == HitObjectParseResult::MALFORMED) {
                    if (unloadable && !*unloadable) *unloadable = p;
                    break;
                } else {
                    reject_hitobject_line(preceding_was_spinner, p, line_end, lazer_format, client);
                }
            }
            p = after_line_ending(line_end, end);
        }
        if (defer_sliders &&
            !parse_deferred_sliders(beatmap, deferred, lazer_format, client, unloadable, &retry))
            return end;

        if (client == pppp::Client::STABLE && unloadable && *unloadable) return end;

        return p;
    }
#endif
    (void)defer_sliders;
    (void)retry;
    HitObjectsSectionLine parse_line;
    parse_line.beatmap = &beatmap;
    parse_line.time_offset = time_offset;
    parse_line.lazer_format = lazer_format;
    parse_line.client = client;
    parse_line.preceding_was_spinner = preceding_was_spinner;
    parse_line.unloadable = unloadable;
    const char* next = for_each_section_line(p, end, parse_line, client);
    preceding_was_spinner = parse_line.preceding_was_spinner;
    if (unloadable && *unloadable) return end;

    return next;
}
