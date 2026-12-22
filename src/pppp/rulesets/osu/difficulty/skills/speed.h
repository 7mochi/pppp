// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/mods.h"
#include "pppp/rulesets/osu/difficulty/evaluators/speed/rhythm_evaluator.h"
#include "pppp/rulesets/osu/difficulty/evaluators/speed/speed_evaluator.h"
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
              current_strain(0.0),
              max_strain(0.0) {
            has_rx_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX);
            has_ap_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_AP);
            slider_strains.reserve(64);
        }

        double object_difficulty_of(const pppp::shared::DifficultyHitObject& base_current) {
            const OsuDifficultyHitObject& current = static_cast<const OsuDifficultyHitObject&>(base_current);
            const double skill_multiplier = 1.16;

            if (has_rx_mod) return 0;

            double decay = strain_decay(current.adjusted_delta_time);

            current_strain *= decay;
            current_strain +=
                calculate_adjusted_difficulty(current, decay) * (1.0 - decay) * skill_multiplier;

            double current_rhythm = RhythmEvaluator::evaluate_difficulty_of(current);

            double total_strain = current_strain * current_rhythm;

            if (current.base_is_slider) slider_strains.push_back(total_strain);

            if (object_difficulties.empty() || max_strain != max_strain || total_strain > max_strain)
                max_strain = total_strain;

            return total_strain;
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
        double current_strain;
        double max_strain;
        pppp::shared::WeightedStrainSum relevant_object_sum;
        std::vector<double> slider_strains;
        shared::IncrementalLogisticSum weighted_slider_sum;

        double strain_decay(double ms) const { return utils::pow(0.3, ms / 1000.0); }
        double calculate_adjusted_difficulty(const OsuDifficultyHitObject& current, double decay) {
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            double difficulty = SpeedEvaluator::evaluate_difficulty_of(current, &decay);
#else
            (void)decay;
            double difficulty = SpeedEvaluator::evaluate_difficulty_of(current);
#endif

            if (has_ap_mod) difficulty *= 0.5;

            return difficulty;
        }
    };
}}} // namespace pppp::osu::internal
