#include "pppp/capi.h"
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

    struct ApiBeatmap {
        PpppNativeBeatmap value;

        explicit ApiBeatmap(const Case& c) {
            value.handle = 0;
            PpppErrorCode code =
                Pppp_Beatmap_CreateFromBytes(c.bytes.data(), c.bytes.size(), Pppp_Lazer, &value);
            if (code != Pppp_Success) throw std::runtime_error(c.id + ": C API beatmap creation failed");
        }

        ~ApiBeatmap() {
            if (value.handle) Pppp_Beatmap_Destroy(value.handle);
        }

    private:
        ApiBeatmap(const ApiBeatmap&);
        ApiBeatmap& operator=(const ApiBeatmap&);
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
                                      const pppp::DifficultyResult& difficulty) {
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

        pppp::DifficultyRequest difficulty_request;
        difficulty_request.beatmap = &map;
        difficulty_request.mods = &mods;
        difficulty_request.clock_rate = mods.clock_rate();
        difficulty_request.ruleset = static_cast<pppp::RulesetId::Value>(c.ruleset);

        pppp::DifficultyResult difficulty;
        const pppp::Status difficulty_status = pppp::calculate_difficulty(difficulty_request, difficulty);
        if (!difficulty_status.ok()) throw std::runtime_error(c.id + ": " + difficulty_status.message());

        pppp::ScoreInfo score = make_score(c, mods, difficulty);

        pppp::PerformanceRequest performance_request;
        performance_request.difficulty = &difficulty;
        performance_request.score = &score;
        performance_request.beatmap = &map;
        performance_request.mods = &mods;
        performance_request.clock_rate = mods.clock_rate();

        pppp::PerformanceResult performance;
        const pppp::Status performance_status = pppp::calculate_performance(performance_request, performance);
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

        pppp::DifficultyRequest request;
        request.beatmap = &map;
        request.mods = &mods;
        request.clock_rate = mods.clock_rate();
        request.ruleset = static_cast<pppp::RulesetId::Value>(c->ruleset);

        for (auto _ : state) {
            pppp::DifficultyResult difficulty;
            const pppp::Status status = pppp::calculate_difficulty(request, difficulty);
            int code = status.code();
            benchmark::DoNotOptimize(code);
            benchmark::DoNotOptimize(difficulty.star_rating());
        }
    }

    static void benchmark_performance(benchmark::State& state, const Case* c) {
        pppp::Beatmap map;
        pppp::Mods mods;
        pppp::DifficultyResult difficulty;
        try {
            load_map(*c, map);
            parse_mods(*c, mods);

            pppp::DifficultyRequest difficulty_request;
            difficulty_request.beatmap = &map;
            difficulty_request.mods = &mods;
            difficulty_request.clock_rate = mods.clock_rate();
            difficulty_request.ruleset = static_cast<pppp::RulesetId::Value>(c->ruleset);
            const pppp::Status status = pppp::calculate_difficulty(difficulty_request, difficulty);
            if (!status.ok()) throw std::runtime_error(c->id + ": " + status.message());
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
            return;
        }

        const pppp::ScoreInfo score = make_score(*c, mods, difficulty);

        pppp::PerformanceRequest request;
        request.difficulty = &difficulty;
        request.score = &score;
        request.beatmap = &map;
        request.mods = &mods;
        request.clock_rate = mods.clock_rate();

        for (auto _ : state) {
            pppp::PerformanceResult performance;
            const pppp::Status status = pppp::calculate_performance(request, performance);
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

        pppp::DifficultyRequest request;
        request.beatmap = &map;
        request.mods = &mods;
        request.clock_rate = mods.clock_rate();
        request.ruleset = static_cast<pppp::RulesetId::Value>(c->ruleset);

        for (auto _ : state) {
            pppp::DifficultySummary summary;
            const pppp::Status status = pppp::calculate_summary(request, summary);
            int code = status.code();
            benchmark::DoNotOptimize(code);
            benchmark::DoNotOptimize(summary.star_rating);
            benchmark::DoNotOptimize(summary.max_combo);
        }
    }

    static void benchmark_osu_visibility(benchmark::State& state, const Case* c) {
        try {
            ApiBeatmap map(*c);
            for (auto _ : state) {
                double stars[4];
                PpppErrorCode code =
                    Pppp_Beatmap_CalculateOsuVisibilityStarRatings(map.value.handle, 0, stars);
                benchmark::DoNotOptimize(code);
                benchmark::DoNotOptimize(stars[0]);
            }
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
        }
    }

    static void benchmark_osu_rate_visibility(benchmark::State& state, const Case* c) {
        try {
            ApiBeatmap map(*c);
            for (auto _ : state) {
                double stars[12];
                PpppErrorCode code =
                    Pppp_Beatmap_CalculateOsuRateVisibilityStarRatings(map.value.handle, 0, stars);
                benchmark::DoNotOptimize(code);
                benchmark::DoNotOptimize(stars[0]);
            }
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
        }
    }

    static void benchmark_mania_rate(benchmark::State& state, const Case* c) {
        try {
            ApiBeatmap map(*c);
            for (auto _ : state) {
                double stars[3];
                PpppErrorCode code = Pppp_Beatmap_CalculateManiaRateStarRatings(map.value.handle, 0, stars);
                benchmark::DoNotOptimize(code);
                benchmark::DoNotOptimize(stars[0]);
            }
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
        }
    }

    static void benchmark_taiko_mod_group(benchmark::State& state, const Case* c) {
        try {
            ApiBeatmap map(*c);
            for (auto _ : state) {
                double stars[9];
                PpppErrorCode code = Pppp_Beatmap_CalculateTaikoModGroupStarRatings(map.value.handle, stars);
                benchmark::DoNotOptimize(code);
                benchmark::DoNotOptimize(stars[0]);
            }
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
        }
    }

    static void benchmark_catch_mod_group(benchmark::State& state, const Case* c) {
        try {
            ApiBeatmap map(*c);
            for (auto _ : state) {
                double stars[9];
                PpppErrorCode code = Pppp_Beatmap_CalculateCatchModGroupStarRatings(map.value.handle, stars);
                benchmark::DoNotOptimize(code);
                benchmark::DoNotOptimize(stars[0]);
            }
        } catch (const std::exception& error) {
            state.SkipWithError(error.what());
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
                ->MinWarmUpTime(0.01)
                ->MinTime(0.05)
                ->Unit(benchmark::kNanosecond);
            benchmark::RegisterBenchmark(("difficulty/" + c.id).c_str(), benchmark_difficulty, &c)
                ->MinWarmUpTime(0.01)
                ->MinTime(0.05)
                ->Unit(benchmark::kNanosecond);
            benchmark::RegisterBenchmark(("performance/" + c.id).c_str(), benchmark_performance, &c)
                ->MinWarmUpTime(0.01)
                ->MinTime(0.05)
                ->Unit(benchmark::kNanosecond);
            benchmark::RegisterBenchmark(("summary/" + c.id).c_str(), benchmark_summary, &c)
                ->MinWarmUpTime(0.01)
                ->MinTime(0.05)
                ->Unit(benchmark::kNanosecond);

            if (has_operation(c, "osu_visibility")) {
                benchmark::RegisterBenchmark(("osu_visibility/" + c.id).c_str(), benchmark_osu_visibility, &c)
                    ->MinWarmUpTime(0.01)
                    ->MinTime(0.05)
                    ->Unit(benchmark::kNanosecond);
                benchmark::RegisterBenchmark(("osu_rate_visibility/" + c.id).c_str(),
                                             benchmark_osu_rate_visibility, &c)
                    ->MinWarmUpTime(0.01)
                    ->MinTime(0.05)
                    ->Unit(benchmark::kNanosecond);
            } else if (has_operation(c, "taiko_mod_group")) {
                benchmark::RegisterBenchmark(("taiko_mod_group/" + c.id).c_str(), benchmark_taiko_mod_group,
                                             &c)
                    ->MinWarmUpTime(0.01)
                    ->MinTime(0.05)
                    ->Unit(benchmark::kNanosecond);
            } else if (has_operation(c, "catch_mod_group")) {
                benchmark::RegisterBenchmark(("catch_mod_group/" + c.id).c_str(), benchmark_catch_mod_group,
                                             &c)
                    ->MinWarmUpTime(0.01)
                    ->MinTime(0.05)
                    ->Unit(benchmark::kNanosecond);
            } else if (has_operation(c, "mania_rate")) {
                benchmark::RegisterBenchmark(("mania_rate/" + c.id).c_str(), benchmark_mania_rate, &c)
                    ->MinWarmUpTime(0.01)
                    ->MinTime(0.05)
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
