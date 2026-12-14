// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/mods.h"
#include "pppp/rulesets/osu/difficulty/evaluators/flashlight_evaluator.h"
#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/osu/mods/mod_hidden.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_skill.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>

namespace pppp { namespace osu { namespace internal {
    /// Represents the skill required to memorise and hit every object in a map with the Flashlight mod
    /// enabled.
    class Flashlight : public pppp::shared::StrainSkill {
    public:
        int total_objects;

        Flashlight(const pppp::Mod* mods_in, size_t mod_count_in, int total_objects_in)
            : pppp::shared::StrainSkill(mods_in, mod_count_in),
              total_objects(total_objects_in),
              current_strain(0.0) {}

        static double difficulty_to_performance(double difficulty) {
            return 25 * pppp::utils::pow(difficulty, 2);
        }

        double strain_value_at(const pppp::shared::DifficultyHitObject& base_current) {
            const OsuDifficultyHitObject& current = static_cast<const OsuDifficultyHitObject&>(base_current);
            const double skill_multiplier = 0.058;

            if (!utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_FL))
                return 0;

            current_strain *= strain_decay(current.delta_time);
            current_strain += calculate_adjusted_difficulty(current) * skill_multiplier;

            return current_strain;
        }
        double calculate_initial_strain(double time, const pppp::shared::DifficultyHitObject& base_current) {
            return current_strain * strain_decay(time - base_current.previous(0)->start_time);
        }
        double difficulty_value() {
            std::vector<double> peaks;
            get_current_strain_peaks(peaks);

            double sum = utils::from(peaks).sum();

            // Account for shorter maps having a higher ratio of 0 combo/100 combo flashlight radius.
            sum *=
                0.7 + 0.1 * std::min(1.0, static_cast<double>(total_objects) / 200.0) +
                (total_objects > 200 ? 0.2 * std::min(1.0, static_cast<double>(total_objects - 200) / 200.0)
                                     : 0.0);

            return sum;
        }

    private:
        double current_strain;

        double strain_decay(double ms) const { return utils::pow(0.15, ms / 1000.0); }
        double calculate_adjusted_difficulty(const OsuDifficultyHitObject& current) {
            bool any_hidden =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_HD);
            bool has_hidden = has_hidden_body_fade(mods, mod_count);
            double difficulty = FlashlightEvaluator::evaluate_difficulty_of(current, has_hidden,
                                                                            current.circle_size, any_hidden);

            if (utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_TD))
                difficulty = utils::pow(difficulty, 0.9);

            if (utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_MG)) {
                float magnetised_strength =
                    pppp::mod_magnetised(utils::from(mods, mod_count)
                                             .first(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_MG))
                        .strength;
                difficulty *= 1.0 - magnetised_strength;
            }

            if (utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_DF)) {
                float deflate_initial_scale =
                    pppp::mod_scale(utils::from(mods, mod_count)
                                        .first(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_DF))
                        .start_scale;
                difficulty *= utils::clamp(utils::reverse_lerp(deflate_initial_scale, 11.0, 1.0), 0.1, 1.0);
            }

            if (utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX))
                difficulty *= 0.7;

            if (utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_AP))
                difficulty *= 0.4;

            double od = std::max(0.0, current.overall_difficulty);
            difficulty *= 0.985 + utils::pow(od, 2) / 4000.0;

            return difficulty;
        }
    };
}}} // namespace pppp::osu::internal
