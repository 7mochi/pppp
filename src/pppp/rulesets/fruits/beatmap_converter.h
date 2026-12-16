// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap/beatmap_converter.h"
#include "pppp/beatmap/legacy_hit_object_type.h"
#include "pppp/beatmap/slider/cache.h"
#include "pppp/rulesets/fruits/beatmap.h"
#include "pppp/rulesets/fruits/object/banana_shower.h"
#include "pppp/rulesets/fruits/object/juice_stream.h"
#include "pppp/slider_event.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/math.h"

#include <cstddef>
#include <vector>

namespace pppp { namespace fruits { namespace internal {
    /// Flattens a juice stream's / banana shower's nested objects into `out`, in order.
    inline void flatten(std::vector<CatchHitObject*>& out, std::vector<CatchHitObject>& objects) {
        for (size_t i = 0; i < objects.size(); i++) {
            out.push_back(&objects[i]);
            flatten(out, objects[i].nested);
        }
    }

    inline Status convert(CatchBeatmap& pb, const pppp::Beatmap& beatmap,
                          const pppp::ObjectConverted<CatchHitObject>& object_converted =
                              pppp::ObjectConverted<CatchHitObject>()) {
        pb.objects.reserve(beatmap.hit_objects.size());

        const pppp::SliderCache* cache_ptr = 0;
        const Status cache_status = beatmap.ensure_slider_cache(cache_ptr);
        if (!cache_status.ok()) return cache_status;

        const pppp::SliderCache& cache = *cache_ptr;
        for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
            const pppp::HitObject& ho = beatmap.hit_objects[i];
            const size_t first = pb.objects.size();

            if (ho.slider >= 0 && static_cast<size_t>(ho.slider) < beatmap.sliders.size()) {
                const pppp::internal::CachedSlider& cached = cache.sliders[ho.slider];
                const std::vector<pppp::SliderEventDescriptor>& events =
                    cached.catch_events.empty() ? cached.events : cached.catch_events;

                // prior to v8, speed multipliers don't adjust for how many ticks are generated over the same
                // distance. this results in more (or less) ticks being generated in <v8 maps for the same
                // time duration.
                pb.objects.push_back(CatchHitObject());
                create_juice_stream(pb.objects.back(), events, cached.path, cached.cumulative_lengths,
                                    cached.undecimated_path, cached.undecimated_cumulative_lengths,
                                    utils::clamp(static_cast<double>(ho.position.x), 0.0, PLAYFIELD_WIDTH),
                                    ho.start_time, cached.timing.end_time, static_cast<int>(ho.slider));
            } else if ((ho.type & (pppp::SPINNER | pppp::HOLD)) != 0) {
                pb.objects.push_back(CatchHitObject());
                create_banana_shower(pb.objects.back(), ho.start_time, ho.end_time);
            } else {
                CatchHitObject fruit;
                fruit.kind = OBJECT_FRUIT;
                fruit.time = ho.start_time;
                fruit.end_time = fruit.time;
                fruit.original_x = ho.position.x;
                fruit.x_offset = 0.0;
                fruit.distance_to_hyper_dash = 0.0;
                fruit.hyper_dash = false;
                fruit.slider_index = -1;
                pb.objects.push_back(fruit);
            }

            if (object_converted.invoke != 0) {
                object_converted.invoke(i, pb.objects.size() > first ? &pb.objects[first] : 0,
                                        pb.objects.size() - first, object_converted.context);
            }
        }

        flatten(pb.all_objects, pb.objects);
        return StatusCode::OK;
    }
}}} // namespace pppp::fruits::internal
