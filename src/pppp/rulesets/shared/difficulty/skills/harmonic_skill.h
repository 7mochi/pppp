// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/isa/math/engine.h"
#include "pppp/rulesets/shared/difficulty/incremental_logistic_sum.h"
#include "pppp/rulesets/shared/difficulty/skills/skill.h"
#include "pppp/utils/csharp/lambda_expression.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace pppp { namespace shared {
    class HarmonicSkill : public Skill {
    protected:
        /// The sum of object weights, calculated during summation.
        /// Required for any calculations which need to normalise difficulty value.
        double object_weight_sum;

        /// Scaling factor applied as HarmonicScale / (1 + index) during weight calculations.
        /// A higher value will increase the influence of the hardest object difficulties during summation.
        virtual double harmonic_scale() const { return 1.0; }

        /// Exponent that controls the rate of which decay increases as the index increases.
        /// Values closer to 1 decay faster whilst lower values give more weight to lower object difficulties.
        virtual double decay_exponent() const { return 0.9; }

        /// Number of leading positive difficulties affected by the transformation.
        /// Changes to this value invalidate the sorted difficulties.
        virtual size_t transformed_prefix_length() const { return object_difficulties.size(); }

    private:
        std::vector<double> sorted_difficulties;
        size_t sorted_object_count;
        size_t sorted_prefix_length;
        std::vector<double> rank_weights;
        double weight_scale;
        double weight_exponent;

        void update_sorted_difficulties() {
            size_t count = object_difficulties.size();
            size_t prefix_length = transformed_prefix_length();
            if (count == sorted_object_count && prefix_length == sorted_prefix_length) return;

            // Once the transformed prefix is stable, new positive difficulties can be inserted directly.
            // Full calculations still sort once rather than inserting every object individually.
            if (count == sorted_object_count + 1 && prefix_length == sorted_prefix_length &&
                sorted_difficulties.size() >= prefix_length) {
                double difficulty = object_difficulties.back();
                if (difficulty > 0) {
                    sorted_difficulties.insert(std::lower_bound(sorted_difficulties.begin(),
                                                                sorted_difficulties.end(), difficulty,
                                                                std::greater<double>()),
                                               difficulty);
                }
            } else {
                sorted_difficulties = get_transformed_difficulties(object_difficulties);

                // Objects with 0 difficulty are excluded to avoid worst-case time complexity of the following
                // sort (e.g. /b/2351871). These objects will not contribute to the difficulty.
                sorted_difficulties.erase(
                    std::remove_if(sorted_difficulties.begin(), sorted_difficulties.end(), !(utils::_1 > 0)),
                    sorted_difficulties.end());
                std::sort(sorted_difficulties.begin(), sorted_difficulties.end(), std::greater<double>());
            }

            sorted_object_count = count;
            sorted_prefix_length = prefix_length;
        }

    public:
        HarmonicSkill(const pppp::Mod* mods_in, size_t mod_count_in)
            : Skill(mods_in, mod_count_in),
              object_weight_sum(0.0),
              sorted_object_count(0),
              sorted_prefix_length(0),
              weight_scale(0.0),
              weight_exponent(0.0) {}

        /// Returns the difficulty value of the current DifficultyHitObject. This value is calculated with or
        /// without respect to previous objects.
        virtual double object_difficulty_of(const DifficultyHitObject& current) = 0;

        /// Transforms the object difficulties specifically for final difficulty summation.
        /// This can be used to decrease weight of certain objects based on a skill-specific criteria.
        virtual std::vector<double>
        get_transformed_difficulties(const std::vector<double>& difficulties) const {
            return difficulties;
        }

        double process_internal(const DifficultyHitObject& current) { return object_difficulty_of(current); }

        double difficulty_value() {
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

            isa::math::get_active_harmonic_implementation()->harmonic(
                sorted_difficulties, rank_weights, summed_weights, difficulty, object_weight_sum);

            return difficulty;
        }

        /// Calculates the number of object difficulties weighted against the top object difficulty.
        virtual double count_top_weighted_object_difficulties(double difficulty_value) {
            if (object_difficulties.empty() || object_weight_sum == 0) return 0.0;

            double consistent_top_object =
                difficulty_value / object_weight_sum; // What would the top difficulty be if all object
            // difficulties were identical

            if (consistent_top_object == 0) return 0.0;

            return weighted_object_sum.calculate(object_difficulties, consistent_top_object, 0.88, 10.0, 1.1);
        }

        static double difficulty_to_performance(double difficulty) {
            return 4.0 * pppp::utils::pow(difficulty, 3);
        }
    };
}} // namespace pppp::shared
