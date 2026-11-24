#include "maps.h"
#include "pppp/beatmap.h"
#include "pppp/fruits/difficulty/catch_difficulty_calculator.h"
#include "pppp/mania/difficulty/mania_difficulty_calculator.h"
#include "pppp/osu/difficulty/osu_difficulty_calculator.h"
#include "pppp/taiko/difficulty/taiko_difficulty_calculator.h"
#include <cstddef>
#include <doctest.h>
#include <fosu/parser.h>
#include <string>
#include <vector>

namespace beatmaps = ::pppp::beatmaps;
namespace utils = ::pppp::utils;

TEST_CASE("fosu parses 2785319.osu with every calculation on") {
    fosu::Parser parser;
    fosu::ParseOptions options;

    options.sections = fosu::kAllSections;
    options.calculate_slider_end_times = true;
    options.calculate_slider_paths = true;
    options.calculate_slider_events = true;
    options.apply_stacking = true;

    const fosu::Result<fosu::Beatmap*> result =
        parser.parse_file(PPPP_TEST_RESOURCES "/osu/2785319.osu", options);

    REQUIRE(result.ok());

    const fosu::Beatmap& map = *result.value();

    CHECK(map.hit_objects.size() == 601);
    CHECK_FALSE(map.timing_points.empty());
    CHECK_FALSE(map.sliders.empty());
    CHECK_FALSE(map.stacking.empty());
    CHECK_FALSE(map.slider_paths.empty());
    CHECK_FALSE(map.slider_events.empty());
    CHECK_FALSE(map.raw_positions.empty());
    CHECK_FALSE(map.raw_slider_points.empty());
    CHECK(map.ar > 0.0);
    CHECK(map.od > 0.0);
    CHECK(map.cs > 0.0);
}

TEST_CASE("from_file fills a beatmap and clear() empties it") {
    pppp::Beatmap beatmap;

    pppp_test::load(beatmap, PPPP_TEST_RESOURCES "/osu/2785319.osu");

    CHECK(beatmap.hit_objects.size() == 601);
    CHECK(beatmap.difficulty.approach_rate > 0.0);
    CHECK(beatmap.difficulty.overall_difficulty > 0.0);
    CHECK(beatmap.difficulty.circle_size > 0.0);
    CHECK(beatmap.slider_path.recompute);
    CHECK(beatmap.slider_path.release);
    CHECK_FALSE(beatmap.timing_points.empty());
    CHECK(beatmap.hit_objects[0].position.x >= 0.0f);
    CHECK(beatmap.hit_objects[0].position.y >= 0.0f);
    CHECK(beatmap.hit_objects[0].start_time >= 0.0);

    beatmap.clear();
    CHECK_FALSE(beatmap.slider_path.recompute);
    CHECK(beatmap.hit_objects.empty());
}

TEST_CASE("the adapter keeps the beatmap metadata") {
    pppp::Beatmap beatmap;
    pppp_test::load(beatmap, PPPP_TEST_RESOURCES "/osu/2785319.osu");

    CHECK(beatmap.beatmap_id == 2785319);
    CHECK(std::string(beatmap.title.empty() ? "" : &beatmap.title[0]) == "re[in]flaw");
    CHECK(std::string(beatmap.artist.empty() ? "" : &beatmap.artist[0]) == "MYUKKE.");
    CHECK(std::string(beatmap.version.empty() ? "" : &beatmap.version[0]) == "toybot's Expert");
}

TEST_CASE("the mode and the hit sounds survive the adapter") {
    pppp::Beatmap beatmap;

    pppp_test::load(beatmap, PPPP_TEST_RESOURCES "/osu/2785319.osu");

    CHECK(beatmap.mode == 0);
    REQUIRE(beatmap.hit_objects.size() > 8);

    CHECK(beatmap.hit_objects[0].hitsound == 6);

    const beatmaps::HitObject& first_slider = beatmap.hit_objects[8];

    REQUIRE(first_slider.slider >= 0);

    const beatmaps::Slider& slider = beatmap.sliders[first_slider.slider];

    REQUIRE(slider.node_sounds.size() == 2);
    CHECK(slider.node_sounds[0] == 2);
    CHECK(slider.node_sounds[1] == 0);
}

