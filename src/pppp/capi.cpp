#include "pppp/capi.h"

#include "pppp/backend.h"
#include "pppp/beatmap.h"
#include "pppp/difficulty.h"
#include "pppp/isa/implementation.h"
#include "pppp/mods.h"
#include "pppp/performance.h"
#include "pppp/rulesets/fruits/difficulty/calculator.h"
#include "pppp/rulesets/mania/beatmap_converter.h"
#include "pppp/rulesets/mania/difficulty/calculator.h"
#include "pppp/rulesets/osu/difficulty/calculator.h"
#include "pppp/rulesets/taiko/difficulty/calculator.h"
#include "pppp/score.h"

#include <cstring>
#include <new>
#include <vector>

struct PpppBeatmap {
    pppp::Beatmap map;
    unsigned refs;
};

struct PpppRuleset {
    int id;
};

struct PpppMods {
    pppp::Mods mods;
};

struct PpppDifficultyCalculator {
    PpppBeatmap* beatmap;
    pppp::DifficultyRequest difficulty;
    int ruleset_id;
    bool clock_rate_explicit;
};

struct PpppOsuDifficultyCalculator : PpppDifficultyCalculator {};
struct PpppTaikoDifficultyCalculator : PpppDifficultyCalculator {};
struct PpppCatchDifficultyCalculator : PpppDifficultyCalculator {};
struct PpppManiaDifficultyCalculator : PpppDifficultyCalculator {};

struct PpppPerformanceCalculator {
    int ruleset_id;
};

struct PpppOsuPerformanceCalculator : PpppPerformanceCalculator {};
struct PpppTaikoPerformanceCalculator : PpppPerformanceCalculator {};
struct PpppCatchPerformanceCalculator : PpppPerformanceCalculator {};
struct PpppManiaPerformanceCalculator : PpppPerformanceCalculator {};

struct PpppTimedResult {
    std::vector<pppp::TimedDifficultyAttributes> entries;
    int ruleset;
};

struct PpppStrains {
    pppp::Strains strains;
    int ruleset;
};

namespace {
#if defined(_MSC_VER)
    __declspec(thread) char g_last_message[256];
    __declspec(thread) PpppBool g_has_message;
#else
    __thread char g_last_message[256];
    __thread PpppBool g_has_message;
#endif

    void clear_error() {
        g_last_message[0] = '\0';
        g_has_message = 0;
    }

    void set_error(const char* message) {
        if (!message) message = "unknown error";

        size_t length = std::strlen(message);
        if (length >= sizeof(g_last_message)) length = sizeof(g_last_message) - 1;

        std::memcpy(g_last_message, message, length);
        g_last_message[length] = '\0';
        g_has_message = 1;
    }

    PpppErrorCode to_error_code(pppp::StatusCode::Value code) {
        switch (code) {
            case pppp::StatusCode::OK: return Pppp_Success;
            case pppp::StatusCode::INVALID_ARGUMENT: return Pppp_InvalidArgument;
            case pppp::StatusCode::ALLOCATION: return Pppp_Allocation;
            case pppp::StatusCode::PARSE: return Pppp_Parse;
            case pppp::StatusCode::NO_SLIDER_PATH_BACKEND: return Pppp_NoSliderPathBackend;
            case pppp::StatusCode::SLIDER_PATH: return Pppp_SliderPath;
            case pppp::StatusCode::INTERNAL: return Pppp_Internal;
            case pppp::StatusCode::UNLOADABLE: return Pppp_Parse;
        }

        return Pppp_Failure;
    }

    PpppErrorCode status_error(const pppp::Status& status) {
        if (status.ok()) return Pppp_Success;

        set_error(status.message());

        return to_error_code(status.code());
    }

    PpppErrorCode get_text(const char* data, size_t length, char* buffer, PpppInt32* size) {
        if (!size) {
            set_error("a size is required");
            return Pppp_InvalidArgument;
        }

        const PpppInt32 required = static_cast<PpppInt32>(length + 1);

        if (!buffer) {
            *size = required;

            return Pppp_BufferSizeQuery;
        }

        if (*size < 1) {
            set_error("the buffer size must be positive");

            return Pppp_InvalidArgument;
        }

        PpppInt32 copy = static_cast<PpppInt32>(length);
        if (copy > *size - 1) copy = *size - 1;

        if (copy > 0) std::memcpy(buffer, data, static_cast<size_t>(copy));
        buffer[copy] = '\0';

        return Pppp_Success;
    }

    PpppErrorCode get_vector_text(const std::vector<char>& text, char* buffer, PpppInt32* size) {
        if (text.empty()) return get_text("", 0, buffer, size);

        return get_text(&text[0], text.size() - 1, buffer, size);
    }

    void retain(PpppBeatmap* beatmap) { beatmap->refs++; }

    void release(PpppBeatmap* beatmap) {
        if (!beatmap) return;

        if (--beatmap->refs == 0) delete beatmap;
    }

    void fill_native(PpppNativeBeatmap* out, PpppBeatmap* handle) {
        const pppp::Beatmap& map = handle->map;

        out->handle = handle;
        out->ruleset_id = map.mode;
        out->beatmap_id = map.beatmap_id;
        out->approach_rate = map.difficulty.approach_rate;
        out->drain_rate = map.difficulty.drain_rate;
        out->overall_difficulty = map.difficulty.overall_difficulty;
        out->circle_size = map.difficulty.circle_size;
        out->slider_multiplier = map.difficulty.slider_multiplier;
        out->slider_tick_rate = map.difficulty.slider_tick_rate;
        out->format_version = map.format_version;
        out->stack_leniency = map.stack_leniency;
    }

    const char* ruleset_short_name(int id) {
        switch (id) {
            case pppp::RulesetId::OSU: return "osu";
            case pppp::RulesetId::TAIKO: return "taiko";
            case pppp::RulesetId::FRUITS: return "fruits";
            case pppp::RulesetId::MANIA: return "mania";
        }

        return 0;
    }

    int ruleset_id_from_short_name(const char* name) {
        if (std::strcmp(name, "osu") == 0) return pppp::RulesetId::OSU;
        if (std::strcmp(name, "taiko") == 0) return pppp::RulesetId::TAIKO;
        if (std::strcmp(name, "fruits") == 0) return pppp::RulesetId::FRUITS;
        if (std::strcmp(name, "mania") == 0) return pppp::RulesetId::MANIA;

        return -1;
    }

    bool client_value(PpppClient client, pppp::Client::Value& out) {
        switch (client) {
            case Pppp_Stable: out = pppp::Client::STABLE; return true;
            case Pppp_Lazer: out = pppp::Client::LAZER; return true;
        }

        return false;
    }

    void set_calculator_clock_rate(PpppDifficultyCalculator* calculator, double clock_rate) {
        calculator->difficulty.clock_rate = clock_rate;
        calculator->clock_rate_explicit = true;
    }

    void clear_calculator_clock_rate(PpppDifficultyCalculator* calculator) {
        calculator->difficulty.clock_rate = 1.0;
        calculator->clock_rate_explicit = false;
    }

    bool is_rate_mod(pppp::ModId id) {
        return id == pppp::MOD_DT || id == pppp::MOD_NC || id == pppp::MOD_HT || id == pppp::MOD_DC ||
               id == pppp::MOD_WU || id == pppp::MOD_WD || id == pppp::MOD_AS;
    }

    void prepare_request(const PpppDifficultyCalculator* calculator, PpppMods* mods, pppp::Mods& effective,
                         pppp::DifficultyRequest& request) {
        request = calculator->difficulty;
        if (mods) request.mods = &mods->mods;

        if (!calculator->clock_rate_explicit) {
            if (mods) request.clock_rate = mods->mods.clock_rate();
            return;
        }

        if (mods && calculator->difficulty.clock_rate == mods->mods.clock_rate()) return;

        if (mods) {
            for (size_t i = 0; i < mods->mods.size(); i++)
                if (!is_rate_mod(mods->mods[i].id)) effective.push_back(mods->mods[i]);
        }

        pppp::Mod rate;
        pppp::mod_make(&rate, pppp::MOD_AS);
        pppp::mod_variable_rate(rate).initial_rate = calculator->difficulty.clock_rate;
        effective.push_back(rate);
        request.mods = &effective;
    }

