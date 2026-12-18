// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/difficulty/aggregation/geometric_series.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_decay_skill.h"
#include "pppp/rulesets/taiko/difficulty/evaluators/colour_evaluator.h"

#include <vector>

namespace pppp { namespace taiko { namespace internal {
    /// Calculates the colour coefficient of taiko difficulty.
    class Colour : public pppp::shared::StrainDecaySkill {
    protected:
        double skill_multiplier() const { return 0.12; }
        double strain_decay_base() const { return 0.8; }

    public:
        // This is set to decay slower than other skills, due to the fact that only the first note of each
        // encoding class having any difficulty values, and we want to allow colour difficulty to be able to
        // build up even on slower maps.
        Colour(const pppp::Mod* mods_in, size_t mod_count_in)
            : pppp::shared::StrainDecaySkill(mods_in, mod_count_in) {}

        double strain_value_of(const pppp::shared::DifficultyHitObject& base_current) {
            return ColourEvaluator::evaluate_difficulty_of(
                static_cast<const TaikoDifficultyHitObject&>(base_current));
        }

        double difficulty_value() {
            std::vector<double> peaks;
            get_current_strain_peaks(peaks);

            return pppp::shared::GeometricSeries::aggregate(peaks);
        }
    };

}}} // namespace pppp::taiko::internal
