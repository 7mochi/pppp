// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"

namespace pppp { namespace osu { namespace internal {
    struct SpinnerEvaluator {
        /// Evaluates difficulty of spinning.
        static double evaluate_difficulty_of(const OsuDifficultyHitObject& current) {
            if (!current.base_is_spinner) return 0.0;

            // This duration is *not* rate scaled because spinners work by applying rates on rotations.
            // This means spinning difficulty remains constant for a spinner, regardless of the applied rate.
            double duration = current.spinner_duration / 1000.0;

            double rps = static_cast<double>(current.spins_required) / duration;

            return rps / duration; // The longer the spinner the more lenient spinning requirements are.
        }
    };
}}} // namespace pppp::osu::internal
