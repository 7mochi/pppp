#pragma once

#include "pppp/beatmap.h"
#include "pppp/difficulty.h"
#include "pppp/mods.h"
#include "pppp/rulesets/fruits/performance.h"
#include "pppp/rulesets/mania/performance.h"
#include "pppp/rulesets/osu/performance.h"
#include "pppp/rulesets/taiko/performance.h"
#include "pppp/score.h"
#include "pppp/status.h"

namespace pppp {
    /// One performance calculation. The ruleset comes from `difficulty`.
    struct PerformanceRequest {
        const DifficultyResult* difficulty;
        const ScoreInfo* score;
        const Beatmap* beatmap;
        const Mods* mods;
        double clock_rate;

        PerformanceRequest()
            : difficulty(0),
              score(0),
              beatmap(0),
              mods(0),
              clock_rate(1.0) {}
    };

    /// The per-mode performance attributes, tagged by ruleset. Same accessor
    /// shape as `DifficultyResult`, with `total()` for the common field.
    class PerformanceResult {
    public:
        PerformanceResult()
            : value() {}
        PerformanceResult(const osu::PerformanceAttributes& attributes)
            : value(attributes) {}
        PerformanceResult(const taiko::PerformanceAttributes& attributes)
            : value(attributes) {}
        PerformanceResult(const fruits::PerformanceAttributes& attributes)
            : value(attributes) {}
        PerformanceResult(const mania::PerformanceAttributes& attributes)
            : value(attributes) {}

        RulesetId::Value ruleset() const {
            if (nonstd::holds_alternative<taiko::PerformanceAttributes>(value)) return RulesetId::TAIKO;
            if (nonstd::holds_alternative<fruits::PerformanceAttributes>(value)) return RulesetId::FRUITS;
            if (nonstd::holds_alternative<mania::PerformanceAttributes>(value)) return RulesetId::MANIA;

            return RulesetId::OSU;
        }

        double total() const {
            if (const osu::PerformanceAttributes* v = osu()) return v->total;
            if (const taiko::PerformanceAttributes* v = taiko()) return v->total;
            if (const fruits::PerformanceAttributes* v = fruits()) return v->total;
            if (const mania::PerformanceAttributes* v = mania()) return v->total;

            return 0.0;
        }

        const osu::PerformanceAttributes* osu() const {
            return nonstd::get_if<osu::PerformanceAttributes>(&value);
        }

        const taiko::PerformanceAttributes* taiko() const {
            return nonstd::get_if<taiko::PerformanceAttributes>(&value);
        }

        const fruits::PerformanceAttributes* fruits() const {
            return nonstd::get_if<fruits::PerformanceAttributes>(&value);
        }

        const mania::PerformanceAttributes* mania() const {
            return nonstd::get_if<mania::PerformanceAttributes>(&value);
        }

    private:
        nonstd::variant<osu::PerformanceAttributes, taiko::PerformanceAttributes,
                        fruits::PerformanceAttributes, mania::PerformanceAttributes>
            value;
    };

    /// Dispatches the request to the ruleset named by `request.difficulty`.
    /// Rejects a null `difficulty`, `score` or `beatmap` with `INVALID_ARGUMENT`.
    inline Status calculate_performance(const PerformanceRequest& request, PerformanceResult& out) {
        if (!request.difficulty || !request.score || !request.beatmap)
            return Status(StatusCode::INVALID_ARGUMENT);

        return ruleset(request.difficulty->ruleset()).performance(request, out);
    }
} // namespace pppp
