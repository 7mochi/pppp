// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/difficulty/skills/strain_skill.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

namespace pppp { namespace shared {
    /// Used to processes strain values of DifficultyHitObjects, keep track of strain levels caused by the
    /// processed objects and to calculate a final difficulty value representing the difficulty of hitting all
    /// the processed objects.
    class StrainDecaySkill : public StrainSkill {
    protected:
        /// Strain values are multiplied by this number for the given skill. Used to balance the value of
        /// different skills between each other.
        virtual double skill_multiplier() const = 0;

        /// Determines how quickly strain decays for the given skill.
        /// For example a value of 0.15 indicates that strain decays to 15% of its original value in one
        /// second.
        virtual double strain_decay_base() const = 0;

        /// The current strain level.
        double current_strain;

    public:
        StrainDecaySkill(const pppp::Mod* mods_in, size_t mod_count_in)
            : StrainSkill(mods_in, mod_count_in),
              current_strain(0.0) {}

        /// Calculates the strain value of a DifficultyHitObject. This value is affected by previously
        /// processed objects.
        virtual double strain_value_of(const DifficultyHitObject& current) = 0;

        double calculate_initial_strain(double time, const DifficultyHitObject& current) {
            return current_strain * strain_decay(time - current.previous(0)->start_time);
        }
        double strain_value_at(const DifficultyHitObject& current) {
            current_strain *= strain_decay(current.delta_time);
            current_strain += strain_value_of(current) * skill_multiplier();

            return current_strain;
        }
        double strain_decay(double ms) { return utils::pow(strain_decay_base(), ms / 1000); }
    };
}} // namespace pppp::shared
