#pragma once

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace pppp_bench {
    struct Case {
        std::string id;
        std::string mods;
        int ruleset;
        nlohmann::json score;
        std::vector<std::string> operations;
        std::vector<char> bytes;
    };

    struct CaseValues {
        double stars;
        int max_combo;
        double pp;
    };

    static std::vector<Case> load_cases() {
        const char* root = std::getenv("PPPP_BENCH_ROOT");
        const std::string root_directory = root ? root : ".";

        const char* path = std::getenv("PPPP_BENCH_CASES");
        const std::string cases_path = path ? path : root_directory + "/benchmarks/cases.json";

        std::ifstream file(cases_path.c_str());
        if (!file) throw std::runtime_error("cannot open " + cases_path);

        nlohmann::json document;
        file >> document;
        std::vector<Case> cases;
        for (const nlohmann::json& row : document.at("cases")) {
            const std::string map_path = root_directory + "/" + row.at("map").get<std::string>();

            Case c;
            c.id = row.at("id").get<std::string>();
            c.mods = row.value("mods", "NM");
            c.ruleset = row.at("ruleset").get<int>();
            c.score = row.value("score", nlohmann::json::object());

            std::ifstream map_file(map_path.c_str(), std::ios::binary);
            if (!map_file) throw std::runtime_error("cannot open " + map_path);
            c.bytes = std::vector<char>((std::istreambuf_iterator<char>(map_file)),
                                        std::istreambuf_iterator<char>());

            if (row.contains("operations"))
                for (const nlohmann::json& operation : row.at("operations"))
                    c.operations.push_back(operation.get<std::string>());

            cases.push_back(c);
        }

        return cases;
    }

    static bool has_operation(const Case& c, const char* operation) {
        for (size_t i = 0; i < c.operations.size(); i++)
            if (c.operations[i] == operation) return true;

        return false;
    }
} // namespace pppp_bench
