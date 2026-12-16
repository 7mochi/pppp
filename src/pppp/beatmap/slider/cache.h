// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/beatmap/slider/events.h"
#include "pppp/beatmap/slider/geometry.h"
#include "pppp/beatmap/slider/timing.h"

#include <cstddef>
#include <vector>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace pppp { namespace internal {
    struct CachedSlider {
        std::vector<utils::Vector2> path;
        std::vector<double> cumulative_lengths;
        std::vector<utils::Vector2> undecimated_path;
        std::vector<double> undecimated_cumulative_lengths;

        PreparedSliderTiming timing;
        int slides;
        bool zero_length;

        std::vector<unsigned> normalized_node_sounds;
        std::vector<SliderEventDescriptor> events;
        std::vector<SliderEventDescriptor> catch_events;

        CachedSlider()
            : timing(),
              slides(1),
              zero_length(false) {}
    };
}} // namespace pppp::internal

namespace pppp {
    struct SliderCache {
        Status status;
        std::vector<internal::CachedSlider> sliders;

        SliderCache()
            : status(StatusCode::OK),
              sliders() {}
    };
} // namespace pppp

namespace pppp { namespace internal {
    inline SliderCache* atomic_load_slider_cache(SliderCache*& slot) {
#if defined(__GNUC__) || defined(__clang__)
        return __atomic_load_n(&slot, __ATOMIC_ACQUIRE);
#elif defined(_MSC_VER)
        return static_cast<SliderCache*>(
            _InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&slot), 0, 0));
#else
        return slot;
#endif
    }

    inline SliderCache* atomic_exchange_slider_cache(SliderCache*& slot, SliderCache* desired) {
#if defined(__GNUC__) || defined(__clang__)
        return __atomic_exchange_n(&slot, desired, __ATOMIC_ACQ_REL);
#elif defined(_MSC_VER)
        return static_cast<SliderCache*>(
            _InterlockedExchangePointer(reinterpret_cast<void* volatile*>(&slot), desired));
#else
        SliderCache* previous = slot;
        slot = desired;
        return previous;
#endif
    }

    inline SliderCache* atomic_compare_exchange_slider_cache(SliderCache*& slot, SliderCache* expected,
                                                             SliderCache* desired) {
#if defined(__GNUC__) || defined(__clang__)
        __atomic_compare_exchange_n(&slot, &expected, desired, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
        return expected;
#elif defined(_MSC_VER)
        return static_cast<SliderCache*>(
            _InterlockedCompareExchangePointer(reinterpret_cast<void* volatile*>(&slot), desired, expected));
#else
        if (slot == expected) {
            slot = desired;
            return expected;
        }
        return slot;
#endif
    }

    inline void build_slider_cache(const pppp::Beatmap& map, SliderCache& cache) {
        cache.status = Status(StatusCode::OK);
        cache.sliders.resize(map.sliders.size());

        CurveBuffers buffers;
        for (size_t i = 0; i < map.sliders.size(); ++i) {
            CachedSlider& cached = cache.sliders[i];
            if (!prepare_slider_path(map.sliders[i], map.format_version, cached.path,
                                     cached.cumulative_lengths, cached.undecimated_path,
                                     cached.undecimated_cumulative_lengths, buffers)) {
                cache.status = Status(StatusCode::SLIDER_PATH);
                return;
            }
        }

        SliderTimingState timing_state;
        timing_state.reset(map);
        for (size_t i = 0; i < map.hit_objects.size(); ++i) {
            const HitObject& object = map.hit_objects[i];
            if (object.slider < 0 || static_cast<size_t>(object.slider) >= map.sliders.size()) continue;

            CachedSlider& cached = cache.sliders[object.slider];
            const Slider& slider = map.sliders[object.slider];
            const double distance =
                cached.cumulative_lengths.empty() ? 0.0 : cached.cumulative_lengths.back();
            cached.timing = timing_state.prepare(object, slider, distance);

            int slides = slider.slides;
            const std::vector<unsigned>* node_sounds = 0;
            std::vector<unsigned> normalized;
            prepared_slider_nodes(object, slider, distance, slides, node_sounds, normalized);

            cached.slides = slides;
            cached.zero_length = utils::almost_equals(distance, 0.0);
            if (cached.zero_length) cached.normalized_node_sounds.swap(normalized);
        }

        size_t remaining = 1u << 20;
        bool events_ok = true;
        for (size_t i = 0; i < map.hit_objects.size(); ++i) {
            const HitObject& object = map.hit_objects[i];
            if (object.slider < 0 || static_cast<size_t>(object.slider) >= map.sliders.size()) continue;

            CachedSlider& cached = cache.sliders[object.slider];
            if (!build_slider_events(object, cached.timing.timing, cached.timing.timing.span_duration,
                                     cached.path, cached.cumulative_lengths,
                                     cached.timing.timing.tick_distance, remaining, cached.events)) {
                events_ok = false;
                continue;
            }

            if (uses_catch_slider_events(cached.timing.timing) &&
                !build_slider_events(object, cached.timing.timing, cached.timing.timing.catch_span_duration,
                                     cached.path, cached.cumulative_lengths,
                                     cached.timing.timing.catch_tick_distance, remaining,
                                     cached.catch_events)) {
                cached.catch_events.clear();
                events_ok = false;
            }
        }

        if (!events_ok) cache.status = Status(StatusCode::ALLOCATION);
    }

    inline Status ensure_slider_cache(SliderCache*& slot, const pppp::Beatmap& map, const SliderCache*& out) {
        SliderCache* cache = atomic_load_slider_cache(slot);
        if (!cache) {
            SliderCache* fresh = new SliderCache();
            build_slider_cache(map, *fresh);
            SliderCache* previous = atomic_compare_exchange_slider_cache(slot, 0, fresh);
            if (previous) {
                delete fresh;
                cache = previous;
            } else {
                cache = fresh;
            }
        }

        out = cache;
        return cache->status;
    }

    inline void invalidate_slider_cache(SliderCache*& slot) {
        SliderCache* old = atomic_exchange_slider_cache(slot, 0);
        delete old;
    }

    inline const std::vector<unsigned>&
    cached_slider_node_sounds(const pppp::Beatmap& map, size_t slider_index, const CachedSlider& cached) {
        return cached.zero_length ? cached.normalized_node_sounds : map.sliders[slider_index].node_sounds;
    }
}} // namespace pppp::internal
