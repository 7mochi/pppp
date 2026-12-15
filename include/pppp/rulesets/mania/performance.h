// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/attributes.h"

namespace pppp { namespace mania {
    struct PerformanceAttributes : pppp::shared::PerformanceAttributesBase {
        /// The performance value of difficulty.
        double difficulty;

        PerformanceAttributes()
            : difficulty(0.0) {}
    };
}} // namespace pppp::mania
