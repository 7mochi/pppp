#pragma once

#include "pppp/difficulty.h"
#include "pppp/mods.h"
#include "pppp/performance.h"
#include "pppp/score.h"

#include <doctest.h>
#include <ostream> // IWYU pragma: keep
#include <vector>

namespace pppp { namespace test {
    inline pppp::Mods parse_mods(const char* spec) {
        pppp::Mods out;

        INFO(spec);
        REQUIRE(out.parse(spec).ok());
        return out;
    }

    inline pppp::DifficultyAttributes calculate(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap,
                                                const pppp::Mods& mods, double clock_rate) {
        pppp::Difficulty calculator;
        calculator.ruleset(ruleset).mods(mods);
        if (clock_rate != mods.clock_rate()) calculator.clock_rate(clock_rate);

        pppp::DifficultyAttributes out;
        REQUIRE(calculator.calculate(beatmap, out).ok());
        return out;
    }

    inline pppp::DifficultyAttributes calculate(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap,
                                                const pppp::Mods& mods) {
        return calculate(ruleset, beatmap, mods, mods.clock_rate());
    }

    inline pppp::DifficultyAttributes calculate(pppp::RulesetId::Value ruleset,
                                                const pppp::Beatmap& beatmap) {
        return calculate(ruleset, beatmap, pppp::Mods());
    }

    inline std::vector<pppp::TimedDifficultyAttributes>
    calculate_timed(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap, const pppp::Mods& mods) {
        pppp::Difficulty calculator;
        calculator.ruleset(ruleset).mods(mods);

        std::vector<pppp::TimedDifficultyAttributes> out;
        REQUIRE(calculator.calculate_timed(beatmap, out).ok());
        return out;
    }

    inline std::vector<pppp::TimedDifficultyAttributes> calculate_timed(pppp::RulesetId::Value ruleset,
                                                                        const pppp::Beatmap& beatmap) {
        return calculate_timed(ruleset, beatmap, pppp::Mods());
    }

    inline pppp::Strains strains(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap,
                                 const pppp::Mods& mods) {
        pppp::Difficulty calculator;
        calculator.ruleset(ruleset).mods(mods);

        pppp::Strains out;
        REQUIRE(calculator.calculate_strains(beatmap, out).ok());
        return out;
    }

    inline pppp::Strains strains(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap) {
        return strains(ruleset, beatmap, pppp::Mods());
    }

    inline pppp::PerformanceAttributes calculate(const pppp::DifficultyAttributes& difficulty,
                                                 const pppp::Beatmap& beatmap, const pppp::ScoreInfo& score,
                                                 const pppp::Mods& mods) {
        pppp::Performance calculator(beatmap, difficulty);
        if (!mods.empty()) calculator.mods(mods);
        calculator.score(score);

        pppp::PerformanceAttributes out;
        REQUIRE(calculator.calculate(out).ok());
        return out;
    }

    inline doctest::Approx difficulty_approx(double value) { return doctest::Approx(value).epsilon(1e-6); }

    inline doctest::Approx pp_approx(double value) { return doctest::Approx(value).epsilon(1e-9); }

    inline bool absent(double expected) { return expected != expected; }

    inline double distance(double a, double b) { return a > b ? a - b : b - a; }

    inline double classic_accuracy(int great, int ok, int meh, int miss) {
        const int total = great + ok + meh + miss;

        if (total <= 0) return 1.0;
        return (great * 300.0 + ok * 100.0 + meh * 50.0) / (total * 300.0);
    }
}} // namespace pppp::test
