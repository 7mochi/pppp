// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/mods.h"
#include "pppp/rulesets/shared/difficulty/incremental_logistic_sum.h"
#include "pppp/rulesets/shared/difficulty/preprocessing/difficulty_hit_object.h"

#include <vector>

namespace pppp { namespace shared {
    /// A bare minimal abstract skill for fully custom skill implementations.
    /// @remarks This class should be considered a "processing" class and not persisted.
    class Skill {
    protected:
        /// List of calculated per-object difficulties, populated by process.
        std::vector<double> object_difficulties;
        IncrementalLogisticSum weighted_object_sum;

        /// Mods for use in skill calculations.
        const pppp::Mod* mods;
        size_t mod_count;

    public:
        Skill(const pppp::Mod* mods_in, size_t mod_count_in)
            : mods(mods_in),
              mod_count(mod_count_in) {
            object_difficulties.reserve(256);
        }

        virtual ~Skill() {}
        virtual double process_internal(const DifficultyHitObject& current) = 0;

        /// Returns the calculated difficulty value representing all DifficultyHitObjects that have been
        /// processed up to this point.
        virtual double difficulty_value() = 0;

        /// Process a DifficultyHitObject.
        /// @param current The DifficultyHitObject to process.
        void process(const DifficultyHitObject& current) {
            double difficulty_value = process_internal(current);
            object_difficulties.push_back(difficulty_value);
        }

        const std::vector<double>& get_object_difficulties() const { return object_difficulties; }
    };
}} // namespace pppp::shared
