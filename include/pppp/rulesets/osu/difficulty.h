// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/attributes.h"

#include <vector>

namespace pppp { namespace osu {
    struct DifficultyAttributes : pppp::shared::DifficultyAttributesBase {
        /// The difficulty corresponding to the aim skill.
        double aim_difficulty;

        /// The difficulty corresponding to the speed skill.
        double speed_difficulty;

        /// The difficulty corresponding to the reading skill.
        double reading_difficulty;

        /// The difficulty corresponding to the flashlight skill.
        double flashlight_difficulty;

        /// Describes how much of aim_difficulty is contributed to by hitcircles or sliders.
        /// A value closer to 1.0 indicates most of aim_difficulty is contributed by hitcircles.
        /// A value closer to 0.0 indicates most of aim_difficulty is contributed by sliders.
        /// @see aim_difficulty
        double slider_factor;

        double aim_difficult_strain_count;

        double speed_difficult_strain_count;

        double reading_difficult_note_count;

        /// The number of sliders weighted by difficulty.
        double aim_difficult_slider_count;

        /// Describes how much of aim_difficult_strain_count is contributed to by hitcircles or
        /// sliders.
        /// A value closer to 0.0 indicates most of aim_difficult_strain_count is contributed by
        /// hitcircles. A value closer to Infinity indicates most of aim_difficult_strain_count is
        /// contributed by sliders.
        /// @see aim_difficult_strain_count
        double aim_top_weighted_slider_factor;

        /// Describes how much of speed_difficult_strain_count is contributed to by hitcircles or
        /// sliders.
        /// A value closer to 0.0 indicates most of speed_difficult_strain_count is contributed by
        /// hitcircles. A value closer to Infinity indicates most of speed_difficult_strain_count is
        /// contributed by sliders.
        /// @see speed_difficult_strain_count
        double speed_top_weighted_slider_factor;

        /// The number of clickable objects weighted by difficulty.
        /// @see speed_difficulty
        double speed_note_count;

        /// The number of hitcircles in the beatmap.
        int hit_circle_count;

        /// The number of sliders in the beatmap.
        int slider_count;

        int large_tick_count;

        /// The number of spinners in the beatmap.
        int spinner_count;

        double nested_score_per_object;
        double legacy_score_base_multiplier;
        double maximum_legacy_combo_score;

        DifficultyAttributes()
            : aim_difficulty(0.0),
              speed_difficulty(0.0),
              reading_difficulty(0.0),
              flashlight_difficulty(0.0),
              slider_factor(1.0),
              aim_difficult_strain_count(0.0),
              speed_difficult_strain_count(0.0),
              reading_difficult_note_count(0.0),
              aim_difficult_slider_count(0.0),
              aim_top_weighted_slider_factor(0.0),
              speed_top_weighted_slider_factor(0.0),
              speed_note_count(0.0),
              hit_circle_count(0),
              slider_count(0),
              large_tick_count(0),
              spinner_count(0),
              nested_score_per_object(0.0),
              legacy_score_base_multiplier(0.0),
              maximum_legacy_combo_score(0.0) {}
    };

    /// The result of calculating the strains on an osu! map.
    ///
    /// Suitable to plot the difficulty of a map over time.
    struct Strains {
        /// The start time of the strain series.
        double start_time;
        /// Time between two strains in ms.
        double section_length;
        /// Strain peaks of the aim skill.
        std::vector<double> aim;
        /// Strain peaks of the aim skill without sliders.
        std::vector<double> aim_no_sliders;
        /// Strain peaks of the speed skill.
        std::vector<double> speed;
        /// Strain peaks of the reading skill.
        std::vector<double> reading;
        /// Strain peaks of the flashlight skill.
        std::vector<double> flashlight;

        Strains()
            : start_time(0.0),
              section_length(0.0) {}
    };
}} // namespace pppp::osu
