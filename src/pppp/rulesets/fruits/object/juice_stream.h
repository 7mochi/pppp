// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap/slider/path.h"
#include "pppp/rulesets/fruits/object/hit_object.h"
#include "pppp/slider_event.h"
#include "pppp/utils/osu/random.h"

namespace pppp { namespace fruits { namespace internal {
    inline void create_juice_stream(CatchHitObject& stream,
                                    const std::vector<pppp::SliderEventDescriptor>& events,
                                    const std::vector<pppp::utils::Vector2>& path,
                                    const std::vector<double>& cumulative_lengths,
                                    const std::vector<pppp::utils::Vector2>& undecimated_path,
                                    const std::vector<double>& undecimated_cumulative_lengths, double head_x,
                                    double time, double end_time, int slider_index,
                                    std::vector<CatchHitObject>* palpable_out = 0,
                                    utils::LegacyRandom* rng = 0) {
        stream.kind = OBJECT_JUICE_STREAM;
        stream.time = time;
        stream.end_time = end_time;
        stream.original_x = head_x;
        stream.x_offset = 0.0;
        stream.distance_to_hyper_dash = 0.0;
        stream.hyper_dash = false;
        stream.slider_index = slider_index;

        bool have_last = false;
        double last_time = 0.0;
        double last_progress = 0.0;

        for (size_t i = 0; i < events.size(); i++) {
            const pppp::SliderEventDescriptor& e = events[i];

            // generate tiny droplets since the last point
            if (have_last) {
                double since_last_tick = static_cast<int>(e.time) - static_cast<int>(last_time);

                if (since_last_tick > 80) {
                    double time_between_tiny = since_last_tick;
                    while (time_between_tiny > 100) time_between_tiny /= 2;

                    // NOLINTNEXTLINE(cert-flp30-c)
                    for (double t = time_between_tiny; t < since_last_tick; t += time_between_tiny) {
                        if (palpable_out) {
                            if (rng) (void)rng->next(-20, 20);
                            continue;
                        }

                        double progress =
                            last_progress + (t / since_last_tick) * (e.path_progress - last_progress);

                        CatchHitObject tiny;
                        tiny.kind = OBJECT_TINY_DROPLET;
                        tiny.time = t + last_time;
                        tiny.end_time = tiny.time;
                        tiny.original_x = head_x + pppp::slider_position_at_undecimated(
                                                       path, cumulative_lengths, undecimated_path,
                                                       undecimated_cumulative_lengths, progress)
                                                       .x;
                        tiny.x_offset = 0.0;
                        tiny.distance_to_hyper_dash = 0.0;
                        tiny.hyper_dash = false;
                        tiny.slider_index = -1;
                        stream.nested.push_back(tiny);
                    }
                }
            }

            have_last = true;
            // this also includes LastTick and this is used for TinyDroplet generation above.
            // this means that the final segment of TinyDroplets are increasingly mistimed where LastTick is
            // being applied.
            last_time = e.time;
            last_progress = e.path_progress;

            if (e.type == pppp::SLIDER_EVENT_LEGACY_LAST_TICK) continue;

            CatchHitObject object;
            object.kind = e.type == pppp::SLIDER_EVENT_TICK ? OBJECT_DROPLET : OBJECT_FRUIT;
            object.time = e.time;
            object.end_time = object.time;
            object.original_x =
                head_x + pppp::slider_position_at_undecimated(path, cumulative_lengths, undecimated_path,
                                                              undecimated_cumulative_lengths, e.path_progress)
                             .x;
            object.x_offset = 0.0;
            object.distance_to_hyper_dash = 0.0;
            object.hyper_dash = false;
            object.slider_index = -1;

            if (palpable_out) {
                if (object.kind == OBJECT_DROPLET && rng) (void)rng->next();
                palpable_out->push_back(object);
            } else {
                stream.nested.push_back(object);
            }
        }
    }
}}} // namespace pppp::fruits::internal
