// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#ifndef PPPP_OSU_DIFFICULTY_SKILLS_SPEED_H
#define PPPP_OSU_DIFFICULTY_SKILLS_SPEED_H

#include "pppp/common/skills/harmonic_skill.h"
#include "pppp/common/skills/weighted_strain_sum.h"
#include "pppp/osu/difficulty/preprocessing/osu_difficulty_hit_object.h"
#include <vector>

namespace pppp { namespace osu { namespace difficulty { namespace skills {
    typedef pppp::common::skills::HarmonicSkill HarmonicSkill;
    typedef pppp::common::preprocessing::DifficultyHitObject DifficultyHitObject;

    /// Represents the skill required to press keys with regards to keeping up with the speed at which objects
    /// need to be hit.
    class Speed : public HarmonicSkill {
    protected:
        double harmonic_scale() const { return 20; }
        double decay_exponent() const { return 0.9; }
        size_t transformed_prefix_length() const { return 0; }

    public:
        Speed(const pppp::mods::Mod* mods_in, size_t mod_count_in);

        double object_difficulty_of(const DifficultyHitObject& base_current);

        double relevant_object_count();
        double count_top_weighted_sliders(double difficulty_value);

    private:
        bool has_rx_mod;
        bool has_ap_mod;
        double current_strain;
        double max_strain;
        pppp::common::skills::WeightedStrainSum relevant_object_sum;
        std::vector<double> slider_strains;
        utils::IncrementalLogisticSum weighted_slider_sum;

        double strain_decay(double ms) const;
        double calculate_adjusted_difficulty(const preprocessing::OsuDifficultyHitObject& current,
                                             double decay);
    };
}}}} // namespace pppp::osu::difficulty::skills

#endif
