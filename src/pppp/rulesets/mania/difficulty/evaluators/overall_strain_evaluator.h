// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/mania/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"
#include "pppp/utils/math/precision.h"

#include <algorithm>
#include <cmath>

namespace pppp { namespace mania { namespace internal {
    const double RELEASE_THRESHOLD = 30;

    struct OverallStrainEvaluator {
        static double evaluate_difficulty_of(const ManiaDifficultyHitObject& current) {
            return evaluate_difficulty_of(current, 0);
        }

        static double evaluate_difficulty_of(const ManiaDifficultyHitObject& current,
                                             double* individual_difficulty) {
            const double start_time = current.start_time;
            const double end_time = current.end_time;
            if (start_time == end_time) {
                // A tap cannot overlap a previous note's end, but it can be inside a held note.
                double hold_factor = 1.0;
                for (size_t i = 0; i < current.previous_in_column_count; i++) {
                    const ManiaDifficultyHitObject* previous = current.previous_in_columns[i];
                    if (previous && utils::definitely_bigger(previous->end_time, end_time, 1) &&
                        utils::definitely_bigger(start_time, previous->start_time, 1)) {
                        hold_factor = 1.25;
                        break;
                    }
                }
                if (individual_difficulty) *individual_difficulty = 2.0 * hold_factor;
                return hold_factor;
            }
            bool is_overlapping = false;

            double closest_end_time =
                std::fabs(end_time - start_time); // Lowest value we can assume with the current information
            double hold_factor = 1.0; // Factor to all additional strains in case something else is held
            double hold_addition =
                0; // Addition to the current note in case it's a hold and has to be released awkwardly

            for (size_t i = 0; i < current.previous_in_column_count; i++) {
                const ManiaDifficultyHitObject* previous = current.previous_in_columns[i];
                if (!previous) continue;

                // The current note is overlapped if a previous note or end is overlapping the current note body
                if (utils::definitely_bigger(previous->end_time, start_time, 1) &&
                    utils::definitely_bigger(end_time, previous->end_time, 1) &&
                    utils::definitely_bigger(start_time, previous->start_time, 1)) {
                    is_overlapping = true;
                }

                // We give a slight bonus to everything if something is held meanwhile
                if (utils::definitely_bigger(previous->end_time, end_time, 1) &&
                    utils::definitely_bigger(start_time, previous->start_time, 1)) {
                    hold_factor = 1.25;
                }

                closest_end_time = std::min(closest_end_time, std::fabs(end_time - previous->end_time));
            }

            // The hold addition is given if there was an overlap, however it is only valid if there are no other
            // note with a similar ending. Releasing multiple notes is just as easy as releasing 1. Nerfs the hold
            // addition by half if the closest release is release_threshold away. holdAddition
            //     ^
            // 1.0 + - - - - - -+-----------
            //     |           /
            // 0.5 + - - - - -/   Sigmoid Curve
            //     |         /|
            // 0.0 +--------+-+---------------> Release Difference / ms
            //         release_threshold
            if (is_overlapping) hold_addition = utils::logistic(closest_end_time, RELEASE_THRESHOLD, 0.27);

            if (individual_difficulty) *individual_difficulty = 2.0 * hold_factor;
            return (1 + hold_addition) * hold_factor;
        }
    };
}}} // namespace pppp::mania::internal
