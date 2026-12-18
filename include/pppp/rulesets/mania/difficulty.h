// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/attributes.h"

#include <vector>

namespace pppp { namespace mania {
    struct DifficultyAttributes : pppp::shared::DifficultyAttributesBase {
        DifficultyAttributes() {}
    };

    /// The result of calculating the strains on an osu!mania map.
    struct Strains {
        /// Strain peaks of the strain skill.
        std::vector<pppp::StrainPeak> strain;
    };
}} // namespace pppp::mania
