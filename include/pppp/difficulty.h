#pragma once

#include "pppp/beatmap.h"
#include "pppp/config.h" // IWYU pragma: export
#include "pppp/mods.h"
#include "pppp/ruleset.h"
#include "pppp/rulesets/fruits/difficulty.h"
#include "pppp/rulesets/mania/difficulty.h"
#include "pppp/rulesets/osu/difficulty.h"
#include "pppp/rulesets/taiko/difficulty.h"
#include "pppp/status.h"

#include <vector>

namespace pppp {
    namespace internal {
        inline Status validate_difficulty(RulesetId::Value ruleset) {
            if (ruleset < RulesetId::OSU || ruleset > RulesetId::MANIA)
                return Status(StatusCode::INVALID_ARGUMENT);
            return Status();
        }

        inline bool is_rate_mod(ModId id) {
            return id == MOD_DT || id == MOD_NC || id == MOD_HT || id == MOD_DC || id == MOD_WU ||
                   id == MOD_WD || id == MOD_AS;
        }
    } // namespace internal

    /// Star rating and maximum combo.
    struct DifficultySummary {
        /// The calculated star rating.
        double star_rating;
        /// The maximum achievable combo.
        int max_combo;

        DifficultySummary()
            : star_rating(0.0),
              max_combo(0) {}
    };

    /// Difficulty attributes for one ruleset. `ruleset()` reports the ruleset.
    /// The mode-specific functions return the attributes or null.
    class DifficultyAttributes {
    public:
        DifficultyAttributes()
            : value() {}
        DifficultyAttributes(const osu::DifficultyAttributes& attributes)
            : value(attributes) {}
        DifficultyAttributes(const taiko::DifficultyAttributes& attributes)
            : value(attributes) {}
        DifficultyAttributes(const fruits::DifficultyAttributes& attributes)
            : value(attributes) {}
        DifficultyAttributes(const mania::DifficultyAttributes& attributes)
            : value(attributes) {}

        RulesetId::Value ruleset() const {
            if (nonstd::holds_alternative<taiko::DifficultyAttributes>(value)) return RulesetId::TAIKO;
            if (nonstd::holds_alternative<fruits::DifficultyAttributes>(value)) return RulesetId::FRUITS;
            if (nonstd::holds_alternative<mania::DifficultyAttributes>(value)) return RulesetId::MANIA;

            return RulesetId::OSU;
        }

        double star_rating() const {
            if (const osu::DifficultyAttributes* v = osu()) return v->star_rating;
            if (const taiko::DifficultyAttributes* v = taiko()) return v->star_rating;
            if (const fruits::DifficultyAttributes* v = fruits()) return v->star_rating;
            if (const mania::DifficultyAttributes* v = mania()) return v->star_rating;

            return 0.0;
        }
        int max_combo() const {
            if (const osu::DifficultyAttributes* v = osu()) return v->max_combo;
            if (const taiko::DifficultyAttributes* v = taiko()) return v->max_combo;
            if (const fruits::DifficultyAttributes* v = fruits()) return v->max_combo;
            if (const mania::DifficultyAttributes* v = mania()) return v->max_combo;

            return 0;
        }

        const osu::DifficultyAttributes* osu() const {
            return nonstd::get_if<osu::DifficultyAttributes>(&value);
        }

        const taiko::DifficultyAttributes* taiko() const {
            return nonstd::get_if<taiko::DifficultyAttributes>(&value);
        }

        const fruits::DifficultyAttributes* fruits() const {
            return nonstd::get_if<fruits::DifficultyAttributes>(&value);
        }

        const mania::DifficultyAttributes* mania() const {
            return nonstd::get_if<mania::DifficultyAttributes>(&value);
        }

    private:
        nonstd::variant<osu::DifficultyAttributes, taiko::DifficultyAttributes, fruits::DifficultyAttributes,
                        mania::DifficultyAttributes>
            value;
    };

    /// A difficulty result with its timestamp.
    struct TimedDifficultyAttributes {
        /// The time of this result.
        double time;
        /// The difficulty attributes at this time.
        DifficultyAttributes attributes;

        TimedDifficultyAttributes()
            : time(0.0),
              attributes() {}
    };

