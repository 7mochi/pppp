// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h" // IWYU pragma: export
#include "pppp/ruleset.h"
#include "pppp/status.h"

#include <cstddef>
#include <vector>

namespace pppp {
    const float EASY_ADJUST_RATIO = 0.5f;
    const float HARD_ROCK_ADJUST_RATIO = 1.4f;

    /// The point in the beatmap at which the final ramping rate should be reached.
    const double FINAL_RATE_PROGRESS = 0.75f;

    enum ModId {
        MOD_EZ = 0,
        MOD_NF,
        MOD_HT,
        MOD_DC,
        MOD_HR,
        MOD_SD,
        MOD_PF,
        MOD_DT,
        MOD_NC,
        MOD_HD,
        MOD_TC,
        MOD_FL,
        MOD_BL,
        MOD_ST,
        MOD_AC,
        MOD_TP,
        MOD_DA,
        MOD_CL,
        MOD_RD,
        MOD_MR,
        MOD_AL,
        MOD_SG,
        MOD_AT,
        MOD_CN,
        MOD_RX,
        MOD_AP,
        MOD_SO,
        MOD_TR,
        MOD_WG,
        MOD_SI,
        MOD_GR,
        MOD_DF,
        MOD_WU,
        MOD_WD,
        MOD_BR,
        MOD_AD,
        MOD_MU,
        MOD_NS,
        MOD_MG,
        MOD_RP,
        MOD_AS,
        MOD_FR,
        MOD_BU,
        MOD_SY,
        MOD_DP,
        MOD_BM,
        MOD_TD,
        MOD_SV2,
        MOD_SW, // osu!taiko
        MOD_SR, // osu!taiko
        MOD_CS, // osu!taiko
        MOD_FF, // osu!catch
        MOD_MF, // osu!catch
        MOD_1K, // osu!mania
        MOD_2K, // osu!mania
        MOD_3K, // osu!mania
        MOD_4K, // osu!mania
        MOD_5K, // osu!mania
        MOD_6K, // osu!mania
        MOD_7K, // osu!mania
        MOD_8K, // osu!mania
        MOD_9K, // osu!mania
        MOD_10K, // osu!mania
        MOD_DS, // osu!mania
        MOD_IN, // osu!mania
        MOD_HO, // osu!mania
        MOD_NR, // osu!mania
        MOD_CO, // osu!mania
        MOD_FI, // osu!mania
        MOD_RF, // osu!catch
        MOD_COUNT
    };

    enum ReflectionAxes {
        MOD_REFLECTION_NONE = 0,
        MOD_REFLECTION_HORIZONTAL = 1,
        MOD_REFLECTION_VERTICAL = 2,
        MOD_REFLECTION_BOTH = 3
    };

    struct DifficultySettings {
        float drain_rate;
        float circle_size;
        float overall_difficulty;
        float approach_rate;
        double slider_multiplier;
        double slider_tick_rate;
    };

    struct RateSettings {
        double speed_change;

        RateSettings()
            : speed_change(0.0) {}
    };

    struct VariableRateSettings {
        double initial_rate;
        double final_rate;

        VariableRateSettings()
            : initial_rate(0.0),
              final_rate(0.0) {}
    };

    struct TimeRamp {
        double final_rate_time;
        double begin_ramp_time;

        TimeRamp()
            : final_rate_time(0.0),
              begin_ramp_time(0.0) {}
    };

    struct RandomSettings {
        nonstd::optional<int> seed;
        float angle_sharpness;

        RandomSettings()
            : seed(),
              angle_sharpness(0.0f) {}
    };

    struct TargetSettings {
        nonstd::optional<int> seed;

        TargetSettings()
            : seed() {}
    };

    struct MagnetisedSettings {
        float strength;

        MagnetisedSettings()
            : strength(0.0f) {}
    };

    struct ScaleSettings {
        float start_scale;

        ScaleSettings()
            : start_scale(0.0f) {}
    };

    struct HiddenSettings {
        bool only_fade_approach_circles;

        HiddenSettings()
            : only_fade_approach_circles(false) {}
    };

    struct RelaxSettings {
        bool perfect_timing;

        RelaxSettings()
            : perfect_timing(false) {}
    };

    struct ClassicSettings {
        bool no_slider_head_accuracy;

        ClassicSettings()
            : no_slider_head_accuracy(false) {}
    };

    struct MirrorSettings {
        int axes;

        MirrorSettings()
            : axes(MOD_REFLECTION_NONE) {}
    };

    struct SimplifiedRhythmSettings {
        bool one_third_conversion;
        bool one_sixth_conversion;
        bool one_eighth_conversion;

