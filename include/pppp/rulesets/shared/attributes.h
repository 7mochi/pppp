// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

namespace pppp {
    /// A strain peak produced by a skill.
    struct StrainPeak {
        /// The strain value of this peak.
        double value;
        /// The length of the strain section in ms.
        double section_length;

        StrainPeak()
            : value(0.0),
              section_length(0.0) {}

        // Reverse sort, highest is first.
        int compare_to(const StrainPeak& other) const {
            if (other.value < value) return -1;
            if (other.value > value) return 1;
            if (other.value == value) return 0;
            if (other.value != other.value) return value != value ? 0 : -1;
            return 1;
        }
    };

    namespace shared {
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
    } // namespace shared
} // namespace pppp