    /// Strain series for one ruleset. `ruleset()` reports the ruleset.
    /// The mode-specific functions return the series or null.
    class Strains {
    public:
        Strains()
            : value() {}
        Strains(const osu::Strains& strains)
            : value(strains) {}
        Strains(const taiko::Strains& strains)
            : value(strains) {}
        Strains(const fruits::Strains& strains)
            : value(strains) {}
        Strains(const mania::Strains& strains)
            : value(strains) {}

        RulesetId::Value ruleset() const {
            if (nonstd::holds_alternative<taiko::Strains>(value)) return RulesetId::TAIKO;
            if (nonstd::holds_alternative<fruits::Strains>(value)) return RulesetId::FRUITS;
            if (nonstd::holds_alternative<mania::Strains>(value)) return RulesetId::MANIA;

            return RulesetId::OSU;
        }

        const osu::Strains* osu() const { return nonstd::get_if<osu::Strains>(&value); }
        const taiko::Strains* taiko() const { return nonstd::get_if<taiko::Strains>(&value); }
        const fruits::Strains* fruits() const { return nonstd::get_if<fruits::Strains>(&value); }
        const mania::Strains* mania() const { return nonstd::get_if<mania::Strains>(&value); }

        double start_time() const {
            if (const osu::Strains* v = osu()) return v->start_time;
            if (const taiko::Strains* v = taiko()) return v->start_time;
            if (const fruits::Strains* v = fruits()) return v->start_time;
            if (const mania::Strains* v = mania()) return v->start_time;

            return 0.0;
        }

        double section_length() const {
            if (const osu::Strains* v = osu()) return v->section_length;
            if (const taiko::Strains* v = taiko()) return v->section_length;
            if (const fruits::Strains* v = fruits()) return v->section_length;
            if (const mania::Strains* v = mania()) return v->section_length;

            return 0.0;
        }

    private:
        nonstd::variant<osu::Strains, taiko::Strains, fruits::Strains, mania::Strains> value;
    };

    /// Difficulty calculator on maps of any mode.
    class Difficulty {
    public:
        Difficulty();

        /// Specify mods.
        Difficulty& mods(const Mods& mods);

        /// Calculate for this ruleset instead of the beatmap's own mode.
        Difficulty& ruleset(RulesetId::Value ruleset);

        /// Adjust the clock rate used in the calculation.
        Difficulty& clock_rate(double clock_rate);

        /// Perform the difficulty calculation.
        Status calculate(const Beatmap& map, DifficultyAttributes& out) const;

        /// Calculate only stars and maximum combo.
        Status calculate_summary(const Beatmap& map, DifficultySummary& out) const;

        /// Calculate difficulty attributes after each object.
        Status calculate_timed(const Beatmap& map, std::vector<TimedDifficultyAttributes>& out) const;

        /// Calculate the strain series.
        Status calculate_strains(const Beatmap& map, Strains& out) const;

        /// Calculate osu! visibility star ratings (NM, HD, FL and HDFL).
        Status calculate_osu_visibility_star_ratings(const Beatmap& map, unsigned base_mods,
                                                     double* stars) const;

        /// Calculate osu! rate and visibility star ratings (NM, HD, FL and HDFL for NM, DT and HT).
        Status calculate_osu_rate_visibility_star_ratings(const Beatmap& map, unsigned difficulty_mod,
                                                          double* stars) const;

        /// Calculate mania rate star ratings (NM, DT and HT).
        Status calculate_mania_rate_star_ratings(const Beatmap& map, unsigned key_mod, double* stars) const;

        /// Calculate taiko mod group star ratings (NM/EZ/HR and NM/DT/HT groups).
        Status calculate_taiko_mod_group_star_ratings(const Beatmap& map, double* stars) const;

        /// Calculate catch mod group star ratings (NM/EZ/HR and NM/DT/HT groups).
        Status calculate_catch_mod_group_star_ratings(const Beatmap& map, double* stars) const;

    private:
        Mods effective_mods() const;
        RulesetId::Value effective_ruleset(const Beatmap& map) const;

        Mods mod_list;
        bool has_ruleset;
        RulesetId::Value ruleset_value;
        bool has_clock_rate;
        double clock_rate_value;
    };