        SimplifiedRhythmSettings()
            : one_third_conversion(false),
              one_sixth_conversion(false),
              one_eighth_conversion(false) {}
    };

    struct DifficultyAdjustSettings {
        nonstd::optional<float> circle_size;
        nonstd::optional<float> approach_rate;
        nonstd::optional<float> drain_rate;
        nonstd::optional<float> overall_difficulty;
        nonstd::optional<float> scroll_speed; // osu!taiko
        bool hard_rock_offsets; // osu!catch
        bool extended_limits;

        DifficultyAdjustSettings()
            : circle_size(),
              approach_rate(),
              drain_rate(),
              overall_difficulty(),
              scroll_speed(),
              hard_rock_offsets(false),
              extended_limits(false) {}
    };

    struct NoSettings {};

    typedef nonstd::variant<NoSettings, RateSettings, VariableRateSettings, RandomSettings, TargetSettings,
                            MagnetisedSettings, ScaleSettings, HiddenSettings, RelaxSettings, ClassicSettings,
                            MirrorSettings, SimplifiedRhythmSettings, DifficultyAdjustSettings>
        ModSettings;

    struct Mod {
        ModId id;
        ModSettings settings;
        TimeRamp time_ramp;

        Mod();
    };

    inline RateSettings& mod_rate(Mod& mod) { return nonstd::get<RateSettings>(mod.settings); }

    inline const RateSettings& mod_rate(const Mod& mod) { return nonstd::get<RateSettings>(mod.settings); }

    inline VariableRateSettings& mod_variable_rate(Mod& mod) {
        return nonstd::get<VariableRateSettings>(mod.settings);
    }

    inline const VariableRateSettings& mod_variable_rate(const Mod& mod) {
        return nonstd::get<VariableRateSettings>(mod.settings);
    }

    inline RandomSettings& mod_random(Mod& mod) { return nonstd::get<RandomSettings>(mod.settings); }

    inline const RandomSettings& mod_random(const Mod& mod) {
        return nonstd::get<RandomSettings>(mod.settings);
    }

    inline TargetSettings& mod_target(Mod& mod) { return nonstd::get<TargetSettings>(mod.settings); }

    inline const TargetSettings& mod_target(const Mod& mod) {
        return nonstd::get<TargetSettings>(mod.settings);
    }

    inline MagnetisedSettings& mod_magnetised(Mod& mod) {
        return nonstd::get<MagnetisedSettings>(mod.settings);
    }

    inline const MagnetisedSettings& mod_magnetised(const Mod& mod) {
        return nonstd::get<MagnetisedSettings>(mod.settings);
    }

    inline ScaleSettings& mod_scale(Mod& mod) { return nonstd::get<ScaleSettings>(mod.settings); }

    inline const ScaleSettings& mod_scale(const Mod& mod) { return nonstd::get<ScaleSettings>(mod.settings); }

    inline HiddenSettings& mod_hidden(Mod& mod) { return nonstd::get<HiddenSettings>(mod.settings); }

    inline const HiddenSettings& mod_hidden(const Mod& mod) {
        return nonstd::get<HiddenSettings>(mod.settings);
    }

    inline RelaxSettings& mod_relax(Mod& mod) { return nonstd::get<RelaxSettings>(mod.settings); }

    inline const RelaxSettings& mod_relax(const Mod& mod) { return nonstd::get<RelaxSettings>(mod.settings); }

    inline ClassicSettings& mod_classic(Mod& mod) { return nonstd::get<ClassicSettings>(mod.settings); }

    inline const ClassicSettings& mod_classic(const Mod& mod) {
        return nonstd::get<ClassicSettings>(mod.settings);
    }

    inline MirrorSettings& mod_mirror(Mod& mod) { return nonstd::get<MirrorSettings>(mod.settings); }

    inline const MirrorSettings& mod_mirror(const Mod& mod) {
        return nonstd::get<MirrorSettings>(mod.settings);
    }

    inline SimplifiedRhythmSettings& mod_simplified_rhythm(Mod& mod) {
        return nonstd::get<SimplifiedRhythmSettings>(mod.settings);
    }

    inline const SimplifiedRhythmSettings& mod_simplified_rhythm(const Mod& mod) {
        return nonstd::get<SimplifiedRhythmSettings>(mod.settings);
    }

    inline DifficultyAdjustSettings& mod_difficulty_adjust(Mod& mod) {
        return nonstd::get<DifficultyAdjustSettings>(mod.settings);
    }

    inline const DifficultyAdjustSettings& mod_difficulty_adjust(const Mod& mod) {
        return nonstd::get<DifficultyAdjustSettings>(mod.settings);
    }

