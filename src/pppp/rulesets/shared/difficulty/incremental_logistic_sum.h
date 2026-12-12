// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/isa/math/engine.h"

#include <cstddef>
#include <vector>

namespace pppp { namespace shared {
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

        double calculate(const std::vector<double>& values, double norm, double mid, double scale,
                         double maximum) {
            const isa::math::Implementation& impl = *isa::math::get_active_implementation();
            if (!isa::math::reuse_enabled())
                return impl.logistic(values, norm, mid, scale, maximum, 0, 0.0, 0);

            if (normalization != norm || midpoint != mid || multiplier != scale || max_value != maximum ||
                count > values.size() || norm == 0.0) {
                normalization = norm;
                midpoint = mid;
                multiplier = scale;
                max_value = maximum;
                count = 0;
                prefix_sum = 0.0;
                result = 0.0;
            }

            if (count != values.size()) {
                // An earlier scalar tail may become a packed group. Recalculate it rather than reusing it.
                size_t start = count - count % impl.width;
                result = impl.logistic(values, norm, mid, scale, maximum, start, prefix_sum, &prefix_sum);
                count = values.size();
            }
            return result;
        }
    };
}} // namespace pppp::shared
