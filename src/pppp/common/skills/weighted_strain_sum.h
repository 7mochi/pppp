// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#ifndef PPPP_COMMON_SKILLS_WEIGHTED_STRAIN_SUM_H
#define PPPP_COMMON_SKILLS_WEIGHTED_STRAIN_SUM_H

#include "pppp/utils/difficulty_calculation_utils.h"
#include <vector>

namespace pppp { namespace common { namespace skills {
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

            double result = sum;
            for (size_t i = count; i < strains.size(); i++) {
                result += utils::logistic(strains[i] / maximum, 0.5, 12.0, 1.0);
            }

            sum = result;
            count = strains.size();
            return sum;
        }
    };
}}} // namespace pppp::common::skills

#endif
