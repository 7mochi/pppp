// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/mania/patterns/legacy_pattern_generator.h"

#include <vector>

namespace pppp { namespace mania { namespace internal {
    /// Converter for legacy "Spinner" hit objects.
    class SpinnerPatternGenerator : public LegacyPatternGenerator {
    public:
        SpinnerPatternGenerator(const pppp::control_points::ControlPointInfo& info_in,
                                const pppp::Beatmap& beatmap_in, const SourceObject& hit_object_in,
                                const Pattern& previous_pattern_in, int total_columns_in,
                                pppp::utils::LegacyRandom& random_in)
            : LegacyPatternGenerator(info_in, beatmap_in, hit_object_in, previous_pattern_in,
                                     total_columns_in, random_in) {}

        void generate(std::vector<Pattern>& out) {
            const int end_time = static_cast<int>(hit_object.end_time());
            const int convert_type = previous_pattern.column_with_objects == total_columns
                                         ? PATTERN_NONE
                                         : PATTERN_FORCE_NOT_STACK;

            const bool generate_hold = end_time - hit_object.start_time >= 100;

            out.push_back(Pattern());
            Pattern& pattern = out.back();
            int column;

            if (total_columns == 8 && has_sample(hit_object.hitsound, HIT_FINISH) &&
                end_time - hit_object.start_time < 1000) {
                column = 0;
            } else {
                const nonstd::optional<int> lower_bound =
                    total_columns == 8 ? nonstd::optional<int>() : nonstd::optional<int>(0);
                const int initial = get_random_column(lower_bound);
                const nonstd::optional<int> found =
                    has_flag(convert_type, PATTERN_FORCE_NOT_STACK)
                        ? find_available_column(initial, lower_bound, nonstd::optional<int>(), false, -1,
                                                &previous_pattern, 0)
                        : find_available_column(initial, lower_bound, nonstd::optional<int>(), false, -1, 0,
                                                0);
                column = found.has_value() ? found.value() : 0;
            }

            add_to_pattern(pattern, column, generate_hold);
        }

    private:
        /// Constructs and adds a note to a pattern.
        /// @param pattern The pattern to add to.
        /// @param column The column to add the note to.
        /// @param hold_note Whether to add a hold note.
        void add_to_pattern(Pattern& pattern, int column, bool hold_note) const {
            const int end_time = static_cast<int>(hit_object.end_time());

            if (hold_note) {
                pattern.add(make_hold(column, hit_object.start_time, end_time - hit_object.start_time));
            } else {
                pattern.add(make_note(column, hit_object.start_time));
            }
        }
    };

}}} // namespace pppp::mania::internal
