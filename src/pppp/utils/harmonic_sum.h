// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#ifndef PPPP_UTILS_HARMONIC_SUM_H
#define PPPP_UTILS_HARMONIC_SUM_H

#include <vector>
#include <cstddef>

namespace pppp { namespace utils {
    bool try_harmonic_sum(const std::vector<double>& values, const std::vector<double>& weights,
                          size_t summed_weights, double& difficulty, double& weight_sum);
}} // namespace pppp::utils

#endif
