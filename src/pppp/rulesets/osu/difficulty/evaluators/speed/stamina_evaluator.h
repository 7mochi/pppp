// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"

namespace pppp { namespace osu { namespace internal {
    struct StaminaEvaluator {
        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current) {
            if (current.base_is_spinner) return 0.0;

            const OsuDifficultyHitObject* next = static_cast<const OsuDifficultyHitObject*>(current.next(0));

            double delta_time = current.adjusted_delta_time;

            if (next != 0) {
                const double next_delta_influence_on_doubletaps = 1.0;

                // If the current and next object are a doubletappable double then we want to partially
                // combine their delta times to treat it as a single press
                double double_tap_feasibility = current.calculate_double_tap_feasibility(next);

                delta_time +=
                    next->adjusted_delta_time * double_tap_feasibility * next_delta_influence_on_doubletaps;
            }

            return 1000.0 / delta_time;
        }
    };
}}} // namespace pppp::osu::internal
