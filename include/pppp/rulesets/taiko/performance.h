// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h" // IWYU pragma: export
#include "pppp/rulesets/shared/attributes.h"

namespace pppp { namespace taiko {
    struct PerformanceAttributes : pppp::shared::PerformanceAttributesBase {
        /// The performance value of difficulty.
        double difficulty;
        /// The performance value of accuracy.
        double accuracy;
        /// The estimated unstable rate.
        nonstd::optional<double> estimated_unstable_rate;

        PerformanceAttributes()
            : difficulty(0.0),
              accuracy(0.0),
              estimated_unstable_rate() {}
    };
}} // namespace pppp::taiko
