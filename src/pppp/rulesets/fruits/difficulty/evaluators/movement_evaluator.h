// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/fruits/difficulty/preprocessing/flow.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"
#include "pppp/utils/math/precision.h"

#include <algorithm>
#include <cmath>

namespace pppp { namespace fruits { namespace internal {
    const double DIRECTION_CHANGE_BONUS = 21.0;

    struct MovementEvaluator {
        static double evaluate_difficulty_of(const CatchDifficultyHitObject& current, double circle_size) {
            const CatchDifficultyHitObject* last =
                static_cast<const CatchDifficultyHitObject*>(current.previous(0));
            const CatchDifficultyHitObject* last_last =
                static_cast<const CatchDifficultyHitObject*>(current.previous(1));

            // In catch, clockrate adjustments do not only affect the timings of hitobjects,
            // but also the speed of the player's catcher, which has an impact on difficulty
            double clock_rate = current.clock_rate;

            double weighted_strain_time = current.strain_time + 16.0 / clock_rate;

            double distance_addition = utils::pow(std::fabs(current.distance_moved), 1.3) / 510.0;
            double sqrt_strain = std::sqrt(weighted_strain_time);

            // Direction change bonus.
            if (std::fabs(current.distance_moved) > 0.1) {
                if (last != 0 && std::fabs(last->distance_moved) > 0.1 &&
                    current.movement_direction != last->movement_direction) {
                    double bonus_factor =
                        static_cast<double>(std::min(50.0f, std::fabs(current.distance_moved)) / 50.0f);
                    double antiflow_factor = std::max(
                        static_cast<double>(std::min(70.0f, std::fabs(last->distance_moved)) / 70.0f), 0.38);

                    distance_addition += DIRECTION_CHANGE_BONUS /
                                         std::sqrt(last->strain_time + 16.0 / clock_rate) * bonus_factor *
                                         antiflow_factor *
                                         std::max(1 - utils::pow(weighted_strain_time / 1000, 3), 0.0);
                }

                // Base bonus for every movement, giving some weight to streams.
                distance_addition += 12.5 *
                                     std::min(std::fabs(current.distance_moved),
                                              static_cast<float>(NORMALIZED_HALF_CATCHER_WIDTH) * 2.0f) /
                                     (NORMALIZED_HALF_CATCHER_WIDTH * 6) / sqrt_strain;
            }

            if (last != 0) distance_addition *= calculate_repetitive_spacing_penalty(current, *last);

            distance_addition *= calculate_linear_spacing_penalty(current);

            distance_addition *= calculate_edge_dash_bonus(current, last, circle_size);

            // There is an edge case where horizontal back and forth sliders create "buzz" patterns which are repeated "movements" with a distance lower than
            // the platter's width but high enough to be considered a movement due to the absolute_player_positioning_error and NORMALIZED_HALF_CATCHER_WIDTH offsets
            // We are detecting this exact scenario. The first back and forth is counted but all subsequent ones are nullified.
            // To achieve that, we need to store the exact distances between consecutive objects.
            if (last != 0 && last_last != 0 &&
                std::fabs(current.distance) <= NORMALIZED_HALF_CATCHER_WIDTH * 2 &&
                utils::almost_equals(current.distance, -last->distance) &&
                utils::almost_equals(last->distance, -last_last->distance) &&
                utils::almost_equals(current.strain_time, last->strain_time) &&
                utils::almost_equals(last->strain_time, last_last->strain_time)) {
                distance_addition = 0;
            }

            return distance_addition / weighted_strain_time;
        }

