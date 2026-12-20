// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

namespace pppp { namespace osu { namespace internal {
    struct SpeedEvaluator {
        /// Evaluates the difficulty of tapping the current object, based on:
        /// - time between pressing the previous and current object,
        /// - and how easily they can be cheesed.
        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current) {
            const OsuDifficultyHitObject* next = static_cast<const OsuDifficultyHitObject*>(current.next(0));

            double delta_time = current.adjusted_delta_time;

            if (next != 0) {
                const double next_delta_influence_on_doubletaps = 0.4;

                // If the current and next object are a doubletappable double then we want to partially combine their delta times to treat it as a single press
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
                double double_tap_feasibility = next->previous_double_tap_feasibility;
#else
                double double_tap_feasibility = current.calculate_double_tap_feasibility(next);
#endif

                delta_time +=
                    next->adjusted_delta_time * double_tap_feasibility * next_delta_influence_on_doubletaps;
            }

            double speed_difficulty = calculate_speed_bonus(delta_time);

            return speed_difficulty;
        }

    private:
        static double calculate_speed_bonus(double delta_time) {
            const double min_speed_bonus = 200; // 200 BPM 1/4th
            const double speed_balancing_factor = 44;

            // speedBonus will be 0.0 for BPM < 200
            double speed_bonus = 0.0;

            // Add additional scaling bonus for streams/bursts higher than 200bpm
            if (utils::milliseconds_to_bpm(delta_time) > min_speed_bonus)
                speed_bonus = utils::pow(
                    (utils::bpm_to_milliseconds(min_speed_bonus) - delta_time) / speed_balancing_factor, 2.1);

            return (1 + speed_bonus) * 1000.0 / delta_time;
        }
    };
}}} // namespace pppp::osu::internal
