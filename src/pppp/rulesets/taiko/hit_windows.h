// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/math/difficulty_range.h"

#include <cmath>

namespace pppp { namespace taiko { namespace internal {
    const pppp::utils::DifficultyRange GREAT_WINDOW_RANGE(50.0, 35.0, 20.0);
    const pppp::utils::DifficultyRange OK_WINDOW_RANGE(120.0, 80.0, 50.0);
    const pppp::utils::DifficultyRange MISS_WINDOW_RANGE(135.0, 95.0, 70.0);

    struct TaikoHitWindows {
        double great;
        double ok;
        double miss;

        TaikoHitWindows()
            : great(0.0),
              ok(0.0),
              miss(0.0) {}

        void set_difficulty(double difficulty) {
            great = std::floor(utils::difficulty_range(difficulty, GREAT_WINDOW_RANGE)) - 0.5;
            ok = std::floor(utils::difficulty_range(difficulty, OK_WINDOW_RANGE)) - 0.5;
            miss = std::floor(utils::difficulty_range(difficulty, MISS_WINDOW_RANGE)) - 0.5;
        }
    };
}}} // namespace pppp::taiko::internal
