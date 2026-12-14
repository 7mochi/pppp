#include "common.h"
#include "parity.h"

#include <cstddef>
#include <doctest.h>
#include <string>

namespace pppp { namespace test {
    TEST_CASE("the decoder matches upstream for every parity row") {
        const pppp::test::parity::Table rows("decode");
        REQUIRE(rows.size() > 0);

        for (int i = 0; i < rows.size(); i++) {
            const pppp::test::parity::Row row = rows[i];
            const pppp::test::parity::Row expected = row.object("decode");
            const char* map = row.text("map");
            INFO(map);

            const std::string path = std::string(PPPP_TEST_RESOURCES) + "/" + map;
            pppp::Beatmap beatmap;
            REQUIRE(beatmap.load_file(path.c_str(), pppp::Client::LAZER).ok());

            CHECK(static_cast<int>(beatmap.format_version) == expected.integer("format"));
            CHECK(static_cast<int>(beatmap.mode) == expected.integer("mode"));
            CHECK(beatmap.difficulty.approach_rate == pppp::test::difficulty_approx(expected.number("ar")));
            CHECK(beatmap.difficulty.overall_difficulty ==
                  pppp::test::difficulty_approx(expected.number("od")));
            CHECK(beatmap.difficulty.circle_size == pppp::test::difficulty_approx(expected.number("cs")));
            CHECK(beatmap.difficulty.drain_rate == pppp::test::difficulty_approx(expected.number("hp")));
            CHECK(beatmap.difficulty.slider_multiplier ==
                  pppp::test::difficulty_approx(expected.number("slider_multiplier")));
            CHECK(beatmap.difficulty.slider_tick_rate ==
                  pppp::test::difficulty_approx(expected.number("slider_tick_rate")));
            CHECK(static_cast<int>(beatmap.hit_objects.size()) == expected.integer("hit_objects"));

            int uninherited = 0;
            for (size_t point = 0; point < beatmap.timing_points.size(); point++)
                if (beatmap.timing_points[point].uninherited != 0) uninherited++;
            CHECK(uninherited == expected.integer("uninherited_points"));

            CHECK(static_cast<int>(beatmap.breaks.size()) == expected.integer("breaks"));
            CHECK(beatmap.stack_leniency == pppp::test::difficulty_approx(expected.number("stack_leniency")));
        }
    }
}} // namespace pppp::test
