// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/hit_result.h"
#include "pppp/utils/math/difficulty_range.h"

#include <cmath>

namespace pppp { namespace osu { namespace internal {
    /// osu! ruleset has a fixed miss window regardless of difficulty settings.
    const double MISS_WINDOW = 400.0;

    const pppp::utils::DifficultyRange GREAT_WINDOW_RANGE(80.0, 50.0, 20.0);
    const pppp::utils::DifficultyRange OK_WINDOW_RANGE(140.0, 100.0, 60.0);
    const pppp::utils::DifficultyRange MEH_WINDOW_RANGE(200.0, 150.0, 100.0);

    struct OsuHitWindows {
        double great;
        double ok;
        double meh;

        void set_difficulty(double od) {
            great = std::floor(utils::difficulty_range(od, GREAT_WINDOW_RANGE)) - 0.5;
            ok = std::floor(utils::difficulty_range(od, OK_WINDOW_RANGE)) - 0.5;
            meh = std::floor(utils::difficulty_range(od, MEH_WINDOW_RANGE)) - 0.5;
        }

        double window_for(pppp::HitResult result) const {
            switch (result) {
                case HIT_RESULT_GREAT: return great;
                case HIT_RESULT_OK: return ok;
                case HIT_RESULT_MEH: return meh;
                case HIT_RESULT_MISS: return MISS_WINDOW;
                default: return 0.0;
            }
        }
    };
}}} // namespace pppp::osu::internal
