#pragma once

#include "pppp/status.h"

#include <vector>

namespace pppp {
    /// Which ruleset a calculation targets. The values are the beatmap's `Mode`.
    struct RulesetId {
        enum Value { OSU = 0, TAIKO, FRUITS, MANIA };
    };

    struct DifficultyRequest;
    struct DifficultySummary;
    class DifficultyResult;
    struct TimedDifficultyAttributes;
    class Strains;
    struct PerformanceRequest;
    class PerformanceResult;

    /// The single extension point for a ruleset's difficulty/performance.
    ///
    /// A mode implements the five operations plus its internal algorithm files;
    /// `difficulty.h`/`performance.h` do not change.
    class Ruleset {
    public:
        virtual ~Ruleset();

        virtual RulesetId::Value id() const = 0;

        virtual Status difficulty(const DifficultyRequest& request, DifficultyResult& out) const = 0;

        virtual Status calculate_summary(const DifficultyRequest& request, DifficultySummary& out) const = 0;

        virtual Status timed_difficulty(const DifficultyRequest& request,
                                        std::vector<TimedDifficultyAttributes>& out) const = 0;

        virtual Status strains(const DifficultyRequest& request, Strains& out) const = 0;

        virtual Status performance(const PerformanceRequest& request, PerformanceResult& out) const = 0;
    };

    /// The compiled ruleset for `id`. Every build provides all four.
    const Ruleset& ruleset(RulesetId::Value id);
} // namespace pppp