        /// Calculates a penalty for the spacing repetitiveness between direction changes.
        /// It is harder to catch irregular distances, especially in case of non-hyperdashes which require one to "miss the rhythm on purpose".
        /// This feature may be treated as a reading penalty: even if the mechanical difficulty is the same, executing it is easier in case of repetitive spacings.
        /// Penalty is given based on the ratio between the last normalised spacing and the previous normalised spacings.
        static double calculate_repetitive_spacing_penalty(const CatchDifficultyHitObject& current,
                                                           const CatchDifficultyHitObject& last) {
            double repetitive_spacing_weight = 0.0;

            const double repetitive_spacing_cutoff = 0.15;
            const double full_repetitive_spacing_penalty_cutoff = 0.05;
            const double repetitive_timing_cutoff = 0.1;
            const double repetitive_spacing_power = 0.9;

            const Flow& current_flow = *current.flow;
            const Flow& last_flow = *last.flow;

            // Penalty is applied only to the direction changes (under a convention that we exclude DistanceMoved == 0).
            if (!current_flow.is_first(current)) return 1;

            for (int i = 0; i < std::min(last_flow.index, 8); i++) {
                const Flow* prev_flow = last_flow.previous(i);

                if (prev_flow == 0 || prev_flow->distance_moved == 0.0f) continue;

                double last_spacing =
                    std::fabs(static_cast<double>(last_flow.distance_moved) / last_flow.strain_time);
                double prev_spacing =
                    std::fabs(static_cast<double>(prev_flow->distance_moved) / prev_flow->strain_time);

                double relative_difference = std::fabs(last_spacing / prev_spacing - 1);
                relative_difference = std::max(
                    0.0,
                    relative_difference -
                        full_repetitive_spacing_penalty_cutoff); // Handle inaccuracies in repetitive patterns.

                // Scaling by time relative time difference: additional penalty for maintaining the rhythm.
                double relative_time_difference =
                    std::fabs(last_flow.strain_time / prev_flow->strain_time - 1);
                relative_time_difference =
                    5.0 *
                    utils::clamp(
                        relative_time_difference, 0.0,
                        repetitive_timing_cutoff); // We apply only 50% of the penalty for different time interval than the current one.

                if (relative_difference > repetitive_spacing_cutoff) continue;

                repetitive_spacing_weight += (1 - relative_difference / repetitive_spacing_cutoff) *
                                             (1 - relative_time_difference) *
                                             utils::pow(repetitive_spacing_power, i);
            }

            double repetitive_spacing_base = current.last_hyper_dash ? 0.95 : 0.93;

            return utils::pow(repetitive_spacing_base, repetitive_spacing_weight);
        }

        /// Calculates a penalty for the spacing linearity between current and multiple previous
        /// CatchDifficultyHitObjects.
        /// The penalty reduces the difficulty of streams (series of notes facing the same direction) with consecutive notes preserving the angle.
        static double calculate_linear_spacing_penalty(const CatchDifficultyHitObject& current) {
            int linear_spacing_count = 0;

            for (int i = 0; i < std::min(current.index, 10); i++) {
                const CatchDifficultyHitObject* previous_obj =
                    static_cast<const CatchDifficultyHitObject*>(current.previous(i));

                // Only same direction movements matter as they do not take any additional inputs.
                if (current.movement_direction != previous_obj->movement_direction ||
                    current.distance_moved == 0 || previous_obj->distance_moved == 0) {
                    break;
                }

                double current_spacing =
                    std::fabs(static_cast<double>(current.distance_moved) / current.strain_time);
                double previous_spacing =
                    std::fabs(static_cast<double>(previous_obj->distance_moved) / previous_obj->strain_time);

                double relative_difference = std::fabs(current_spacing / previous_spacing - 1);

                if (relative_difference > 0.05) break;

                linear_spacing_count++;
            }

            return utils::pow(0.5, linear_spacing_count);
        }

        static double calculate_edge_dash_bonus(const CatchDifficultyHitObject& current,
                                                const CatchDifficultyHitObject* last, double circle_size) {
            if (current.last_distance_to_hyper_dash > 30.0f || current.last_hyper_dash) return 1;

            // Precision value (time window to hit the note) is lower for higher CS assuming the distance to the hyperdash is fixed.
            double edge_dash_multiplier = 2.9 + 0.1 * utils::pow(circle_size, 0.8);

            if (last != 0 && last->last_hyper_dash)
                edge_dash_multiplier *=
                    1.3; // Edge dashes are harder when they appear right after a hyperdash.

            if (last != 0 && current.movement_direction == last->movement_direction)
                edge_dash_multiplier *=
                    0.75; // Edge dashes in the middle of the streams are easier for both precision and positioning.

            return 1 + edge_dash_multiplier *
                           static_cast<double>(30.0f - current.last_distance_to_hyper_dash) / 30;
        }
    };
}}} // namespace pppp::fruits::internal
