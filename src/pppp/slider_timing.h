// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

namespace pppp { namespace internal {
    template <typename T>
    inline T clamp_value(T v, T low, T high) {
        return v < low ? low : (high < v ? high : v);
    }

    inline double timing_point_velocity(double beat_length) {
        return beat_length < 0 ? clamp_value(100.0 / -beat_length, 0.1, 10.0) : 1.0;
    }

    inline bool generate_ticks(double beat_length) { return beat_length == beat_length; }

    inline double pixels_per_millisecond(double slider_multiplier, double velocity, double beat_length) {
        const double bpm_multiplier = clamp_value(static_cast<float>(100 / velocity), 10.0f, 1000.0f) / 100.0;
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
        double beat_length; // NaN means this group does not change the beat length.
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

    inline bool is_nan(double value) { return value != value; }

    struct TimingChangeOrder {
        bool operator()(const SliderTimingChange& a, const SliderTimingChange& b) const {
            return a.time < b.time || (a.time == b.time && a.input_order < b.input_order);
        }
    };

    inline void set_slider_end_times(pppp::Beatmap& map, std::vector<SliderTiming>& timings) {
        if (map.sliders.empty()) return;
        std::vector<SliderTimingChange> changes;
        changes.reserve(map.timing_points.size());
        for (size_t i = 0; i < map.timing_points.size();) {
            const double time = map.timing_points[i].time;
            const pppp::TimingPoint* red = 0;
            const pppp::TimingPoint* green = 0;
            do {
                const pppp::TimingPoint& point = map.timing_points[i++];
                if (point.uninherited) {
                    if (!red) red = &point;
                } else {
                    green = &point;
                }
            } while (i < map.timing_points.size() && map.timing_points[i].time == time);
            const pppp::TimingPoint& speed = green ? *green : *red;
            SliderTimingChange change;
            change.time = time;
            change.beat_length =
                red ? clamp_value(red->beat_length, 6.0, 60000.0) : std::numeric_limits<double>::quiet_NaN();
            change.velocity = speed.beat_length < 0 ? clamp_value(100.0 / -speed.beat_length, 0.1, 10.0) : 1;
            change.input_order = i;
            change.generate_ticks = !is_nan(speed.beat_length);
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
        // osu! discards redundant velocity changes as it reads them. Sorting first
        // would revive a discarded point if a later line changes an earlier time.
        // Keep this input-order resolution off the usual ordered-map path.
        if (!ordered) {
            for (size_t i = 0; i < count; ++i) {
                double latest = -std::numeric_limits<double>::infinity();
                double velocity = 1;
                bool ticks = true;
                for (size_t j = 0; j < i; ++j) {
                    if (!is_nan(data[j].velocity) && data[j].time <= data[i].time && data[j].time >= latest) {
                        latest = data[j].time;
                        velocity = data[j].velocity;
                        ticks = data[j].generate_ticks;
                    }
                }
                if (data[i].velocity == velocity && data[i].generate_ticks == ticks)
                    data[i].velocity = std::numeric_limits<double>::quiet_NaN();
            }
            std::sort(data, data + count, TimingChangeOrder());
        }
        // The first red point supplies BPM even to objects preceding it. Green
        // points, unlike red points, never apply before their timestamp.
        double beat_length = 1000, velocity = 1;
        bool generate_ticks = true;
        for (size_t i = 0; i < count; ++i) {
            if (!is_nan(data[i].beat_length)) {
                beat_length = data[i].beat_length;
                for (size_t j = i + 1; j < count && data[j].time == data[i].time; ++j)
                    if (!is_nan(data[j].beat_length)) beat_length = data[j].beat_length;
                break;
            }
        }
        size_t next = 0;
        for (size_t index = 0; index < map.hit_objects.size(); ++index) {
            pppp::HitObject& object = map.hit_objects[index];
            if (object.slider < 0) continue;
            while (next < count && data[next].time <= object.start_time) {
                if (!is_nan(data[next].beat_length)) beat_length = data[next].beat_length;
                if (!is_nan(data[next].velocity)) {
                    velocity = data[next].velocity;
                    generate_ticks = data[next].generate_ticks;
                }
                ++next;
            }
            const pppp::Slider& slider = map.sliders[object.slider];
            const double distance =
                slider.cumulative_lengths.empty() ? 0.0 : slider.cumulative_lengths.back();
            const double bpm_multiplier =
                clamp_value(static_cast<float>(100 / velocity), 10.0f, 1000.0f) / 100.0;
            const double pixels_per_millisecond =
                100 * map.difficulty.slider_multiplier / (beat_length * bpm_multiplier);
            // osu! suppresses repeats on effectively zero-length paths. Keep the
            // encoded span count on Slider, but use the effective count for duration.
            const int spans = distance <= 1e-7 ? 1 : slider.slides;
            const double duration = spans * distance / pixels_per_millisecond;
            object.end_time = object.start_time + duration;
            if (!timings.empty()) {
                const double catch_tick_distance = pixels_per_millisecond * beat_length /
                                                   map.difficulty.slider_tick_rate *
                                                   (map.format_version < 8 ? 1 / velocity : 1);
                const double tick =
                    generate_ticks ? catch_tick_distance : std::numeric_limits<double>::infinity();
                SliderTiming& timing = timings[object.slider];
                timing.velocity = pixels_per_millisecond;
                timing.tick_distance = tick;
                timing.catch_tick_distance = catch_tick_distance;
                timing.span_duration = (object.end_time - object.start_time) / spans;
                timing.catch_span_duration = duration / spans;
                timing.spans = spans;
            }
        }
    }

}} // namespace pppp::internal
