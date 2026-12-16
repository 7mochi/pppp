// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/isa/math/engine.h"

#include <vector>

namespace pppp { namespace shared {
    class WeightedStrainSum {
        double normalization;
        double sum;
        size_t count;

    public:
        WeightedStrainSum()
            : normalization(0.0),
              sum(0.0),
              count(0) {}

        // Strains are append-only; a changed maximum requires recalculating the entire sum.
        double calculate(const std::vector<double>& strains, double maximum) {
            if (normalization != maximum || count > strains.size()) {
                normalization = maximum;
                sum = 0.0;
                count = 0;
            }

            if (count != strains.size()) {
                const isa::math::Implementation& impl = *isa::math::get_active_implementation();
                sum = impl.logistic(strains, maximum, 0.5, 12.0, 1.0, count, sum, 0);
                count = strains.size();
            }

            return sum;
        }
    };
}} // namespace pppp::shared
