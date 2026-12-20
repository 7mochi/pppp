// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/difficulty/aggregation/geometric_series.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_skill.h"
#include "pppp/rulesets/taiko/difficulty/evaluators/stamina_evaluator.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <vector>

namespace pppp { namespace taiko { namespace internal {
    const double SKILL_MULTIPLIER = 1.1;
    const double STRAIN_DECAY_BASE = 0.4;

    /// Calculates the stamina coefficient of taiko difficulty.
    class Stamina : public pppp::shared::StrainSkill {
    public:
        bool single_colour_stamina;
        bool is_convert;

        /// Creates a Stamina skill.
        /// @param mods_in Mods for use in skill calculations.
        /// @param single_colour Reads when Stamina is from a single coloured pattern.
        /// @param convert Determines if the currently evaluated beatmap is converted.
        Stamina(const pppp::Mod* mods_in, size_t mod_count_in, bool single_colour, bool convert)
            : pppp::shared::StrainSkill(mods_in, mod_count_in),
              single_colour_stamina(single_colour),
              is_convert(convert),
              current_strain(0.0) {}

        double strain_value_at(const pppp::shared::DifficultyHitObject& base_current) {
            const TaikoDifficultyHitObject& current =
                static_cast<const TaikoDifficultyHitObject&>(base_current);

            current_strain *= strain_decay(current.delta_time);
            double stamina_difficulty = StaminaEvaluator::evaluate_difficulty_of(current) * SKILL_MULTIPLIER;

            // Safely prevents previous strains from shifting as new notes are added.
            int index = current.colour.mono_streak
                            ? current.index - current.colour.mono_streak->first_hit_object()->index
                            : 0;
            double mono_length_bonus = is_convert ? 1.0 : 1.0 + 0.5 * utils::reverse_lerp(index, 5.0, 20.0);

            // Mono-streak bonus is only applied to colour-based stamina to reward longer sequences of
            // same-colour hits within patterns.
            if (!single_colour_stamina) stamina_difficulty *= mono_length_bonus;

            current_strain += stamina_difficulty;

            // For converted maps, difficulty often comes entirely from long mono streams with no colour
            // variation.
            // To avoid over-rewarding these maps based purely on stamina strain, we dampen the strain value
            // once the index exceeds 10.
            return single_colour_stamina ? utils::logistic(-(index - 10) / 2.0, current_strain)
                                         : current_strain;
        }
        double calculate_initial_strain(double time, const pppp::shared::DifficultyHitObject& base_current) {
            return single_colour_stamina
                       ? 0
                       : current_strain * strain_decay(time - base_current.previous(0)->start_time);
        }

        double difficulty_value() {
            std::vector<double> peaks;
            get_current_strain_peaks(peaks);

            return pppp::shared::GeometricSeries::aggregate(peaks);
        }

    private:
        double current_strain;

        double strain_decay(double ms) const { return utils::pow(STRAIN_DECAY_BASE, ms / 1000.0); }
    };
}}} // namespace pppp::taiko::internal
