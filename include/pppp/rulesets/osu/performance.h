// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h" // IWYU pragma: export
#include "pppp/rulesets/shared/attributes.h"

namespace pppp { namespace osu {
    struct PerformanceAttributes : pppp::shared::PerformanceAttributesBase {
        /// The performance value of the aim skill.
        double aim;
        /// The performance value of the speed skill.
        double speed;
        /// The performance value of accuracy.
        double accuracy;
        /// The performance value of the flashlight skill.
        double flashlight;
        /// The performance value of the reading skill.
        double reading;
        /// The effective miss count.
        double effective_miss_count;
        /// The estimated miss count based on combo.
        double combo_based_estimated_miss_count;
        /// The estimated miss count based on score.
        nonstd::optional<double> score_based_estimated_miss_count;
        /// The estimated slider breaks from the aim skill.
        double aim_estimated_slider_breaks;
        /// The estimated slider breaks from the speed skill.
        double speed_estimated_slider_breaks;
        /// The estimated speed deviation.
        nonstd::optional<double> speed_deviation;

        PerformanceAttributes()
            : aim(0.0),
              speed(0.0),
              accuracy(0.0),
              flashlight(0.0),
              reading(0.0),
              effective_miss_count(0.0),
              combo_based_estimated_miss_count(0.0),
              score_based_estimated_miss_count(),
              aim_estimated_slider_breaks(0.0),
              speed_estimated_slider_breaks(0.0),
              speed_deviation() {}
    };
}} // namespace pppp::osu
