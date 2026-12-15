// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/beatmap/slider/events.h"
#include "pppp/beatmap/slider/geometry.h"
#include "pppp/isa/parser/engine.h"
#include "pppp/status.h"
#include "pppp/utils/math/precision.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <vector>

namespace pppp {
    struct BreakEarlier {
        bool operator()(const pppp::BreakPeriod& a, const pppp::BreakPeriod& b) const {
            return a.start_time < b.start_time;
        }
    };

    struct HitObjectEarlier {
        bool operator()(const pppp::HitObject& a, const pppp::HitObject& b) const {
            return a.start_time < b.start_time;
        }
    };

    inline void finalize_stable_breaks(pppp::Beatmap& out) {
        std::vector<pppp::BreakPeriod> kept;
        for (size_t i = 0; i < out.breaks.size(); ++i)
            if (out.breaks[i].end_time - out.breaks[i].start_time >= 650.0) kept.push_back(out.breaks[i]);

        std::stable_sort(kept.begin(), kept.end(), BreakEarlier());
        out.breaks.swap(kept);
    }

    inline void finalize_objects(pppp::Beatmap& out) {
        bool objects_ordered = true;
        for (size_t i = 1; i < out.hit_objects.size(); ++i)
            if (out.hit_objects[i].start_time < out.hit_objects[i - 1].start_time) {
                objects_ordered = false;
                break;
            }

        if (!objects_ordered)
            std::stable_sort(out.hit_objects.begin(), out.hit_objects.end(), HitObjectEarlier());

        size_t next_object = 0;
        for (size_t b = 0; b < out.breaks.size(); ++b) {
            size_t low = next_object;
            size_t high = out.hit_objects.size();
            while (low < high) {
                const size_t middle = low + (high - low) / 2;
                if (out.breaks[b].end_time < out.hit_objects[middle].start_time) high = middle;
                else low = middle + 1;
            }

            next_object = low;
            if (next_object == out.hit_objects.size()) break;

            out.hit_objects[next_object].new_combo = true;
        }
    }

    inline Status finalize_slider_paths(Beatmap& out) {
        internal::set_slider_paths(out);
        for (size_t i = 0; i < out.sliders.size(); ++i)
            if (out.sliders[i].path.empty()) return Status(StatusCode::SLIDER_PATH);

        return Status(StatusCode::OK);
    }

    inline Status finalize_slider_objects(Beatmap& out) {
        if (!internal::set_slider_events(out)) return Status(StatusCode::ALLOCATION);

        for (size_t index = 0; index < out.hit_objects.size(); ++index) {
            HitObject& object = out.hit_objects[index];
            if (object.slider < 0) continue;

            object.duration = object.end_time - object.start_time;
            Slider& slider = out.sliders[object.slider];
            const double distance =
                slider.cumulative_lengths.empty() ? 0.0 : slider.cumulative_lengths.back();
            if (utils::almost_equals(distance, 0.0)) {
                const int nodes = slider.slides + 1;
                const unsigned first = slider.node_sounds.empty() ? object.hitsound : slider.node_sounds[0];
                const unsigned last = static_cast<size_t>(nodes - 1) < slider.node_sounds.size()
                                          ? slider.node_sounds[static_cast<size_t>(nodes - 1)]
                                          : object.hitsound;
                slider.slides = 1;
                slider.node_sounds.clear();
                slider.node_sounds.push_back(first);
                slider.node_sounds.push_back(last);
            }
        }

        return Status(StatusCode::OK);
    }

    inline Status decode_buffer(const void* data, size_t size, Client::Value client, Beatmap& out) {
        if (!data) return Status(StatusCode::INVALID_ARGUMENT);

        const Status status = isa::parser::get_active_implementation()->parse_document(
            static_cast<const char*>(data), size, client, out);
        if (!status.ok()) return status;

        if (client == Client::STABLE) finalize_stable_breaks(out);
        finalize_objects(out);
        const Status paths = finalize_slider_paths(out);

        if (!paths.ok()) return paths;

        return finalize_slider_objects(out);
    }

    inline Status decode_file(const char* path, Client::Value client, Beatmap& out) {
        if (!path) return Status(StatusCode::INVALID_ARGUMENT);

        std::FILE* file = std::fopen(path, "rb");
        if (!file) return Status(StatusCode::PARSE);

        std::vector<char> data;
        char chunk[4096];
        size_t got = 0;
        while ((got = std::fread(chunk, 1, sizeof(chunk), file)) > 0)
            data.insert(data.end(), chunk, chunk + got);

        const bool read_failed = std::ferror(file) != 0;
        std::fclose(file);
        if (read_failed) return Status(StatusCode::PARSE);

        const char* begin = data.empty() ? "" : &data[0];

        return decode_buffer(begin, data.size(), client, out);
    }
} // namespace pppp
