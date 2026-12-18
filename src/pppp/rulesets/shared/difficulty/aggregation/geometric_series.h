// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/difficulty/skills/variable_length_strain_skill.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace pppp { namespace shared {
    struct GeometricSeries {
        /// Geometric series summation.
        static double aggregate(const std::vector<double>& difficulties, double decay_weight = 0.9) {
            double difficulty = 0.0;
            double weight = 1.0;

            std::vector<double> sorted;
            sorted.reserve(difficulties.size());
            for (size_t i = 0; i < difficulties.size(); i++)
                if (difficulties[i] > 0.0) sorted.push_back(difficulties[i]);

            std::sort(sorted.begin(), sorted.end(), std::greater<double>());
            for (size_t i = 0; i < sorted.size(); i++) {
                difficulty += sorted[i] * weight;
                weight *= decay_weight;
            }

            return difficulty;
        }

        /// Continuous geometric series summation.
        static double aggregate_strains(const std::vector<pppp::StrainPeak>& strains,
                                        double decay_weight = 0.9, int max_section_length = 400) {
            double difficulty = 0.0;
            double time = 0.0;

            std::vector<pppp::StrainPeak> sorted;
            sorted.reserve(strains.size());
            for (size_t i = 0; i < strains.size(); i++)
                if (strains[i].value > 0.0) sorted.push_back(strains[i]);

            std::stable_sort(sorted.begin(), sorted.end(), strain_peak_greater);
            for (size_t i = 0; i < sorted.size(); i++) {
                const pppp::StrainPeak& strain = sorted[i];
                double start_time = time;
                double end_time = time + strain.section_length / max_section_length;

                double weight = utils::pow(decay_weight, start_time) - utils::pow(decay_weight, end_time);

                difficulty += strain.value * weight;
                time = end_time;
            }

            return difficulty / std::log(1.0 / decay_weight);
        }

    private:
        static bool strain_peak_greater(const pppp::StrainPeak& a, const pppp::StrainPeak& b) {
            return a.value > b.value;
        }
    };
}} // namespace pppp::shared
