// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/attributes.h"

#include <vector>

namespace pppp { namespace taiko {
    struct DifficultyAttributes : pppp::shared::DifficultyAttributesBase {
        /// The difficulty corresponding to the mechanical skills in osu!taiko.
        /// This includes colour and stamina combined.
        double mechanical_difficulty;

        /// The difficulty corresponding to the rhythm skill.
        double rhythm_difficulty;

        /// The difficulty corresponding to the reading skill.
        double reading_difficulty;

        /// The difficulty corresponding to the colour skill.
        double colour_difficulty;

        /// The difficulty corresponding to the stamina skill.
        double stamina_difficulty;

        /// The ratio of stamina difficulty from mono-color (single colour) streams to total stamina
        /// difficulty.
        double mono_stamina_factor;

        /// The factor corresponding to the consistency of a map.
        double consistency_factor;

        double stamina_top_strains;

        DifficultyAttributes()
            : mechanical_difficulty(0.0),
              rhythm_difficulty(0.0),
              reading_difficulty(0.0),
              colour_difficulty(0.0),
              stamina_difficulty(0.0),
              mono_stamina_factor(0.0),
              consistency_factor(0.0),
              stamina_top_strains(0.0) {}
    };

    /// The result of calculating the strains on an osu!taiko map.
    struct Strains {
        /// Strain peaks of the color skill.
        std::vector<pppp::StrainPeak> colour;
        /// Strain peaks of the reading skill.
        std::vector<pppp::StrainPeak> reading;
        /// Strain peaks of the rhythm skill.
        std::vector<pppp::StrainPeak> rhythm;
        /// Strain peaks of the stamina skill.
        std::vector<pppp::StrainPeak> stamina;
        /// Strain peaks of the single color stamina skill.
        std::vector<pppp::StrainPeak> single_colour_stamina;
    };
}} // namespace pppp::taiko