    enum LegacyMod {
        LEGACY_MOD_NO_FAIL = 1u << 0,
        LEGACY_MOD_EASY = 1u << 1,
        LEGACY_MOD_TOUCH_DEVICE = 1u << 2,
        LEGACY_MOD_HIDDEN = 1u << 3,
        LEGACY_MOD_HARD_ROCK = 1u << 4,
        LEGACY_MOD_SUDDEN_DEATH = 1u << 5,
        LEGACY_MOD_DOUBLE_TIME = 1u << 6,
        LEGACY_MOD_RELAX = 1u << 7,
        LEGACY_MOD_HALF_TIME = 1u << 8,
        LEGACY_MOD_NIGHTCORE = 1u << 9,
        LEGACY_MOD_FLASHLIGHT = 1u << 10,
        LEGACY_MOD_AUTOPLAY = 1u << 11,
        LEGACY_MOD_SPUN_OUT = 1u << 12,
        LEGACY_MOD_AUTOPILOT = 1u << 13,
        LEGACY_MOD_PERFECT = 1u << 14,
        LEGACY_MOD_RANDOM = 1u << 21,
        LEGACY_MOD_CINEMA = 1u << 22,
        LEGACY_MOD_TARGET = 1u << 23,
        LEGACY_MOD_SCORE_V2 = 1u << 29,
        LEGACY_MOD_MIRROR = 1u << 30,
        LEGACY_MOD_KEY4 = 1u << 15,
        LEGACY_MOD_KEY5 = 1u << 16,
        LEGACY_MOD_KEY6 = 1u << 17,
        LEGACY_MOD_KEY7 = 1u << 18,
        LEGACY_MOD_KEY8 = 1u << 19,
        LEGACY_MOD_FADE_IN = 1u << 20,
        LEGACY_MOD_KEY9 = 1u << 24,
        LEGACY_MOD_KEY_COOP = 1u << 25,
        LEGACY_MOD_KEY1 = 1u << 26,
        LEGACY_MOD_KEY3 = 1u << 27,
        LEGACY_MOD_KEY2 = 1u << 28
    };

    const char* mod_acronym(ModId id);
    const char* mod_name(ModId id);

    unsigned mod_rulesets(ModId id);

    void mod_defaults(ModId id, Mod* out);
    int mod_make(Mod* out, ModId id);
    int mod_from_acronym(Mod* out, const char* acronym);
    int mod_apply_settings(Mod* out, const char* settings);
    void mod_apply_setting_rules(Mod* mod);
    int mod_from_acronyms(Mod* out, size_t max_count, const char* acronyms);
    double mod_calculate_rate(const Mod* mods, size_t mod_count);
    void mod_time_ramp_apply_to_beatmap(Mod* mod, bool any_objects, double first_object_start,
                                        double last_object_end);
    void mod_apply_to_difficulty(const Mod* mods, size_t mod_count, DifficultySettings* settings);
    float clamp_to_extended_limits(float value, float min_value, float max_value,
                                   nonstd::optional<float> extended_min_value,
                                   nonstd::optional<float> extended_max_value);
    bool mod_has(const Mod* mods, size_t mod_count, ModId id);
    int mod_reflection(const Mod* mods, size_t mod_count);

    int mod_from_legacy(Mod* out, size_t max_count, unsigned mods, RulesetId::Value ruleset);
    unsigned mod_to_legacy(const Mod* mods, size_t mod_count, RulesetId::Value ruleset);

    /// A list of mods with their per-mod settings.
    class Mods {
    public:
        typedef std::vector<Mod>::const_iterator const_iterator;
        typedef const_iterator iterator;

        Mods();

        template <class InputIterator>
        Mods(InputIterator first, InputIterator last)
            : list(first, last) {
            for (size_t i = 0; i < list.size(); i++) mod_apply_setting_rules(&list[i]);
        }

        /// Creates a mod list from osu!stable's bitmask.
        static Mods from_legacy(unsigned bits, RulesetId::Value ruleset);

        /// Parses a mod specification.
        Status parse(const char* specification);

        /// Adds a mod.
        void push_back(const Mod& mod);
        /// Adds a mod by ID.
        void push_back(ModId id);
        /// Adds the classic mod.
        void add_classic();
        /// Removes all mods.
        void clear();

        /// Reports whether the list contains a mod.
        bool contains(ModId id) const;
        /// Returns the mod set's clock rate.
        double clock_rate() const;
        /// Returns the mod list as osu!stable's bitmask.
        unsigned to_legacy(RulesetId::Value ruleset) const;

        bool empty() const;
        size_t size() const;
        const Mod& operator[](size_t index) const;
        const Mod* data() const;
        const_iterator begin() const;
        const_iterator end() const;

    private:
        std::vector<Mod> list;
    };
} // namespace pppp