    inline Difficulty::Difficulty()
        : mod_list(),
          has_ruleset(false),
          ruleset_value(RulesetId::OSU),
          has_clock_rate(false),
          clock_rate_value(1.0) {}

    inline Difficulty& Difficulty::mods(const Mods& mods) {
        mod_list = mods;
        return *this;
    }

    inline Difficulty& Difficulty::ruleset(RulesetId::Value ruleset) {
        has_ruleset = true;
        ruleset_value = ruleset;
        return *this;
    }

    inline Difficulty& Difficulty::clock_rate(double clock_rate) {
        has_clock_rate = true;
        clock_rate_value = clock_rate;
        return *this;
    }

    inline RulesetId::Value Difficulty::effective_ruleset(const Beatmap& map) const {
        return has_ruleset ? ruleset_value : static_cast<RulesetId::Value>(map.mode);
    }

    inline Mods Difficulty::effective_mods() const {
        if (!has_clock_rate || clock_rate_value == mod_list.clock_rate()) return mod_list;

        Mods mods;
        for (Mods::const_iterator it = mod_list.begin(); it != mod_list.end(); ++it)
            if (!internal::is_rate_mod(it->id)) mods.push_back(*it);

        Mod rate;
        mod_make(&rate, MOD_AS);
        mod_variable_rate(rate).initial_rate = clock_rate_value;
        mods.push_back(rate);
        return mods;
    }

    inline Status Difficulty::calculate(const Beatmap& map, DifficultyAttributes& out) const {
        out = DifficultyAttributes();
        const RulesetId::Value mode = effective_ruleset(map);
        const Status status = internal::validate_difficulty(mode);
        if (!status.ok()) return status;

        return pppp::ruleset(mode).difficulty(map, effective_mods(), out);
    }

    inline Status Difficulty::calculate_summary(const Beatmap& map, DifficultySummary& out) const {
        out = DifficultySummary();
        const RulesetId::Value mode = effective_ruleset(map);
        const Status status = internal::validate_difficulty(mode);
        if (!status.ok()) return status;

        return pppp::ruleset(mode).calculate_summary(map, effective_mods(), out);
    }

    inline Status Difficulty::calculate_timed(const Beatmap& map,
                                              std::vector<TimedDifficultyAttributes>& out) const {
        out.clear();
        const RulesetId::Value mode = effective_ruleset(map);
        const Status status = internal::validate_difficulty(mode);
        if (!status.ok()) return status;

        return pppp::ruleset(mode).timed_difficulty(map, effective_mods(), out);
    }

    inline Status Difficulty::calculate_strains(const Beatmap& map, Strains& out) const {
        out = Strains();
        const RulesetId::Value mode = effective_ruleset(map);
        const Status status = internal::validate_difficulty(mode);
        if (!status.ok()) return status;

        return pppp::ruleset(mode).strains(map, effective_mods(), out);
    }

    inline Status Difficulty::calculate_osu_visibility_star_ratings(const Beatmap& map, unsigned base_mods,
                                                                    double* stars) const {
        return pppp::ruleset(RulesetId::OSU).calculate_osu_visibility_star_ratings(map, base_mods, stars);
    }

    inline Status Difficulty::calculate_osu_rate_visibility_star_ratings(const Beatmap& map,
                                                                         unsigned difficulty_mod,
                                                                         double* stars) const {
        return pppp::ruleset(RulesetId::OSU)
            .calculate_osu_rate_visibility_star_ratings(map, difficulty_mod, stars);
    }

    inline Status Difficulty::calculate_mania_rate_star_ratings(const Beatmap& map, unsigned key_mod,
                                                                double* stars) const {
        return pppp::ruleset(RulesetId::MANIA).calculate_mania_rate_star_ratings(map, key_mod, stars);
    }

    inline Status Difficulty::calculate_taiko_mod_group_star_ratings(const Beatmap& map,
                                                                     double* stars) const {
        return pppp::ruleset(RulesetId::TAIKO).calculate_taiko_mod_group_star_ratings(map, stars);
    }

    inline Status Difficulty::calculate_catch_mod_group_star_ratings(const Beatmap& map,
                                                                     double* stars) const {
        return pppp::ruleset(RulesetId::FRUITS).calculate_catch_mod_group_star_ratings(map, stars);
    }
} // namespace pppp
