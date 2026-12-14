// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/difficulty/evaluators/movement_evaluator.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_decay_skill.h"

namespace pppp { namespace fruits { namespace internal {
    class Movement : public pppp::shared::StrainDecaySkill {
    protected:
        double skill_multiplier() const { return 1; }
        double strain_decay_base() const { return 0.2; }

        double decay_weight() const { return 0.94; }

        int section_length() const { return 750; }

    public:
        Movement(const pppp::Mod* mods_in, size_t mod_count_in)
            : pppp::shared::StrainDecaySkill(mods_in, mod_count_in) {}

        double strain_value_of(const pppp::shared::DifficultyHitObject& base_current) {
            return MovementEvaluator::evaluate_difficulty_of(
                static_cast<const CatchDifficultyHitObject&>(base_current));
        }
    };
}}} // namespace pppp::fruits::internal
