// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include "pppp/rulesets/mania/difficulty/evaluators/individual_strain_evaluator.h"
#endif
#include "pppp/rulesets/mania/difficulty/evaluators/overall_strain_evaluator.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_decay_skill.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <vector>

namespace pppp { namespace mania { namespace internal {
    const double INDIVIDUAL_DECAY_BASE = 0.125;
    const double OVERALL_DECAY_BASE = 0.30;

    inline double apply_decay(double value, double delta_time, double decay_base) {
        return value * utils::pow(decay_base, delta_time / 1000);
    }

    class Strain : public pppp::shared::StrainDecaySkill {
    protected:
        double skill_multiplier() const { return 1; }
        double strain_decay_base() const { return 1; }

    public:
        Strain(const pppp::Mod* mods_in, size_t mod_count_in, int total_columns)
            : pppp::shared::StrainDecaySkill(mods_in, mod_count_in),
              individual_strains(static_cast<size_t>(total_columns > 0 ? total_columns : 0), 0.0),
              highest_individual_strain(0.0),
              overall_strain(1.0) {}

        double strain_value_of(const pppp::shared::DifficultyHitObject& base_current) {
            const ManiaDifficultyHitObject& current =
                static_cast<const ManiaDifficultyHitObject&>(base_current);
            const size_t column = static_cast<size_t>(current.column);

            individual_strains[column] =
                apply_decay(individual_strains[column], current.column_strain_time, INDIVIDUAL_DECAY_BASE);
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            double individual_difficulty;
            const double overall_difficulty =
                OverallStrainEvaluator::evaluate_difficulty_of(current, &individual_difficulty);
            individual_strains[column] += individual_difficulty;
#else
            individual_strains[column] += IndividualStrainEvaluator::evaluate_difficulty_of(current);
#endif

            // Take the hardest individualStrain for notes that happen at the same time (in a chord).
            // This is to ensure the order in which the notes are processed does not affect the resultant total
            // strain.
            highest_individual_strain = current.delta_time <= 1
                                            ? std::max(highest_individual_strain, individual_strains[column])
                                            : individual_strains[column];

            overall_strain = apply_decay(overall_strain, current.delta_time, OVERALL_DECAY_BASE);
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            overall_strain += overall_difficulty;
#else
            overall_strain += OverallStrainEvaluator::evaluate_difficulty_of(current);
#endif

            // By subtracting CurrentStrain, this skill effectively only considers the maximum strain of any one
            // hitobject within each strain section.
            return highest_individual_strain + overall_strain - current_strain;
        }

        double calculate_initial_strain(double time, const pppp::shared::DifficultyHitObject& current) {
            return apply_decay(highest_individual_strain, time - current.previous(0)->start_time,
                               INDIVIDUAL_DECAY_BASE) +
                   apply_decay(overall_strain, time - current.previous(0)->start_time, OVERALL_DECAY_BASE);
        }

    private:
        std::vector<double> individual_strains;
        double highest_individual_strain;
        double overall_strain;
    };

}}} // namespace pppp::mania::internal
