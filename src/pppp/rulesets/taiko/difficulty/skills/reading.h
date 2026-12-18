// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/difficulty/aggregation/geometric_series.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_decay_skill.h"
#include "pppp/rulesets/taiko/difficulty/evaluators/reading_evaluator.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <vector>

namespace pppp { namespace taiko { namespace internal {
    /// Calculates the reading coefficient of taiko difficulty.
    class Reading : public pppp::shared::StrainDecaySkill {
    protected:
        double skill_multiplier() const { return 1.0; }
        double strain_decay_base() const { return 0.4; }

    public:
        Reading(const pppp::Mod* mods_in, size_t mod_count_in)
            : pppp::shared::StrainDecaySkill(mods_in, mod_count_in),
              current_strain(0.0) {}

        double strain_value_of(const pppp::shared::DifficultyHitObject& base_current) {
            const TaikoDifficultyHitObject& current =
                static_cast<const TaikoDifficultyHitObject&>(base_current);

            // Drum Rolls and Swells are exempt.
            if (!current.is_hit()) return 0.0;

            int index = current.colour.mono_streak
                            ? current.index - current.colour.mono_streak->first_hit_object()->index
                            : 0;

            current_strain *= utils::logistic(index, 4.0, -1.0 / 25.0, 0.5) + 0.5;
            current_strain *= strain_decay_base();
            current_strain += ReadingEvaluator::evaluate_difficulty_of(current) * skill_multiplier();

            return current_strain;
        }

        double difficulty_value() {
            std::vector<double> peaks;
            get_current_strain_peaks(peaks);

            return pppp::shared::GeometricSeries::aggregate(peaks);
        }

    private:
        double current_strain;
    };
}}} // namespace pppp::taiko::internal
