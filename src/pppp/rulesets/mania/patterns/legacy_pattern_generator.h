// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h" // IWYU pragma: export
#include "pppp/rulesets/mania/patterns/pattern_generator.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/precision.h"
#include "pppp/utils/random/osu.h"

#include <algorithm>
#include <cmath>

namespace pppp { namespace mania { namespace internal {
    enum HitSampleBits { HIT_NORMAL = 1 << 0, HIT_WHISTLE = 1 << 1, HIT_FINISH = 1 << 2, HIT_CLAP = 1 << 3 };

    inline bool has_flag(int flags, int flag) { return (flags & flag) != 0; }

    inline bool has_sample(unsigned hitsound, unsigned bit) { return (hitsound & bit) != 0; }

    inline ManiaHitObject make_note(int column, double start_time) {
        ManiaHitObject note;
        note.column = column;
        note.start_time = start_time;
        note.duration = 0;
        note.hold = false;
        return note;
    }

    inline ManiaHitObject make_hold(int column, double start_time, double duration) {
        ManiaHitObject hold;
        hold.column = column;
        hold.start_time = start_time;
        hold.duration = duration;
        hold.hold = true;
        return hold;
    }

    inline double conversion_difficulty_of(const pppp::Beatmap& beatmap) {
        const pppp::HitObject last_object = utils::from(beatmap.hit_objects).last_or_default();
        const pppp::HitObject first_object = utils::from(beatmap.hit_objects).first_or_default();
        const double total_break_time = utils::from(beatmap.breaks)
                                            .sum(utils::bind(&pppp::BreakPeriod::end_time, utils::_1) -
                                                 utils::bind(&pppp::BreakPeriod::start_time, utils::_1));

        // Drain time in seconds
        int drain_time =
            static_cast<int>((last_object.start_time - first_object.start_time - total_break_time) / 1000);

        if (drain_time == 0) drain_time = 10000;

        const double difficulty =
            (utils::f32(beatmap.difficulty.drain_rate +
                        utils::clamp(static_cast<double>(beatmap.difficulty.approach_rate), 4.0, 7.0)) /
                 1.5 +
             static_cast<double>(beatmap.hit_objects.size()) / drain_time * 9.0) /
            38.0 * 5.0 / 1.15;

        return std::min(difficulty, 12.0);
    }

    /// A pattern generator for legacy hit objects.
    class LegacyPatternGenerator : public PatternGenerator {
    public:
        /// The random number generator to use.
        pppp::utils::LegacyRandom& random;

        /// The column index at which to start generating random notes.
        int random_start;

        /// A difficulty factor used for various conversion methods from osu!stable.
        double conversion_difficulty;

        LegacyPatternGenerator(const pppp::control_points::ControlPointInfo& info_in,
                               const pppp::Beatmap& beatmap_in, const SourceObject& hit_object_in,
                               const Pattern& previous_pattern_in, int total_columns_in,
                               pppp::utils::LegacyRandom& random_in)
            : PatternGenerator(info_in, beatmap_in, hit_object_in, previous_pattern_in, total_columns_in),
              random(random_in),
              random_start(total_columns_in == 8 ? 1 : 0),
              conversion_difficulty(hit_object_in.precomputed_conversion_difficulty
                                        ? *hit_object_in.precomputed_conversion_difficulty
                                        : conversion_difficulty_of(beatmap_in)) {}

        static double get_conversion_difficulty(const pppp::Beatmap& beatmap) {
            return conversion_difficulty_of(beatmap);
        }

        /// Converts an x-position into a column.
        /// @param position The x-position.
        /// @param allow_special Whether to treat as 7K + 1.
        /// @returns The column.
        int get_column(float position, bool allow_special) const {
            if (allow_special && total_columns == 8) {
                const float local_x_divisor = 512.0f / 7;
                const int column = static_cast<int>(std::floor(utils::f32(position / local_x_divisor)));
                return utils::clamp(column, 0, 6) + 1;
            }

            const float local_x_divisor = 512.0f / static_cast<float>(total_columns);
            const int column = static_cast<int>(std::floor(utils::f32(position / local_x_divisor)));
            return utils::clamp(column, 0, total_columns - 1);
        }

