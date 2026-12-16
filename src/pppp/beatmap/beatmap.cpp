// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/beatmap.h"

#include "pppp/beatmap/slider/cache.h"
#include "pppp/parser.h"

namespace pppp {
    Beatmap::Beatmap()
        : cache(0) {
        clear();
    }

    Beatmap::~Beatmap() { internal::invalidate_slider_cache(cache); }

    void Beatmap::clear() {
        internal::invalidate_slider_cache(cache);
        format_version = 14;
        countdown = 1;
        mode = 0;
        stack_leniency = 0.7f;
        sample_set = SampleSet::NORMAL;
        distance_spacing = 1;
        beat_divisor = 4;
        grid_size = 0;
        timeline_zoom = 1;
        beatmap_id = -1;

        difficulty.drain_rate = 5;
        difficulty.circle_size = 5;
        difficulty.overall_difficulty = 5;
        difficulty.approach_rate = 5;
        difficulty.slider_multiplier = 1.4;
        difficulty.slider_tick_rate = 1.0;

        title.clear();
        artist.clear();
        version.clear();
        bookmarks.clear();
        background.clear();
        video.clear();
        velocity_presets.clear();

        hit_objects.clear();
        sliders.clear();
        timing_points.clear();
        combo_colours.clear();
        breaks.clear();
    }

    Status Beatmap::load_file(const char* path, Client::Value client) {
        return decode_file(path, client, *this);
    }

    Status Beatmap::load_buffer(const void* data, size_t size, Client::Value client) {
        return decode_buffer(data, size, client, *this);
    }

    void Beatmap::invalidate_cache() { internal::invalidate_slider_cache(cache); }

    Status Beatmap::ensure_slider_cache(const SliderCache*& out) const {
        return internal::ensure_slider_cache(cache, *this, out);
    }
} // namespace pppp
