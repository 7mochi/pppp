// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/csharp/math.h"

namespace pppp { namespace utils {
    inline int calculate_difficulty_peppy_stars(double drain_rate, double overall_difficulty,
                                                double circle_size, int object_count, int drain_length) {
        const float object_to_drain_ratio =
            drain_length != 0
                ? clamp(static_cast<float>((static_cast<double>(object_count) / drain_length) * 8.0), 0.0f,
                        16.0f)
                : 16.0f;

        return static_cast<int>(round_half_even(
            (drain_rate + overall_difficulty + circle_size + static_cast<double>(object_to_drain_ratio)) /
            38.0 * 5.0));
    }
}} // namespace pppp::utils
