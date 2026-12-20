// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/rulesets/fruits/beatmap.h"
#include "pppp/rulesets/fruits/difficulty.h"
#include "pppp/rulesets/fruits/performance.h"
#include "pppp/score.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"
#include "pppp/utils/math/difficulty_range.h"

#include <algorithm>
#include <cmath>

namespace pppp { namespace fruits { namespace internal {
    const double PERFORMANCE_MULTIPLIER = 1.01;

    struct CatchPerformanceCalculator {
        const ScoreInfo& score;
        const pppp::fruits::DifficultyAttributes& attributes;

        int num300;
        int num100;
        int num50;
        int num_katu;
        int num_miss;

        CatchPerformanceCalculator(const ScoreInfo& s, const pppp::fruits::DifficultyAttributes& a)
            : score(s),
              attributes(a),
              num300(0),
              num100(0),
              num50(0),
              num_katu(0),
              num_miss(0) {}

        double accuracy() const {
            return total_hits() == 0
                       ? 0.0
                       : utils::clamp(static_cast<double>(total_successful_hits()) / total_hits(), 0.0, 1.0);
        }

        int total_hits() const { return num50 + num100 + num300 + num_miss + num_katu; }
        int total_successful_hits() const { return num50 + num100 + num300; }
        int total_combo_hits() const { return num_miss + num100 + num300; }
    };

    inline Status calculate_performance(pppp::fruits::PerformanceAttributes& out, const ScoreInfo& score,
                                        const pppp::fruits::DifficultyAttributes& attributes,
                                        const pppp::Beatmap& beatmap) {
        out = pppp::fruits::PerformanceAttributes();

        CatchPerformanceCalculator c(score, attributes);

        c.num300 = score.statistics[HIT_RESULT_GREAT]; // HitResult.Great
        c.num100 = score.statistics[HIT_RESULT_LARGE_TICK_HIT]; // HitResult.LargeTickHit
        c.num50 = score.statistics[HIT_RESULT_SMALL_TICK_HIT]; // HitResult.SmallTickHit
        c.num_katu = score.statistics[HIT_RESULT_SMALL_TICK_MISS]; // HitResult.SmallTickMiss
        c.num_miss = std::max(0, score.statistics[HIT_RESULT_MISS] +
                                     score.statistics[HIT_RESULT_LARGE_TICK_MISS]); // HitResult.Miss PLUS
        // HitResult.LargeTickMiss

        double score_max_combo = utils::clamp(score.max_combo, 0, attributes.max_combo);

        // We are heavily relying on aim in catch the beat
        double value = utils::pow(5.0 * std::max(1.0, attributes.star_rating / 0.0049) - 4.0, 2.1) / 210000.0;

        value *= utils::pow(0.97, c.num_miss);

        // Combo scaling
        if (attributes.max_combo > 0) {
            value *=
                std::min(utils::pow(score_max_combo, 0.35) / utils::pow(attributes.max_combo, 0.35), 1.0);
        }

        double clock_rate = pppp::mod_calculate_rate(score.mods.data(), score.mods.size());
        ModdedDifficulty difficulty = modded_difficulty(beatmap, score.mods.data(), score.mods.size());

        // this is the same as osu!, so there's potential to share the implementation... maybe
        double preempt =
            utils::difficulty_range(difficulty.approach_rate, 1800.0, 1200.0, 450.0) / clock_rate;
        double approach_rate =
            preempt > 1200.0 ? -(preempt - 1800.0) / 120.0 : -(preempt - 1200.0) / 150.0 + 5.0;

        double approach_rate_factor = 1.0;
        if (approach_rate > 9.0)
            approach_rate_factor += 0.1 * (approach_rate - 9.0); // 10% for each AR above 9
        if (approach_rate > 10.0) {
            approach_rate_factor += 0.1 * (approach_rate - 10.0); // Additional 10% at AR 11, 30% total
        } else if (approach_rate < 8.0) {
            approach_rate_factor += 0.025 * (8.0 - approach_rate); // 2.5% for each AR below 8
        }

        value *= approach_rate_factor;

        if (utils::from(score.mods.data(), score.mods.size())
                .any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_HD)) {
            // Hiddens gives almost nothing on max approach rate, and more the lower it is
            if (approach_rate <= 10.0) {
                value *= 1.05 + 0.075 * (10.0 - approach_rate); // 7.5% for each AR below 10
            } else {
                value *= 1.01 + 0.04 * (11.0 - std::min(11.0, approach_rate)); // 5% at AR 10, 1% at AR 11
            }
        }

        // Longer maps are worth more when Flashlight is applied. "Longer" means how many notes there are which can contribute to combo
        if (utils::from(score.mods.data(), score.mods.size())
                .any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_FL)) {
            int total_combo = c.total_combo_hits();
            double flashlight_length_bonus =
                1.35 * (0.95 + 0.3 * std::min(1.0, total_combo / 2500.0) +
                        (total_combo > 2500 ? std::log10(total_combo / 2500.0) * 0.475 : 0.0));
            value *= flashlight_length_bonus;
        }

        value *= utils::pow(c.accuracy(), 5.5);

        if (utils::from(score.mods.data(), score.mods.size())
                .any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_NF)) {
            value *= std::max(0.90, 1.0 - 0.02 * c.num_miss);
        }

        value *= PERFORMANCE_MULTIPLIER;

        out.total = value;

        return StatusCode::OK;
    }
}}} // namespace pppp::fruits::internal
