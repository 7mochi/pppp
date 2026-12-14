#pragma once

#include "cases.h"
#include "pppp/pppp.h"

#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pppp_bench {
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

    static void set_hit_result_count(pppp::ScoreInfo& score, const nlohmann::json& input, const char* key,
                                     pppp::HitResult result, int default_count = 0) {
        score.statistics[result] = input.value(key, default_count);
    }

    static pppp::ScoreInfo make_score(const Case& c, const pppp::Mods& mods,
                                      const pppp::DifficultyAttributes& difficulty) {
        pppp::ScoreInfo score;
        score.mods = mods;
        score.accuracy = c.score.value("accuracy", 1.0);
        score.max_combo = c.score.value("max_combo", difficulty.max_combo());

        set_hit_result_count(score, c.score, "count_miss", pppp::HIT_RESULT_MISS);
        set_hit_result_count(score, c.score, "count_meh", pppp::HIT_RESULT_MEH);
        set_hit_result_count(score, c.score, "count_ok", pppp::HIT_RESULT_OK);
        set_hit_result_count(score, c.score, "count_good", pppp::HIT_RESULT_GOOD);
        set_hit_result_count(score, c.score, "count_great", pppp::HIT_RESULT_GREAT);
        set_hit_result_count(score, c.score, "count_perfect", pppp::HIT_RESULT_PERFECT);
        set_hit_result_count(score, c.score, "count_small_tick_miss", pppp::HIT_RESULT_SMALL_TICK_MISS);
        set_hit_result_count(score, c.score, "count_small_tick_hit", pppp::HIT_RESULT_SMALL_TICK_HIT);
        set_hit_result_count(score, c.score, "count_large_tick_miss", pppp::HIT_RESULT_LARGE_TICK_MISS);
        set_hit_result_count(score, c.score, "count_large_tick_hit", pppp::HIT_RESULT_LARGE_TICK_HIT);
        set_hit_result_count(score, c.score, "count_slider_tail_hit", pppp::HIT_RESULT_SLIDER_TAIL_HIT,
                             difficulty.osu() ? difficulty.osu()->slider_count : 0);

        return score;
    }

    static CaseValues calculate_case_values(const Case& c) {
        pppp::Beatmap map;
        const pppp::Status map_status = map.load_buffer(c.bytes.data(), c.bytes.size(), pppp::Client::LAZER);
        if (!map_status.ok()) throw std::runtime_error(c.id + ": " + map_status.message());

        pppp::Mods mods;
        const pppp::Status mods_status = mods.parse(c.mods.c_str());
        if (!mods_status.ok()) throw std::runtime_error(c.id + ": " + mods_status.message());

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

        CaseValues values;
        values.stars = difficulty.star_rating();
        values.max_combo = difficulty.max_combo();
        values.pp = performance.total();

        return values;
    }

    static void write_normalized_values(const std::string& path, const std::vector<Case>& cases) {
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
            const CaseValues values = calculate_case_values(c);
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
} // namespace pppp_bench
