// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h"
#include "pppp/parse.h"
#include "pppp/slider_event.h"
#include "pppp/status.h"
#include "pppp/timing.h"
#include "pppp/utils/vector2.h"

#include <cstddef>
#include <vector>

namespace pppp {
    struct SliderCache;

    /// A representation of all top-level difficulty settings for a beatmap.
    struct BeatmapDifficulty {
        /// The drain rate of the associated beatmap.
        float drain_rate;

        /// The circle size of the associated beatmap.
        float circle_size;

        /// The overall difficulty of the associated beatmap.
        float overall_difficulty;

        /// The approach rate of the associated beatmap.
        float approach_rate;

        /// The base slider velocity of the associated beatmap.
        /// This was known as "SliderMultiplier" in the .osu format and stable editor.
        double slider_multiplier;

        /// The slider tick rate of the associated beatmap.
        double slider_tick_rate;
    };

    /// The type of one path segment of a slider.
    enum SliderPathType {
        SLIDER_PATH_LINEAR,
        SLIDER_PATH_PERFECT_CURVE,
        SLIDER_PATH_BEZIER,
        SLIDER_PATH_CATMULL
    };

    /// The sample bank; `NONE` is the legacy zero, a timing point then uses the beatmap default.
    struct SampleSet {
        enum Value { NONE = 0, NORMAL = 1, SOFT = 2, DRUM = 3 };
    };

    /// One path segment of a slider. It indexes into the slider's `control_points`, which include
    /// the slider head as point 0. Adjacent segments may share the boundary point.
    struct SliderSegment {
        SliderPathType type;
        int degree; // only for B<degree>
        size_t first_point;
        size_t point_count;
    };

    struct Slider {
        int slides;
        double expected_length;

        /// One entry per node, head first (the head, then the repeats, then the tail): the
        /// parsed edge-sounds list padded with the object's hitsound to `slides + 1`
        /// entries; entries beyond the node count are kept as parsed.
        std::vector<unsigned> node_sounds;
        std::vector<pppp::utils::Vector2> control_points;

        /// The whole-path curve type, set as the reference sets `Slider::curve_type`
        /// (segments ? first_curve_type : current_curve_type): the path's first letter for
        /// a v128+ file, the decoded last one-character token type below that. `calculate_slider_path`
        /// evaluates the implicit pieces with it when `segments` is empty.
        SliderPathType curve_type;

        /// The path segments so the path can be rebuilt after mods. Transforms change
        /// `control_points` but not `segments`. Empty means the v128 implicit path
        /// (no mid-list curve letter): the geometry applies the reference's
        /// repeated-control-point split to it. A pre-v128 slider always has one segment.
        std::vector<SliderSegment> segments;
    };

    /// A HitObject describes an object in a Beatmap.
    struct HitObject {
        pppp::utils::Vector2 position;
        unsigned type;
        unsigned hitsound;

        /// The time at which the HitObject starts.
        double start_time;

        /// The time at which the HitObject ends.
        double end_time;

        /// The duration of the HitObject.
        double duration;

        bool new_combo;
        int combo_offset;
        int slider;
    };

    struct TimingPoint {
        double time;

        /// The beat length at this control point.
        double beat_length;

        /// The time signature at this control point.
        int meter;

        SampleSet::Value sample_set;
        int sample_index;
        int volume;

        bool uninherited;
        unsigned effects;
    };

    /// A parsed beatmap.
    class Beatmap {
    public:
        /// The .osu file format version.
        int format_version;
        int countdown;
        /// The beatmap's ruleset ID.
        int mode;
        /// The beatmap's stack leniency.
        float stack_leniency;
        SampleSet::Value sample_set;

        /// The beatmap's online ID.
        pppp_int64 beatmap_id;
        /// The beatmap title.
        std::vector<char> title;
        /// The beatmap artist.
        std::vector<char> artist;
        /// The beatmap difficulty name.
        std::vector<char> version;
        std::vector<char> bookmarks;
        std::vector<char> background;
        std::vector<char> video;

        double distance_spacing;
        int beat_divisor;
        int grid_size;
        double timeline_zoom;
        std::vector<double> velocity_presets;

        /// The beatmap's difficulty settings.
        BeatmapDifficulty difficulty;
        std::vector<HitObject> hit_objects;
        std::vector<Slider> sliders;
        std::vector<TimingPoint> timing_points;
        std::vector<unsigned> combo_colours;

        std::vector<BreakPeriod> breaks;

        Beatmap();
        ~Beatmap();

        void clear();

        /// Loads the .osu file at `path`, replacing the current contents.
        Status load_file(const char* path, Client::Value client = Client::LAZER);

        /// Decodes `size` bytes of .osu text at `data`, replacing the current contents.
        Status load_buffer(const void* data, size_t size, Client::Value client = Client::LAZER);

        /// Discards cached slider data. Call after editing the parsed fields.
        void invalidate_cache();

        /// Returns cached slider data, building it if needed.
        Status ensure_slider_cache(const SliderCache*& out) const;

    private:
        /// Parsed fields must not be edited while a calculation is in flight.
        mutable SliderCache* cache;

        Beatmap(const Beatmap&);
        Beatmap& operator=(const Beatmap&);
    };
} // namespace pppp
