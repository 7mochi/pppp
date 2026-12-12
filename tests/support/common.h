#pragma once

#include "pppp/difficulty.h"
#include "pppp/mods.h"
#include "pppp/performance.h"
#include "pppp/score.h"

#include <doctest.h>
#include <vector>

namespace pppp { namespace test {
    inline pppp::Mods parse_mods(const char* spec) {
        pppp::Mods out;

        INFO(spec);
        REQUIRE(out.parse(spec).ok());
        return out;
    }

    inline bool is_rate_mod(pppp::ModId id) {
        return id == pppp::MOD_DT || id == pppp::MOD_NC || id == pppp::MOD_HT || id == pppp::MOD_DC ||
               id == pppp::MOD_WU || id == pppp::MOD_WD || id == pppp::MOD_AS;
    }

    inline pppp::DifficultyResult calculate(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap,
                                            const pppp::Mods& mods, double clock_rate) {
        pppp::DifficultyRequest request;
        pppp::Mods effective;

        request.beatmap = &beatmap;
        request.clock_rate = clock_rate;
        request.ruleset = ruleset;
        if (clock_rate != mods.clock_rate()) {
            for (size_t i = 0; i < mods.size(); i++)
                if (!is_rate_mod(mods[i].id)) effective.push_back(mods[i]);

            pppp::Mod rate;
            pppp::mod_make(&rate, pppp::MOD_AS);
            pppp::mod_variable_rate(rate).initial_rate = clock_rate;
            effective.push_back(rate);
            request.mods = &effective;
        } else {
            request.mods = &mods;
        }

        pppp::DifficultyResult out;
        REQUIRE(pppp::calculate_difficulty(request, out).ok());
        return out;
    }

    inline pppp::DifficultyResult calculate(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap,
                                            const pppp::Mods& mods) {
        return calculate(ruleset, beatmap, mods, mods.clock_rate());
    }

    inline pppp::DifficultyResult calculate(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap) {
        return calculate(ruleset, beatmap, pppp::Mods());
    }

    inline std::vector<pppp::TimedDifficultyAttributes>
    calculate_timed(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap, const pppp::Mods& mods) {
        pppp::DifficultyRequest request;

        request.beatmap = &beatmap;
        request.mods = &mods;
        request.clock_rate = mods.clock_rate();
        request.ruleset = ruleset;

        std::vector<pppp::TimedDifficultyAttributes> out;
        REQUIRE(pppp::calculate_timed_difficulty(request, out).ok());
        return out;
    }

    inline std::vector<pppp::TimedDifficultyAttributes> calculate_timed(pppp::RulesetId::Value ruleset,
                                                                        const pppp::Beatmap& beatmap) {
        return calculate_timed(ruleset, beatmap, pppp::Mods());
    }

    inline pppp::Strains strains(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap,
                                 const pppp::Mods& mods) {
        pppp::DifficultyRequest request;

        request.beatmap = &beatmap;
        request.mods = &mods;
        request.clock_rate = mods.clock_rate();
        request.ruleset = ruleset;

        pppp::Strains out;
        REQUIRE(pppp::calculate_strains(request, out).ok());
        return out;
    }

    inline pppp::Strains strains(pppp::RulesetId::Value ruleset, const pppp::Beatmap& beatmap) {
        return strains(ruleset, beatmap, pppp::Mods());
    }

    inline pppp::PerformanceResult calculate(const pppp::DifficultyResult& difficulty,
                                             const pppp::Beatmap& beatmap, const pppp::ScoreInfo& score,
                                             const pppp::Mods& mods) {
        pppp::PerformanceRequest request;

        request.difficulty = &difficulty;
        request.score = &score;
        request.beatmap = &beatmap;
        request.mods = &mods;
        request.clock_rate = mods.clock_rate();

        pppp::PerformanceResult out;
        REQUIRE(pppp::calculate_performance(request, out).ok());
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