    PpppErrorCode calculate_into(const PpppDifficultyCalculator* calculator, PpppMods* mods,
                                 pppp::DifficultyResult& out) {
        pppp::Mods effective;
        pppp::DifficultyRequest request;
        prepare_request(calculator, mods, effective, request);

        return status_error(pppp::calculate_difficulty(request, out));
    }

    template <class Calculator, class Native>
    PpppErrorCode create_calculator(int expected_ruleset, PpppRuleset* ruleset, PpppBeatmap* beatmap,
                                    Native* out) {
        clear_error();

        if (!ruleset || !beatmap || !out) {
            set_error("a ruleset, a beatmap and an output are required");

            return Pppp_InvalidArgument;
        }

        if (ruleset->id != expected_ruleset) {
            set_error("the ruleset doesn't match the calculator");

            return Pppp_UnexpectedRuleset;
        }

        Calculator* calculator = new (std::nothrow) Calculator;
        if (!calculator) {
            set_error("out of memory");

            return Pppp_Allocation;
        }

        calculator->beatmap = beatmap;
        calculator->ruleset_id = expected_ruleset;
        calculator->difficulty.beatmap = &beatmap->map;
        calculator->difficulty.mods = 0;
        calculator->difficulty.clock_rate = 1.0;
        calculator->difficulty.ruleset = static_cast<pppp::RulesetId::Value>(expected_ruleset);
        calculator->clock_rate_explicit = false;
        retain(beatmap);
        out->handle = calculator;

        return Pppp_Success;
    }

    template <class Calculator>
    void destroy_calculator(Calculator* calculator) {
        if (!calculator) return;

        release(calculator->beatmap);
        delete calculator;
    }

    void fill_osu(PpppOsuDifficultyAttributes* out, const pppp::osu::DifficultyAttributes& attributes) {
        out->star_rating = attributes.star_rating;
        out->max_combo = attributes.max_combo;
        out->aim_difficulty = attributes.aim_difficulty;
        out->speed_difficulty = attributes.speed_difficulty;
        out->reading_difficulty = attributes.reading_difficulty;
        out->flashlight_difficulty = attributes.flashlight_difficulty;
        out->slider_factor = attributes.slider_factor;
        out->aim_difficult_strain_count = attributes.aim_difficult_strain_count;
        out->speed_difficult_strain_count = attributes.speed_difficult_strain_count;
        out->reading_difficult_note_count = attributes.reading_difficult_note_count;
        out->aim_difficult_slider_count = attributes.aim_difficult_slider_count;
        out->aim_top_weighted_slider_factor = attributes.aim_top_weighted_slider_factor;
        out->speed_top_weighted_slider_factor = attributes.speed_top_weighted_slider_factor;
        out->speed_note_count = attributes.speed_note_count;
        out->hit_circle_count = attributes.hit_circle_count;
        out->slider_count = attributes.slider_count;
        out->large_tick_count = attributes.large_tick_count;
        out->spinner_count = attributes.spinner_count;
        out->nested_score_per_object = attributes.nested_score_per_object;
        out->legacy_score_base_multiplier = attributes.legacy_score_base_multiplier;
        out->maximum_legacy_combo_score = attributes.maximum_legacy_combo_score;
    }

    void fill_taiko(PpppTaikoDifficultyAttributes* out, const pppp::taiko::DifficultyAttributes& attributes) {
        out->star_rating = attributes.star_rating;
        out->max_combo = attributes.max_combo;
        out->mechanical_difficulty = attributes.mechanical_difficulty;
        out->rhythm_difficulty = attributes.rhythm_difficulty;
        out->reading_difficulty = attributes.reading_difficulty;
        out->colour_difficulty = attributes.colour_difficulty;
        out->stamina_difficulty = attributes.stamina_difficulty;
        out->mono_stamina_factor = attributes.mono_stamina_factor;
        out->consistency_factor = attributes.consistency_factor;
        out->stamina_top_strains = attributes.stamina_top_strains;
    }

    void fill_catch(PpppCatchDifficultyAttributes* out,
                    const pppp::fruits::DifficultyAttributes& attributes) {
        out->star_rating = attributes.star_rating;
        out->max_combo = attributes.max_combo;
    }

    void fill_mania(PpppManiaDifficultyAttributes* out, const pppp::mania::DifficultyAttributes& attributes) {
        out->star_rating = attributes.star_rating;
        out->max_combo = attributes.max_combo;
    }

    void from_native(const PpppOsuDifficultyAttributes& in, pppp::DifficultyResult& out) {
        pppp::osu::DifficultyAttributes attributes;
        attributes.star_rating = in.star_rating;
        attributes.max_combo = in.max_combo;
        attributes.aim_difficulty = in.aim_difficulty;
        attributes.speed_difficulty = in.speed_difficulty;
        attributes.reading_difficulty = in.reading_difficulty;
        attributes.flashlight_difficulty = in.flashlight_difficulty;
        attributes.slider_factor = in.slider_factor;
        attributes.aim_difficult_strain_count = in.aim_difficult_strain_count;
        attributes.speed_difficult_strain_count = in.speed_difficult_strain_count;
        attributes.reading_difficult_note_count = in.reading_difficult_note_count;
        attributes.aim_difficult_slider_count = in.aim_difficult_slider_count;
        attributes.aim_top_weighted_slider_factor = in.aim_top_weighted_slider_factor;
        attributes.speed_top_weighted_slider_factor = in.speed_top_weighted_slider_factor;
        attributes.speed_note_count = in.speed_note_count;
        attributes.hit_circle_count = in.hit_circle_count;
        attributes.slider_count = in.slider_count;
        attributes.large_tick_count = in.large_tick_count;
        attributes.spinner_count = in.spinner_count;
        attributes.nested_score_per_object = in.nested_score_per_object;
        attributes.legacy_score_base_multiplier = in.legacy_score_base_multiplier;
        attributes.maximum_legacy_combo_score = in.maximum_legacy_combo_score;
        out = pppp::DifficultyResult(attributes);
    }

    void from_native(const PpppTaikoDifficultyAttributes& in, pppp::DifficultyResult& out) {
        pppp::taiko::DifficultyAttributes attributes;
        attributes.star_rating = in.star_rating;
        attributes.max_combo = in.max_combo;
        attributes.mechanical_difficulty = in.mechanical_difficulty;
        attributes.rhythm_difficulty = in.rhythm_difficulty;
        attributes.reading_difficulty = in.reading_difficulty;
        attributes.colour_difficulty = in.colour_difficulty;
        attributes.stamina_difficulty = in.stamina_difficulty;
        attributes.mono_stamina_factor = in.mono_stamina_factor;
        attributes.consistency_factor = in.consistency_factor;
        attributes.stamina_top_strains = in.stamina_top_strains;
        out = pppp::DifficultyResult(attributes);
    }

    void from_native(const PpppCatchDifficultyAttributes& in, pppp::DifficultyResult& out) {
        pppp::fruits::DifficultyAttributes attributes;
        attributes.star_rating = in.star_rating;
        attributes.max_combo = in.max_combo;
        out = pppp::DifficultyResult(attributes);
    }

    void from_native(const PpppManiaDifficultyAttributes& in, pppp::DifficultyResult& out) {
        pppp::mania::DifficultyAttributes attributes;
        attributes.star_rating = in.star_rating;
        attributes.max_combo = in.max_combo;
        out = pppp::DifficultyResult(attributes);
    }

