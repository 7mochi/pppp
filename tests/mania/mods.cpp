#include "pppp/beatmap/control_points/control_point_info.h"
#include "pppp/rulesets/mania/beatmap.h"
#include "pppp/rulesets/mania/mods/mod_hold_off.h"
#include "pppp/rulesets/mania/mods/mod_invert.h"
#include "pppp/rulesets/mania/mods/mod_mirror.h"
#include "pppp/rulesets/mania/mods/mod_random.h"

#include <algorithm>
#include <doctest.h>
#include <ostream> // IWYU pragma: keep
#include <vector>

namespace pppp { namespace test {
    TEST_CASE("mania mirror maps columns to the opposite side") {
        pppp::mania::internal::ManiaBeatmap beatmap;
        beatmap.target_columns = 4;

        pppp::mania::internal::ManiaHitObject first;
        first.column = 0;
        pppp::mania::internal::ManiaHitObject second;
        second.column = 2;
        pppp::mania::internal::ManiaHitObject third;
        third.column = 3;
        beatmap.objects.push_back(first);
        beatmap.objects.push_back(second);
        beatmap.objects.push_back(third);

        pppp::mania::internal::apply_mirror(beatmap);

        REQUIRE(beatmap.objects.size() == 3u);
        CHECK(beatmap.objects[0].column == 3);
        CHECK(beatmap.objects[1].column == 1);
        CHECK(beatmap.objects[2].column == 0);
    }

    TEST_CASE("mania hold off replaces holds with their head notes") {
        pppp::mania::internal::ManiaBeatmap beatmap;
        beatmap.target_columns = 4;

        pppp::mania::internal::ManiaHitObject hold;
        hold.column = 1;
        hold.start_time = 200.0;
        hold.duration = 400.0;
        hold.hold = true;
        pppp::mania::internal::ManiaHitObject tap;
        tap.column = 2;
        tap.start_time = 100.0;
        beatmap.objects.push_back(hold);
        beatmap.objects.push_back(tap);

        pppp::mania::internal::apply_hold_off(beatmap);

        REQUIRE(beatmap.objects.size() == 2u);
        CHECK(beatmap.objects[0].column == 2);
        CHECK(beatmap.objects[0].start_time == 100.0);
        CHECK_FALSE(beatmap.objects[0].hold);
        CHECK(beatmap.objects[1].column == 1);
        CHECK(beatmap.objects[1].start_time == 200.0);
        CHECK(beatmap.objects[1].duration == 0.0);
        CHECK_FALSE(beatmap.objects[1].hold);
    }

    TEST_CASE("mania invert turns taps into holds between their times") {
        pppp::mania::internal::ManiaBeatmap beatmap;
        beatmap.target_columns = 4;

        pppp::mania::internal::ManiaHitObject first;
        first.column = 0;
        first.start_time = 0.0;
        pppp::mania::internal::ManiaHitObject second;
        second.column = 0;
        second.start_time = 500.0;
        pppp::mania::internal::ManiaHitObject third;
        third.column = 0;
        third.start_time = 1000.0;
        beatmap.objects.push_back(first);
        beatmap.objects.push_back(second);
        beatmap.objects.push_back(third);

        pppp::control_points::ControlPointInfo info;
        pppp::mania::internal::apply_invert(beatmap, info);

        REQUIRE(beatmap.objects.size() == 2u);
        CHECK(beatmap.objects[0].column == 0);
        CHECK(beatmap.objects[0].start_time == 0.0);
        CHECK(beatmap.objects[0].duration == 250.0);
        CHECK(beatmap.objects[0].hold);
        CHECK(beatmap.objects[1].column == 0);
        CHECK(beatmap.objects[1].start_time == 500.0);
        CHECK(beatmap.objects[1].duration == 250.0);
        CHECK(beatmap.objects[1].hold);
    }

    TEST_CASE("mania random produces a deterministic column permutation") {
        pppp::mania::internal::ManiaBeatmap first;
        first.target_columns = 4;
        pppp::mania::internal::ManiaBeatmap second;
        second.target_columns = 4;

        for (int column = 0; column < 4; column++) {
            pppp::mania::internal::ManiaHitObject object;
            object.column = column;
            first.objects.push_back(object);
            second.objects.push_back(object);
        }

        pppp::mania::internal::apply_random(first, 1234);
        pppp::mania::internal::apply_random(second, 1234);

        std::vector<int> columns;
        for (size_t i = 0; i < first.objects.size(); i++) {
            columns.push_back(first.objects[i].column);
            CHECK(first.objects[i].column == second.objects[i].column);
        }

        std::sort(columns.begin(), columns.end());
        REQUIRE(columns.size() == 4u);
        CHECK(columns[0] == 0);
        CHECK(columns[1] == 1);
        CHECK(columns[2] == 2);
        CHECK(columns[3] == 3);
    }
}} // namespace pppp::test
