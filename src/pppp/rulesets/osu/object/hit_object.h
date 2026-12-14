// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/slider_event.h"
#include "pppp/utils/math/difficulty_range.h"
#include "pppp/utils/vector2.h"

#include <algorithm>
#include <vector>

namespace pppp { namespace osu { namespace internal {
    /// The radius of hit objects (ie. the radius of a HitCircle).
    const double OBJECT_RADIUS = 64.0;

    /// Minimum preempt time at AR=10.
    const double PREEMPT_MIN = 450.0;

    /// Median preempt time at AR=5.
    const double PREEMPT_MID = 1200.0;

    /// Maximum preempt time at AR=0.
    const double PREEMPT_MAX = 1800.0;

    const pppp::utils::DifficultyRange PREEMPT_RANGE(PREEMPT_MAX, PREEMPT_MID, PREEMPT_MIN);

    struct OsuHitObject {
        unsigned type;
        double time;
        double end_time;
        double duration;
        pppp::utils::Vector2 position;
        bool new_combo;
        int combo_offset;
        int combo_index;
        int index_in_current_combo;
        bool last_in_combo;
        bool kiai;
        int stack_height;
        double time_preempt;
        double time_fade_in;
        int slider;

        static bool is_slider_type(unsigned type_in) { return (type_in & 2) != 0; }
        static bool is_spinner_type(unsigned type_in) { return (type_in & 8) != 0; }

        static double time_preempt_for_ar(double ar) {
            return utils::difficulty_range_int(static_cast<float>(ar), PREEMPT_RANGE);
        }
        static double time_fade_in_for_preempt(double preempt) {
            return 400.0 * std::min(1.0, preempt / PREEMPT_MIN);
        }

        /// Calculates scale from a CS value, with the fudge that was historically applied to the osu!
        /// ruleset.
        static double calculate_scale_from_cs(double cs) {
            // The following comment is copied verbatim from osu-stable:
            //
            //   Builds of osu! up to 2013-05-04 had the gamefield being rounded down, which caused incorrect
            //   radius calculations in widescreen cases. This ratio adjusts to allow for old replays to work
            //   post-fix, which in turn increases the lenience for all plays, but by an amount so small it
            //   should only be effective in replays.
            //
            // To match expectations of gameplay we need to apply this multiplier to circle scale. It's weird
            // but is what it is. It works out to under 1 game pixel and is generally not meaningful to
            // gameplay, but is to replay playback accuracy.
            const float broken_gamefield_rounding_allowance = 1.00041f;

            double range = utils::difficulty_range(static_cast<float>(cs));
            float scale = static_cast<float>(1.0f - 0.7f * range) / 2 * broken_gamefield_rounding_allowance;
            return scale;
        }

        static double calculate_radius(double cs) { return OBJECT_RADIUS * calculate_scale_from_cs(cs); }
    };

    struct PlayableSlider {
        unsigned owner_object;
        int slides;
        double length;
        std::vector<pppp::utils::Vector2> control_points;
        std::vector<pppp::SliderSegment> segments;
        /// The whole-path curve type the geometry uses when `segments` is empty
        /// (fosu's `Slider::curve_type`); `calculate_slider_path` takes it as a parameter.
        pppp::SliderPathType curve_type;
        std::vector<pppp::utils::Vector2> path;
        std::vector<double> cumulative_lengths;
        std::vector<pppp::SliderEventDescriptor> events;

        // Difficulty calculations may borrow immutable slider geometry from the source beatmap.
        // The source must outlive the playable beatmap; geometry-changing mods use owned copies.
        // Borrowing is a wholesale, all-of-geometry contract: the `owns_geometry` flag states
        // which mode this slider is in, so container emptiness never decides ownership.
        const pppp::Slider* borrowed_geometry;

        /// True when the owned vectors above hold this slider's geometry. Task 8's converter
        /// sets it when it copies geometry or rebuilds a path for a mod, and leaves it false
        /// when the geometry is borrowed wholesale from `borrowed_geometry`.
        bool owns_geometry;

        PlayableSlider()
            : owner_object(0),
              slides(0),
              length(0.0),
              curve_type(pppp::SLIDER_PATH_BEZIER),
              borrowed_geometry(0),
              owns_geometry(false) {}

        /// The accessors answer from the borrowed source slider only while the playable slider
        /// borrows wholesale; once `owns_geometry` is set, the owned vectors win even if empty.
        bool borrows_geometry() const { return borrowed_geometry && !owns_geometry; }

        const std::vector<pppp::utils::Vector2>& path_vertices() const {
            return borrows_geometry() ? borrowed_geometry->path : path;
        }

        const std::vector<double>& path_lengths() const {
            return borrows_geometry() ? borrowed_geometry->cumulative_lengths : cumulative_lengths;
        }

        const std::vector<pppp::SliderEventDescriptor>& slider_events() const {
            return borrows_geometry() ? borrowed_geometry->events : events;
        }

        const std::vector<pppp::SliderSegment>& slider_segments() const {
            return borrows_geometry() ? borrowed_geometry->segments : segments;
        }

        pppp::SliderPathType slider_curve_type() const {
            return borrows_geometry() ? borrowed_geometry->curve_type : curve_type;
        }
    };
}}} // namespace pppp::osu::internal