TEST_CASE("from_parsed copies what the parser produced") {
    fosu::Parser parser;
    fosu::ParseOptions options;

    options.sections = fosu::kAllSections;
    options.calculate_slider_end_times = true;
    options.calculate_slider_paths = true;
    options.calculate_slider_events = true;
    options.apply_stacking = true;

    const fosu::Result<fosu::Beatmap*> result =
        parser.parse_file(PPPP_TEST_RESOURCES "/osu/2785319.osu", options);

    REQUIRE(result.ok());

    const fosu::Beatmap* parsed = result.value();
    pppp::Beatmap beatmap;

    REQUIRE(beatmaps::from_parsed(beatmap, parsed).ok());
    CHECK(beatmap.hit_objects.size() == parsed->hit_objects.size());
    CHECK(beatmap.sliders.size() == parsed->sliders.size());
    REQUIRE(beatmap.slider_path.recompute);

    SUBCASE("every slider carries a path") {
        for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
            if (!(beatmap.hit_objects[i].type & 2)) {
                continue;
            }

            const int s = beatmap.hit_objects[i].slider;

            CAPTURE(i);
            REQUIRE(s >= 0);
            REQUIRE(static_cast<size_t>(s) < beatmap.sliders.size());
            CHECK_FALSE(beatmap.sliders[s].path.empty());
        }
    }

    SUBCASE("recomputing a path reproduces the parsed one") {
        for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
            const int s = beatmap.hit_objects[i].slider;

            if (s < 0) {
                continue;
            }

            const beatmaps::Slider& slider = beatmap.sliders[s];
            std::vector<utils::Vector2> relative(slider.control_points.size());
            std::vector<utils::Vector2> path;
            std::vector<double> lengths;

            for (size_t k = 0; k < relative.size(); k++) {
                relative[k].x = slider.control_points[k].x - beatmap.hit_objects[i].position.x;
                relative[k].y = slider.control_points[k].y - beatmap.hit_objects[i].position.y;
            }

            CAPTURE(i);
            REQUIRE(beatmap.slider_path.recompute(beatmap.slider_path.ctx, static_cast<unsigned>(i),
                                                  relative.empty() ? 0 : &relative[0], relative.size(), &path,
                                                  &lengths) == 0);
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

    const std::vector<utils::Vector2>& path = beatmap.sliders[0].path;

    REQUIRE(path.size() == 2);
    CHECK(path[1].x == 200.0f);
    CHECK(path[1].y == doctest::Approx(0.0015258789).epsilon(1e-6));
}

TEST_CASE("a slider's ticks are computed from its end time") {
    pppp::Beatmap beatmap;

    pppp_test::load(beatmap, PPPP_TEST_RESOURCES "/osu/control-points-redundant-after-sorting.osu");

    size_t found = beatmap.hit_objects.size();
    for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
        if (beatmap.hit_objects[i].start_time == 4830) {
            found = i;
        }
    }

    REQUIRE(found < beatmap.hit_objects.size());
    REQUIRE(beatmap.hit_objects[found].slider >= 0);

    const beatmaps::Slider& slider = beatmap.sliders[beatmap.hit_objects[found].slider];
    double last_tick = 0;
    for (size_t i = 0; i < slider.events.size(); i++) {
        if (slider.events[i].type == beatmaps::SLIDER_EVENT_TICK && slider.events[i].time > last_tick) {
            last_tick = slider.events[i].time;
        }
    }

    CHECK(last_tick == 5161.333333333332);
}

TEST_CASE("bad input is rejected") {
    pppp::Beatmap beatmap;

    CHECK(beatmap.load_file("nonexistent.osu").code() == pppp::StatusCode::PARSE);
    CHECK(beatmap.load_file(0).code() == pppp::StatusCode::INVALID_ARGUMENT);
    CHECK(beatmap.load_buffer(0, 1).code() == pppp::StatusCode::PARSE);
    CHECK(beatmaps::from_parsed(beatmap, 0).code() == pppp::StatusCode::INVALID_ARGUMENT);

    const char unloadable[] = "osu file format vx\n[HitObjects]\n1,2,3,1,0\n";
    CHECK(beatmap.load_buffer(unloadable, sizeof(unloadable) - 1).code() == pppp::StatusCode::PARSE);
}

namespace {
    void load_empty(beatmaps::Beatmap& beatmap) {
        fosu::Parser parser;
        const fosu::Result<fosu::Beatmap*> parsed = parser.parse("", 0, fosu::ParseOptions());

        REQUIRE(parsed.ok());
        REQUIRE(beatmaps::from_parsed(beatmap, parsed.value()).ok());
    }
} // namespace

TEST_CASE("an empty map has default osu! attributes") {
    pppp::Beatmap beatmap;

    load_empty(beatmap);
    pppp::osu::difficulty::OsuDifficultyAttributes attrs;

    CHECK(pppp::osu::difficulty::calculate_difficulty(attrs, beatmap, 0, 0).ok());
}

TEST_CASE("an empty map has default taiko attributes") {
    pppp::Beatmap beatmap;

    load_empty(beatmap);
    pppp::taiko::difficulty::TaikoDifficultyAttributes attrs;

    CHECK(pppp::taiko::difficulty::calculate_difficulty(attrs, beatmap, 0, 0).ok());
}

TEST_CASE("an empty map has default osu!catch attributes") {
    pppp::Beatmap beatmap;

    load_empty(beatmap);
    pppp::fruits::difficulty::CatchDifficultyAttributes attrs;

    CHECK(pppp::fruits::difficulty::calculate_difficulty(attrs, beatmap, 0, 0).ok());
}

TEST_CASE("an empty map has default osu!mania attributes") {
    pppp::Beatmap beatmap;

    load_empty(beatmap);
    pppp::mania::difficulty::ManiaDifficultyAttributes attrs;

    CHECK(pppp::mania::difficulty::calculate_difficulty(attrs, beatmap, 0, 0).ok());
}