    void fill_optional(PpppOptionalDouble* out, const nonstd::optional<double>& value) {
        out->has_value = value.has_value() ? 1 : 0;
        out->value = value.has_value() ? value.value() : 0.0;
    }

    void fill_performance(PpppOsuPerformanceAttributes* out,
                          const pppp::osu::PerformanceAttributes& attributes) {
        out->total = attributes.total;
        out->aim = attributes.aim;
        out->speed = attributes.speed;
        out->accuracy = attributes.accuracy;
        out->flashlight = attributes.flashlight;
        out->reading = attributes.reading;
        out->effective_miss_count = attributes.effective_miss_count;
        out->combo_based_estimated_miss_count = attributes.combo_based_estimated_miss_count;
        fill_optional(&out->score_based_estimated_miss_count, attributes.score_based_estimated_miss_count);
        out->aim_estimated_slider_breaks = attributes.aim_estimated_slider_breaks;
        out->speed_estimated_slider_breaks = attributes.speed_estimated_slider_breaks;
        fill_optional(&out->speed_deviation, attributes.speed_deviation);
    }

    void fill_performance(PpppTaikoPerformanceAttributes* out,
                          const pppp::taiko::PerformanceAttributes& attributes) {
        out->total = attributes.total;
        out->difficulty = attributes.difficulty;
        out->accuracy = attributes.accuracy;
        fill_optional(&out->estimated_unstable_rate, attributes.estimated_unstable_rate);
    }

    void fill_performance(PpppCatchPerformanceAttributes* out,
                          const pppp::fruits::PerformanceAttributes& attributes) {
        out->total = attributes.total;
    }

    void fill_performance(PpppManiaPerformanceAttributes* out,
                          const pppp::mania::PerformanceAttributes& attributes) {
        out->total = attributes.total;
        out->difficulty = attributes.difficulty;
    }

    void fill_score_info(pppp::ScoreInfo& out, const PpppNativeScoreInfo& score) {
        out.statistics[pppp::HIT_RESULT_MISS] = score.count_miss;
        out.statistics[pppp::HIT_RESULT_MEH] = score.count_meh;
        out.statistics[pppp::HIT_RESULT_OK] = score.count_ok;
        out.statistics[pppp::HIT_RESULT_GOOD] = score.count_good;
        out.statistics[pppp::HIT_RESULT_GREAT] = score.count_great;
        out.statistics[pppp::HIT_RESULT_PERFECT] = score.count_perfect;
        out.statistics[pppp::HIT_RESULT_SMALL_TICK_MISS] = score.count_small_tick_miss;
        out.statistics[pppp::HIT_RESULT_SMALL_TICK_HIT] = score.count_small_tick_hit;
        out.statistics[pppp::HIT_RESULT_LARGE_TICK_MISS] = score.count_large_tick_miss;
        out.statistics[pppp::HIT_RESULT_LARGE_TICK_HIT] = score.count_large_tick_hit;
        out.statistics[pppp::HIT_RESULT_SLIDER_TAIL_HIT] = score.count_slider_tail_hit;
        out.max_combo = score.max_combo;
        out.accuracy = score.accuracy;

        if (score.legacy_total_score.has_value)
            out.legacy_total_score = static_cast<pppp_int64>(score.legacy_total_score.value);

        if (score.mods) out.mods = score.mods->mods;
    }

    PpppErrorCode validate_performance(const PpppPerformanceCalculator* calculator,
                                       const PpppNativeScoreInfo* score) {
        if (!calculator || !score) {
            set_error("a calculator and a score are required");

            return Pppp_InvalidArgument;
        }

        if (!score->ruleset || !score->beatmap) {
            set_error("the score requires a ruleset and a beatmap");

            return Pppp_InvalidArgument;
        }

        if (score->ruleset->id != calculator->ruleset_id) {
            set_error("the score is for another ruleset");

            return Pppp_UnexpectedRuleset;
        }

        return Pppp_Success;
    }

    template <class NativeDifficulty>
    PpppErrorCode prepare_difficulty(const PpppPerformanceCalculator* calculator,
                                     const PpppNativeScoreInfo* score, const NativeDifficulty* difficulty,
                                     pppp::DifficultyResult& out) {
        if (difficulty) {
            from_native(*difficulty, out);
        } else {
            pppp::DifficultyRequest request;
            request.beatmap = &score->beatmap->map;
            request.mods = score->mods ? &score->mods->mods : 0;
            request.clock_rate = score->mods ? score->mods->mods.clock_rate() : 1.0;
            request.ruleset = static_cast<pppp::RulesetId::Value>(calculator->ruleset_id);

            const pppp::Status status = pppp::calculate_difficulty(request, out);
            if (!status.ok()) return status_error(status);
        }

        if (out.ruleset() != static_cast<pppp::RulesetId::Value>(calculator->ruleset_id)) {
            set_error("the difficulty attributes are for another ruleset");

            return Pppp_UnexpectedRuleset;
        }

        return Pppp_Success;
    }

    template <class NativeDifficulty>
    PpppErrorCode
    calculate_performance_into(const PpppPerformanceCalculator* calculator, const PpppNativeScoreInfo* score,
                               const NativeDifficulty* difficulty, pppp::PerformanceResult& out) {
        const PpppErrorCode checked = validate_performance(calculator, score);
        if (checked != Pppp_Success) return checked;

        pppp::DifficultyResult attributes;
        const PpppErrorCode prepared = prepare_difficulty(calculator, score, difficulty, attributes);
        if (prepared != Pppp_Success) return prepared;

        pppp::ScoreInfo info;
        fill_score_info(info, *score);

        pppp::PerformanceRequest request;
        request.difficulty = &attributes;
        request.score = &info;
        request.beatmap = &score->beatmap->map;
        request.mods = score->mods ? &score->mods->mods : 0;
        request.clock_rate = score->mods ? score->mods->mods.clock_rate() : 1.0;

        return status_error(pppp::calculate_performance(request, out));
    }

    template <class Calculator, class Native>
    PpppErrorCode create_performance_calculator(int expected_ruleset, Native* out) {
        clear_error();

        if (!out) {
            set_error("an output is required");
            return Pppp_InvalidArgument;
        }

        Calculator* calculator = new (std::nothrow) Calculator;
        if (!calculator) {
            set_error("out of memory");
            return Pppp_Allocation;
        }

        calculator->ruleset_id = expected_ruleset;
        out->handle = calculator;

        return Pppp_Success;
    }

    bool fill_timed(PpppTimedOsuDifficultyAttributes* out, const pppp::TimedDifficultyAttributes& entry) {
        const pppp::osu::DifficultyAttributes* attributes = entry.attributes.osu();
        if (!attributes) return false;

        out->time = entry.time;
        fill_osu(&out->attributes, *attributes);
        return true;
    }

    bool fill_timed(PpppTimedTaikoDifficultyAttributes* out, const pppp::TimedDifficultyAttributes& entry) {
        const pppp::taiko::DifficultyAttributes* attributes = entry.attributes.taiko();
        if (!attributes) return false;

        out->time = entry.time;
        fill_taiko(&out->attributes, *attributes);
        return true;
    }

    bool fill_timed(PpppTimedCatchDifficultyAttributes* out, const pppp::TimedDifficultyAttributes& entry) {
        const pppp::fruits::DifficultyAttributes* attributes = entry.attributes.fruits();
        if (!attributes) return false;

        out->time = entry.time;
        fill_catch(&out->attributes, *attributes);
        return true;
    }

    bool fill_timed(PpppTimedManiaDifficultyAttributes* out, const pppp::TimedDifficultyAttributes& entry) {
        const pppp::mania::DifficultyAttributes* attributes = entry.attributes.mania();
        if (!attributes) return false;

        out->time = entry.time;
        fill_mania(&out->attributes, *attributes);
        return true;
    }