        /// Returns a random column index in the range [lower_bound, upper_bound).
        /// @param lower_bound The minimum column index. If empty, random_start is used.
        /// @param upper_bound The maximum column index. If empty, total_columns is used.
        int get_random_column(nonstd::optional<int> lower_bound = nonstd::optional<int>(),
                              nonstd::optional<int> upper_bound = nonstd::optional<int>()) {
            const int low = lower_bound.has_value() ? lower_bound.value() : random_start;
            const int high = upper_bound.has_value() ? upper_bound.value() : total_columns;
            return random.next(low, high);
        }

        /// Generates a count of notes to be generated from probabilities.
        /// @param p2 Probability for 2 notes to be generated.
        /// @param p3 Probability for 3 notes to be generated.
        /// @param p4 Probability for 4 notes to be generated.
        /// @param p5 Probability for 5 notes to be generated.
        /// @param p6 Probability for 6 notes to be generated.
        /// @returns The amount of notes to be generated.
        int get_random_note_count(double p2, double p3, double p4, double p5, double p6) {
            const double val = random.next_double();

            if (val >= 1 - p6) return 6;
            if (val >= 1 - p5) return 5;
            if (val >= 1 - p4) return 4;
            if (val >= 1 - p3) return 3;
            return val >= 1 - p2 ? 2 : 1;
        }

        /// Finds a new column in which a hit object can be placed. This uses get_random_column to pick
        /// the next candidate column.
        /// @param initial_column The initial column to test. This may be returned if it is already a
        /// valid column.
        /// @param lower_bound The minimum column index. If empty, random_start is used.
        /// @param upper_bound The maximum column index. If empty, total_columns is used.
        /// @param gathered_step Whether to step through the columns in order rather than picking them
        /// at random.
        /// @param forbidden_column A column that is never a valid candidate, or -1 for none.
        /// @param first A pattern the validity of a column should be checked against. A column is not
        /// a valid candidate if a hit object occupies the same column in it.
        /// @param second A second such pattern, or null.
        /// @returns The column, or empty when there are no valid candidate columns.
        nonstd::optional<int>
        find_available_column(int initial_column, nonstd::optional<int> lower_bound = nonstd::optional<int>(),
                              nonstd::optional<int> upper_bound = nonstd::optional<int>(),
                              bool gathered_step = false, int forbidden_column = -1, const Pattern* first = 0,
                              const Pattern* second = 0) {
            const int low = lower_bound.has_value() ? lower_bound.value() : random_start;
            const int high = upper_bound.has_value() ? upper_bound.value() : total_columns;

            // Check for the initial column
            if (is_valid(initial_column, forbidden_column, first, second))
                return nonstd::optional<int>(initial_column);

            // At least one free column has to exist or the loop below never ends.
            bool has_valid_columns = false;

            for (int i = low; i < high; i++) {
                has_valid_columns = is_valid(i, forbidden_column, first, second);
                if (has_valid_columns) break;
            }

            if (!has_valid_columns) return nonstd::optional<int>();

            // Iterate until a valid column is found. This is a random iteration in the default case.
            int column = initial_column;
            do {
                if (gathered_step) {
                    column++;
                    if (column == total_columns) column = random_start;
                } else {
                    column = get_random_column(low, high);
                }
            } while (!is_valid(column, forbidden_column, first, second));

            return nonstd::optional<int>(column);
        }

    private:
        bool is_valid(int column, int forbidden_column, const Pattern* first, const Pattern* second) const {
            if (forbidden_column >= 0 && column == forbidden_column) return false;
            if (first != 0 && first->column_has_object(column)) return false;
            if (second != 0 && second->column_has_object(column)) return false;
            return true;
        }
    };
    namespace control_points = ::pppp::control_points;

}}} // namespace pppp::mania::internal
