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
    ///
    /// Suitable to plot the difficulty of a map over time.
    struct Strains {
        /// The start time of the strain series.
        double start_time;
        /// Time between two strains in ms.
        double section_length;
        /// Strain peaks of the strain skill.
        std::vector<double> strain;

        Strains()
            : start_time(0.0),
              section_length(0.0) {}
    };
}} // namespace pppp::mania
