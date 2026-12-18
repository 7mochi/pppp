// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/difficulty/aggregation/geometric_series.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_decay_skill.h"
#include "pppp/rulesets/taiko/difficulty/evaluators/rhythm_evaluator.h"
#include "pppp/rulesets/taiko/difficulty/evaluators/stamina_evaluator.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <vector>

namespace pppp { namespace taiko { namespace internal {
    /// Calculates the rhythm coefficient of taiko difficulty.
    class Rhythm : public pppp::shared::StrainDecaySkill {
    protected:
        double skill_multiplier() const { return 1.0; }
        double strain_decay_base() const { return 0.4; }

    public:
        Rhythm(const pppp::Mod* mods_in, size_t mod_count_in)
            : pppp::shared::StrainDecaySkill(mods_in, mod_count_in) {}

        double strain_value_of(const pppp::shared::DifficultyHitObject& base_current) {
            const TaikoDifficultyHitObject& current =
                static_cast<const TaikoDifficultyHitObject&>(base_current);
            double difficulty = RhythmEvaluator::evaluate_difficulty_of(current);

            // To prevent abuse of exceedingly long intervals between awkward rhythms, we penalise its
            // difficulty.
            // Remove base strain
            double stamina_difficulty = StaminaEvaluator::evaluate_difficulty_of(current) - 0.5;
            difficulty *= utils::logistic(stamina_difficulty, 1.0 / 15.0, 50.0);

            return difficulty;
        }

        double difficulty_value() {
            std::vector<double> peaks;
            get_current_strain_peaks(peaks);

            return pppp::shared::GeometricSeries::aggregate(peaks);
        }
    };
}}} // namespace pppp::taiko::internal
