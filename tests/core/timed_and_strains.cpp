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
        const pppp::DifficultyAttributes attributes = pppp::test::calculate(pppp::RulesetId::OSU, empty);

        REQUIRE_UNARY(attributes.osu() != 0);
        CHECK(attributes.star_rating() == 0.0);
        CHECK(attributes.osu()->slider_factor == 0.0);
    }

    TEST_CASE("the facade reports a calculation that could not run") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        pppp::Difficulty calculator;
        calculator.ruleset(static_cast<pppp::RulesetId::Value>(4));

        pppp::DifficultyAttributes attributes;
        std::vector<pppp::TimedDifficultyAttributes> timed;
        pppp::Strains strains;
        CHECK(calculator.calculate(beatmap, attributes).code() == pppp::StatusCode::INVALID_ARGUMENT);
        CHECK(calculator.calculate_timed(beatmap, timed).code() == pppp::StatusCode::INVALID_ARGUMENT);
        CHECK(calculator.calculate_strains(beatmap, strains).code() == pppp::StatusCode::INVALID_ARGUMENT);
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
            {PPPP_TEST_RESOURCES "/osu/diffcalc-test.osu", "NM", 0, 124, 18000, 5.776183164996486, 63, 103000,
             6.599955495251316, 239},
            {PPPP_TEST_RESOURCES "/shared/2785319.osu", "HD,DT", 0, 601, 61309.235290751734,
             8.239255825060747, 433, 115486.23529075173, 8.946095010545896, 909},
            {PPPP_TEST_RESOURCES "/taiko/diffcalc-test.osu", "DT", 1, 238, 21624, 4.403686852094672, 118,
             53000, 4.462215604030145, 200},
            {PPPP_TEST_RESOURCES "/fruits/diffcalc-test.osu", "DT", 2, 93, 14500, 3.752716630072178, 47,
             45250, 4.321788135879728, 127},
            {PPPP_TEST_RESOURCES "/shared/mania-diffcalc-test.osu", "NM", 3, 137, 16250, 1.7720522511313885,
             69, 30500, 2.2828159411139572, 242},
            {PPPP_TEST_RESOURCES "/shared/2785319.osu", "4K", 3, 838, 61662, 2.5692749270333657, 530, 115486,
             2.6543882979138886, 1072},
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
        REQUIRE(osu.aim.size() == 143);
        REQUIRE(osu.aim_no_sliders.size() == 149);
        REQUIRE(osu.speed.size() == 254);
        REQUIRE(osu.reading.size() == 254);
        REQUIRE(osu.flashlight.size() == 254);
        CHECK(osu.aim[0].value == pppp::test::difficulty_approx(565.9124611595682));
        CHECK(osu.aim[0].section_length == 400.0);
        CHECK(osu.aim[1].value == pppp::test::difficulty_approx(565.4556990097651));
        CHECK(osu.aim[32].section_length == 250.0);
        CHECK(osu.aim_no_sliders[0].value == pppp::test::difficulty_approx(565.9124611595682));
        CHECK(osu.speed[19].value == pppp::test::difficulty_approx(57.68341376408973));
        CHECK(osu.speed[19].section_length == 400.0);
        CHECK(osu.reading[46].value == pppp::test::difficulty_approx(193.40400673186255));
        CHECK(osu.reading[253].value == pppp::test::difficulty_approx(12.417219091284982));
        CHECK(osu.flashlight[18].value == pppp::test::difficulty_approx(42.27047667030382));
        CHECK(osu.flashlight[18].section_length == 400.0);

        pppp::Beatmap rated;
        pppp::test::load(rated, PPPP_TEST_RESOURCES "/shared/2785319.osu");
        const pppp::Strains dt =
            pppp::test::strains(pppp::RulesetId::OSU, rated, pppp::test::parse_mods("DT"));
        REQUIRE(dt.osu());
        REQUIRE(dt.osu()->aim.size() == 226);
        REQUIRE(dt.osu()->speed.size() == 189);
        REQUIRE(dt.osu()->reading.size() == 189);
        CHECK(dt.osu()->aim[0].value == pppp::test::difficulty_approx(600.4044508785113));
        CHECK(dt.osu()->aim[0].section_length == 400.0);
        CHECK(dt.osu()->aim[1].value == pppp::test::difficulty_approx(566.6803658741256));
        CHECK(dt.osu()->speed[130].value == pppp::test::difficulty_approx(249.85188496565226));
        CHECK(dt.osu()->speed[130].section_length == 400.0);
        CHECK(dt.osu()->flashlight.empty());
    }

    TEST_CASE("the osu!taiko strain graph matches upstream_ref --strain-graph") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/taiko/diffcalc-test.osu");

        const pppp::Strains strains =
            pppp::test::strains(pppp::RulesetId::TAIKO, beatmap, pppp::test::parse_mods("DT"));
        REQUIRE(strains.taiko());
        const pppp::taiko::Strains& taiko = *strains.taiko();
        REQUIRE(taiko.colour.size() == 89);
        REQUIRE(taiko.reading.size() == 89);
        REQUIRE(taiko.rhythm.size() == 89);
        REQUIRE(taiko.stamina.size() == 89);
        REQUIRE(taiko.single_colour_stamina.size() == 89);
        CHECK(taiko.colour[29].value == pppp::test::difficulty_approx(2.6337298882145888));
        CHECK(taiko.colour[29].section_length == 400.0);
        CHECK(taiko.reading[32].value == pppp::test::difficulty_approx(0.0001525556772378032));
        CHECK(taiko.rhythm[40].value == pppp::test::difficulty_approx(0.1353227417658808));
        CHECK(taiko.stamina[32].value == pppp::test::difficulty_approx(8.807433788330115));
        CHECK(taiko.single_colour_stamina[6].value == pppp::test::difficulty_approx(4.473586847131765));
        CHECK(taiko.stamina[88].value == pppp::test::difficulty_approx(1.324675633775491));
        CHECK(taiko.stamina[88].section_length == 400.0);
    }

    TEST_CASE("the osu!catch strain graph matches upstream_ref --strain-graph") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/fruits/diffcalc-test.osu");

        const pppp::Strains strains =
            pppp::test::strains(pppp::RulesetId::FRUITS, beatmap, pppp::test::parse_mods("DT"));
        REQUIRE(strains.fruits());
        REQUIRE(strains.fruits()->movement.size() == 41);
        CHECK(strains.fruits()->movement[11].value == pppp::test::difficulty_approx(0.23225420487286136));
        CHECK(strains.fruits()->movement[11].section_length == 750.0);
        CHECK(strains.fruits()->movement[40].value == pppp::test::difficulty_approx(0.017071215491849607));
    }

    TEST_CASE("the osu!mania strain peaks match VariableLengthStrainSkill") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/mania-diffcalc-test.osu");

        const pppp::Strains strains = pppp::test::strains(pppp::RulesetId::MANIA, beatmap);
        REQUIRE(strains.mania());
        REQUIRE(strains.mania()->strain.size() == 145);
        CHECK(strains.mania()->strain[0].value == pppp::test::difficulty_approx(16.8859847732691));
        CHECK(strains.mania()->strain[0].section_length == 400.0);
        CHECK(strains.mania()->strain[1].value == pppp::test::difficulty_approx(16.363963256682354));
        CHECK(strains.mania()->strain[1].section_length == 400.0);
        CHECK(strains.mania()->strain[144].value == pppp::test::difficulty_approx(0.31272419391577094));
        CHECK(strains.mania()->strain[144].section_length == 100.0);
        for (size_t i = 1; i < strains.mania()->strain.size(); i++)
            CHECK(strains.mania()->strain[i - 1].value >= strains.mania()->strain[i].value);

        pppp::Beatmap convert;
        pppp::test::load(convert, PPPP_TEST_RESOURCES "/shared/2785319.osu");
        const pppp::Strains keys =
            pppp::test::strains(pppp::RulesetId::MANIA, convert, pppp::test::parse_mods("4K"));
        REQUIRE(keys.mania());
        REQUIRE(keys.mania()->strain.size() == 176);
        CHECK(keys.mania()->strain[0].value == pppp::test::difficulty_approx(15.725755965531633));
        CHECK(keys.mania()->strain[0].section_length == 400.0);
        CHECK(keys.mania()->strain[88].value == pppp::test::difficulty_approx(12.824609256066545));
        CHECK(keys.mania()->strain[88].section_length == 176.0);
    }

    TEST_CASE("a beatmap without hit objects has upstream's strain graph") {
        const pppp::Beatmap empty;

        const pppp::Strains osu = pppp::test::strains(pppp::RulesetId::OSU, empty);
        REQUIRE(osu.osu());
        CHECK(osu.osu()->aim.empty());

        const pppp::Strains taiko = pppp::test::strains(pppp::RulesetId::TAIKO, empty);
        REQUIRE(taiko.taiko());
        REQUIRE(taiko.taiko()->colour.size() == 1);
        CHECK(taiko.taiko()->colour[0].value == 0.0);
        CHECK(taiko.taiko()->colour[0].section_length == 400.0);
    }
}} // namespace pppp::test
