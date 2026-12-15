// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/attributes.h"

#include <vector>

namespace pppp { namespace fruits {
    struct DifficultyAttributes : pppp::shared::DifficultyAttributesBase {};

    /// The result of calculating the strains on an osu!catch map.
    ///
    /// Suitable to plot the difficulty of a map over time.
    struct Strains {
        /// The start time of the strain series.
        double start_time;
        /// Time between two strains in ms.
        double section_length;
        /// Strain peaks of the movement skill.
        std::vector<double> movement;

        Strains()
            : start_time(0.0),
              section_length(0.0) {}
    };
}} // namespace pppp::fruits
