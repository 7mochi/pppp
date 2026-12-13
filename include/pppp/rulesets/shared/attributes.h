// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

namespace pppp { namespace shared {
    /// The fields every per-mode difficulty-attributes struct shares. Internal:
    /// public consumers read them through `DifficultyAttributes`.
    struct DifficultyAttributesBase {
        /// The combined star rating of all skills.
        double star_rating;

        /// The maximum achievable combo.
        int max_combo;

        /// Creates new DifficultyAttributesBase.
        DifficultyAttributesBase()
            : star_rating(0.0),
              max_combo(0) {}
    };

    /// The fields every per-mode performance-attributes struct shares.
    /// Internal: public consumers read them through `PerformanceAttributes`.
    struct PerformanceAttributesBase {
        /// Calculated score performance points.
        double total;

        PerformanceAttributesBase()
            : total(0.0) {}
    };
}} // namespace pppp::shared
