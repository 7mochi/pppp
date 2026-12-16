// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/precision.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

namespace pppp { namespace internal {
    inline double timing_point_velocity(double beat_length) {
        return beat_length < 0 ? utils::clamp(100.0 / -beat_length, 0.1, 10.0) : 1.0;
    }

    inline bool generate_ticks(double beat_length) { return beat_length == beat_length; }

    inline double pixels_per_millisecond(double slider_multiplier, double velocity, double beat_length) {
        const double bpm_multiplier =
            utils::clamp(static_cast<float>(100 / velocity), 10.0f, 1000.0f) / 100.0;
        return 100 * slider_multiplier / (beat_length * bpm_multiplier);
    }

    inline double catch_tick_distance(double slider_multiplier, double slider_tick_rate, double velocity,
                                      double beat_length, int format_version) {
        return pixels_per_millisecond(slider_multiplier, velocity, beat_length) * beat_length /
               slider_tick_rate * (format_version < 8 ? 1 / velocity : 1);
    }

    inline double tick_distance(double slider_multiplier, double slider_tick_rate, double velocity,
                                double beat_length, bool ticks, int format_version) {
        const double catch_distance =
            catch_tick_distance(slider_multiplier, slider_tick_rate, velocity, beat_length, format_version);
        return ticks ? catch_distance : std::numeric_limits<double>::infinity();
    }

    inline double span_duration(double distance, double velocity) { return distance / velocity; }

    struct SliderTimingChange {
        double time;
        double beat_length;
        double velocity;
        size_t input_order;
        bool generate_ticks;
    };

    struct SliderTiming {
        double velocity;
        double tick_distance;
        double catch_tick_distance;
        double span_duration;
        double catch_span_duration;
        int spans;
    };

    struct TimingChangeOrder {
        bool operator()(const SliderTimingChange& a, const SliderTimingChange& b) const {
            return a.time < b.time || (a.time == b.time && a.input_order < b.input_order);
        }
    };

    struct PreparedSliderTiming {
        SliderTiming timing;
        double end_time;
        double duration;
        int slides;

        PreparedSliderTiming()
            : timing(),
              end_time(0.0),
              duration(0.0),
              slides(1) {}
    };

    class SliderTimingState {
    public:
        SliderTimingState()
            : map(0),
              next(0),
              beat_length(1000),
              velocity(1),
              generate_ticks(true) {}

        void reset(const pppp::Beatmap& map_in) {
            map = &map_in;
            changes.clear();
            beat_length = 1000;
            velocity = 1;
            generate_ticks = true;
            next = 0;
            if (map_in.sliders.empty()) return;

            changes.reserve(map_in.timing_points.size());
            for (size_t i = 0; i < map_in.timing_points.size();) {
                const double time = map_in.timing_points[i].time;
                const pppp::TimingPoint* red = 0;
                const pppp::TimingPoint* green = 0;
                do {
                    const pppp::TimingPoint& point = map_in.timing_points[i++];
                    if (point.uninherited) {
                        if (!red) red = &point;
                    } else {
                        green = &point;
                    }
                } while (i < map_in.timing_points.size() && map_in.timing_points[i].time == time);

                const pppp::TimingPoint& speed = green ? *green : *red;
                SliderTimingChange change;
                change.time = time;
                change.beat_length = red ? utils::clamp(red->beat_length, 6.0, 60000.0)
                                         : std::numeric_limits<double>::quiet_NaN();
                change.velocity =
                    speed.beat_length < 0 ? utils::clamp(100.0 / -speed.beat_length, 0.1, 10.0) : 1;
                change.input_order = i;
                change.generate_ticks = !utils::is_nan(speed.beat_length);
                changes.push_back(change);
            }

            const size_t count = changes.size();
            SliderTimingChange* data = count ? &changes[0] : 0;
            bool ordered = true;
            for (size_t i = 1; i < count; ++i) {
                if (data[i].time < data[i - 1].time) {
                    ordered = false;
                    break;
                }
            }

            if (!ordered) {
                for (size_t i = 0; i < count; ++i) {
                    double latest = -std::numeric_limits<double>::infinity();
                    double latest_velocity = 1;
                    bool latest_ticks = true;
                    for (size_t j = 0; j < i; ++j) {
                        if (!utils::is_nan(data[j].velocity) && data[j].time <= data[i].time &&
                            data[j].time >= latest) {
                            latest = data[j].time;
                            latest_velocity = data[j].velocity;
                            latest_ticks = data[j].generate_ticks;
                        }
                    }
                    if (data[i].velocity == latest_velocity && data[i].generate_ticks == latest_ticks)
                        data[i].velocity = std::numeric_limits<double>::quiet_NaN();
                }

                std::sort(data, data + count, TimingChangeOrder());
            }

            for (size_t i = 0; i < count; ++i) {
                if (!utils::is_nan(data[i].beat_length)) {
                    beat_length = data[i].beat_length;
                    for (size_t j = i + 1; j < count && data[j].time == data[i].time; ++j)
                        if (!utils::is_nan(data[j].beat_length)) beat_length = data[j].beat_length;
                    break;
                }
            }
        }

