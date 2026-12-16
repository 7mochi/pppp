#include "pppp/beatmap.h"

#include "common.h"
#include "maps.h"
#include "pppp/beatmap/slider/cache.h"
#include "pppp/beatmap/slider/events.h"
#include "pppp/beatmap/slider/geometry.h"
#include "pppp/beatmap/slider/timing.h"
#include "pppp/difficulty.h"
#include "pppp/rulesets/fruits/object/juice_stream.h"

#include <cstddef>
#include <doctest.h>
#include <string>
#include <vector>

namespace pppp { namespace test {
    inline bool prepare_test_path(const pppp::Beatmap& beatmap, size_t slider_index,
                                  std::vector<pppp::utils::Vector2>& path, std::vector<double>& lengths) {
        pppp::internal::CurveBuffers buffers;
        std::vector<pppp::utils::Vector2> undecimated_path;
        std::vector<double> undecimated_lengths;
        return pppp::internal::prepare_slider_path(beatmap.sliders[slider_index], beatmap.format_version,
                                                   path, lengths, undecimated_path, undecimated_lengths,
                                                   buffers);
    }

    inline bool prepare_test_slider(const pppp::Beatmap& beatmap, size_t object_index,
                                    std::vector<pppp::utils::Vector2>& path, std::vector<double>& lengths,
                                    std::vector<pppp::SliderEventDescriptor>& events) {
        pppp::internal::CurveBuffers buffers;
        pppp::internal::SliderTimingState timing_state;
        timing_state.reset(beatmap);

        size_t remaining = 1u << 20;

        std::vector<pppp::utils::Vector2> scratch_path;
        std::vector<double> scratch_lengths;
        std::vector<pppp::utils::Vector2> undecimated_path;
        std::vector<double> undecimated_lengths;
        for (size_t i = 0; i < beatmap.hit_objects.size(); ++i) {
            const pppp::HitObject& ho = beatmap.hit_objects[i];
            if (ho.slider < 0 || static_cast<size_t>(ho.slider) >= beatmap.sliders.size()) continue;
            const pppp::Slider& slider = beatmap.sliders[ho.slider];
            if (!pppp::internal::prepare_slider_path(slider, beatmap.format_version, scratch_path,
                                                     scratch_lengths, undecimated_path, undecimated_lengths,
                                                     buffers)) {
                return false;
            }

            const double distance = scratch_lengths.empty() ? 0.0 : scratch_lengths.back();
            const pppp::internal::PreparedSliderTiming timing = timing_state.prepare(ho, slider, distance);
            if (i == object_index) {
                path = scratch_path;
                lengths = scratch_lengths;
                events.clear();
                return pppp::internal::build_slider_events(ho, timing.timing, timing.timing.span_duration,
                                                           scratch_path, scratch_lengths,
                                                           timing.timing.tick_distance, remaining, events);
            }
        }

        return false;
    }

    TEST_CASE("the parser parses 2785319.osu with every calculation on") {
        pppp::Beatmap beatmap;

        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        CHECK(beatmap.hit_objects.size() == 601);
        CHECK_FALSE(beatmap.timing_points.empty());
        REQUIRE_FALSE(beatmap.sliders.empty());
        size_t slider_object = beatmap.hit_objects.size();
        for (size_t i = 0; i < beatmap.hit_objects.size(); ++i)
            if (beatmap.hit_objects[i].slider == 0) slider_object = i;
        REQUIRE(slider_object < beatmap.hit_objects.size());
        std::vector<pppp::utils::Vector2> path;
        std::vector<double> lengths;
        std::vector<pppp::SliderEventDescriptor> events;
        REQUIRE(prepare_test_slider(beatmap, slider_object, path, lengths, events));
        CHECK_FALSE(path.empty());
        CHECK_FALSE(events.empty());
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
        std::vector<pppp::utils::Vector2> path;
        std::vector<double> lengths;
        REQUIRE(prepare_test_path(beatmap, 0, path, lengths));
        CHECK_FALSE(path.empty());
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
                std::vector<pppp::utils::Vector2> path;
                std::vector<double> lengths;
                REQUIRE(prepare_test_path(beatmap, static_cast<size_t>(s), path, lengths));
                CHECK_FALSE(path.empty());
            }
        }

