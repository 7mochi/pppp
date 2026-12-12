// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "common.h"
#include "maps.h"
#include "pppp/difficulty.h"

#include <cstddef>
#include <doctest.h>
#include <vector>

namespace pppp { namespace test {
    TEST_CASE("an empty beatmap has default attributes") {
        const pppp::Beatmap empty;
        const pppp::DifficultyResult attributes = pppp::test::calculate(pppp::RulesetId::OSU, empty);

        REQUIRE_UNARY(attributes.osu() != 0);
        CHECK(attributes.star_rating() == 0.0);
        CHECK(attributes.osu()->slider_factor == 0.0);
    }

    TEST_CASE("every ruleset rejects a null beatmap") {
        const pppp::RulesetId::Value rulesets[] = {pppp::RulesetId::OSU, pppp::RulesetId::TAIKO,
                                                   pppp::RulesetId::FRUITS, pppp::RulesetId::MANIA};

        for (size_t i = 0; i < sizeof(rulesets) / sizeof(rulesets[0]); i++) {
            pppp::DifficultyRequest request;
            request.ruleset = rulesets[i];
            pppp::DifficultyResult result;
            CHECK(pppp::calculate_difficulty(request, result).code() == pppp::StatusCode::INVALID_ARGUMENT);
        }
    }

    TEST_CASE("the facade reports a calculation that could not run") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        pppp::DifficultyRequest request;
        request.beatmap = &beatmap;
        request.ruleset = static_cast<pppp::RulesetId::Value>(4);

        pppp::DifficultyResult attributes;
        std::vector<pppp::TimedDifficultyAttributes> timed;
        pppp::Strains strains;
        CHECK(pppp::calculate_difficulty(request, attributes).code() == pppp::StatusCode::INVALID_ARGUMENT);
        CHECK(pppp::calculate_timed_difficulty(request, timed).code() == pppp::StatusCode::INVALID_ARGUMENT);
        CHECK(pppp::calculate_strains(request, strains).code() == pppp::StatusCode::INVALID_ARGUMENT);
    }

    struct TimedRow {
        const char* map;
        const char* mods;
        int ruleset;
        size_t count;
        double middle_time;
        double middle_stars;
        int middle_combo;
        double last_time;
        double last_stars;
        int last_combo;
    };

    TEST_CASE("the timed attributes match upstream's CalculateTimed") {
        static const pppp::test::TimedRow rows[] = {
            {PPPP_TEST_RESOURCES "/osu/diffcalc-test.osu", "NM", 0, 124, 18000, 5.727266936277771, 63, 103000,
             6.524323005451468, 239},
            {PPPP_TEST_RESOURCES "/shared/2785319.osu", "HD,DT", 0, 601, 61309.235290751734,
             8.272126401328721, 433, 115486.23529075173, 8.898179651893287, 909},
            {PPPP_TEST_RESOURCES "/taiko/diffcalc-test.osu", "DT", 1, 238, 21624, 4.397186455763557, 118,
             53000, 4.455142137225538, 200},
            {PPPP_TEST_RESOURCES "/fruits/diffcalc-test.osu", "DT", 2, 93, 14500, 4.27412411307246, 47, 45250,
             5.152717389780087, 127},
            {PPPP_TEST_RESOURCES "/shared/mania-diffcalc-test.osu", "NM", 3, 137, 16250, 1.8228476946125378,
             69, 30500, 2.3493769750220914, 242},
            {PPPP_TEST_RESOURCES "/shared/2785319.osu", "4K", 3, 838, 61662, 2.5718820820666117, 530, 115486,
             2.653795415351293, 1072},
        };

        for (size_t r = 0; r < sizeof(rows) / sizeof(rows[0]); r++) {
            const pppp::test::TimedRow& row = rows[r];
            INFO(row.map);
            INFO(row.mods);
            pppp::Beatmap beatmap;
            pppp::test::load(beatmap, row.map);

            const std::vector<pppp::TimedDifficultyAttributes> timed = pppp::test::calculate_timed(
                static_cast<pppp::RulesetId::Value>(row.ruleset), beatmap, pppp::test::parse_mods(row.mods));

            REQUIRE(timed.size() == row.count);
            const pppp::TimedDifficultyAttributes& middle = timed[row.count / 2];
            const pppp::TimedDifficultyAttributes& last = timed[row.count - 1];
            CHECK(middle.time == row.middle_time);
            CHECK(middle.attributes.star_rating() == pppp::test::difficulty_approx(row.middle_stars));
            CHECK(middle.attributes.max_combo() == row.middle_combo);
            CHECK(last.time == row.last_time);
            CHECK(last.attributes.star_rating() == pppp::test::difficulty_approx(row.last_stars));
            CHECK(last.attributes.max_combo() == row.last_combo);
            CHECK(last.attributes.ruleset() == static_cast<pppp::RulesetId::Value>(row.ruleset));
        }
    }

