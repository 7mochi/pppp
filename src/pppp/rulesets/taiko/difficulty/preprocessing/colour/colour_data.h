// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/taiko/difficulty/preprocessing/colour/data/alternating_mono_pattern.h"
#include "pppp/rulesets/taiko/difficulty/preprocessing/colour/data/mono_streak.h"
#include "pppp/rulesets/taiko/difficulty/preprocessing/colour/data/repeating_hit_patterns.h"

namespace pppp { namespace taiko { namespace internal {
    struct TaikoDifficultyHitObject;

    /// Stores colour compression information for a TaikoDifficultyHitObject.
    struct TaikoColourData {
        /// The MonoStreak that encodes this note.
        MonoStreak* mono_streak;

        /// The AlternatingMonoPattern that encodes this note.
        AlternatingMonoPattern* alternating_mono_pattern;

        /// The RepeatingHitPatterns that encodes this note.
        RepeatingHitPatterns* repeating_hit_pattern;

        TaikoColourData()
            : mono_streak(0),
              alternating_mono_pattern(0),
              repeating_hit_pattern(0) {}

        /// The closest past TaikoDifficultyHitObject that's not the same colour.
        TaikoDifficultyHitObject* previous_colour_change() const;

        /// The closest future TaikoDifficultyHitObject that's not the same colour.
        TaikoDifficultyHitObject* next_colour_change() const;
    };
}}} // namespace pppp::taiko::internal
