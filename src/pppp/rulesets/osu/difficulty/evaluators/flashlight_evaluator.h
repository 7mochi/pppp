// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/osu/object/hit_object.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"
#include "pppp/utils/vector2.h"

#include <algorithm>
#include <cmath>

namespace pppp { namespace osu { namespace internal {
    struct FlashlightEvaluator {
        /// The distance objects can be _easily_ seen.
        static double flashlight_radius() { return 75.0; }

        /// Evaluates the difficulty of memorising and hitting an object, based on:
        /// - distance between a number of previous objects and the current object,
        /// - the visual opacity of the current object,
        /// - the angle made by the current object,
        /// - length and speed of the current object (for sliders),
        /// - and whether the hidden mod is enabled.
        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current, bool has_hidden,
                                             double cs, bool hidden_bonus_applies) {
            const double radius = flashlight_radius();

            if (current.base_is_spinner) return 0.0;

            const double max_opacity_bonus = 0.4;
            const double hidden_bonus = 1.2;

            double scaling_factor = 52.0 / OsuHitObject::calculate_radius(cs);
            double small_dist_nerf = 1.0;
            double cumulative_strain_time = 0.0;

            double flashlight_difficulty = 0.0;
            double angle_repeat_count = 0.0;

            const OsuDifficultyHitObject* last_obj = &current;

            // This is iterating backwards in time from the current object.
            int max_iter = std::min(current.index, 10);
            for (int i = 0; i < max_iter; i++) {
                const OsuDifficultyHitObject& current_obj =
                    *static_cast<const OsuDifficultyHitObject*>(current.previous(i));

                cumulative_strain_time += last_obj->adjusted_delta_time;

                double jump_distance =
                    length(current.base_stacked_position - current_obj.base_stacked_end_position);

                // We want to nerf objects that can be easily seen within the Flashlight circle radius.
                if (i == 0) small_dist_nerf = std::min(1.0, jump_distance / radius);

                // We also want to nerf stacks so that only the first object of the stack is accounted for.
                double stack_nerf = std::min(1.0, (current_obj.lazy_jump_distance / scaling_factor) / 25.0);

                // Bonus based on how visible the object is.
                double opacity_bonus =
                    1.0 + max_opacity_bonus *
                              (1.0 - current.opacity_at(current_obj.base_object_start_time, has_hidden));

                flashlight_difficulty +=
                    stack_nerf * opacity_bonus * scaling_factor * jump_distance / cumulative_strain_time;

                if (current_obj.angle.has_value() && current.angle.has_value()) {
                    double angle_difference = std::fabs(current_obj.angle.value() - current.angle.value());

                    angle_repeat_count +=
                        utils::reverse_lerp(angle_difference, utils::degrees_to_radians(2), 0) *
                        std::max(1.0 - 0.1 * i,
                                 0.0); // Objects further back in time should count less for the nerf.
                }

                last_obj = &current_obj;
            }

            flashlight_difficulty = utils::pow(small_dist_nerf * flashlight_difficulty, 2);

            flashlight_difficulty *= calculate_repeated_angle_nerf(angle_repeat_count);

            if (hidden_bonus_applies)
                flashlight_difficulty *=
                    hidden_bonus; // Additional bonus for Hidden due to there being no approach circles.

            if (current.base_is_slider)
                flashlight_difficulty += calculate_slider_bonus(current, scaling_factor);

            return flashlight_difficulty;
        }

    private:
        static double calculate_repeated_angle_nerf(double angle_repeat_count) {
            const double min_angle_multiplier = 0.2;

            // Nerf patterns with repeated angles.
            return min_angle_multiplier + (1.0 - min_angle_multiplier) / (angle_repeat_count + 1.0);
        }

        static double calculate_slider_bonus(const OsuDifficultyHitObject& current, double scaling_factor) {
            const double slider_multiplier = 2.5;
            const double repeat_nerf = 0.1;
            const double radius = flashlight_radius();

            // Invert the scaling factor to determine the true travel distance independent of circle size.
            double pixel_travel_distance =
                current.lazy_travel_distance / scaling_factor / (current.repeat_count + 1);

            // Longer and faster sliders require more memorisation.
            double slider_bonus = utils::pow(current.lazy_travel_distance, 0.8) *
                                  utils::logistic(current.slider_velocity * current.clock_rate, 1.2, 10.0);

            // Nerf sliders whose movement is easily seen from the Flashlight radius and slider follow circle.
            slider_bonus *= std::min(1.0, pixel_travel_distance / (radius + 75.0));

            // Nerf sliders whose lazy distance is much shorter than the path distance.
            if (current.slider_path_distance > 0)
                slider_bonus *= std::min(1.0, 2.0 * pixel_travel_distance / current.slider_path_distance);

            // Nerf sliders with repeats, as less memorisation is required.
            if (current.repeat_count > 0) slider_bonus /= repeat_nerf * current.repeat_count + 1;

            return slider_bonus * slider_multiplier;
        }
    };
}}} // namespace pppp::osu::internal