        PreparedSliderTiming prepare(const pppp::HitObject& object, const pppp::Slider& slider,
                                     double distance) {
            const size_t count = changes.size();
            const SliderTimingChange* data = count ? &changes[0] : 0;
            while (next < count && data[next].time <= object.start_time) {
                if (!utils::is_nan(data[next].beat_length)) beat_length = data[next].beat_length;
                if (!utils::is_nan(data[next].velocity)) {
                    velocity = data[next].velocity;
                    generate_ticks = data[next].generate_ticks;
                }
                ++next;
            }

            const double bpm_multiplier =
                utils::clamp(static_cast<float>(100 / velocity), 10.0f, 1000.0f) / 100.0;
            const double pixels_per_millisecond =
                100 * map->difficulty.slider_multiplier / (beat_length * bpm_multiplier);
            const bool collapsed = utils::almost_equals(distance, 0.0);
            const int spans = collapsed ? 1 : slider.slides;
            const double duration = spans * distance / pixels_per_millisecond;

            PreparedSliderTiming out;
            out.end_time = object.start_time + duration;
            out.duration = out.end_time - object.start_time;
            out.slides = spans;
            const double catch_tick = pixels_per_millisecond * beat_length /
                                      map->difficulty.slider_tick_rate *
                                      (map->format_version < 8 ? 1 / velocity : 1);
            out.timing.velocity = pixels_per_millisecond;
            out.timing.tick_distance = generate_ticks ? catch_tick : std::numeric_limits<double>::infinity();
            out.timing.catch_tick_distance = catch_tick;
            out.timing.span_duration = (out.end_time - object.start_time) / spans;
            out.timing.catch_span_duration = duration / spans;
            out.timing.spans = spans;

            return out;
        }

    private:
        const pppp::Beatmap* map;
        std::vector<SliderTimingChange> changes;
        size_t next;
        double beat_length;
        double velocity;
        bool generate_ticks;
    };

    inline void prepared_slider_nodes(const pppp::HitObject& object, const pppp::Slider& slider,
                                      double distance, int& slides, const std::vector<unsigned>*& node_sounds,
                                      std::vector<unsigned>& storage) {
        if (utils::almost_equals(distance, 0.0)) {
            const int nodes = slider.slides + 1;
            const unsigned first = slider.node_sounds.empty() ? object.hitsound : slider.node_sounds[0];
            const unsigned last = static_cast<size_t>(nodes - 1) < slider.node_sounds.size()
                                      ? slider.node_sounds[static_cast<size_t>(nodes - 1)]
                                      : object.hitsound;
            slides = 1;
            storage.clear();
            storage.push_back(first);
            storage.push_back(last);
            node_sounds = &storage;
            return;
        }

        slides = slider.slides;
        node_sounds = &slider.node_sounds;
    }

}} // namespace pppp::internal
