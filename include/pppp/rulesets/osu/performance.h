// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h" // IWYU pragma: export
#include "pppp/rulesets/shared/attributes.h"

namespace pppp { namespace osu {
    struct PerformanceAttributes : pppp::shared::PerformanceAttributesBase {
        double aim;
        double speed;
        double accuracy;
        double flashlight;
        double reading;
        double effective_miss_count;
        double combo_based_estimated_miss_count;
        nonstd::optional<double> score_based_estimated_miss_count;
        double aim_estimated_slider_breaks;
        double speed_estimated_slider_breaks;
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
