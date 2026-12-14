#include "calculation.h"
#include "cases.h"

#include <benchmark/benchmark.h>
#include <iostream>

using namespace pppp_bench;

namespace {
    static void benchmark_parse(benchmark::State& state, const Case* c) {
        for (auto _ : state) {
            pppp::Beatmap map;
            const pppp::Status status =
                map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(map);
        }
    }

    static void benchmark_difficulty(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Mods mods;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        const pppp::Status mods_status = mods.parse(c->mods.c_str());
        if (!mods_status.ok()) {
            state.SkipWithError(mods_status.message());
            return;
        }

        pppp::Difficulty calculator;
        calculator.ruleset(static_cast<pppp::RulesetId::Value>(c->ruleset)).mods(mods);

        for (auto _ : state) {
            pppp::DifficultyAttributes difficulty;
            const pppp::Status status = calculator.calculate(map, difficulty);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(difficulty);
        }
    }

    static void benchmark_performance(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Mods mods;
        pppp::DifficultyAttributes difficulty;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        const pppp::Status mods_status = mods.parse(c->mods.c_str());
        if (!mods_status.ok()) {
            state.SkipWithError(mods_status.message());
            return;
        }

        pppp::Difficulty difficulty_calculator;
        difficulty_calculator.ruleset(static_cast<pppp::RulesetId::Value>(c->ruleset)).mods(mods);
        const pppp::Status difficulty_status = difficulty_calculator.calculate(map, difficulty);
        if (!difficulty_status.ok()) {
            state.SkipWithError(difficulty_status.message());
            return;
        }

        const pppp::ScoreInfo score = make_score(*c, mods, difficulty);

        pppp::Performance calculator(map, difficulty);
        calculator.score(score);

        for (auto _ : state) {
            pppp::PerformanceAttributes performance;
            const pppp::Status status = calculator.calculate(performance);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(performance);
        }
    }

    static void benchmark_summary(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Mods mods;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        const pppp::Status mods_status = mods.parse(c->mods.c_str());
        if (!mods_status.ok()) {
            state.SkipWithError(mods_status.message());
            return;
        }

        pppp::Difficulty calculator;
        calculator.ruleset(static_cast<pppp::RulesetId::Value>(c->ruleset)).mods(mods);

        for (auto _ : state) {
            pppp::DifficultySummary summary;
            const pppp::Status status = calculator.calculate_summary(map, summary);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(summary);
        }
    }

    static void benchmark_osu_visibility(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        for (auto _ : state) {
            double stars[4];
            const pppp::Status status = calculator.calculate_osu_visibility_star_ratings(map, 0, stars);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(stars);
        }
    }

    static void benchmark_osu_rate_visibility(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        for (auto _ : state) {
            double stars[12];
            const pppp::Status status = calculator.calculate_osu_rate_visibility_star_ratings(map, 0, stars);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(stars);
        }
    }

    static void benchmark_mania_rate(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        for (auto _ : state) {
            double stars[3];
            const pppp::Status status = calculator.calculate_mania_rate_star_ratings(map, 0, stars);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(stars);
        }
    }

    static void benchmark_taiko_mod_group(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        for (auto _ : state) {
            double stars[9];
            const pppp::Status status = calculator.calculate_taiko_mod_group_star_ratings(map, stars);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(stars);
        }
    }

    static void benchmark_catch_mod_group(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;

        const pppp::Status map_status =
            map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) {
            state.SkipWithError(map_status.message());
            return;
        }

        for (auto _ : state) {
            double stars[9];
            const pppp::Status status = calculator.calculate_catch_mod_group_star_ratings(map, stars);
            if (!status.ok()) {
                state.SkipWithError(status.message());
                return;
            }

            benchmark::DoNotOptimize(stars);
        }
    }
} // namespace

int main(int argc, char** argv) {
    std::string values_path;
    for (int i = 1; i < argc; i++) {
        const std::string arg = argv[i];
        if (arg == "--values" && i + 1 < argc) values_path = argv[++i];
    }

    try {
        const std::vector<Case> cases = load_cases();
        if (!values_path.empty()) {
            write_normalized_values(values_path, cases);
            return 0;
        }

        for (const Case& c : cases) {
            benchmark::RegisterBenchmark(("parse/" + c.id).c_str(), benchmark_parse, &c);
            benchmark::RegisterBenchmark(("difficulty/" + c.id).c_str(), benchmark_difficulty, &c);
            benchmark::RegisterBenchmark(("performance/" + c.id).c_str(), benchmark_performance, &c);
            benchmark::RegisterBenchmark(("summary/" + c.id).c_str(), benchmark_summary, &c);

            if (has_operation(c, "osu_visibility"))
                benchmark::RegisterBenchmark(("osu_visibility/" + c.id).c_str(), benchmark_osu_visibility,
                                             &c);
            if (has_operation(c, "osu_rate_visibility"))
                benchmark::RegisterBenchmark(("osu_rate_visibility/" + c.id).c_str(),
                                             benchmark_osu_rate_visibility, &c);
            if (has_operation(c, "taiko_mod_group"))
                benchmark::RegisterBenchmark(("taiko_mod_group/" + c.id).c_str(), benchmark_taiko_mod_group,
                                             &c);
            if (has_operation(c, "catch_mod_group"))
                benchmark::RegisterBenchmark(("catch_mod_group/" + c.id).c_str(), benchmark_catch_mod_group,
                                             &c);
            if (has_operation(c, "mania_rate"))
                benchmark::RegisterBenchmark(("mania_rate/" + c.id).c_str(), benchmark_mania_rate, &c);
        }

        benchmark::Initialize(&argc, argv);
        benchmark::RunSpecifiedBenchmarks();
        benchmark::Shutdown();
    } catch (const std::exception& error) {
        std::cerr << "benchmark failed: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
