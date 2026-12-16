// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/utils/vector2.h"

#include <cmath>
#include <vector>

namespace pppp {
    // Keep the official implementation's separate single-precision operations.
    // A pure query: no approximation, allocation, or cached mutation. Progress is
    // clamped to [0, 1]; add the hit object's x/y to obtain playfield coordinates.
    inline utils::Vector2 slider_position_at(const std::vector<utils::Vector2>& path,
                                             const std::vector<double>& cumulative_lengths, double progress) {
        if (path.empty()) {
            utils::Vector2 zero = {0.0f, 0.0f};
            return zero;
        }
        const double clamped = progress < 0.0 ? 0.0 : (progress > 1.0 ? 1.0 : progress);
        const double distance = clamped * (cumulative_lengths.empty() ? 0.0 : cumulative_lengths.back());
        // The first length not below distance. Heads, tails and repeats sit
        // at the path's ends, so search only between them.
        size_t i = 0;
        if (progress >= 1 && !cumulative_lengths.empty()) {
            i = cumulative_lengths.size() - 1;
            while (i && cumulative_lengths[i - 1] >= distance) --i;
        } else if (progress > 0 && !cumulative_lengths.empty()) {
            // std::lower_bound, choosing each half with a conditional move: where
            // a tick falls along the path is unpredictable, so a branch per step
            // mispredicts about half the time.
            const double* const base = &cumulative_lengths[0];
            const double* first = base;
            size_t count = cumulative_lengths.size();
            while (count > 1) {
                const size_t half = count / 2;
                first = first[half] < distance ? first + half : first;
                count -= half;
            }
            i = static_cast<size_t>(first - base) + (count && *first < distance);
        }
        if (!i) return path.front();
        if (i >= path.size()) return path.back();
        const double start = cumulative_lengths[i - 1];
        const double length = cumulative_lengths[i] - start;
        if (std::fabs(length) < 1e-7) return path[i - 1];
        const float t = static_cast<float>((distance - start) / length);
        utils::Vector2 result = path[i - 1];
        result.x += (path[i].x - path[i - 1].x) * t;
        result.y += (path[i].y - path[i - 1].y) * t;
        return result;
    }

    inline utils::Vector2 slider_position_at_undecimated(
        const std::vector<utils::Vector2>& path, const std::vector<double>& cumulative_lengths,
        const std::vector<utils::Vector2>& undecimated_path,
        const std::vector<double>& undecimated_cumulative_lengths, double progress) {
        if (!undecimated_path.empty())
            return slider_position_at(undecimated_path, undecimated_cumulative_lengths, progress);

        return slider_position_at(path, cumulative_lengths, progress);
    }
} // namespace pppp
