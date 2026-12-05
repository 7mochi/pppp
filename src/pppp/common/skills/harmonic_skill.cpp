// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/common/skills/harmonic_skill.h"
#include "pppp/utils/difficulty_calculation_utils.h"
#include "pppp/utils/logistic_sum.h"
#include "pppp/utils/harmonic_sum.h"
#include "pppp/utils/linq/csharp.h"
#include <algorithm>
#include <functional>
#include <vector>

namespace pppp { namespace common { namespace skills {
    namespace linq = ::pppp::utils::linq;

    HarmonicSkill::HarmonicSkill(const mods::Mod* mods_in, size_t mod_count_in)
        : Skill(mods_in, mod_count_in),
          object_weight_sum(0.0),
          sorted_object_count(0),
          sorted_prefix_length(0),
          weight_scale(0.0),
          weight_exponent(0.0) {}

    double HarmonicSkill::process_internal(const preprocessing::DifficultyHitObject& current) {
        return object_difficulty_of(current);
    }

    void HarmonicSkill::update_sorted_difficulties() {
        size_t count = object_difficulties.size();
        size_t prefix_length = transformed_prefix_length();
        if (count == sorted_object_count && prefix_length == sorted_prefix_length) {
            return;
        }

        // Once the transformed prefix is stable, new positive difficulties can be inserted directly.
        // Full calculations still sort once rather than inserting every object individually.
        if (count == sorted_object_count + 1 && prefix_length == sorted_prefix_length &&
            sorted_difficulties.size() >= prefix_length) {
            double difficulty = object_difficulties.back();
            if (difficulty > 0) {
                sorted_difficulties.insert(std::lower_bound(sorted_difficulties.begin(),
                                                           sorted_difficulties.end(), difficulty,
                                                           std::greater<double>()), difficulty);
            }
        } else {
            sorted_difficulties = get_transformed_difficulties(object_difficulties);

            // Objects with 0 difficulty are excluded to avoid worst-case time complexity of the following sort
            // (e.g. /b/2351871). These objects will not contribute to the difficulty.
            sorted_difficulties.erase(std::remove_if(sorted_difficulties.begin(), sorted_difficulties.end(),
                                                     !(linq::_1 > 0)), sorted_difficulties.end());
            std::sort(sorted_difficulties.begin(), sorted_difficulties.end(), std::greater<double>());
        }

        sorted_object_count = count;
        sorted_prefix_length = prefix_length;
    }

    double HarmonicSkill::difficulty_value() {
        size_t summed_weights = sorted_difficulties.size();

        if (object_difficulties.empty()) {
            object_weight_sum = 0.0;
            return 0.0;
        }

        update_sorted_difficulties();
        if (summed_weights > sorted_difficulties.size()) {
            summed_weights = 0;
            object_weight_sum = 0.0;
        }
        double difficulty = 0.0;

        double scale = harmonic_scale();
        double exponent = decay_exponent();
        if (scale != weight_scale || exponent != weight_exponent) {
            rank_weights.clear();
            summed_weights = 0;
            object_weight_sum = 0.0;
            weight_scale = scale;
            weight_exponent = exponent;
        }

        // Weights depend only on rank and skill parameters, not on object difficulty.
        for (size_t i = rank_weights.size(); i < sorted_difficulties.size(); i++) {
            // Use a harmonic sum that considers each object of the map according to a predefined
            // weight.
            double weight = (1.0 + scale / (1.0 + static_cast<double>(i))) /
                            (utils::pow(static_cast<double>(i), exponent) + 1.0 +
                             scale / (1.0 + static_cast<double>(i)));
            rank_weights.push_back(weight);
        }

        if (utils::try_harmonic_sum(sorted_difficulties, rank_weights, summed_weights, difficulty,
                                    object_weight_sum)) {
            return difficulty;
        }

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || \
    (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        // The sum of weights depends only on the number of ranks, not their values.
        for (size_t i = summed_weights; i < sorted_difficulties.size(); i++) {
            object_weight_sum += rank_weights[i];
        }
        for (size_t i = 0; i < sorted_difficulties.size(); i++) {
            difficulty += sorted_difficulties[i] * rank_weights[i];
        }
#else
        // Preserve the original x87 accumulation, including its intermediate precision.
        object_weight_sum = 0.0;
        for (size_t i = 0; i < sorted_difficulties.size(); i++) {
            double weight = rank_weights[i];
            object_weight_sum += weight;
            difficulty += sorted_difficulties[i] * weight;
        }
#endif

        return difficulty;
    }

    double HarmonicSkill::count_top_weighted_object_difficulties(double difficulty_value) {
        if (object_difficulties.empty() || object_weight_sum == 0) {
            return 0.0;
        }

        double consistent_top_object =
            difficulty_value /
            object_weight_sum; // What would the top difficulty be if all object difficulties were identical

        if (consistent_top_object == 0) {
            return 0.0;
        }

        return weighted_object_sum.calculate(object_difficulties, consistent_top_object, 0.88, 10.0, 1.1);
    }
}}} // namespace pppp::common::skills