    TEST_CASE("the first timed taiko entries keep upstream's NaN") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/taiko/diffcalc-test.osu");

        const std::vector<pppp::TimedDifficultyAttributes> timed =
            pppp::test::calculate_timed(pppp::RulesetId::TAIKO, beatmap, pppp::test::parse_mods("DT"));

        REQUIRE(!timed.empty());
        REQUIRE(timed[0].attributes.taiko());
        CHECK(timed[0].time == 0.0);
        CHECK(timed[0].attributes.star_rating() == 0.0);
        CHECK(timed[0].attributes.max_combo() == 1);
        const double mechanical = timed[0].attributes.taiko()->mechanical_difficulty;
        CHECK(mechanical != mechanical);
    }

    TEST_CASE("a beatmap without hit objects has no timed attributes") {
        const pppp::Beatmap empty;
        CHECK(pppp::test::calculate_timed(pppp::RulesetId::OSU, empty).empty());
    }

    TEST_CASE("the osu! strain graph matches upstream_ref --strain-graph") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/osu/diffcalc-test.osu");

        const pppp::Strains strains =
            pppp::test::strains(pppp::RulesetId::OSU, beatmap, pppp::test::parse_mods("HD,FL"));
        REQUIRE(strains.osu());
        const pppp::osu::Strains& osu = *strains.osu();
        CHECK(strains.start_time() == 800.0);
        CHECK(strains.section_length() == 400.0);
        REQUIRE(osu.aim.size() == 254);
        REQUIRE(osu.aim_no_sliders.size() == 254);
        REQUIRE(osu.speed.size() == 254);
        REQUIRE(osu.reading.size() == 254);
        REQUIRE(osu.flashlight.size() == 254);
        CHECK(osu.aim[46] == pppp::test::difficulty_approx(522.4551066294925));
        CHECK(osu.aim_no_sliders[46] == pppp::test::difficulty_approx(522.4551066294925));
        CHECK(osu.speed[19] == pppp::test::difficulty_approx(62.17504943719141));
        CHECK(osu.reading[46] == pppp::test::difficulty_approx(268.69741068992795));
        CHECK(osu.reading[253] == pppp::test::difficulty_approx(12.417220542954208));
        CHECK(osu.flashlight[18] == pppp::test::difficulty_approx(41.02690817661656));

        pppp::Beatmap rated;
        pppp::test::load(rated, PPPP_TEST_RESOURCES "/shared/2785319.osu");
        const pppp::Strains dt =
            pppp::test::strains(pppp::RulesetId::OSU, rated, pppp::test::parse_mods("DT"));
        REQUIRE(dt.osu());
        CHECK(dt.start_time() == 2400.0);
        CHECK(dt.section_length() == 600.0);
        REQUIRE(dt.osu()->aim.size() == 189);
        CHECK(dt.osu()->aim[161] == pppp::test::difficulty_approx(549.3785675344396));
        CHECK(dt.osu()->aim[188] == pppp::test::difficulty_approx(360.47840960759805));
        CHECK(dt.osu()->speed[130] == pppp::test::difficulty_approx(264.03121219093333));
        CHECK(dt.osu()->flashlight.empty());
    }

    TEST_CASE("the osu!taiko strain graph matches upstream_ref --strain-graph") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/taiko/diffcalc-test.osu");

        const pppp::Strains strains =
            pppp::test::strains(pppp::RulesetId::TAIKO, beatmap, pppp::test::parse_mods("DT"));
        REQUIRE(strains.taiko());
        const pppp::taiko::Strains& taiko = *strains.taiko();
        CHECK(strains.start_time() == 0.0);
        CHECK(strains.section_length() == 600.0);
        REQUIRE(taiko.colour.size() == 89);
        REQUIRE(taiko.reading.size() == 89);
        REQUIRE(taiko.rhythm.size() == 89);
        REQUIRE(taiko.stamina.size() == 89);
        REQUIRE(taiko.single_colour_stamina.size() == 89);
        CHECK(taiko.colour[29] == pppp::test::difficulty_approx(2.604853902561832));
        CHECK(taiko.reading[32] == pppp::test::difficulty_approx(0.0001525556772378032));
        CHECK(taiko.rhythm[40] == pppp::test::difficulty_approx(0.13536813853766497));
        CHECK(taiko.stamina[32] == pppp::test::difficulty_approx(8.807433788330115));
        CHECK(taiko.single_colour_stamina[6] == pppp::test::difficulty_approx(4.473586847131765));
        CHECK(taiko.stamina[88] == pppp::test::difficulty_approx(1.324675633775491));
    }

    TEST_CASE("the osu!catch strain graph matches upstream_ref --strain-graph") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/fruits/diffcalc-test.osu");

        const pppp::Strains strains =
            pppp::test::strains(pppp::RulesetId::FRUITS, beatmap, pppp::test::parse_mods("DT"));
        REQUIRE(strains.fruits());
        CHECK(strains.start_time() == 0.0);
        CHECK(strains.section_length() == 1125.0);
        REQUIRE(strains.fruits()->movement.size() == 41);
        CHECK(strains.fruits()->movement[11] == pppp::test::difficulty_approx(0.35301054964344125));
        CHECK(strains.fruits()->movement[40] == pppp::test::difficulty_approx(0.028384444121763497));
    }

    TEST_CASE("the osu!mania strain graph matches upstream_ref --strain-graph") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/mania-diffcalc-test.osu");

        const pppp::Strains strains = pppp::test::strains(pppp::RulesetId::MANIA, beatmap);
        REQUIRE(strains.mania());
        CHECK(strains.start_time() == 400.0);
        CHECK(strains.section_length() == 400.0);
        REQUIRE(strains.mania()->strain.size() == 76);
        CHECK(strains.mania()->strain[70] == pppp::test::difficulty_approx(16.8859847732691));
        CHECK(strains.mania()->strain[75] == pppp::test::difficulty_approx(16.363963256682354));

        pppp::Beatmap convert;
        pppp::test::load(convert, PPPP_TEST_RESOURCES "/shared/2785319.osu");
        const pppp::Strains keys =
            pppp::test::strains(pppp::RulesetId::MANIA, convert, pppp::test::parse_mods("4K"));
        REQUIRE(keys.mania());
        CHECK(keys.start_time() == 2800.0);
        REQUIRE(keys.mania()->strain.size() == 282);
        CHECK(keys.mania()->strain[195] == pppp::test::difficulty_approx(15.725755965531633));
    }

    TEST_CASE("a beatmap without hit objects has upstream's strain graph") {
        const pppp::Beatmap empty;

        const pppp::Strains osu = pppp::test::strains(pppp::RulesetId::OSU, empty);
        REQUIRE(osu.osu());
        CHECK(osu.section_length() == 400.0);
        CHECK(osu.osu()->aim.empty());

        const pppp::Strains taiko = pppp::test::strains(pppp::RulesetId::TAIKO, empty);
        REQUIRE(taiko.taiko());
        REQUIRE(taiko.taiko()->colour.size() == 1);
        CHECK(taiko.taiko()->colour[0] == 0.0);
    }
}} // namespace pppp::test
