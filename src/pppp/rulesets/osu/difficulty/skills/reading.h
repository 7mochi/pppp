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
              reduced_note_count(0.0),
              reduced_duration() {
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
            const double reduced_difficulty_duration = 60.0 * 1000.0;

            double decay = strain_decay(current.delta_time);

            current_strain *= decay;
            current_strain += calculate_adjusted_difficulty(current) * (1.0 - decay) * skill_multiplier;

            // This operates under the assumption that the object difficulty is calculated once per object and
            // in order. Under that assumption, the current object's start time refers to the start time of
            // the first object while the reduced duration is yet to be set.
            if (!reduced_duration.has_value())
                reduced_duration = current.start_time + reduced_difficulty_duration;

            // This relies on the same assumption, as calling in order means that we can safely increase the
            // note count until we reach the first object after the reduced duration.
            if (current.start_time <= reduced_duration.value()) reduced_note_count++;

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
            current_strain *= decay;
            current_strain += base_value * (1.0 - decay) * 2.5;
            hidden.current_strain *= decay;
            hidden.current_strain += hidden_value * (1.0 - decay) * 2.5;
            if (!reduced_duration.has_value()) reduced_duration = current.start_time + 60.0 * 1000.0;
            if (!hidden.reduced_duration.has_value())
                hidden.reduced_duration = current.start_time + 60.0 * 1000.0;
            if (current.start_time <= reduced_duration.value()) reduced_note_count++;
            if (current.start_time <= hidden.reduced_duration.value()) hidden.reduced_note_count++;
            object_difficulties.push_back(current_strain);
            hidden.object_difficulties.push_back(hidden.current_strain);
        }
#endif

        std::vector<double> get_transformed_difficulties(const std::vector<double>& difficulties) const {
            std::vector<double> result = utils::from(difficulties).where(utils::_1 > 0).to_list();

            const double reduced_difficulty_base_line =
                0.0; // Assume the first seconds are completely memorised

            int count = static_cast<int>(std::min(result.size(), static_cast<size_t>(reduced_note_count)));
            for (int i = 0; i < count; i++) {
                double t = utils::clamp(static_cast<double>(i) / reduced_note_count,
                                        reduced_difficulty_base_line, 1.0);
                double scale = std::log10(1.0 + 9.0 * t);
                result[i] *= scale;
            }

            return result;
        }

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
        size_t transformed_prefix_length() const { return static_cast<size_t>(reduced_note_count); }

        bool has_hidden_mod;
        bool has_td_mod;
        bool has_mg_mod;
        bool has_rx_mod;
        bool has_ap_mod;
        float magnetised_strength;
        double current_strain;
        double reduced_note_count;
        nonstd::optional<double> reduced_duration;

        double strain_decay(double ms) const { return utils::pow(0.8, ms / 1000.0); }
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
