// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/csharp/math.h"

#include <cmath>

namespace pppp { namespace utils {
    /// Represents a piecewise-linear difficulty curve for a given gameplay quantity.
    struct DifficultyRange {
        /// Minimum of the resulting range which will be achieved by a difficulty value of 0.
        double min;
        /// Midpoint of the resulting range which will be achieved by a difficulty value of 5.
        double mid;
        /// Maximum of the resulting range which will be achieved by a difficulty value of 10.
        double max;

        DifficultyRange(double min_in, double mid_in, double max_in)
            : min(min_in),
              mid(mid_in),
              max(max_in) {}
    };

    /// Maps a difficulty value [0, 10] to a linear range of [-1, 1].
    /// @param difficulty The difficulty value to be mapped.
    /// @returns Value to which the difficulty value maps in the specified range.
    inline double difficulty_range(double difficulty) { return (difficulty - 5.0) / 5.0; }

    /// Maps a difficulty value [0, 10] to a two-piece linear range of values.
    /// @param difficulty The difficulty value to be mapped.
    /// @param min_val Minimum of the resulting range which will be achieved by a difficulty value of 0.
    /// @param mid Midpoint of the resulting range which will be achieved by a difficulty value of 5.
    /// @param max_val Maximum of the resulting range which will be achieved by a difficulty value of 10.
    /// @returns Value to which the difficulty value maps in the specified range.
    inline double difficulty_range(double difficulty, double min_val, double mid, double max_val) {
        if (difficulty > 5.0) return mid + (max_val - mid) * difficulty_range(difficulty);
        if (difficulty < 5.0) return mid + (mid - min_val) * difficulty_range(difficulty);
        return mid;
    }

    /// Maps a difficulty value [0, 10] to a two-piece linear range of values.
    /// @param difficulty The difficulty value to be mapped.
    /// @param range The values that define the two linear ranges, where min is the minimum of the
    /// resulting range which will be achieved by a difficulty value of 0, mid is the midpoint
    /// achieved by a difficulty value of 5 and max is the maximum achieved by a difficulty value of
    /// 10.
    /// @returns Value to which the difficulty value maps in the specified range.
    inline double difficulty_range(double difficulty, const DifficultyRange& range) {
        return difficulty_range(difficulty, range.min, range.mid, range.max);
    }

    /// Maps a difficulty value [0, 10] to a two-piece linear range of values. Floors the value to
    /// `int`, usually to match osu!stable spec.
    /// @param difficulty The difficulty value to be mapped.
    /// @param range The values that define the two linear ranges, where min is the minimum of the
    /// resulting range which will be achieved by a difficulty value of 0, mid is the midpoint
    /// achieved by a difficulty value of 5 and max is the maximum achieved by a difficulty value of
    /// 10.
    /// @returns Value to which the difficulty value maps in the specified range.
    inline int difficulty_range_int(double difficulty, const DifficultyRange& range) {
        return static_cast<int>(std::floor(difficulty_range(difficulty, range.min, range.mid, range.max)));
    }

    /// Inverse function to difficulty_range(double,double,double,double).
    /// Maps a value returned by the function above back to the difficulty that produced it.
    /// @param difficulty_value The difficulty-dependent value to be unmapped.
    /// @param diff0 Minimum of the resulting range which will be achieved by a difficulty value of 0.
    /// @param diff5 Midpoint of the resulting range which will be achieved by a difficulty value of 5.
    /// @param diff10 Maximum of the resulting range which will be achieved by a difficulty value of 10.
    /// @returns Value to which the difficulty value maps in the specified range.
    inline double inverse_difficulty_range(double difficulty_value, double diff0, double diff5,
                                           double diff10) {
        return utils::sign(difficulty_value - diff5) == utils::sign(diff10 - diff5)
                   ? (difficulty_value - diff5) / (diff10 - diff5) * 5.0 + 5.0
                   : (difficulty_value - diff5) / (diff5 - diff0) * 5.0 + 5.0;
    }
}} // namespace pppp::utils
