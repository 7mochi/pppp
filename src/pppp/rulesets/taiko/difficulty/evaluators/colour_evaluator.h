// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/taiko/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <cmath>

namespace pppp { namespace taiko { namespace internal {
    const double E = 2.7182818284590451;

    struct ColourEvaluator {
        /// Evaluate the difficulty of the first hitobject within a colour streak.
        static double evaluate_difficulty_of(const TaikoDifficultyHitObject& hit_object) {
            const TaikoDifficultyHitObject& taiko_object = hit_object;
            const TaikoColourData& colour_data = taiko_object.colour;
            double difficulty = 0.0;

            if (colour_data.mono_streak != 0 &&
                colour_data.mono_streak->first_hit_object() == &hit_object) { // Difficulty for MonoStreak
                difficulty += evaluate_mono_streak_difficulty(*colour_data.mono_streak);
            }

            if (colour_data.alternating_mono_pattern != 0 &&
                colour_data.alternating_mono_pattern->first_hit_object() ==
                    &hit_object) { // Difficulty for AlternatingMonoPattern
                difficulty +=
                    evaluate_alternating_mono_pattern_difficulty(*colour_data.alternating_mono_pattern);
            }

            if (colour_data.repeating_hit_pattern != 0 &&
                colour_data.repeating_hit_pattern->first_hit_object() ==
                    &hit_object) { // Difficulty for RepeatingHitPattern
                difficulty += evaluate_repeating_hit_patterns_difficulty(*colour_data.repeating_hit_pattern);
            }

            double consistency_penalty = consistent_ratio_penalty(taiko_object);
            difficulty *= consistency_penalty;

            return difficulty;
        }

    private:
        /// Calculates a consistency penalty based on the number of consecutive consistent intervals,
        /// considering the delta time between each colour sequence.
        /// @param hit_object The current hitObject to consider.
        /// @param threshold  The allowable margin of error for determining whether ratios are consistent.
        static double consistent_ratio_penalty(const TaikoDifficultyHitObject& hit_object,
                                               double threshold = 0.01) {
            int consistent_ratio_count = 0;
            double total_ratio_count = 0.0;

            const int max_objects_to_check = 64;
            double recent_ratios[max_objects_to_check];
            size_t ratio_count = 0;
            const TaikoDifficultyHitObject* current = &hit_object;
            const TaikoDifficultyHitObject* previous_hit_object =
                static_cast<const TaikoDifficultyHitObject*>(current->previous(1));

            for (int i = 0; i < max_objects_to_check; i++) {
                // Break if there is no valid previous object
                if (previous_hit_object == 0) break;

                double current_ratio = current->rhythm.ratio;
                double previous_ratio = previous_hit_object->rhythm.ratio;

                recent_ratios[ratio_count++] = current_ratio;

                // A consistent interval is defined as the percentage difference between the two rhythmic
                // ratios with the margin of error.
                if (std::fabs(1 - current_ratio / previous_ratio) <= threshold) {
                    consistent_ratio_count++;
                    total_ratio_count += current_ratio;
                    break;
                }

                current = previous_hit_object;
            }

            // Ensure no division by zero
            if (consistent_ratio_count > 0)
                return std::max(1 - total_ratio_count / (consistent_ratio_count + 1) * 0.80, 0.0);

            if (ratio_count <= 1) return 1.0;

            // As a fallback, calculate the maximum deviation from the average of the recent ratios to ensure
            // slightly off-snapped objects don't bypass the penalty.
            double max_ratio_deviation =
                utils::from(recent_ratios, ratio_count)
                    .max(utils::bind(static_cast<double (*)(double)>(&std::fabs),
                                     utils::_1 - utils::from(recent_ratios, ratio_count).average()));

            double consistent_ratio_penalty = 0.7 + 0.3 * utils::smootherstep(max_ratio_deviation, 0.0, 1.0);

            return consistent_ratio_penalty;
        }

        static double
        evaluate_repeating_hit_patterns_difficulty(const RepeatingHitPatterns& repeating_hit_pattern) {
            return 2 * (1 - utils::logistic(E * repeating_hit_pattern.repetition_interval - 2 * E));
        }

        static double
        evaluate_alternating_mono_pattern_difficulty(const AlternatingMonoPattern& alternating_mono_pattern) {
            return utils::logistic(E * alternating_mono_pattern.index - 2 * E) *
                   evaluate_repeating_hit_patterns_difficulty(*alternating_mono_pattern.parent);
        }

        static double evaluate_mono_streak_difficulty(const MonoStreak& mono_streak) {
            return utils::logistic(E * mono_streak.index - 2 * E) *
                   evaluate_alternating_mono_pattern_difficulty(*mono_streak.parent) * 0.5;
        }
    };
}}} // namespace pppp::taiko::internal
