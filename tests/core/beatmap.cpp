#include "pppp/beatmap.h"

#include "common.h"
#include "maps.h"
#include "pppp/difficulty.h"
#include "pppp/beatmap/slider/geometry.h"

#include <cstddef>
#include <doctest.h>
#include <string>
#include <vector>

namespace pppp { namespace test {
    TEST_CASE("the parser parses 2785319.osu with every calculation on") {
        pppp::Beatmap beatmap;

        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        CHECK(beatmap.hit_objects.size() == 601);
        CHECK_FALSE(beatmap.timing_points.empty());
        CHECK_FALSE(beatmap.sliders.empty());
        CHECK_FALSE(beatmap.sliders[0].path.empty());
        CHECK_FALSE(beatmap.sliders[0].events.empty());
        CHECK(beatmap.difficulty.approach_rate > 0.0);
        CHECK(beatmap.difficulty.overall_difficulty > 0.0);
        CHECK(beatmap.difficulty.circle_size > 0.0);
    }

    TEST_CASE("common three-digit slider point pairs decode") {
        static const char map[] = "osu file format v14\n"
                                  "[Difficulty]\n"
                                  "SliderMultiplier:1.4\n"
                                  "SliderTickRate:1\n"
                                  "[HitObjects]\n"
                                  "0,0,1000,2,0,B|123:456|789:123|321:654,1,200\n";

        pppp::Beatmap beatmap;

        REQUIRE(beatmap.load_buffer(map, sizeof(map) - 1).ok());
        REQUIRE(beatmap.sliders.size() == 1);

        const std::vector<pppp::utils::Vector2>& points = beatmap.sliders[0].control_points;

        REQUIRE(points.size() == 4);
        CHECK(points[0].x == 0.0f);
        CHECK(points[0].y == 0.0f);
        CHECK(points[1].x == 123.0f);
        CHECK(points[1].y == 456.0f);
        CHECK(points[2].x == 789.0f);
        CHECK(points[2].y == 123.0f);
        CHECK(points[3].x == 321.0f);
        CHECK(points[3].y == 654.0f);
    }

    TEST_CASE("from_file fills a beatmap and clear() empties it") {
        pppp::Beatmap beatmap;

        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        CHECK(beatmap.hit_objects.size() == 601);
        CHECK(beatmap.difficulty.approach_rate > 0.0);
        CHECK(beatmap.difficulty.overall_difficulty > 0.0);
        CHECK(beatmap.difficulty.circle_size > 0.0);
        CHECK_FALSE(beatmap.sliders.empty());
        CHECK_FALSE(beatmap.sliders[0].path.empty());
        CHECK_FALSE(beatmap.timing_points.empty());
        CHECK(beatmap.hit_objects[0].position.x >= 0.0f);
        CHECK(beatmap.hit_objects[0].position.y >= 0.0f);
        CHECK(beatmap.hit_objects[0].start_time >= 0.0);

        beatmap.clear();
        CHECK(beatmap.sliders.empty());
        CHECK(beatmap.hit_objects.empty());
    }

    TEST_CASE("the adapter keeps the beatmap metadata") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        CHECK(beatmap.beatmap_id == 2785319);
        CHECK(std::string(beatmap.title.empty() ? "" : &beatmap.title[0]) == "re[in]flaw");
        CHECK(std::string(beatmap.artist.empty() ? "" : &beatmap.artist[0]) == "MYUKKE.");
        CHECK(std::string(beatmap.version.empty() ? "" : &beatmap.version[0]) == "toybot's Expert");
    }

    TEST_CASE("the mode and the hit sounds survive the adapter") {
        pppp::Beatmap beatmap;

        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        CHECK(beatmap.mode == 0);
        REQUIRE(beatmap.hit_objects.size() > 8);

        CHECK(beatmap.hit_objects[0].hitsound == 6);

        const pppp::HitObject& first_slider = beatmap.hit_objects[8];

        REQUIRE(first_slider.slider >= 0);

        const pppp::Slider& slider = beatmap.sliders[first_slider.slider];

        REQUIRE(slider.node_sounds.size() == 2);
        CHECK(slider.node_sounds[0] == 2);
        CHECK(slider.node_sounds[1] == 0);
    }

    TEST_CASE("from_parsed copies what the parser produced") {
        pppp::Beatmap beatmap;

        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        CHECK(beatmap.sliders.size() > 0);
        REQUIRE(beatmap.sliders.size() > 0);

        SUBCASE("every slider carries a path") {
            for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
                if (!(beatmap.hit_objects[i].type & 2)) continue;

                const int s = beatmap.hit_objects[i].slider;

                CAPTURE(i);
                REQUIRE(s >= 0);
                REQUIRE(static_cast<size_t>(s) < beatmap.sliders.size());
                CHECK_FALSE(beatmap.sliders[s].path.empty());
            }
        }

