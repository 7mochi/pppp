// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/osu/difficulty/utils/angle_utils.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>

namespace pppp { namespace osu { namespace internal {
    struct AgilityEvaluator {
        /// Evaluates the difficulty of fast aiming
        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current) {
            const double previous_delta_influence = 0.5;

            if (current.base_is_spinner) return 0.0;

            const OsuDifficultyHitObject* prev =
                static_cast<const OsuDifficultyHitObject*>(current.previous(0));

            // Assume that the player always uses at least the full great hitwindow for the movement
            double current_delta = std::max(current.adjusted_delta_time, current.hit_window_great);

            // For objects that are stacked we want to reduce the agility difficulty slightly by combining delta times of both objects together.
            // Because we can assume that they likely would be done in one movement.
            double previous_delta = 0.0;

            if (prev != 0) {
                previous_delta = prev->adjusted_delta_time *
                                 utils::reverse_lerp(prev->lazy_jump_distance, NORMALISED_RADIUS, 0);
            }

            double combined_delta = current_delta + previous_delta * previous_delta_influence;

            double angle_switching_bonus = calculate_angle_switching_bonus(current, prev);

            double agility_difficulty =
                (1 + angle_switching_bonus) * 10000000.0 / utils::pow(combined_delta, 3.1);

            agility_difficulty += current.small_circle_bonus * 5.0;

            return agility_difficulty;
        }

    private:
        static double calculate_angle_switching_bonus(const OsuDifficultyHitObject& current,
                                                      const OsuDifficultyHitObject* prev) {
            const double angle_switching_bonus = 0.8;

            if (!current.angle.has_value() || prev == 0 || !prev->angle.has_value()) return 0.0;

            double acuteness_difference =
                1.0 - std::min(AngleUtils::calculate_acuteness(current.angle.value()),
                               utils::pow(AngleUtils::calculate_acuteness(prev->angle.value()), 3));

            double rhythm_difference_penalty =
                utils::pow(std::min(current.adjusted_delta_time, prev->adjusted_delta_time) /
                               std::max(current.adjusted_delta_time, prev->adjusted_delta_time),
                           3);

            return acuteness_difference * rhythm_difference_penalty *
                   utils::reverse_lerp(prev->lazy_jump_distance, NORMALISED_RADIUS, NORMALISED_DIAMETER) *
                   angle_switching_bonus;
        }
    };
}}} // namespace pppp::osu::internal
