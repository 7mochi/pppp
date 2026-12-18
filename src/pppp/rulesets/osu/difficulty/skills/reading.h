// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/mods.h"
#include "pppp/rulesets/osu/difficulty/evaluators/reading_evaluator.h"
#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/osu/mods/mod_hidden.h"
#include "pppp/rulesets/shared/difficulty/incremental_logistic_sum.h"
#include "pppp/rulesets/shared/difficulty/skills/harmonic_skill.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace pppp { namespace osu { namespace internal {
    class Reading : public pppp::shared::HarmonicSkill {
    protected:
        double harmonic_scale() const { return 1.0; }
        double decay_exponent() const { return 0.9; }
        size_t transformed_prefix_length() const { return 0; }

    public:
        Reading(const pppp::Mod* mods_in, size_t mod_count_in)
            : pppp::shared::HarmonicSkill(mods_in, mod_count_in),
              has_hidden_mod(false),
              has_td_mod(false),
              has_mg_mod(false),
              has_rx_mod(false),
              has_ap_mod(false),
              magnetised_strength(0.0f),
              current_strain(0.0),
              first_object_start_time() {
            has_hidden_mod = has_hidden_body_fade(mods, mod_count);
            has_td_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_TD);
            has_mg_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_MG);
            has_rx_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX);
            has_ap_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_AP);
            if (has_mg_mod) {
                magnetised_strength =
                    pppp::mod_magnetised(utils::from(mods, mod_count)
                                             .first(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_MG))
                        .strength;
            }
        }

        double object_difficulty_of(const pppp::shared::DifficultyHitObject& base_current) {
            const OsuDifficultyHitObject& current = static_cast<const OsuDifficultyHitObject&>(base_current);
            const double skill_multiplier = 2.5;
            const double reduced_difficulty_duration = 40.0 * 1000.0;

            double decay = strain_decay(current.delta_time);

            double current_object_strain =
                calculate_adjusted_difficulty(current) * (1.0 - decay) * skill_multiplier;

            current_object_strain =
                apply_reduced_difficulty(current_object_strain, current.start_time, first_object_start_time,
                                         reduced_difficulty_duration);

            current_strain *= decay;
            current_strain += current_object_strain;

            return current_strain;
        }

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        void process_visibility_pair(Reading& hidden, const OsuDifficultyHitObject& current) {
            double base_value, hidden_value;
            ReadingEvaluator::evaluate_visibility_pair(current, base_value, hidden_value);
            double decay = strain_decay(current.delta_time);
            double od = std::max(0.0, current.overall_difficulty);
            double od_factor = 0.825 + utils::pow(od, 2.2) / 1125.0;
            base_value *= od_factor;
            hidden_value *= od_factor;

            double base_object_strain = base_value * (1.0 - decay) * 2.5;
            double hidden_object_strain = hidden_value * (1.0 - decay) * 2.5;

            base_object_strain = apply_reduced_difficulty(base_object_strain, current.start_time,
                                                          first_object_start_time, 40.0 * 1000.0);
            hidden_object_strain = apply_reduced_difficulty(hidden_object_strain, current.start_time,
                                                            hidden.first_object_start_time, 40.0 * 1000.0);

            current_strain *= decay;
            current_strain += base_object_strain;
            hidden.current_strain *= decay;
            hidden.current_strain += hidden_object_strain;

            object_difficulties.push_back(current_strain);
            hidden.object_difficulties.push_back(hidden.current_strain);
        }
#endif

        double count_top_weighted_object_difficulties(double difficulty_value) {
            if (object_difficulties.empty()) return 0.0;

            if (object_weight_sum == 0) return 0.0;

            double consistent_top_note =
                difficulty_value / object_weight_sum; // What would the top difficulty be if all object
            // difficulties were identical

            if (consistent_top_note == 0) return 0;

            return weighted_object_sum.calculate(object_difficulties, consistent_top_note, 1.15, 5.0, 1.1);
        }

    private:
        bool has_hidden_mod;
        bool has_td_mod;
        bool has_mg_mod;
        bool has_rx_mod;
        bool has_ap_mod;
        float magnetised_strength;
        double current_strain;
        nonstd::optional<double> first_object_start_time;

        double strain_decay(double ms) const { return utils::pow(0.8, ms / 1000.0); }

        static double apply_reduced_difficulty(double current_object_strain, double current_start_time,
                                               nonstd::optional<double>& first_start_time,
                                               double reduced_difficulty_duration) {
            const double reduced_difficulty_base_line = 0.2;

            if (!first_start_time.has_value()) first_start_time = current_start_time;

            if (current_start_time <= first_start_time.value() + reduced_difficulty_duration) {
                double t = utils::clamp(
                    (current_start_time - first_start_time.value()) / reduced_difficulty_duration, 0.0, 1.0);
                double scale = std::log10(utils::lerp(1.0, 10.0, t));
                current_object_strain *= utils::lerp(reduced_difficulty_base_line, 1.0, scale);
            }

            return current_object_strain;
        }

        double calculate_adjusted_difficulty(const OsuDifficultyHitObject& current) {
            double difficulty = ReadingEvaluator::evaluate_difficulty_of(current, has_hidden_mod);

            if (has_td_mod) difficulty = utils::pow(difficulty, 0.89);

            if (has_mg_mod) difficulty *= 1.0 - magnetised_strength;

            if (has_rx_mod) difficulty *= 0.4;

            if (has_ap_mod) difficulty *= 0.1;

            double od = std::max(0.0, current.overall_difficulty);
            difficulty *= 0.825 + utils::pow(od, 2.2) / 1125.0;

            return difficulty;
        }
    };
}}} // namespace pppp::osu::internal
