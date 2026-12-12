// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#ifndef PPPP_UTILS_LOGISTIC_SUM_H
#define PPPP_UTILS_LOGISTIC_SUM_H

#include <cstdio>
#include <vector>

namespace pppp { namespace utils {
    double logistic_sum(const std::vector<double>& values, double normalization, double midpoint,
                        double multiplier, double max_value);
    // One instance per append-only strain list. Reuse only an unchanged normalization and formula.
    class IncrementalLogisticSum {
        double normalization;
        double midpoint;
        double multiplier;
        double max_value;
        double prefix_sum;
        double result;
        size_t count;

    public:
        IncrementalLogisticSum()
            : normalization(0.0),
              midpoint(0.0),
              multiplier(0.0),
              max_value(0.0),
              prefix_sum(0.0),
              result(0.0),
              count(0) {}

        double calculate(const std::vector<double>& values, double normalization, double midpoint,
                         double multiplier, double max_value);
    };

    void write_math_profile(std::FILE* file);
}} // namespace pppp::utils

#endif