    PpppErrorCode calculate_timed_into(const PpppDifficultyCalculator* calculator, PpppMods* mods,
                                       PpppTimedResult** out) {
        pppp::Mods effective;
        pppp::DifficultyRequest request;
        prepare_request(calculator, mods, effective, request);

        std::vector<pppp::TimedDifficultyAttributes> entries;
        const pppp::Status status = pppp::calculate_timed_difficulty(request, entries);
        if (!status.ok()) return status_error(status);

        PpppTimedResult* result = new (std::nothrow) PpppTimedResult;
        if (!result) {
            set_error("out of memory");
            return Pppp_Allocation;
        }

        result->entries.swap(entries);
        result->ruleset = calculator->ruleset_id;
        *out = result;

        return Pppp_Success;
    }

    template <class NativeTimed>
    PpppErrorCode get_timed(PpppTimedResult* result, int expected_ruleset, NativeTimed* buffer,
                            PpppInt32* size) {
        if (!result || !size) {
            set_error("a result and a size are required");
            return Pppp_InvalidArgument;
        }

        if (result->ruleset != expected_ruleset) {
            set_error("the result is for another ruleset");
            return Pppp_UnexpectedRuleset;
        }

        const PpppInt32 count = static_cast<PpppInt32>(result->entries.size());

        if (!buffer) {
            *size = count;
            return Pppp_BufferSizeQuery;
        }

        if (*size < 0) {
            set_error("the buffer size must not be negative");
            return Pppp_InvalidArgument;
        }

        PpppInt32 copy = count;
        if (copy > *size) copy = *size;

        for (PpppInt32 i = 0; i < copy; i++) {
            if (!fill_timed(&buffer[i], result->entries[static_cast<size_t>(i)])) {
                set_error("the result entries do not match the result ruleset");
                return Pppp_Internal;
            }
        }

        return Pppp_Success;
    }

    PpppErrorCode calculate_strains_into(const PpppDifficultyCalculator* calculator, PpppMods* mods,
                                         PpppStrains** out) {
        pppp::Mods effective;
        pppp::DifficultyRequest request;
        prepare_request(calculator, mods, effective, request);

        pppp::Strains strains;
        const pppp::Status status = pppp::calculate_strains(request, strains);
        if (!status.ok()) return status_error(status);

        PpppStrains* result = new (std::nothrow) PpppStrains;
        if (!result) {
            set_error("out of memory");
            return Pppp_Allocation;
        }

        result->strains = strains;
        result->ruleset = calculator->ruleset_id;
        *out = result;

        return Pppp_Success;
    }

    PpppErrorCode get_doubles(const std::vector<double>& values, double* buffer, PpppInt32* size) {
        if (!size) {
            set_error("a size is required");
            return Pppp_InvalidArgument;
        }

        const PpppInt32 count = static_cast<PpppInt32>(values.size());

        if (!buffer) {
            *size = count;
            return Pppp_BufferSizeQuery;
        }

        if (*size < 0) {
            set_error("the buffer size must not be negative");
            return Pppp_InvalidArgument;
        }

        PpppInt32 copy = count;
        if (copy > *size) copy = *size;

        for (PpppInt32 i = 0; i < copy; i++) buffer[i] = values[static_cast<size_t>(i)];

        return Pppp_Success;
    }

    PpppErrorCode get_strain_series(PpppStrains* result, int expected_ruleset,
                                    const std::vector<double>* series, double* buffer, PpppInt32* size) {
        if (!result || !size) {
            set_error("a result and a size are required");
            return Pppp_InvalidArgument;
        }

        if (result->ruleset != expected_ruleset) {
            set_error("the result is for another ruleset");
            return Pppp_UnexpectedRuleset;
        }

        if (!series) {
            set_error("the result does not hold this strain series");
            return Pppp_Internal;
        }

        return get_doubles(*series, buffer, size);
    }
} // namespace

const char* Pppp_Version(void) { return PPPP_VERSION_STRING; }

PpppUint32 Pppp_VersionNumber(void) { return PPPP_VERSION_NUMBER; }

const char* Pppp_ParserBackend(void) { return pppp::isa::name(pppp::parser_backend()); }

const char* Pppp_MathBackend(void) { return pppp::isa::name(pppp::math_backend()); }

const char* Pppp_ErrorHandler_GetLastMessage(void) { return g_has_message ? g_last_message : 0; }

