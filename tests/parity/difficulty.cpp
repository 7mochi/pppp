#include "pppp/difficulty.h"

#include "common.h"
#include "maps.h"
#include "parity.h"

#include <doctest.h>
#include <string>

namespace pppp { namespace test {
    pppp::DifficultyAttributes calculate(const char* map, pppp::RulesetId::Value ruleset, const char* mods) {
        const std::string path = std::string(PPPP_TEST_RESOURCES) + "/" + map;

        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, path.c_str());

        return pppp::test::calculate(ruleset, beatmap, pppp::test::parse_mods(mods));
    }

    TEST_CASE("osu! difficulty attributes match upstream") {
        const pppp::test::parity::Table rows("difficulty", "osu");
        REQUIRE(rows.size() > 0);

        for (int i = 0; i < rows.size(); i++) {
            const pppp::test::parity::Row row = rows[i];
            const pppp::test::parity::Row expected = row.object("attributes");
            const char* name = row.text("name");
            const char* map = row.text("map");
            const char* mods = row.text("mods");
            INFO(name << " " << map << " " << mods);

            const pppp::DifficultyAttributes attributes =
                pppp::test::calculate(map, pppp::RulesetId::OSU, mods);

            const pppp::osu::DifficultyAttributes* a = attributes.osu();
            REQUIRE_UNARY(a != 0);

            CHECK(a->star_rating == pppp::test::difficulty_approx(expected.number("star_rating")));
            CHECK(a->max_combo == expected.integer("max_combo"));
            CHECK(a->aim_difficulty == pppp::test::difficulty_approx(expected.number("aim_difficulty")));
            CHECK(a->aim_difficult_slider_count ==
                  pppp::test::difficulty_approx(expected.number("aim_difficult_slider_count")));
            CHECK(a->speed_difficulty == pppp::test::difficulty_approx(expected.number("speed_difficulty")));
            CHECK(a->speed_note_count == pppp::test::difficulty_approx(expected.number("speed_note_count")));
            if (pppp::test::absent(expected.number("flashlight_difficulty")))
                CHECK(a->flashlight_difficulty == 0.0);
            else
                CHECK(a->flashlight_difficulty ==
                      pppp::test::difficulty_approx(expected.number("flashlight_difficulty")));
            CHECK(a->reading_difficulty ==
                  pppp::test::difficulty_approx(expected.number("reading_difficulty")));
            CHECK(a->slider_factor == pppp::test::difficulty_approx(expected.number("slider_factor")));
            CHECK(a->aim_top_weighted_slider_factor ==
                  pppp::test::difficulty_approx(expected.number("aim_top_weighted_slider_factor")));
            CHECK(a->speed_top_weighted_slider_factor ==
                  pppp::test::difficulty_approx(expected.number("speed_top_weighted_slider_factor")));
            CHECK(a->aim_difficult_strain_count ==
                  pppp::test::difficulty_approx(expected.number("aim_difficult_strain_count")));
            CHECK(a->speed_difficult_strain_count ==
                  pppp::test::difficulty_approx(expected.number("speed_difficult_strain_count")));
            CHECK(a->reading_difficult_note_count ==
                  pppp::test::difficulty_approx(expected.number("reading_difficult_note_count")));
            CHECK(a->hit_circle_count == expected.integer("hit_circle_count"));
            CHECK(a->slider_count == expected.integer("slider_count"));
            CHECK(a->spinner_count == expected.integer("spinner_count"));
            CHECK(a->nested_score_per_object ==
                  pppp::test::difficulty_approx(expected.number("nested_score_per_object")));
            CHECK(a->legacy_score_base_multiplier ==
                  pppp::test::difficulty_approx(expected.number("legacy_score_base_multiplier")));
            CHECK(a->maximum_legacy_combo_score ==
                  pppp::test::difficulty_approx(expected.number("maximum_legacy_combo_score")));
        }
    }

