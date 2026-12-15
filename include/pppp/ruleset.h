#pragma once

#include "pppp/status.h"

#include <vector>

namespace pppp {
    /// Which ruleset a calculation targets. The values are the beatmap's `Mode`.
    struct RulesetId {
        enum Value {
            /// osu!standard.
            OSU = 0,
            /// osu!taiko.
            TAIKO,
            /// osu!catch.
            FRUITS,
            /// osu!mania.
            MANIA
        };
    };

    class Beatmap;
    class Mods;
    struct ScoreInfo;
    struct DifficultySummary;
    class DifficultyAttributes;
    struct TimedDifficultyAttributes;
    class Strains;
    class PerformanceAttributes;

    /// The single extension point for a ruleset's difficulty/performance.
    ///
    /// A mode implements the five core operations plus its internal algorithm files;
    /// `difficulty.h`/`performance.h` do not change.
    class Ruleset {
    public:
        virtual ~Ruleset();

        virtual RulesetId::Value id() const = 0;

        virtual Status difficulty(const Beatmap& beatmap, const Mods& mods,
                                  DifficultyAttributes& out) const = 0;

        virtual Status calculate_summary(const Beatmap& beatmap, const Mods& mods,
                                         DifficultySummary& out) const = 0;

        virtual Status timed_difficulty(const Beatmap& beatmap, const Mods& mods,
                                        std::vector<TimedDifficultyAttributes>& out) const = 0;

        virtual Status strains(const Beatmap& beatmap, const Mods& mods, Strains& out) const = 0;

        virtual Status performance(const Beatmap& beatmap, const DifficultyAttributes& difficulty,
                                   const ScoreInfo& score, PerformanceAttributes& out) const = 0;

        virtual Status calculate_osu_visibility_star_ratings(const Beatmap&, unsigned, double*) const {
            return Status(StatusCode::INVALID_ARGUMENT);
        }

        virtual Status calculate_osu_rate_visibility_star_ratings(const Beatmap&, unsigned, double*) const {
            return Status(StatusCode::INVALID_ARGUMENT);
        }

        virtual Status calculate_mania_rate_star_ratings(const Beatmap&, unsigned, double*) const {
            return Status(StatusCode::INVALID_ARGUMENT);
        }

        virtual Status calculate_taiko_mod_group_star_ratings(const Beatmap&, double*) const {
            return Status(StatusCode::INVALID_ARGUMENT);
        }

        virtual Status calculate_catch_mod_group_star_ratings(const Beatmap&, double*) const {
            return Status(StatusCode::INVALID_ARGUMENT);
        }
    };

    /// The compiled ruleset for `id`. Every build provides all four.
    const Ruleset& ruleset(RulesetId::Value id);
} // namespace pppp
