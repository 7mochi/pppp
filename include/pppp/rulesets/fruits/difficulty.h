// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/attributes.h"

#include <vector>

namespace pppp { namespace fruits {
    struct DifficultyAttributes : pppp::shared::DifficultyAttributesBase {};

    /// The result of calculating the strains on an osu!catch map.
    struct Strains {
        /// Strain peaks of the movement skill.
        std::vector<pppp::StrainPeak> movement;
    };
}} // namespace pppp::fruits
