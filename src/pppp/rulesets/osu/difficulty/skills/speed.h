// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/mods.h"
#include "pppp/rulesets/osu/difficulty/evaluators/speed/rhythm_evaluator.h"
#include "pppp/rulesets/osu/difficulty/evaluators/speed/speed_evaluator.h"
#include "pppp/rulesets/osu/difficulty/evaluators/speed/stamina_evaluator.h"
#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/shared/difficulty/incremental_logistic_sum.h"
#include "pppp/rulesets/shared/difficulty/skills/harmonic_skill.h"
#include "pppp/rulesets/shared/difficulty/weighted_strain_sum.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <vector>

namespace pppp { namespace osu { namespace internal {
    /// Represents the skill required to press keys with regards to keeping up with the speed at which objects
    /// need to be hit.
    class Speed : public pppp::shared::HarmonicSkill {
    protected:
        double harmonic_scale() const { return 20; }
        double decay_exponent() const { return 0.9; }
        size_t transformed_prefix_length() const { return 0; }

    public:
        Speed(const pppp::Mod* mods_in, size_t mod_count_in)
            : pppp::shared::HarmonicSkill(mods_in, mod_count_in),
              has_rx_mod(false),
              has_ap_mod(false),
              current_burst_strain(0.0),
              current_stamina_strain(0.0),
              current_rhythm(0.0),
              max_strain(0.0) {
            has_rx_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX);
            has_ap_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_AP);
        }

        double object_difficulty_of(const pppp::shared::DifficultyHitObject& base_current) {
            const OsuDifficultyHitObject& current = static_cast<const OsuDifficultyHitObject&>(base_current);
            const double total_multiplier = 1.0;
            const double burst_multiplier = 0.985;
            const double stamina_multiplier = 0.043;

            if (has_rx_mod) return 0;

            double burst_difficulty = adjust_difficulty(SpeedEvaluator::evaluate_difficulty_of(current));
            double stamina_difficulty = adjust_difficulty(StaminaEvaluator::evaluate_difficulty_of(current));
            double rhythm_difficulty = RhythmEvaluator::evaluate_difficulty_of(current);

            current_rhythm = rhythm_difficulty;

            current_burst_strain *= strain_decay_burst(current.adjusted_delta_time);
            current_burst_strain += burst_difficulty * burst_multiplier;

            current_stamina_strain *= strain_decay_stamina(current.adjusted_delta_time);
            current_stamina_strain += stamina_difficulty * stamina_multiplier;

            double total_value =
                (current_burst_strain * current_rhythm + current_stamina_strain) * total_multiplier;

            if (current.base_is_slider) slider_strains.push_back(total_value);

            if (object_difficulties.empty() || max_strain != max_strain || total_value > max_strain)
                max_strain = total_value;

            return total_value;
        }

        double relevant_object_count() {
            if (object_difficulties.empty()) return 0;

            if (max_strain == 0) return 0;

            return relevant_object_sum.calculate(object_difficulties, max_strain);
        }
        double count_top_weighted_sliders(double difficulty_value) {
            if (slider_strains.empty()) return 0;

            if (object_weight_sum == 0) return 0.0;

            double consistent_top_object =
                difficulty_value /
                object_weight_sum; // What would the top note be if all note values were identical

            if (consistent_top_object == 0) return 0;

            // Use a weighted sum of all notes. Constants are arbitrary and give nice values
            return weighted_slider_sum.calculate(slider_strains, consistent_top_object, 0.88, 10.0, 1.1);
        }

    private:
        bool has_rx_mod;
        bool has_ap_mod;
        double current_burst_strain;
        double current_stamina_strain;
        double current_rhythm;
        double max_strain;
        pppp::shared::WeightedStrainSum relevant_object_sum;
        std::vector<double> slider_strains;
        shared::IncrementalLogisticSum weighted_slider_sum;

        double strain_decay_burst(double ms) const { return utils::pow(0.3, ms / 1000.0); }

        double strain_decay_stamina(double ms) const {
            return utils::pow(0.1, utils::pow(ms / 1000.0, 2.5) * 2.75);
        }

        double adjust_difficulty(double difficulty) const {
            if (has_ap_mod) difficulty *= 0.5;
            return difficulty;
        }
    };
}}} // namespace pppp::osu::internal
