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
        inline Status validate_difficulty(const Beatmap* beatmap, RulesetId::Value ruleset) {
            if (!beatmap) return Status(StatusCode::INVALID_ARGUMENT);
            if (ruleset < RulesetId::OSU || ruleset > RulesetId::MANIA)
                return Status(StatusCode::INVALID_ARGUMENT);
            return Status();
        }
    } // namespace internal

    /// One difficulty request. `ruleset` selects the ruleset. A converted map
    /// has `ruleset != beatmap->mode` and is still valid.
    struct DifficultyRequest {
        const Beatmap* beatmap;
        const Mods* mods;
        double clock_rate;
        RulesetId::Value ruleset;

        DifficultyRequest()
            : beatmap(0),
              mods(0),
              clock_rate(1.0),
              ruleset(RulesetId::OSU) {}
    };

    /// Star rating and maximum combo.
    struct DifficultySummary {
        double star_rating;
        int max_combo;

        DifficultySummary()
            : star_rating(0.0),
              max_combo(0) {}
    };

    /// Difficulty attributes for one ruleset. `ruleset()` reports the ruleset.
    /// The mode-specific functions return the attributes or null.
    class DifficultyResult {
    public:
        DifficultyResult()
            : value() {}
        DifficultyResult(const osu::DifficultyAttributes& attributes)
            : value(attributes) {}
        DifficultyResult(const taiko::DifficultyAttributes& attributes)
            : value(attributes) {}
        DifficultyResult(const fruits::DifficultyAttributes& attributes)
            : value(attributes) {}
        DifficultyResult(const mania::DifficultyAttributes& attributes)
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
        double time;
        DifficultyResult attributes;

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

    /// Calculates difficulty attributes for `request.ruleset`. Rejects a null
    /// beatmap or an invalid ruleset.
    inline Status calculate_difficulty(const DifficultyRequest& request, DifficultyResult& out) {
        const Status status = internal::validate_difficulty(request.beatmap, request.ruleset);
        if (!status.ok()) return status;

        return ruleset(request.ruleset).difficulty(request, out);
    }

    /// Calculates only the star rating and maximum combo.
    inline Status calculate_summary(const DifficultyRequest& request, DifficultySummary& out) {
        const Status status = internal::validate_difficulty(request.beatmap, request.ruleset);
        if (!status.ok()) return status;

        return ruleset(request.ruleset).calculate_summary(request, out);
    }

    /// Calculates difficulty attributes after each object.
    inline Status calculate_timed_difficulty(const DifficultyRequest& request,
                                             std::vector<TimedDifficultyAttributes>& out) {
        const Status status = internal::validate_difficulty(request.beatmap, request.ruleset);
        if (!status.ok()) return status;

        return ruleset(request.ruleset).timed_difficulty(request, out);
    }

    /// Calculates the strain series.
    inline Status calculate_strains(const DifficultyRequest& request, Strains& out) {
        const Status status = internal::validate_difficulty(request.beatmap, request.ruleset);
        if (!status.ok()) return status;

        return ruleset(request.ruleset).strains(request, out);
    }
} // namespace pppp