PpppErrorCode Pppp_Beatmap_CreateFromFile(const char* path, PpppClient client, PpppNativeBeatmap* out) {
    clear_error();

    if (!path || !out) {
        set_error("a path and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::Client::Value value;
    if (!client_value(client, value)) {
        set_error("unknown parser client");
        return Pppp_InvalidArgument;
    }

    PpppBeatmap* beatmap = new (std::nothrow) PpppBeatmap;
    if (!beatmap) {
        set_error("out of memory");
        return Pppp_Allocation;
    }

    const pppp::Status status = beatmap->map.load_file(path, value);
    if (!status.ok()) {
        const PpppErrorCode code = status_error(status);
        delete beatmap;
        return code;
    }

    beatmap->refs = 0;
    retain(beatmap);
    fill_native(out, beatmap);

    return Pppp_Success;
}

PpppErrorCode Pppp_Beatmap_CreateFromText(const char* text, PpppClient client, PpppNativeBeatmap* out) {
    clear_error();

    if (!text || !out) {
        set_error("a text and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::Client::Value value;
    if (!client_value(client, value)) {
        set_error("unknown parser client");
        return Pppp_InvalidArgument;
    }

    PpppBeatmap* beatmap = new (std::nothrow) PpppBeatmap;
    if (!beatmap) {
        set_error("out of memory");
        return Pppp_Allocation;
    }

    const pppp::Status status = beatmap->map.load_buffer(text, std::strlen(text), value);
    if (!status.ok()) {
        const PpppErrorCode code = status_error(status);
        delete beatmap;
        return code;
    }

    beatmap->refs = 0;
    retain(beatmap);
    fill_native(out, beatmap);

    return Pppp_Success;
}

PpppErrorCode Pppp_Beatmap_CreateFromBytes(const void* data, size_t size, PpppClient client,
                                           PpppNativeBeatmap* out) {
    clear_error();

    if (!data || !out) {
        set_error("data and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::Client::Value value;
    if (!client_value(client, value)) {
        set_error("unknown parser client");
        return Pppp_InvalidArgument;
    }

    PpppBeatmap* beatmap = new (std::nothrow) PpppBeatmap;
    if (!beatmap) {
        set_error("out of memory");
        return Pppp_Allocation;
    }

    const pppp::Status status = beatmap->map.load_buffer(data, size, value);
    if (!status.ok()) {
        const PpppErrorCode code = status_error(status);
        delete beatmap;
        return code;
    }

    beatmap->refs = 0;
    retain(beatmap);
    fill_native(out, beatmap);

    return Pppp_Success;
}

PpppErrorCode Pppp_Beatmap_GetTitle(PpppBeatmap* beatmap, char* buffer, PpppInt32* size) {
    clear_error();

    if (!beatmap) {
        set_error("a beatmap is required");
        return Pppp_InvalidArgument;
    }

    return get_vector_text(beatmap->map.title, buffer, size);
}

PpppErrorCode Pppp_Beatmap_GetArtist(PpppBeatmap* beatmap, char* buffer, PpppInt32* size) {
    clear_error();

    if (!beatmap) {
        set_error("a beatmap is required");
        return Pppp_InvalidArgument;
    }

    return get_vector_text(beatmap->map.artist, buffer, size);
}

PpppErrorCode Pppp_Beatmap_GetVersion(PpppBeatmap* beatmap, char* buffer, PpppInt32* size) {
    clear_error();

    if (!beatmap) {
        set_error("a beatmap is required");
        return Pppp_InvalidArgument;
    }

    return get_vector_text(beatmap->map.version, buffer, size);
}

void Pppp_Beatmap_Destroy(PpppBeatmap* beatmap) { release(beatmap); }

PpppErrorCode Pppp_Ruleset_CreateFromId(PpppInt32 id, PpppNativeRuleset* out) {
    clear_error();

    if (!out) {
        set_error("an output is required");
        return Pppp_InvalidArgument;
    }

    if (!ruleset_short_name(id)) {
        set_error("unknown ruleset id");
        return Pppp_RulesetUnavailable;
    }

    PpppRuleset* ruleset = new (std::nothrow) PpppRuleset;
    if (!ruleset) {
        set_error("out of memory");
        return Pppp_Allocation;
    }

    ruleset->id = id;
    out->handle = ruleset;
    out->ruleset_id = id;

    return Pppp_Success;
}

PpppErrorCode Pppp_Ruleset_CreateFromShortName(const char* name, PpppNativeRuleset* out) {
    clear_error();

    if (!name || !out) {
        set_error("a name and an output are required");
        return Pppp_InvalidArgument;
    }

    const int id = ruleset_id_from_short_name(name);
    if (id < 0) {
        set_error("unknown ruleset name");
        return Pppp_RulesetUnavailable;
    }

    PpppRuleset* ruleset = new (std::nothrow) PpppRuleset;
    if (!ruleset) {
        set_error("out of memory");
        return Pppp_Allocation;
    }

    ruleset->id = id;
    out->handle = ruleset;
    out->ruleset_id = id;

    return Pppp_Success;
}

PpppErrorCode Pppp_Ruleset_GetShortName(PpppRuleset* ruleset, char* buffer, PpppInt32* size) {
    clear_error();

    if (!ruleset) {
        set_error("a ruleset is required");
        return Pppp_InvalidArgument;
    }

    const char* name = ruleset_short_name(ruleset->id);
    if (!name) {
        set_error("unknown ruleset id");
        return Pppp_Internal;
    }

    return get_text(name, std::strlen(name), buffer, size);
}

void Pppp_Ruleset_Destroy(PpppRuleset* ruleset) { delete ruleset; }

PpppErrorCode Pppp_Mods_Create(PpppNativeMods* out) {
    clear_error();

    if (!out) {
        set_error("an output is required");
        return Pppp_InvalidArgument;
    }

    PpppMods* mods = new (std::nothrow) PpppMods;
    if (!mods) {
        set_error("out of memory");
        return Pppp_Allocation;
    }

    out->handle = mods;
    return Pppp_Success;
}

PpppErrorCode Pppp_Mods_Parse(PpppMods* mods, const char* specification) {
    clear_error();

    if (!mods || !specification) {
        set_error("mods and a specification are required");
        return Pppp_InvalidArgument;
    }

    return status_error(mods->mods.parse(specification));
}

PpppErrorCode Pppp_Mods_FromLegacy(PpppMods* mods, PpppUint32 bits, PpppInt32 ruleset) {
    clear_error();

    if (!mods) {
        set_error("mods are required");
        return Pppp_InvalidArgument;
    }

    if (!ruleset_short_name(ruleset)) {
        set_error("unknown ruleset id");
        return Pppp_RulesetUnavailable;
    }

    mods->mods = pppp::Mods::from_legacy(bits, static_cast<pppp::RulesetId::Value>(ruleset));

    return Pppp_Success;
}

PpppErrorCode Pppp_Mods_AddClassic(PpppMods* mods) {
    clear_error();

    if (!mods) {
        set_error("mods are required");
        return Pppp_InvalidArgument;
    }

    mods->mods.add_classic();
    return Pppp_Success;
}

PpppErrorCode Pppp_Mods_Contains(PpppMods* mods, const char* acronym, PpppBool* out) {
    clear_error();

    if (!mods || !acronym || !out) {
        set_error("mods, an acronym and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::Mod mod;
    if (pppp::mod_from_acronym(&mod, acronym) != 0) {
        set_error("unknown mod acronym");
        return Pppp_InvalidArgument;
    }

    *out = mods->mods.contains(mod.id) ? 1 : 0;
    return Pppp_Success;
}

PpppErrorCode Pppp_Mods_GetCount(PpppMods* mods, PpppInt32* out) {
    clear_error();

    if (!mods || !out) {
        set_error("mods and an output are required");
        return Pppp_InvalidArgument;
    }

    *out = static_cast<PpppInt32>(mods->mods.size());
    return Pppp_Success;
}

PpppErrorCode Pppp_Mods_GetAcronym(PpppMods* mods, PpppInt32 index, char* buffer, PpppInt32* size) {
    clear_error();

    if (!mods || !size) {
        set_error("mods and a size are required");
        return Pppp_InvalidArgument;
    }

    if (index < 0 || static_cast<size_t>(index) >= mods->mods.size()) {
        set_error("the mod index is out of range");
        return Pppp_InvalidArgument;
    }

    const char* acronym = pppp::mod_acronym(mods->mods[static_cast<size_t>(index)].id);
    if (!acronym) {
        set_error("the mod has no acronym");
        return Pppp_Internal;
    }

    return get_text(acronym, std::strlen(acronym), buffer, size);
}

PpppErrorCode Pppp_Mods_GetClockRate(PpppMods* mods, double* out) {
    clear_error();

    if (!mods || !out) {
        set_error("mods and an output are required");
        return Pppp_InvalidArgument;
    }

    *out = mods->mods.clock_rate();
    return Pppp_Success;
}

PpppErrorCode Pppp_Mods_GetLegacyBits(PpppMods* mods, PpppInt32 ruleset, PpppUint32* out) {
    clear_error();

    if (!mods || !out) {
        set_error("mods and an output are required");
        return Pppp_InvalidArgument;
    }

    if (!ruleset_short_name(ruleset)) {
        set_error("unknown ruleset id");
        return Pppp_RulesetUnavailable;
    }

    *out = mods->mods.to_legacy(static_cast<pppp::RulesetId::Value>(ruleset));
    return Pppp_Success;
}

void Pppp_Mods_Destroy(PpppMods* mods) { delete mods; }

PpppErrorCode Pppp_OsuDifficultyCalculator_Create(PpppRuleset* ruleset, PpppBeatmap* beatmap,
                                                  PpppNativeOsuDifficultyCalculator* out) {
    return create_calculator<PpppOsuDifficultyCalculator>(pppp::RulesetId::OSU, ruleset, beatmap, out);
}

PpppErrorCode Pppp_OsuDifficultyCalculator_Calculate(PpppOsuDifficultyCalculator* calculator, PpppMods* mods,
                                                     PpppOsuDifficultyAttributes* out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::DifficultyResult result;
    const PpppErrorCode code = calculate_into(calculator, mods, result);
    if (code != Pppp_Success) return code;

    const pppp::osu::DifficultyAttributes* attributes = result.osu();
    if (!attributes) {
        set_error("the result has no osu attributes");
        return Pppp_Internal;
    }

    fill_osu(out, *attributes);
    return Pppp_Success;
}

PpppErrorCode Pppp_OsuDifficultyCalculator_CalculateSummary(PpppOsuDifficultyCalculator* calculator,
                                                            PpppMods* mods, double* stars,
                                                            PpppInt32* max_combo) {
    clear_error();

    if (!calculator || !stars || !max_combo) {
        set_error("a calculator and both outputs are required");
        return Pppp_InvalidArgument;
    }

    pppp::Mods effective;
    pppp::DifficultyRequest request;
    prepare_request(calculator, mods, effective, request);

    pppp::DifficultySummary summary;
    const pppp::Status status = pppp::calculate_summary(request, summary);
    if (!status.ok()) return status_error(status);

    *stars = summary.star_rating;
    *max_combo = summary.max_combo;
    return Pppp_Success;
}

PpppErrorCode Pppp_OsuDifficultyCalculator_CalculateTimed(PpppOsuDifficultyCalculator* calculator,
                                                          PpppMods* mods, PpppTimedResult** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_timed_into(calculator, mods, out);
}

PpppErrorCode Pppp_OsuDifficultyCalculator_CalculateStrains(PpppOsuDifficultyCalculator* calculator,
                                                            PpppMods* mods, PpppStrains** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_strains_into(calculator, mods, out);
}

PpppErrorCode Pppp_OsuDifficultyCalculator_SetClockRate(PpppOsuDifficultyCalculator* calculator,
                                                        double clock_rate) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    set_calculator_clock_rate(calculator, clock_rate);
    return Pppp_Success;
}

PpppErrorCode Pppp_OsuDifficultyCalculator_ClearClockRate(PpppOsuDifficultyCalculator* calculator) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    clear_calculator_clock_rate(calculator);
    return Pppp_Success;
}

void Pppp_OsuDifficultyCalculator_Destroy(PpppOsuDifficultyCalculator* calculator) {
    destroy_calculator(calculator);
}

PpppErrorCode Pppp_TaikoDifficultyCalculator_Create(PpppRuleset* ruleset, PpppBeatmap* beatmap,
                                                    PpppNativeTaikoDifficultyCalculator* out) {
    return create_calculator<PpppTaikoDifficultyCalculator>(pppp::RulesetId::TAIKO, ruleset, beatmap, out);
}

PpppErrorCode Pppp_TaikoDifficultyCalculator_Calculate(PpppTaikoDifficultyCalculator* calculator,
                                                       PpppMods* mods, PpppTaikoDifficultyAttributes* out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::DifficultyResult result;
    const PpppErrorCode code = calculate_into(calculator, mods, result);
    if (code != Pppp_Success) return code;

    const pppp::taiko::DifficultyAttributes* attributes = result.taiko();
    if (!attributes) {
        set_error("the result has no taiko attributes");
        return Pppp_Internal;
    }

    fill_taiko(out, *attributes);
    return Pppp_Success;
}

PpppErrorCode Pppp_TaikoDifficultyCalculator_CalculateSummary(PpppTaikoDifficultyCalculator* calculator,
                                                              PpppMods* mods, double* stars,
                                                              PpppInt32* max_combo) {
    clear_error();

    if (!calculator || !stars || !max_combo) {
        set_error("a calculator and both outputs are required");
        return Pppp_InvalidArgument;
    }

    pppp::Mods effective;
    pppp::DifficultyRequest request;
    prepare_request(calculator, mods, effective, request);

    pppp::DifficultySummary summary;
    const pppp::Status status = pppp::calculate_summary(request, summary);
    if (!status.ok()) return status_error(status);

    *stars = summary.star_rating;
    *max_combo = summary.max_combo;
    return Pppp_Success;
}

PpppErrorCode Pppp_TaikoDifficultyCalculator_CalculateTimed(PpppTaikoDifficultyCalculator* calculator,
                                                            PpppMods* mods, PpppTimedResult** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_timed_into(calculator, mods, out);
}

PpppErrorCode Pppp_TaikoDifficultyCalculator_CalculateStrains(PpppTaikoDifficultyCalculator* calculator,
                                                              PpppMods* mods, PpppStrains** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_strains_into(calculator, mods, out);
}

PpppErrorCode Pppp_TaikoDifficultyCalculator_SetClockRate(PpppTaikoDifficultyCalculator* calculator,
                                                          double clock_rate) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    set_calculator_clock_rate(calculator, clock_rate);
    return Pppp_Success;
}

PpppErrorCode Pppp_TaikoDifficultyCalculator_ClearClockRate(PpppTaikoDifficultyCalculator* calculator) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    clear_calculator_clock_rate(calculator);
    return Pppp_Success;
}

void Pppp_TaikoDifficultyCalculator_Destroy(PpppTaikoDifficultyCalculator* calculator) {
    destroy_calculator(calculator);
}

PpppErrorCode Pppp_CatchDifficultyCalculator_Create(PpppRuleset* ruleset, PpppBeatmap* beatmap,
                                                    PpppNativeCatchDifficultyCalculator* out) {
    return create_calculator<PpppCatchDifficultyCalculator>(pppp::RulesetId::FRUITS, ruleset, beatmap, out);
}

PpppErrorCode Pppp_CatchDifficultyCalculator_Calculate(PpppCatchDifficultyCalculator* calculator,
                                                       PpppMods* mods, PpppCatchDifficultyAttributes* out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::DifficultyResult result;
    const PpppErrorCode code = calculate_into(calculator, mods, result);
    if (code != Pppp_Success) return code;

    const pppp::fruits::DifficultyAttributes* attributes = result.fruits();
    if (!attributes) {
        set_error("the result has no catch attributes");
        return Pppp_Internal;
    }

    fill_catch(out, *attributes);
    return Pppp_Success;
}

PpppErrorCode Pppp_CatchDifficultyCalculator_CalculateSummary(PpppCatchDifficultyCalculator* calculator,
                                                              PpppMods* mods, double* stars,
                                                              PpppInt32* max_combo) {
    clear_error();

    if (!calculator || !stars || !max_combo) {
        set_error("a calculator and both outputs are required");
        return Pppp_InvalidArgument;
    }

    pppp::Mods effective;
    pppp::DifficultyRequest request;
    prepare_request(calculator, mods, effective, request);

    pppp::DifficultySummary summary;
    const pppp::Status status = pppp::calculate_summary(request, summary);
    if (!status.ok()) return status_error(status);

    *stars = summary.star_rating;
    *max_combo = summary.max_combo;
    return Pppp_Success;
}

PpppErrorCode Pppp_CatchDifficultyCalculator_CalculateTimed(PpppCatchDifficultyCalculator* calculator,
                                                            PpppMods* mods, PpppTimedResult** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_timed_into(calculator, mods, out);
}

PpppErrorCode Pppp_CatchDifficultyCalculator_CalculateStrains(PpppCatchDifficultyCalculator* calculator,
                                                              PpppMods* mods, PpppStrains** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_strains_into(calculator, mods, out);
}

PpppErrorCode Pppp_CatchDifficultyCalculator_SetClockRate(PpppCatchDifficultyCalculator* calculator,
                                                          double clock_rate) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    set_calculator_clock_rate(calculator, clock_rate);
    return Pppp_Success;
}

PpppErrorCode Pppp_CatchDifficultyCalculator_ClearClockRate(PpppCatchDifficultyCalculator* calculator) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    clear_calculator_clock_rate(calculator);
    return Pppp_Success;
}

void Pppp_CatchDifficultyCalculator_Destroy(PpppCatchDifficultyCalculator* calculator) {
    destroy_calculator(calculator);
}

PpppErrorCode Pppp_ManiaDifficultyCalculator_Create(PpppRuleset* ruleset, PpppBeatmap* beatmap,
                                                    PpppNativeManiaDifficultyCalculator* out) {
    return create_calculator<PpppManiaDifficultyCalculator>(pppp::RulesetId::MANIA, ruleset, beatmap, out);
}

PpppErrorCode Pppp_ManiaDifficultyCalculator_Calculate(PpppManiaDifficultyCalculator* calculator,
                                                       PpppMods* mods, PpppManiaDifficultyAttributes* out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    pppp::DifficultyResult result;
    const PpppErrorCode code = calculate_into(calculator, mods, result);
    if (code != Pppp_Success) return code;

    const pppp::mania::DifficultyAttributes* attributes = result.mania();
    if (!attributes) {
        set_error("the result has no mania attributes");
        return Pppp_Internal;
    }

    fill_mania(out, *attributes);
    return Pppp_Success;
}

PpppErrorCode Pppp_ManiaDifficultyCalculator_CalculateSummary(PpppManiaDifficultyCalculator* calculator,
                                                              PpppMods* mods, double* stars,
                                                              PpppInt32* max_combo) {
    clear_error();

    if (!calculator || !stars || !max_combo) {
        set_error("a calculator and both outputs are required");
        return Pppp_InvalidArgument;
    }

    pppp::Mods effective;
    pppp::DifficultyRequest request;
    prepare_request(calculator, mods, effective, request);

    pppp::DifficultySummary summary;
    const pppp::Status status = pppp::calculate_summary(request, summary);
    if (!status.ok()) return status_error(status);

    *stars = summary.star_rating;
    *max_combo = summary.max_combo;
    return Pppp_Success;
}

PpppErrorCode Pppp_ManiaDifficultyCalculator_CalculateTimed(PpppManiaDifficultyCalculator* calculator,
                                                            PpppMods* mods, PpppTimedResult** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_timed_into(calculator, mods, out);
}

PpppErrorCode Pppp_ManiaDifficultyCalculator_CalculateStrains(PpppManiaDifficultyCalculator* calculator,
                                                              PpppMods* mods, PpppStrains** out) {
    clear_error();

    if (!calculator || !out) {
        set_error("a calculator and an output are required");
        return Pppp_InvalidArgument;
    }

    return calculate_strains_into(calculator, mods, out);
}

PpppErrorCode Pppp_ManiaDifficultyCalculator_SetClockRate(PpppManiaDifficultyCalculator* calculator,
                                                          double clock_rate) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    set_calculator_clock_rate(calculator, clock_rate);
    return Pppp_Success;
}

PpppErrorCode Pppp_ManiaDifficultyCalculator_ClearClockRate(PpppManiaDifficultyCalculator* calculator) {
    clear_error();

    if (!calculator) {
        set_error("a calculator is required");
        return Pppp_InvalidArgument;
    }

    clear_calculator_clock_rate(calculator);
    return Pppp_Success;
}

void Pppp_ManiaDifficultyCalculator_Destroy(PpppManiaDifficultyCalculator* calculator) {
    destroy_calculator(calculator);
}

PpppErrorCode Pppp_OsuPerformanceCalculator_Create(PpppNativeOsuPerformanceCalculator* out) {
    return create_performance_calculator<PpppOsuPerformanceCalculator>(pppp::RulesetId::OSU, out);
}

PpppErrorCode Pppp_OsuPerformanceCalculator_Calculate(PpppOsuPerformanceCalculator* calculator,
                                                      const PpppNativeScoreInfo* score,
                                                      const PpppOsuDifficultyAttributes* difficulty,
                                                      PpppOsuPerformanceAttributes* out) {
    clear_error();

    if (!out) {
        set_error("an output is required");
        return Pppp_InvalidArgument;
    }

    pppp::PerformanceResult result;
    const PpppErrorCode code = calculate_performance_into(calculator, score, difficulty, result);
    if (code != Pppp_Success) return code;

    const pppp::osu::PerformanceAttributes* attributes = result.osu();
    if (!attributes) {
        set_error("the result has no osu performance attributes");
        return Pppp_Internal;
    }

    fill_performance(out, *attributes);
    return Pppp_Success;
}

void Pppp_OsuPerformanceCalculator_Destroy(PpppOsuPerformanceCalculator* calculator) { delete calculator; }

PpppErrorCode Pppp_TaikoPerformanceCalculator_Create(PpppNativeTaikoPerformanceCalculator* out) {
    return create_performance_calculator<PpppTaikoPerformanceCalculator>(pppp::RulesetId::TAIKO, out);
}

PpppErrorCode Pppp_TaikoPerformanceCalculator_Calculate(PpppTaikoPerformanceCalculator* calculator,
                                                        const PpppNativeScoreInfo* score,
                                                        const PpppTaikoDifficultyAttributes* difficulty,
                                                        PpppTaikoPerformanceAttributes* out) {
    clear_error();

    if (!out) {
        set_error("an output is required");
        return Pppp_InvalidArgument;
    }

    pppp::PerformanceResult result;
    const PpppErrorCode code = calculate_performance_into(calculator, score, difficulty, result);
    if (code != Pppp_Success) return code;

    const pppp::taiko::PerformanceAttributes* attributes = result.taiko();
    if (!attributes) {
        set_error("the result has no taiko performance attributes");
        return Pppp_Internal;
    }

    fill_performance(out, *attributes);
    return Pppp_Success;
}

void Pppp_TaikoPerformanceCalculator_Destroy(PpppTaikoPerformanceCalculator* calculator) {
    delete calculator;
}

PpppErrorCode Pppp_CatchPerformanceCalculator_Create(PpppNativeCatchPerformanceCalculator* out) {
    return create_performance_calculator<PpppCatchPerformanceCalculator>(pppp::RulesetId::FRUITS, out);
}

PpppErrorCode Pppp_CatchPerformanceCalculator_Calculate(PpppCatchPerformanceCalculator* calculator,
                                                        const PpppNativeScoreInfo* score,
                                                        const PpppCatchDifficultyAttributes* difficulty,
                                                        PpppCatchPerformanceAttributes* out) {
    clear_error();

    if (!out) {
        set_error("an output is required");
        return Pppp_InvalidArgument;
    }

    pppp::PerformanceResult result;
    const PpppErrorCode code = calculate_performance_into(calculator, score, difficulty, result);
    if (code != Pppp_Success) return code;

    const pppp::fruits::PerformanceAttributes* attributes = result.fruits();
    if (!attributes) {
        set_error("the result has no catch performance attributes");
        return Pppp_Internal;
    }

    fill_performance(out, *attributes);
    return Pppp_Success;
}

void Pppp_CatchPerformanceCalculator_Destroy(PpppCatchPerformanceCalculator* calculator) {
    delete calculator;
}

PpppErrorCode Pppp_ManiaPerformanceCalculator_Create(PpppNativeManiaPerformanceCalculator* out) {
    return create_performance_calculator<PpppManiaPerformanceCalculator>(pppp::RulesetId::MANIA, out);
}

PpppErrorCode Pppp_ManiaPerformanceCalculator_Calculate(PpppManiaPerformanceCalculator* calculator,
                                                        const PpppNativeScoreInfo* score,
                                                        const PpppManiaDifficultyAttributes* difficulty,
                                                        PpppManiaPerformanceAttributes* out) {
    clear_error();

    if (!out) {
        set_error("an output is required");
        return Pppp_InvalidArgument;
    }

    pppp::PerformanceResult result;
    const PpppErrorCode code = calculate_performance_into(calculator, score, difficulty, result);
    if (code != Pppp_Success) return code;

    const pppp::mania::PerformanceAttributes* attributes = result.mania();
    if (!attributes) {
        set_error("the result has no mania performance attributes");
        return Pppp_Internal;
    }

    fill_performance(out, *attributes);
    return Pppp_Success;
}

void Pppp_ManiaPerformanceCalculator_Destroy(PpppManiaPerformanceCalculator* calculator) {
    delete calculator;
}

PpppErrorCode Pppp_TimedResult_GetCount(PpppTimedResult* result, PpppInt32* out) {
    clear_error();

    if (!result || !out) {
        set_error("a result and an output are required");
        return Pppp_InvalidArgument;
    }

    *out = static_cast<PpppInt32>(result->entries.size());
    return Pppp_Success;
}

PpppErrorCode Pppp_TimedResult_GetOsu(PpppTimedResult* result, PpppTimedOsuDifficultyAttributes* buffer,
                                      PpppInt32* size) {
    clear_error();
    return get_timed(result, pppp::RulesetId::OSU, buffer, size);
}

PpppErrorCode Pppp_TimedResult_GetTaiko(PpppTimedResult* result, PpppTimedTaikoDifficultyAttributes* buffer,
                                        PpppInt32* size) {
    clear_error();
    return get_timed(result, pppp::RulesetId::TAIKO, buffer, size);
}

PpppErrorCode Pppp_TimedResult_GetCatch(PpppTimedResult* result, PpppTimedCatchDifficultyAttributes* buffer,
                                        PpppInt32* size) {
    clear_error();
    return get_timed(result, pppp::RulesetId::FRUITS, buffer, size);
}

PpppErrorCode Pppp_TimedResult_GetMania(PpppTimedResult* result, PpppTimedManiaDifficultyAttributes* buffer,
                                        PpppInt32* size) {
    clear_error();
    return get_timed(result, pppp::RulesetId::MANIA, buffer, size);
}

void Pppp_TimedResult_Destroy(PpppTimedResult* result) { delete result; }

PpppErrorCode Pppp_Strains_GetRuleset(PpppStrains* strains, PpppInt32* out) {
    clear_error();

    if (!strains || !out) {
        set_error("strains and an output are required");
        return Pppp_InvalidArgument;
    }

    *out = strains->ruleset;
    return Pppp_Success;
}

PpppErrorCode Pppp_Strains_GetStartTime(PpppStrains* strains, double* out) {
    clear_error();

    if (!strains || !out) {
        set_error("strains and an output are required");
        return Pppp_InvalidArgument;
    }

    *out = strains->strains.start_time();
    return Pppp_Success;
}

PpppErrorCode Pppp_Strains_GetSectionLength(PpppStrains* strains, double* out) {
    clear_error();

    if (!strains || !out) {
        set_error("strains and an output are required");
        return Pppp_InvalidArgument;
    }

    *out = strains->strains.section_length();
    return Pppp_Success;
}

PpppErrorCode Pppp_Strains_GetOsuAim(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::OSU) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::osu::Strains* series = strains->strains.osu();
    if (!series) {
        set_error("the result has no osu strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::OSU, &series->aim, buffer, size);
}

PpppErrorCode Pppp_Strains_GetOsuAimNoSliders(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::OSU) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::osu::Strains* series = strains->strains.osu();
    if (!series) {
        set_error("the result has no osu strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::OSU, &series->aim_no_sliders, buffer, size);
}

PpppErrorCode Pppp_Strains_GetOsuSpeed(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::OSU) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::osu::Strains* series = strains->strains.osu();
    if (!series) {
        set_error("the result has no osu strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::OSU, &series->speed, buffer, size);
}

PpppErrorCode Pppp_Strains_GetOsuReading(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::OSU) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::osu::Strains* series = strains->strains.osu();
    if (!series) {
        set_error("the result has no osu strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::OSU, &series->reading, buffer, size);
}

PpppErrorCode Pppp_Strains_GetOsuFlashlight(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::OSU) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::osu::Strains* series = strains->strains.osu();
    if (!series) {
        set_error("the result has no osu strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::OSU, &series->flashlight, buffer, size);
}

PpppErrorCode Pppp_Strains_GetTaikoColour(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::TAIKO) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::taiko::Strains* series = strains->strains.taiko();
    if (!series) {
        set_error("the result has no taiko strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::TAIKO, &series->colour, buffer, size);
}

PpppErrorCode Pppp_Strains_GetTaikoReading(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::TAIKO) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::taiko::Strains* series = strains->strains.taiko();
    if (!series) {
        set_error("the result has no taiko strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::TAIKO, &series->reading, buffer, size);
}

PpppErrorCode Pppp_Strains_GetTaikoRhythm(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::TAIKO) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::taiko::Strains* series = strains->strains.taiko();
    if (!series) {
        set_error("the result has no taiko strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::TAIKO, &series->rhythm, buffer, size);
}

PpppErrorCode Pppp_Strains_GetTaikoStamina(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::TAIKO) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::taiko::Strains* series = strains->strains.taiko();
    if (!series) {
        set_error("the result has no taiko strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::TAIKO, &series->stamina, buffer, size);
}

PpppErrorCode Pppp_Strains_GetTaikoSingleColourStamina(PpppStrains* strains, double* buffer,
                                                       PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::TAIKO) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::taiko::Strains* series = strains->strains.taiko();
    if (!series) {
        set_error("the result has no taiko strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::TAIKO, &series->single_colour_stamina, buffer, size);
}

PpppErrorCode Pppp_Strains_GetCatchMovement(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::FRUITS) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::fruits::Strains* series = strains->strains.fruits();
    if (!series) {
        set_error("the result has no catch strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::FRUITS, &series->movement, buffer, size);
}

PpppErrorCode Pppp_Strains_GetManiaStrain(PpppStrains* strains, double* buffer, PpppInt32* size) {
    clear_error();

    if (!strains) {
        set_error("strains are required");
        return Pppp_InvalidArgument;
    }

    if (strains->ruleset != pppp::RulesetId::MANIA) {
        set_error("the result is for another ruleset");
        return Pppp_UnexpectedRuleset;
    }

    const pppp::mania::Strains* series = strains->strains.mania();
    if (!series) {
        set_error("the result has no mania strains");
        return Pppp_Internal;
    }

    return get_strain_series(strains, pppp::RulesetId::MANIA, &series->strain, buffer, size);
}

void Pppp_Strains_Destroy(PpppStrains* strains) { delete strains; }

PpppErrorCode Pppp_Beatmap_GetDefaultManiaKeyCount(PpppBeatmap* beatmap, PpppInt32* out) {
    clear_error();

    if (!beatmap || !out || beatmap->map.mode != 0) {
        set_error("a standard beatmap and an output are required");
        return Pppp_InvalidArgument;
    }

    *out = pppp::mania::internal::get_column_count(beatmap->map);
    return Pppp_Success;
}

PpppErrorCode Pppp_Beatmap_CalculateOsuVisibilityStarRatings(PpppBeatmap* beatmap, PpppUint32 base_mods,
                                                             double* stars) {
    clear_error();

    if (!beatmap || !stars) {
        set_error("a beatmap and an output buffer are required");
        return Pppp_InvalidArgument;
    }

    return status_error(
        pppp::osu::internal::calculate_visibility_star_ratings(stars, beatmap->map, base_mods));
}

PpppErrorCode Pppp_Beatmap_CalculateManiaRateStarRatings(PpppBeatmap* beatmap, PpppUint32 key_mod,
                                                         double* stars) {
    clear_error();

    if (!beatmap || !stars) {
        set_error("a beatmap and an output buffer are required");
        return Pppp_InvalidArgument;
    }

    return status_error(pppp::mania::internal::calculate_rate_star_ratings(stars, beatmap->map, key_mod));
}

PpppErrorCode Pppp_Beatmap_CalculateTaikoModGroupStarRatings(PpppBeatmap* beatmap, double* stars) {
    clear_error();

    if (!beatmap || !stars) {
        set_error("a beatmap and an output buffer are required");
        return Pppp_InvalidArgument;
    }

    return status_error(pppp::taiko::internal::calculate_mod_group_star_ratings(stars, beatmap->map));
}

PpppErrorCode Pppp_Beatmap_CalculateCatchModGroupStarRatings(PpppBeatmap* beatmap, double* stars) {
    clear_error();

    if (!beatmap || !stars) {
        set_error("a beatmap and an output buffer are required");
        return Pppp_InvalidArgument;
    }

    return status_error(pppp::fruits::internal::calculate_mod_group_star_ratings(stars, beatmap->map));
}

PpppErrorCode Pppp_Beatmap_CalculateOsuRateVisibilityStarRatings(PpppBeatmap* beatmap,
                                                                 PpppUint32 difficulty_mod, double* stars) {
    clear_error();

    if (!beatmap || !stars) {
        set_error("a beatmap and an output buffer are required");
        return Pppp_InvalidArgument;
    }

    return status_error(
        pppp::osu::internal::calculate_rate_visibility_star_ratings(stars, beatmap->map, difficulty_mod));
}