    TEST_CASE("taiko difficulty attributes match upstream") {
        const pppp::test::parity::Table rows("difficulty", "taiko");
        REQUIRE(rows.size() > 0);

        for (int i = 0; i < rows.size(); i++) {
            const pppp::test::parity::Row row = rows[i];
            const pppp::test::parity::Row expected = row.object("attributes");
            const char* name = row.text("name");
            const char* map = row.text("map");
            const char* mods = row.text("mods");
            INFO(name << " " << map << " " << mods);

            const pppp::DifficultyAttributes attributes =
                pppp::test::calculate(map, pppp::RulesetId::TAIKO, mods);

            const pppp::taiko::DifficultyAttributes* a = attributes.taiko();
            REQUIRE_UNARY(a != 0);

            CHECK(a->star_rating == pppp::test::difficulty_approx(expected.number("star_rating")));
            CHECK(a->max_combo == expected.integer("max_combo"));
            CHECK(a->mechanical_difficulty ==
                  pppp::test::difficulty_approx(expected.number("mechanical_difficulty")));
            CHECK(a->rhythm_difficulty ==
                  pppp::test::difficulty_approx(expected.number("rhythm_difficulty")));
            CHECK(a->reading_difficulty ==
                  pppp::test::difficulty_approx(expected.number("reading_difficulty")));
            CHECK(a->colour_difficulty ==
                  pppp::test::difficulty_approx(expected.number("colour_difficulty")));
            CHECK(a->stamina_difficulty ==
                  pppp::test::difficulty_approx(expected.number("stamina_difficulty")));
            CHECK(a->mono_stamina_factor ==
                  pppp::test::difficulty_approx(expected.number("mono_stamina_factor")));
            CHECK(a->consistency_factor ==
                  pppp::test::difficulty_approx(expected.number("consistency_factor")));
            CHECK(a->stamina_top_strains ==
                  pppp::test::difficulty_approx(expected.number("stamina_top_strains")));
        }
    }

    TEST_CASE("osu!catch difficulty attributes match upstream") {
        const pppp::test::parity::Table rows("difficulty", "catch");
        REQUIRE(rows.size() > 0);

        for (int i = 0; i < rows.size(); i++) {
            const pppp::test::parity::Row row = rows[i];
            const pppp::test::parity::Row expected = row.object("attributes");
            const char* name = row.text("name");
            const char* map = row.text("map");
            const char* mods = row.text("mods");
            INFO(name << " " << map << " " << mods);

            const pppp::DifficultyAttributes attributes =
                pppp::test::calculate(map, pppp::RulesetId::FRUITS, mods);

            const pppp::fruits::DifficultyAttributes* a = attributes.fruits();
            REQUIRE_UNARY(a != 0);

            CHECK(a->star_rating == pppp::test::difficulty_approx(expected.number("star_rating")));
            CHECK(a->max_combo == expected.integer("max_combo"));
        }
    }

    TEST_CASE("osu!mania difficulty attributes match upstream") {
        const pppp::test::parity::Table rows("difficulty", "mania");
        REQUIRE(rows.size() > 0);

        for (int i = 0; i < rows.size(); i++) {
            const pppp::test::parity::Row row = rows[i];
            const pppp::test::parity::Row expected = row.object("attributes");
            const char* name = row.text("name");
            const char* map = row.text("map");
            const char* mods = row.text("mods");
            INFO(name << " " << map << " " << mods);

            const pppp::DifficultyAttributes attributes =
                pppp::test::calculate(map, pppp::RulesetId::MANIA, mods);

            const pppp::mania::DifficultyAttributes* a = attributes.mania();
            REQUIRE_UNARY(a != 0);

            CHECK(a->star_rating == pppp::test::difficulty_approx(expected.number("star_rating")));
            CHECK(a->max_combo == expected.integer("max_combo"));
        }
    }
}} // namespace pppp::test
