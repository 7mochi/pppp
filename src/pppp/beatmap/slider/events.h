// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/beatmap/slider/path.h"
#include "pppp/beatmap/slider/timing.h"
#include "pppp/utils/csharp/math.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace pppp { namespace internal {
    struct SliderEventFactory {
        const pppp::HitObject* object;
        const std::vector<utils::Vector2>* path;
        const std::vector<double>* cumulative_lengths;
        double span_duration;

        pppp::SliderEventDescriptor operator()(pppp::SliderEventType type, double time, int span,
                                               double progress) const {
            pppp::SliderEventDescriptor event;
            event.type = type;
            event.time = time;
            event.span_index = span;
            event.span_start_time = object->start_time + span * span_duration;
            event.path_progress = progress;
            event.position = slider_position_at(*path, *cumulative_lengths, progress);
            return event;
        }
    };

    inline bool build_slider_events(const pppp::HitObject& object, const SliderTiming& timing,
                                    double span_duration, const std::vector<utils::Vector2>& path,
                                    const std::vector<double>& cumulative_lengths, double raw_tick_distance,
                                    size_t& remaining, std::vector<pppp::SliderEventDescriptor>& out) {
        const double path_distance = cumulative_lengths.empty() ? 0.0 : cumulative_lengths.back();
        // A very lenient maximum length of a slider for ticks to be generated.
        // This exists for edge cases such as /b/1573664 where the beatmap has been edited by the user, and
        // should never be reached in normal usage.
        const double length = std::min(100000.0, path_distance);
        const double tick_distance = utils::clamp(raw_tick_distance, 0.0, length);
        const double minimum_from_end = timing.velocity * 10;
        size_t tick_count = 0;
        // Count with the same repeated addition used to position ticks, avoiding a
        // division/rounding disagreement at an exact tick or exclusion boundary.
        if (tick_distance > 0)
            for (double d = tick_distance; d <= length && d < length - minimum_from_end; d += tick_distance)
                ++tick_count;

        const size_t count = 2 + static_cast<size_t>(timing.spans) * (tick_count + 1);
        if (count > remaining) return false;
        remaining -= count;

        std::vector<pppp::SliderEventDescriptor> events;
        events.resize(count);

        size_t next = 0;
        SliderEventFactory event;

        event.object = &object;
        event.path = &path;
        event.cumulative_lengths = &cumulative_lengths;
        event.span_duration = span_duration;
        events[next++] = event(pppp::SLIDER_EVENT_HEAD, object.start_time, 0, 0);

        for (int span = 0; span < timing.spans; ++span) {
            const double start = object.start_time + span * span_duration;
            double d = tick_distance;
            for (size_t tick = 0; tick < tick_count; ++tick, d += tick_distance) {
                const double progress = d / length;
                const double time_progress = span % 2 ? 1 - progress : progress;
                const size_t index_in_span = span % 2 ? tick_count - tick - 1 : tick;
                events[next + index_in_span] =
                    event(pppp::SLIDER_EVENT_TICK, start + time_progress * span_duration, span, progress);
            }

            next += tick_count;
            if (span < timing.spans - 1)
                events[next++] =
                    event(pppp::SLIDER_EVENT_REPEAT, start + span_duration, span, (span + 1) % 2);
        }

        const int final_span = timing.spans - 1;
        const double final_span_start = object.start_time + final_span * span_duration;
        const double duration = timing.spans * span_duration;
        const double legacy_time =
            std::max(object.start_time + duration / 2, final_span_start + span_duration - 36);
        double legacy_progress;
        if (span_duration == 0) {
            legacy_progress = timing.spans % 2;
        } else {
            legacy_progress = (legacy_time - final_span_start) / span_duration;
            if (timing.spans % 2 == 0) legacy_progress = 1 - legacy_progress;
        }

        events[next++] = event(pppp::SLIDER_EVENT_LEGACY_LAST_TICK, legacy_time, final_span, legacy_progress);
        events[next++] = event(pppp::SLIDER_EVENT_TAIL, object.start_time + timing.spans * span_duration,
                               final_span, timing.spans % 2);

        out.swap(events);

        return true;
    }

    inline bool set_slider_events(pppp::Beatmap& map) {
        if (map.sliders.empty()) return true;
        std::vector<SliderTiming> timings(map.sliders.size());
        set_slider_end_times(map, timings);

        size_t remaining = 1u << 20; // Bound pathological repeat/tick expansion.
        bool success = true;

        for (size_t index = 0; index < map.hit_objects.size(); ++index) {
            const pppp::HitObject& object = map.hit_objects[index];
            if (object.slider < 0) continue;

            pppp::Slider& slider = map.sliders[object.slider];
            const SliderTiming& timing = timings[object.slider];

            slider.events.clear();
            slider.catch_events.clear();

            if (!build_slider_events(object, timing, timing.span_duration, slider.path,
                                     slider.cumulative_lengths, timing.tick_distance, remaining,
                                     slider.events)) {
                success = false;
                continue;
            }

            if ((timing.catch_tick_distance != timing.tick_distance ||
                 timing.catch_span_duration != timing.span_duration) &&
                !build_slider_events(object, timing, timing.catch_span_duration, slider.path,
                                     slider.cumulative_lengths, timing.catch_tick_distance, remaining,
                                     slider.catch_events)) {
                slider.catch_events.clear();
                success = false;
            }
        }

        return success;
    }
}} // namespace pppp::internal
