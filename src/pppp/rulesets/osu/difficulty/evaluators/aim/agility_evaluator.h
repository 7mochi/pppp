// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>

namespace pppp { namespace osu { namespace internal {
    struct AgilityEvaluator {
        /// Evaluates the difficulty of fast aiming
        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current) {
            return evaluate_difficulty_of(current, 0);
        }

        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current, const double* decay) {
            if (current.base_is_spinner) return 0.0;

            const double distance_cap = NORMALISED_DIAMETER * 1.2; // 1.2 circles distance between centers

            const OsuDifficultyHitObject* prev =
                static_cast<const OsuDifficultyHitObject*>(current.previous(0));

            double travel_distance = prev ? prev->lazy_travel_distance : 0.0;
            double distance = travel_distance + current.lazy_jump_distance;

            double distance_scaled = std::min(distance, distance_cap) / distance_cap;

            double agility_difficulty = distance_scaled * 1000.0 / current.adjusted_delta_time;

            agility_difficulty *= utils::pow(current.small_circle_bonus, 1.5);

            agility_difficulty *=
                decay ? 1.0 / (1.0 - *decay) : high_bpm_bonus_agility(current.adjusted_delta_time);

            return agility_difficulty;
        }

    private:
        static double high_bpm_bonus_agility(double ms) { return 1.0 / (1.0 - utils::pow(0.2, ms / 1000.0)); }
    };
}}} // namespace pppp::osu::internal
