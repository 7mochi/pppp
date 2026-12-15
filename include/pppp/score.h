// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h"
#include "pppp/hit_result.h"
#include "pppp/mods.h"

namespace pppp {
    struct ScoreInfo {
        /// The hit result counts.
        int statistics[HIT_RESULT_COUNT];
        int maximum_statistics[HIT_RESULT_COUNT];
        /// The maximum combo achieved by the score.
        int max_combo;
        /// The score's accuracy.
        double accuracy;

        /// Used to preserve the total score for legacy scores.
        /// @remarks Not populated when the score is not a legacy score.
        nonstd::optional<pppp_int64> legacy_total_score;

        /// Specify mods.
        Mods mods;

        ScoreInfo()
            : max_combo(0),
              accuracy(0.0) {
            for (int i = 0; i < HIT_RESULT_COUNT; i++) {
                statistics[i] = 0;
                maximum_statistics[i] = 0;
            }
        }
    };
} // namespace pppp
