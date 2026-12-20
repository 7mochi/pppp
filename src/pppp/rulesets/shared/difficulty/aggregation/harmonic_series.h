// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace pppp { namespace shared {
    struct HarmonicSeries {
        struct Result {
            double difficulty;
            double weight_sum;
        };

        /// Harmonic series summation.
        /// @param difficulties List of difficulties to sum.
        /// @param harmonic_scale Scaling factor applied as harmonic_scale / (1 + index) during weight
        /// calculations.
        /// @param decay_exponent Exponent controlling how quickly decay increases with the index.
        /// @returns difficulty and the sum of weights.
        static Result aggregate(const std::vector<double>& difficulties, double harmonic_scale = 1.0,
                                double decay_exponent = 0.9) {
            Result result;
            result.difficulty = 0.0;
            result.weight_sum = 0.0;

            if (difficulties.empty()) return result;

            std::vector<double> sorted;
            sorted.reserve(difficulties.size());
            for (size_t i = 0; i < difficulties.size(); i++)
                if (difficulties[i] > 0.0) sorted.push_back(difficulties[i]);

            std::sort(sorted.begin(), sorted.end(), std::greater<double>());

            int index = 0;
            for (size_t i = 0; i < sorted.size(); i++) {
                double weight = (1.0 + harmonic_scale / (1.0 + index)) /
                                (utils::pow(static_cast<double>(index), decay_exponent) + 1.0 +
                                 harmonic_scale / (1.0 + index));
                result.weight_sum += weight;
                result.difficulty += sorted[i] * weight;
                index++;
            }

            return result;
        }
    };
}} // namespace pppp::shared
