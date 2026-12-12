// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/mania/patterns/legacy_pattern_generator.h"

#include <vector>

namespace pppp { namespace mania { namespace internal {
    /// A simple generator which, for any object, if the hitobject has an end time
    /// it becomes a HoldNote or otherwise a Note
    class PassThroughPatternGenerator : public LegacyPatternGenerator {
    public:
        PassThroughPatternGenerator(const pppp::control_points::ControlPointInfo& info_in,
                                    const pppp::Beatmap& beatmap_in, const SourceObject& hit_object_in,
                                    const Pattern& previous_pattern_in, int total_columns_in,
                                    pppp::utils::LegacyRandom& random_in)
            : LegacyPatternGenerator(info_in, beatmap_in, hit_object_in, previous_pattern_in,
                                     total_columns_in, random_in) {}

        void generate(std::vector<Pattern>& out) {
            const int column = get_column(static_cast<float>(hit_object.position.x), false);

            out.push_back(Pattern());
            Pattern& pattern = out.back();
            if (hit_object.has_duration)
                pattern.add(make_hold(column, hit_object.start_time, hit_object.duration));
            else pattern.add(make_note(column, hit_object.start_time));
        }
    };
}}} // namespace pppp::mania::internal
