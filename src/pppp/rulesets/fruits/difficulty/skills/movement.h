// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/difficulty/evaluators/movement_evaluator.h"
#include "pppp/rulesets/shared/difficulty/aggregation/harmonic_series.h"
#include "pppp/rulesets/shared/difficulty/skills/strain_decay_skill.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace pppp { namespace fruits { namespace internal {
    class Movement : public pppp::shared::StrainDecaySkill {
    protected:
        double skill_multiplier() const { return 1.0; }
        double strain_decay_base() const { return 0.05; }

        int section_length() const { return 750; }

        double circle_size;

    public:
        Movement(const pppp::Mod* mods_in, size_t mod_count_in, double circle_size_in)
            : pppp::shared::StrainDecaySkill(mods_in, mod_count_in),
              circle_size(circle_size_in) {}

        double strain_value_of(const pppp::shared::DifficultyHitObject& base_current) {
            return MovementEvaluator::evaluate_difficulty_of(
                static_cast<const CatchDifficultyHitObject&>(base_current), circle_size);
        }

        double difficulty_value() {
            std::vector<double> peaks;
            get_current_strain_peaks(peaks);

            if (object_difficulties.empty()) return 0.0;

            // Difficulty reduction based on time: the earlier strain is, the easier it is to catch
            const double reduced_difficulty_sections =
                40.0; // a total of 40 sections (equivalently: first 30 seconds) are affected
            const double reduced_difficulty_base_line = 0.5;
            const double reduced_difficulty_power = 0.5;

            const int count =
                static_cast<int>(std::min(reduced_difficulty_sections, static_cast<double>(peaks.size())));
            for (int section_count = 0; section_count < count; section_count++) {
                double scale = utils::pow(std::min(1.0, section_count / reduced_difficulty_sections),
                                          reduced_difficulty_power);
                peaks[static_cast<size_t>(section_count)] *=
                    utils::lerp_dotnet(reduced_difficulty_base_line, 1.0, scale);
            }

            const pppp::shared::HarmonicSeries::Result result =
                pppp::shared::HarmonicSeries::aggregate(peaks, 15.0, 0.7);

            return result.difficulty;
        }
    };
}}} // namespace pppp::fruits::internal
