#include "pppp/beatmap.h"

#include "common.h"
#include "maps.h"
#include "pppp/mods.h"
#include "pppp/rulesets/mania/beatmap.h"
#include "pppp/rulesets/mania/beatmap_converter.h"

#include <doctest.h>
#include <vector>

namespace pppp { namespace test {
    TEST_CASE("mania conversion uses the requested key count") {
        pppp::Beatmap source;
        pppp::test::load(source, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        pppp::Mods mods = pppp::test::parse_mods("4K");
        pppp::mania::internal::ManiaBeatmap converted;
        REQUIRE(pppp::mania::internal::build(converted, source, mods.data(), mods.size()).ok());

        CHECK(converted.target_columns == 4);
        CHECK(converted.total_columns() == 4);
        REQUIRE(!converted.objects.empty());
        for (size_t i = 0; i < converted.objects.size(); i++) {
            CHECK(converted.objects[i].column >= 0);
            CHECK(converted.objects[i].column < converted.total_columns());
        }
    }

    TEST_CASE("mania dual stages double the column count") {
        pppp::Beatmap source;
        pppp::test::load(source, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        pppp::Mods mods = pppp::test::parse_mods("4K,DS");
        pppp::mania::internal::ManiaBeatmap converted;
        REQUIRE(pppp::mania::internal::build(converted, source, mods.data(), mods.size()).ok());

        CHECK(converted.target_columns == 4);
        CHECK(converted.dual);
        CHECK(converted.total_columns() == 8);
        for (size_t i = 0; i < converted.objects.size(); i++) {
            CHECK(converted.objects[i].column >= 0);
            CHECK(converted.objects[i].column < converted.total_columns());
        }
    }

    TEST_CASE("mania map conversion keeps hold notes") {
        pppp::Beatmap source;
        pppp::test::load(source, PPPP_TEST_RESOURCES "/shared/keys_4_holds.osu");

        pppp::mania::internal::ManiaBeatmap converted;
        REQUIRE(pppp::mania::internal::build(converted, source, 0, 0).ok());

        CHECK(converted.is_for_current_ruleset);
        REQUIRE(!converted.objects.empty());
        CHECK(pppp::mania::internal::max_combo(converted) >= static_cast<int>(converted.objects.size()));

        bool has_hold = false;
        for (size_t i = 0; i < converted.objects.size(); i++)
            if (converted.objects[i].hold) has_hold = true;
        CHECK(has_hold);
    }

    TEST_CASE("mania max combo counts hold ticks") {
        pppp::mania::internal::ManiaHitObject hold;
        hold.start_time = 100.0;
        hold.duration = 250.0;
        hold.hold = true;

        pppp::mania::internal::ManiaHitObject tap;
        tap.start_time = 500.0;

        pppp::mania::internal::ManiaBeatmap beatmap;
        beatmap.objects.push_back(hold);
        beatmap.objects.push_back(tap);

        CHECK(pppp::mania::internal::max_combo_for_object(hold) == 3);
        CHECK(pppp::mania::internal::max_combo(beatmap) == 4);
    }
}} // namespace pppp::test
