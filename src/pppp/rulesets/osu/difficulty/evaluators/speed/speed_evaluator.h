// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

namespace pppp { namespace osu { namespace internal {
    struct SpeedEvaluator {
        /// Evaluates the difficulty of tapping the current object, based on:
        /// - time between pressing the previous and current object
        /// - and how easily they can be cheesed
        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current) {
            return evaluate_difficulty_of(current, 0);
        }

        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current, const double* decay) {
            if (current.base_is_spinner) return 0.0;

            const double min_speed_bonus = 200; // 200 BPM 1/4th
            const double speed_balancing_factor = 40;

            double strain_time = current.adjusted_delta_time;

            const OsuDifficultyHitObject* next = static_cast<const OsuDifficultyHitObject*>(current.next(0));
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            double double_tap_feasibility = 1.0 - (next ? next->previous_double_tap_feasibility : 0.0);
#else
            double double_tap_feasibility = 1.0 - current.calculate_double_tap_feasibility(next);
#endif

            // Cap deltatime to the OD 300 hitwindow.
            // 0.93 is derived from making sure 260bpm OD8 streams aren't nerfed harshly, whilst 0.92 limits
            // the effect of the cap.
            strain_time /= utils::clamp((strain_time / current.hit_window_great) / 0.93, 0.92, 1.0);

            // speedBonus will be 0.0 for BPM < 200
            double speed_bonus = 0.0;

            // Add additional scaling bonus for streams/bursts higher than 200bpm
            if (utils::milliseconds_to_bpm(strain_time) > min_speed_bonus) {
                speed_bonus = 0.75 * utils::pow((utils::bpm_to_milliseconds(min_speed_bonus) - strain_time) /
                                                    speed_balancing_factor,
                                                2);
            }

            // Base difficulty with all bonuses
            double speed_difficulty = (1.0 + speed_bonus) * 1000.0 / strain_time;

            speed_difficulty *=
                decay ? 1.0 / (1.0 - *decay) : high_bpm_bonus_speed(current.adjusted_delta_time);

            // Apply penalty if there's doubletappable doubles
            return speed_difficulty * double_tap_feasibility;
        }

    private:
        static double high_bpm_bonus_speed(double ms) { return 1.0 / (1.0 - utils::pow(0.3, ms / 1000.0)); }
    };
}}} // namespace pppp::osu::internal
