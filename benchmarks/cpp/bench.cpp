#include "pppp/pppp.h"

#include <benchmark/benchmark.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    struct Case {
        std::string id;
        std::string map_path;
        std::string mods;
        int ruleset;
        nlohmann::json score;
        std::vector<std::string> operations;
        std::vector<char> bytes;
    };

    struct Values {
        double stars;
        int max_combo;
        double pp;
    };

    static std::string root_directory() {
        const char* root = std::getenv("PPPP_BENCH_ROOT");
        return root ? root : ".";
    }

    static std::string cases_path() {
        const char* path = std::getenv("PPPP_BENCH_CASES");
        return path ? path : root_directory() + "/benchmarks/cases.json";
    }

    static std::string backend_name(pppp::EngineKind::Value value) {
        switch (value) {
            case pppp::EngineKind::SCALAR: return "scalar";
            case pppp::EngineKind::AVX2: return "avx2";
            case pppp::EngineKind::NEON: return "neon";
            case pppp::EngineKind::SSE2: return "sse2";
            case pppp::EngineKind::SSSE3: return "ssse3";
            case pppp::EngineKind::AVX: return "avx";
            case pppp::EngineKind::AVX512: return "avx512";
        }

        return "unknown";
    }

    static std::vector<char> read_file(const std::string& path) {
        std::ifstream file(path.c_str(), std::ios::binary);
        if (!file) throw std::runtime_error("cannot open " + path);

        return std::vector<char>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    static std::vector<Case> load_cases() {
        std::ifstream file(cases_path().c_str());
        if (!file) throw std::runtime_error("cannot open " + cases_path());

        nlohmann::json document;
        file >> document;

        std::vector<Case> cases;
        for (const nlohmann::json& row : document.at("cases")) {
            Case c;
            c.id = row.at("id").get<std::string>();
            c.map_path = root_directory() + "/" + row.at("map").get<std::string>();
            c.mods = row.value("mods", "NM");
            c.ruleset = row.at("ruleset").get<int>();
            c.score = row.value("score", nlohmann::json::object());
            if (row.contains("operations"))
                for (const nlohmann::json& operation : row.at("operations"))
                    c.operations.push_back(operation.get<std::string>());
            c.bytes = read_file(c.map_path);
            cases.push_back(c);
        }

        return cases;
    }

    static bool has_operation(const Case& c, const char* operation) {
        for (size_t i = 0; i < c.operations.size(); i++)
            if (c.operations[i] == operation) return true;
        return false;
    }

    static void load_map(const Case& c, pppp::Beatmap& map) {
        const pppp::Status status = map.load_buffer(c.bytes.data(), c.bytes.size(), pppp::Client::LAZER);
        if (!status.ok()) throw std::runtime_error(c.id + ": " + status.message());
    }

    static void parse_mods(const Case& c, pppp::Mods& mods) {
        const pppp::Status status = mods.parse(c.mods.c_str());
        if (!status.ok()) throw std::runtime_error(c.id + ": " + status.message());
    }

    static void set_count(pppp::ScoreInfo& score, const nlohmann::json& input, const char* key,
                          pppp::HitResult result) {
        score.statistics[result] = input.value(key, 0);
    }

    static pppp::ScoreInfo make_score(const Case& c, const pppp::Mods& mods,
                                      const pppp::DifficultyAttributes& difficulty) {
        pppp::ScoreInfo score;
        score.mods = mods;
        score.accuracy = c.score.value("accuracy", 1.0);
        score.max_combo = c.score.value("max_combo", difficulty.max_combo());

        set_count(score, c.score, "count_miss", pppp::HIT_RESULT_MISS);
        set_count(score, c.score, "count_meh", pppp::HIT_RESULT_MEH);
        set_count(score, c.score, "count_ok", pppp::HIT_RESULT_OK);
        set_count(score, c.score, "count_good", pppp::HIT_RESULT_GOOD);
        set_count(score, c.score, "count_great", pppp::HIT_RESULT_GREAT);
        set_count(score, c.score, "count_perfect", pppp::HIT_RESULT_PERFECT);
        set_count(score, c.score, "count_small_tick_miss", pppp::HIT_RESULT_SMALL_TICK_MISS);
        set_count(score, c.score, "count_small_tick_hit", pppp::HIT_RESULT_SMALL_TICK_HIT);
        set_count(score, c.score, "count_large_tick_miss", pppp::HIT_RESULT_LARGE_TICK_MISS);
        set_count(score, c.score, "count_large_tick_hit", pppp::HIT_RESULT_LARGE_TICK_HIT);
        score.statistics[pppp::HIT_RESULT_SLIDER_TAIL_HIT] =
            c.score.value("count_slider_tail_hit", difficulty.osu() ? difficulty.osu()->slider_count : 0);

        return score;
    }

    static Values evaluate(const Case& c) {
        pppp::Beatmap map;
        load_map(c, map);

        pppp::Mods mods;
        parse_mods(c, mods);

        pppp::Difficulty difficulty_calculator;
        difficulty_calculator.ruleset(static_cast<pppp::RulesetId::Value>(c.ruleset)).mods(mods);

        pppp::DifficultyAttributes difficulty;
        const pppp::Status difficulty_status = difficulty_calculator.calculate(map, difficulty);
        if (!difficulty_status.ok()) throw std::runtime_error(c.id + ": " + difficulty_status.message());

        pppp::ScoreInfo score = make_score(c, mods, difficulty);

        pppp::Performance performance_calculator(map, difficulty);
        performance_calculator.score(score);

        pppp::PerformanceAttributes performance;
        const pppp::Status performance_status = performance_calculator.calculate(performance);
        if (!performance_status.ok()) throw std::runtime_error(c.id + ": " + performance_status.message());

        Values values;
        values.stars = difficulty.star_rating();
        values.max_combo = difficulty.max_combo();
        values.pp = performance.total();
        return values;
    }

    static void write_values(const std::string& path, const std::vector<Case>& cases) {
        nlohmann::json document;
        document["schema_version"] = 1;
        document["library"] = "pppp";
        document["language"] = "cpp";
        document["version"] = PPPP_VERSION;
        document["isa"] = std::getenv("PPPP_ISA") ? std::getenv("PPPP_ISA") : "auto";
        document["parser_backend"] = backend_name(pppp::parser_backend());
        document["math_backend"] = backend_name(pppp::math_backend());

        nlohmann::json rows = nlohmann::json::array();
        for (const Case& c : cases) {
            const Values values = evaluate(c);
            nlohmann::json row;
            row["id"] = c.id;
            row["stars"] = values.stars;
            row["max_combo"] = values.max_combo;
            row["pp"] = values.pp;
            rows.push_back(row);
        }
        document["cases"] = rows;

        std::ofstream file(path.c_str());
        if (!file) throw std::runtime_error("cannot write " + path);
        file << document.dump(2) << '\n';
    }

    static void benchmark_parse(benchmark::State& state, const Case* c) {
        for (auto _ : state) {
            pppp::Beatmap map;
            const pppp::Status status =
                map.load_buffer(c->bytes.data(), c->bytes.size(), pppp::Client::LAZER);
            int code = status.code();
            benchmark::DoNotOptimize(code);
            benchmark::DoNotOptimize(map.hit_objects.size());
        }
    }

    static void benchmark_difficulty(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Mods mods;
        try {
            load_map(*c, map);
            parse_mods(*c, mods);
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        pppp::Difficulty calculator;
        calculator.ruleset(static_cast<pppp::RulesetId::Value>(c->ruleset)).mods(mods);

        for (auto _ : state) {
            pppp::DifficultyAttributes difficulty;
            const pppp::Status status = calculator.calculate(map, difficulty);
            int code = status.code();
            benchmark::DoNotOptimize(code);
            benchmark::DoNotOptimize(difficulty.star_rating());
        }
    }

    static void benchmark_performance(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Mods mods;
        pppp::DifficultyAttributes difficulty;
        try {
            load_map(*c, map);
            parse_mods(*c, mods);

            pppp::Difficulty difficulty_calculator;
            difficulty_calculator.ruleset(static_cast<pppp::RulesetId::Value>(c->ruleset)).mods(mods);
            const pppp::Status status = difficulty_calculator.calculate(map, difficulty);
            if (!status.ok()) throw std::runtime_error(c->id + ": " + status.message());
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        const pppp::ScoreInfo score = make_score(*c, mods, difficulty);

        pppp::Performance calculator(map, difficulty);
        calculator.score(score);

        for (auto _ : state) {
            pppp::PerformanceAttributes performance;
            const pppp::Status status = calculator.calculate(performance);
            int code = status.code();
            benchmark::DoNotOptimize(code);
            benchmark::DoNotOptimize(performance.total());
        }
    }

    static void benchmark_summary(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Mods mods;
        try {
            load_map(*c, map);
            parse_mods(*c, mods);
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        pppp::Difficulty calculator;
        calculator.ruleset(static_cast<pppp::RulesetId::Value>(c->ruleset)).mods(mods);

        for (auto _ : state) {
            pppp::DifficultySummary summary;
            const pppp::Status status = calculator.calculate_summary(map, summary);
            int code = status.code();
            benchmark::DoNotOptimize(code);
            benchmark::DoNotOptimize(summary.star_rating);
            benchmark::DoNotOptimize(summary.max_combo);
        }
    }

    static void benchmark_osu_visibility(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;
        try {
            load_map(*c, map);
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        for (auto _ : state) {
            double stars[4];
            const pppp::Status status = calculator.calculate_osu_visibility_star_ratings(map, 0, stars);
            benchmark::DoNotOptimize(status.code());
            benchmark::DoNotOptimize(stars[0]);
        }
    }

    static void benchmark_osu_rate_visibility(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;
        try {
            load_map(*c, map);
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        for (auto _ : state) {
            double stars[12];
            const pppp::Status status = calculator.calculate_osu_rate_visibility_star_ratings(map, 0, stars);
            benchmark::DoNotOptimize(status.code());
            benchmark::DoNotOptimize(stars[0]);
        }
    }

    static void benchmark_mania_rate(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;
        try {
            load_map(*c, map);
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        for (auto _ : state) {
            double stars[3];
            const pppp::Status status = calculator.calculate_mania_rate_star_ratings(map, 0, stars);
            benchmark::DoNotOptimize(status.code());
            benchmark::DoNotOptimize(stars[0]);
        }
    }

    static void benchmark_taiko_mod_group(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;
        try {
            load_map(*c, map);
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        for (auto _ : state) {
            double stars[9];
            const pppp::Status status = calculator.calculate_taiko_mod_group_star_ratings(map, stars);
            benchmark::DoNotOptimize(status.code());
            benchmark::DoNotOptimize(stars[0]);
        }
    }

    static void benchmark_catch_mod_group(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Difficulty calculator;
        try {
            load_map(*c, map);
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        for (auto _ : state) {
            double stars[9];
            const pppp::Status status = calculator.calculate_catch_mod_group_star_ratings(map, stars);
            benchmark::DoNotOptimize(status.code());
            benchmark::DoNotOptimize(stars[0]);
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
            write_values(values_path, cases);
            return 0;
        }

        for (const Case& c : cases) {
            benchmark::RegisterBenchmark(("parse/" + c.id).c_str(), benchmark_parse, &c)
                ->MinWarmUpTime(0.005)
                ->MinTime(0.02)
                ->Unit(benchmark::kNanosecond);
            benchmark::RegisterBenchmark(("difficulty/" + c.id).c_str(), benchmark_difficulty, &c)
                ->MinWarmUpTime(0.005)
                ->MinTime(0.02)
                ->Unit(benchmark::kNanosecond);
            benchmark::RegisterBenchmark(("performance/" + c.id).c_str(), benchmark_performance, &c)
                ->MinWarmUpTime(0.005)
                ->MinTime(0.02)
                ->Unit(benchmark::kNanosecond);
            benchmark::RegisterBenchmark(("summary/" + c.id).c_str(), benchmark_summary, &c)
                ->MinWarmUpTime(0.005)
                ->MinTime(0.02)
                ->Unit(benchmark::kNanosecond);

            if (has_operation(c, "osu_visibility")) {
                benchmark::RegisterBenchmark(("osu_visibility/" + c.id).c_str(), benchmark_osu_visibility, &c)
                    ->MinWarmUpTime(0.005)
                    ->MinTime(0.02)
                    ->Unit(benchmark::kNanosecond);
            }

            if (has_operation(c, "osu_rate_visibility")) {
                benchmark::RegisterBenchmark(("osu_rate_visibility/" + c.id).c_str(),
                                             benchmark_osu_rate_visibility, &c)
                    ->MinWarmUpTime(0.005)
                    ->MinTime(0.02)
                    ->Unit(benchmark::kNanosecond);
            }

            if (has_operation(c, "taiko_mod_group")) {
                benchmark::RegisterBenchmark(("taiko_mod_group/" + c.id).c_str(), benchmark_taiko_mod_group,
                                             &c)
                    ->MinWarmUpTime(0.005)
                    ->MinTime(0.02)
                    ->Unit(benchmark::kNanosecond);
            }

            if (has_operation(c, "catch_mod_group")) {
                benchmark::RegisterBenchmark(("catch_mod_group/" + c.id).c_str(), benchmark_catch_mod_group,
                                             &c)
                    ->MinWarmUpTime(0.005)
                    ->MinTime(0.02)
                    ->Unit(benchmark::kNanosecond);
            }

            if (has_operation(c, "mania_rate")) {
                benchmark::RegisterBenchmark(("mania_rate/" + c.id).c_str(), benchmark_mania_rate, &c)
                    ->MinWarmUpTime(0.005)
                    ->MinTime(0.02)
                    ->Unit(benchmark::kNanosecond);
            }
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