        SUBCASE("recomputing a path reproduces the parsed one") {
            for (size_t i = 0; i < beatmap.sliders.size(); i++) {
                const pppp::Slider& slider = beatmap.sliders[i];
                std::vector<pppp::utils::Vector2> path;
                std::vector<double> lengths;
                std::vector<pppp::utils::Vector2> undecimated;
                std::vector<double> undecimated_lengths;

                CAPTURE(i);
                pppp::internal::calculate_slider_path(
                    slider.control_points, slider.segments, slider.curve_type, slider.expected_length,
                    beatmap.format_version, path, lengths, undecimated, undecimated_lengths);
                REQUIRE(path.size() == slider.path.size());
                CHECK(lengths == slider.cumulative_lengths);
                for (size_t k = 0; k < path.size(); k++) {
                    CAPTURE(k);
                    CHECK(path[k].x == slider.path[k].x);
                    CHECK(path[k].y == slider.path[k].y);
                }
            }
        }
    }

    TEST_CASE("a perfect curve of huge radius takes the bezier fallback") {
        static const char map[] = "osu file format v14\n"
                                  "[Difficulty]\n"
                                  "SliderMultiplier:1.4\n"
                                  "SliderTickRate:1\n"
                                  "[HitObjects]\n"
                                  "0,0,1000,6,0,P|131072:1|131071:1,1,200\n";

        pppp::Beatmap beatmap;

        REQUIRE(beatmap.load_buffer(map, sizeof(map) - 1).ok());
        REQUIRE(beatmap.sliders.size() == 1);

        const std::vector<pppp::utils::Vector2>& path = beatmap.sliders[0].path;

        REQUIRE(path.size() == 2);
        CHECK(path[1].x == 200.0f);
        CHECK(path[1].y == doctest::Approx(0.0015258789).epsilon(1e-6));
    }

    TEST_CASE("a slider's ticks are computed from its end time") {
        pppp::Beatmap beatmap;

        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/control-points-redundant-after-sorting.osu");

        size_t found = beatmap.hit_objects.size();
        for (size_t i = 0; i < beatmap.hit_objects.size(); i++)
            if (beatmap.hit_objects[i].start_time == 4830) found = i;

        REQUIRE(found < beatmap.hit_objects.size());
        REQUIRE(beatmap.hit_objects[found].slider >= 0);

        const pppp::Slider& slider = beatmap.sliders[beatmap.hit_objects[found].slider];
        double last_tick = 0;
        for (size_t i = 0; i < slider.events.size(); i++)
            if (slider.events[i].type == pppp::SLIDER_EVENT_TICK && slider.events[i].time > last_tick)
                last_tick = slider.events[i].time;

        CHECK(last_tick == 5161.333333333332);
    }

    TEST_CASE("bad input is rejected") {
        pppp::Beatmap beatmap;

        CHECK(beatmap.load_file("nonexistent.osu").code() == pppp::StatusCode::PARSE);
        CHECK(beatmap.load_file(0).code() == pppp::StatusCode::INVALID_ARGUMENT);
        CHECK(beatmap.load_buffer(0, 1).code() == pppp::StatusCode::INVALID_ARGUMENT);

        const char unloadable[] = "osu file format vx\n[HitObjects]\n1,2,3,1,0\n";
        CHECK(beatmap.load_buffer(unloadable, sizeof(unloadable) - 1).code() == pppp::StatusCode::PARSE);
    }

    void load_empty(pppp::Beatmap& beatmap) { REQUIRE(beatmap.load_buffer("", 0).ok()); }

    TEST_CASE("an empty map has default osu! attributes") {
        pppp::Beatmap beatmap;

        pppp::test::load_empty(beatmap);
        const pppp::DifficultyAttributes attributes = pppp::test::calculate(pppp::RulesetId::OSU, beatmap);

        REQUIRE_UNARY(attributes.osu() != 0);
    }

    TEST_CASE("an empty map has default taiko attributes") {
        pppp::Beatmap beatmap;

        pppp::test::load_empty(beatmap);
        const pppp::DifficultyAttributes attributes = pppp::test::calculate(pppp::RulesetId::TAIKO, beatmap);

        REQUIRE_UNARY(attributes.taiko() != 0);
    }

    TEST_CASE("an empty map has default osu!catch attributes") {
        pppp::Beatmap beatmap;

        pppp::test::load_empty(beatmap);
        const pppp::DifficultyAttributes attributes = pppp::test::calculate(pppp::RulesetId::FRUITS, beatmap);

        REQUIRE_UNARY(attributes.fruits() != 0);
    }

    TEST_CASE("an empty map has default osu!mania attributes") {
        pppp::Beatmap beatmap;

        pppp::test::load_empty(beatmap);
        const pppp::DifficultyAttributes attributes = pppp::test::calculate(pppp::RulesetId::MANIA, beatmap);

        REQUIRE_UNARY(attributes.mania() != 0);
    }
}} // namespace pppp::test
