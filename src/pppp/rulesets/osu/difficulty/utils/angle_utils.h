// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

namespace pppp { namespace osu { namespace internal {
    struct AngleUtils {
        static double calculate_wideness(double angle) {
            return utils::smoothstep(angle, utils::degrees_to_radians(40), utils::degrees_to_radians(140));
        }

        static double calculate_acuteness(double angle) {
            return utils::smoothstep(angle, utils::degrees_to_radians(140), utils::degrees_to_radians(40));
        }
    };
}}} // namespace pppp::osu::internal