        SUBCASE("recomputing a path reproduces the prepared one") {
            for (size_t i = 0; i < beatmap.sliders.size(); i++) {
                const pppp::Slider& slider = beatmap.sliders[i];
                std::vector<pppp::utils::Vector2> path;
                std::vector<double> lengths;
                std::vector<pppp::utils::Vector2> undecimated;
                std::vector<double> undecimated_lengths;
                std::vector<pppp::utils::Vector2> prepared_path;
                std::vector<double> prepared_lengths;

                CAPTURE(i);
                pppp::internal::calculate_slider_path(
                    slider.control_points, slider.segments, slider.curve_type, slider.expected_length,
                    beatmap.format_version, path, lengths, undecimated, undecimated_lengths);
                REQUIRE(prepare_test_path(beatmap, i, prepared_path, prepared_lengths));
                REQUIRE(prepared_path.size() == path.size());
                CHECK(prepared_lengths == lengths);
                for (size_t k = 0; k < path.size(); k++) {
                    CAPTURE(k);
                    CHECK(prepared_path[k].x == path[k].x);
                    CHECK(prepared_path[k].y == path[k].y);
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

        std::vector<pppp::utils::Vector2> path;
        std::vector<double> lengths;
        REQUIRE(prepare_test_path(beatmap, 0, path, lengths));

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

        std::vector<pppp::utils::Vector2> path;
        std::vector<double> lengths;
        std::vector<pppp::SliderEventDescriptor> events;
        REQUIRE(prepare_test_slider(beatmap, found, path, lengths, events));
        double last_tick = 0;
        for (size_t i = 0; i < events.size(); i++)
            if (events[i].type == pppp::SLIDER_EVENT_TICK && events[i].time > last_tick)
                last_tick = events[i].time;

        CHECK(last_tick == 5161.333333333332);
    }

    TEST_CASE("zero-length sliders prepare to one span and two node sounds") {
        static const char map[] = "osu file format v14\n"
                                  "[Difficulty]\n"
                                  "SliderMultiplier:1.4\n"
                                  "SliderTickRate:1\n"
                                  "[HitObjects]\n"
                                  "0,0,1000,2,0,B|0:0,2,200,1|2\n";

        pppp::Beatmap beatmap;

        REQUIRE(beatmap.load_buffer(map, sizeof(map) - 1).ok());
        REQUIRE(beatmap.sliders.size() == 1);
        REQUIRE(beatmap.hit_objects.size() == 1);
        REQUIRE(beatmap.hit_objects[0].slider == 0);

        std::vector<pppp::utils::Vector2> path;
        std::vector<double> lengths;
        REQUIRE(prepare_test_path(beatmap, 0, path, lengths));
        const double distance = lengths.empty() ? 0.0 : lengths.back();

        int slides = beatmap.sliders[0].slides;
        const std::vector<unsigned>* node_sounds = 0;
        std::vector<unsigned> storage;
        pppp::internal::prepared_slider_nodes(beatmap.hit_objects[0], beatmap.sliders[0], distance, slides,
                                              node_sounds, storage);

        CHECK(slides == 1);
        REQUIRE_UNARY(node_sounds != 0);
        REQUIRE(node_sounds->size() == 2);
        CHECK((*node_sounds)[0] == 1);
        CHECK((*node_sounds)[1] == 0);
    }

    TEST_CASE("catch juice streams position nested objects with the undecimated path") {
        std::vector<pppp::utils::Vector2> path(2);
        path[0].x = 0;
        path[0].y = 0;
        path[1].x = 10;
        path[1].y = 0;
        std::vector<double> lengths(2);
        lengths[0] = 0;
        lengths[1] = 10;
        std::vector<pppp::utils::Vector2> undecimated_path(2);
        undecimated_path[0].x = 0;
        undecimated_path[0].y = 0;
        undecimated_path[1].x = 20;
        undecimated_path[1].y = 0;
        std::vector<double> undecimated_lengths(2);
        undecimated_lengths[0] = 0;
        undecimated_lengths[1] = 20;

        std::vector<pppp::SliderEventDescriptor> events(2);
        events[0].type = pppp::SLIDER_EVENT_HEAD;
        events[0].time = 0;
        events[0].span_index = 0;
        events[0].span_start_time = 0;
        events[0].path_progress = 0;
        events[0].position.x = 0;
        events[0].position.y = 0;
        events[1].type = pppp::SLIDER_EVENT_TAIL;
        events[1].time = 1000;
        events[1].span_index = 0;
        events[1].span_start_time = 0;
        events[1].path_progress = 1;
        events[1].position.x = 10;
        events[1].position.y = 0;

        pppp::fruits::internal::CatchHitObject stream;
        pppp::fruits::internal::create_juice_stream(stream, events, path, lengths, undecimated_path,
                                                    undecimated_lengths, 0.0, 0.0, 1000.0, 0);

        bool found_tail = false;
        bool found_tiny = false;
        for (size_t i = 0; i < stream.nested.size(); ++i) {
            const pppp::fruits::internal::CatchHitObject& nested = stream.nested[i];
            if (nested.kind == pppp::fruits::internal::OBJECT_FRUIT && nested.time == 1000.0) {
                found_tail = true;
                CHECK(nested.original_x == 20.0);
            }
            if (nested.kind == pppp::fruits::internal::OBJECT_TINY_DROPLET) found_tiny = true;
        }
        REQUIRE(found_tail);
        REQUIRE(found_tiny);
    }

    TEST_CASE("prepared catmull paths also produce an undecimated path") {
        static const char map[] = "osu file format v14\n"
                                  "[Difficulty]\n"
                                  "SliderMultiplier:1.4\n"
                                  "SliderTickRate:1\n"
                                  "[HitObjects]\n"
                                  "0,0,1000,2,0,C|100:0|100:100|0:100,1,200\n";

        pppp::Beatmap beatmap;

        REQUIRE(beatmap.load_buffer(map, sizeof(map) - 1).ok());
        REQUIRE(beatmap.sliders.size() == 1);

        pppp::internal::CurveBuffers buffers;
        std::vector<pppp::utils::Vector2> path;
        std::vector<double> lengths;
        std::vector<pppp::utils::Vector2> undecimated_path;
        std::vector<double> undecimated_lengths;
        REQUIRE(pppp::internal::prepare_slider_path(beatmap.sliders[0], beatmap.format_version, path, lengths,
                                                    undecimated_path, undecimated_lengths, buffers));
        CHECK_FALSE(path.empty());
        CHECK_FALSE(undecimated_path.empty());
    }

    TEST_CASE("slider event expansion respects the shared budget") {
        pppp::HitObject object;
        object.start_time = 0;
        pppp::internal::SliderTiming timing;
        timing.velocity = 100;
        timing.tick_distance = 10;
        timing.catch_tick_distance = 10;
        timing.span_duration = 10;
        timing.catch_span_duration = 10;
        timing.spans = 1;
        std::vector<pppp::utils::Vector2> path(2);
        path[0].x = 0;
        path[0].y = 0;
        path[1].x = 10;
        path[1].y = 0;
        std::vector<double> lengths(2);
        lengths[0] = 0;
        lengths[1] = 10;

        size_t remaining = 1;
        std::vector<pppp::SliderEventDescriptor> events;
        CHECK_FALSE(
            pppp::internal::build_slider_events(object, timing, 10, path, lengths, 10, remaining, events));
        CHECK(remaining == 1);
    }

    TEST_CASE("reloading a beatmap discards the slider cache") {
        pppp::Beatmap map;
        pppp::test::load(map, PPPP_TEST_RESOURCES "/shared/2785319.osu");
        const pppp::DifficultyAttributes first = pppp::test::calculate(pppp::RulesetId::OSU, map);

        pppp::test::load(map, PPPP_TEST_RESOURCES "/shared/control-points-redundant-after-sorting.osu");
        const pppp::DifficultyAttributes reloaded = pppp::test::calculate(pppp::RulesetId::OSU, map);

        pppp::Beatmap fresh;
        pppp::test::load(fresh, PPPP_TEST_RESOURCES "/shared/control-points-redundant-after-sorting.osu");
        const pppp::DifficultyAttributes expected = pppp::test::calculate(pppp::RulesetId::OSU, fresh);

        CHECK(first.star_rating() != reloaded.star_rating());
        CHECK(reloaded.star_rating() == expected.star_rating());
        CHECK(reloaded.max_combo() == expected.max_combo());
    }

    TEST_CASE("editing a beatmap after calculation requires invalidate_cache") {
        static const char map[] = "osu file format v14\n"
                                  "[Difficulty]\n"
                                  "SliderMultiplier:1.4\n"
                                  "SliderTickRate:1\n"
                                  "[TimingPoints]\n"
                                  "0,1000,4,1,0,100,1,0\n"
                                  "[HitObjects]\n"
                                  "0,0,0,2,0,L|100:0,1,100\n";

        pppp::Beatmap beatmap;
        REQUIRE(beatmap.load_buffer(map, sizeof(map) - 1).ok());

        const pppp::SliderCache* cache = 0;
        REQUIRE(beatmap.ensure_slider_cache(cache).ok());
        REQUIRE(cache->sliders.size() == 1);
        const double before = cache->sliders[0].timing.end_time;

        beatmap.timing_points[0].beat_length = 2000;
        beatmap.invalidate_cache();

        REQUIRE(beatmap.ensure_slider_cache(cache).ok());
        CHECK(cache->sliders[0].timing.end_time != before);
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
