// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/beatmap/beatmap_converter.h"
#include "pppp/beatmap/control_points/control_point_info.h"
#include "pppp/beatmap/legacy_hit_object_type.h"
#include "pppp/beatmap/slider/geometry.h"
#include "pppp/beatmap/slider/timing.h"
#include "pppp/rulesets/taiko/beatmap.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/math/precision.h"

#include <algorithm>
#include <limits>

namespace pppp { namespace taiko { namespace internal {
    /// A speed multiplier applied globally to osu!taiko.
    /// @remarks osu! is generally slower than taiko, so a factor was historically added to increase
    /// speed for converts. This must be used everywhere slider length or beat length is used in
    /// taiko.
    ///
    /// Of note, this has never been exposed to the end user, and is considered a hidden internal
    /// multiplier.
    const double VELOCITY_MULTIPLIER = 1.399999976158142;
    /// Base osu! slider scoring distance.
    const double OSU_BASE_SCORING_DISTANCE = 100.0;

    namespace control_points = ::pppp::control_points;

    inline double precision_adjusted_beat_length(double slider_velocity, double beat_length) {
        double slider_velocity_as_beat_length = -100.0 / slider_velocity;

        // Note: In stable, the division occurs on floats, but with compiler optimisations turned on
        // actually seems to occur on doubles via some .NET black magic (possibly inlining?).
        double bpm_multiplier = 1.0;
        if (slider_velocity_as_beat_length < 0) {
            double clamped = utils::f32(-slider_velocity_as_beat_length);
            if (clamped < 10.0) clamped = 10.0;
            if (clamped > 10000.0) clamped = 10000.0;
            bpm_multiplier = clamped / 100.0;
        }
        return beat_length * bpm_multiplier;
    }

    inline double slider_velocity_at(const std::vector<control_points::DifficultyControlPoint>& points,
                                     double time) {
        double velocity = 1.0;
        for (size_t i = 0; i < points.size(); i++) {
            if (points[i].time > time) break;
            velocity = points[i].slider_velocity();
        }
        return velocity;
    }

    inline bool should_convert_slider_to_hits(
        const pppp::Beatmap& beatmap, const control_points::ControlPointInfo& info,
        const std::vector<control_points::DifficultyControlPoint>& difficulty_points,
        bool is_for_current_ruleset, const pppp::HitObject& ho, const pppp::Slider& slider, int slides_in,
        int* taiko_duration, double* tick_spacing) {
        // DO NOT CHANGE OR REFACTOR ANYTHING IN HERE WITHOUT TESTING AGAINST _ALL_ BEATMAPS.
        // Some of these calculations look redundant, but they are not - extremely small floating point
        // errors are introduced to maintain 1:1 compatibility with stable.
        // Rounding cannot be used as an alternative since the error deltas have been observed to be
        // between 1e-2 and 1e-6.

        // The true distance, accounting for any repeats. This ends up being the drum roll distance later
        int spans = slides_in > 0 ? slides_in : 1;
        double distance = slider.expected_length;

        // Do not combine the following two lines!
        distance *= VELOCITY_MULTIPLIER;
        distance *= spans;

        const control_points::TimingControlPoint* timing = info.timing_point_at(ho.start_time);
        double timing_beat_length = timing != 0 ? timing->beat_length() : control_points::DEFAULT_BEAT_LENGTH;

        double slider_velocity = slider_velocity_at(difficulty_points, ho.start_time);
        double beat_length = precision_adjusted_beat_length(slider_velocity, timing_beat_length);

        double slider_scoring_point_distance = OSU_BASE_SCORING_DISTANCE *
                                               (beatmap.difficulty.slider_multiplier * VELOCITY_MULTIPLIER) /
                                               beatmap.difficulty.slider_tick_rate;

        // The velocity and duration of the taiko hit object - calculated as the velocity of a drum roll.
        double taiko_velocity = slider_scoring_point_distance * beatmap.difficulty.slider_tick_rate;
        *taiko_duration = static_cast<int>(distance / taiko_velocity * beat_length);

        if (is_for_current_ruleset) {
            *tick_spacing = 0.0;
            return false;
        }

        double osu_velocity = taiko_velocity * (utils::f32(1000.0) / beat_length);

        // osu-stable always uses the speed-adjusted beatlength to determine the osu! velocity, but only
        // uses it for conversion if beatmap version < 8
        if (beatmap.format_version >= 8) beat_length = timing_beat_length;

        // If the drum roll is to be split into hit circles, assume the ticks are 1/8 spaced within the
        // duration of one beat
        *tick_spacing = std::min(beat_length / beatmap.difficulty.slider_tick_rate,
                                 static_cast<double>(*taiko_duration) / spans);

        return *tick_spacing > 0 && distance / osu_velocity * 1000.0 < 2.0 * beat_length;
    }

    inline Status convert(TaikoBeatmap& pb, const pppp::Beatmap& beatmap,
                          const pppp::ObjectConverted<TaikoHitObject>& object_converted) {
        pb = TaikoBeatmap();
        pb.overall_difficulty = beatmap.difficulty.overall_difficulty;
        pb.drain_rate = beatmap.difficulty.drain_rate;
        pb.slider_multiplier = beatmap.difficulty.slider_multiplier;
        pb.is_convert = beatmap.mode == 0;
        const bool is_for_current_ruleset = beatmap.mode == 1;

        control_points::ControlPointInfo original;
        original.build(beatmap);
        pb.info = original.deep_clone();

        pppp::internal::CurveBuffers curve_buffers;
        std::vector<pppp::utils::Vector2> path;
        std::vector<double> cumulative_lengths;
        std::vector<pppp::utils::Vector2> undecimated_path;
        std::vector<double> undecimated_cumulative_lengths;
        std::vector<unsigned> normalized_node_sounds;

        for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
            const pppp::HitObject& ho = beatmap.hit_objects[i];
            const size_t first = pb.objects.size();

            // Old osu! used hit sounding to determine various hit type information
            if (ho.slider >= 0 && static_cast<size_t>(ho.slider) < beatmap.sliders.size()) {
                const pppp::Slider& slider = beatmap.sliders[ho.slider];
                if (!pppp::internal::prepare_slider_path(slider, beatmap.format_version, path,
                                                         cumulative_lengths, undecimated_path,
                                                         undecimated_cumulative_lengths, curve_buffers)) {
                    return Status(StatusCode::SLIDER_PATH);
                }

                const double distance = cumulative_lengths.empty() ? 0.0 : cumulative_lengths.back();
                int slides = slider.slides;
                const std::vector<unsigned>* node_sounds = 0;
                pppp::internal::prepared_slider_nodes(ho, slider, distance, slides, node_sounds,
                                                      normalized_node_sounds);
                int taiko_duration = 0;
                double tick_spacing = 0.0;

                if (should_convert_slider_to_hits(beatmap, pb.info, pb.info.difficulty_points,
                                                  is_for_current_ruleset, ho, slider, slides, &taiko_duration,
                                                  &tick_spacing)) {
                    size_t node_count = static_cast<size_t>(slides > 0 ? slides : 1) + 1;
                    size_t node = 0;

                    for (double j = ho.start_time; j <= ho.start_time + taiko_duration + tick_spacing / 8.0;
                         // NOLINTNEXTLINE(cert-flp30-c)
                         j += tick_spacing) {
                        unsigned sound = node < node_sounds->size() ? (*node_sounds)[node] : ho.hitsound;

                        TaikoHitObject out;
                        out.kind = OBJECT_HIT;
                        out.type = TaikoHitObject::hit_type_of(sound);
                        out.time = j;
                        out.duration = 0.0;
                        out.is_strong = (sound & HIT_SOUND_FINISH) != 0;
                        pb.objects.push_back(out);

                        node = (node + 1) % node_count;

                        if (utils::almost_equals(0.0, tick_spacing)) break;
                    }
                } else {
                    TaikoHitObject out;
                    out.kind = OBJECT_DRUM_ROLL;
                    out.type = HIT_TYPE_CENTRE;
                    out.time = ho.start_time;
                    out.duration = taiko_duration;
                    out.is_strong = (ho.hitsound & HIT_SOUND_FINISH) != 0;
                    pb.objects.push_back(out);
                }
            } else if ((ho.type & (pppp::SPINNER | pppp::HOLD)) != 0) {
                TaikoHitObject out;
                out.kind = OBJECT_SWELL;
                out.type = HIT_TYPE_CENTRE;
                out.time = ho.start_time;
                out.duration = ho.duration;
                out.is_strong = false;
                pb.objects.push_back(out);
            } else {
                TaikoHitObject out;
                out.kind = OBJECT_HIT;
                out.type = TaikoHitObject::hit_type_of(ho.hitsound);
                out.time = ho.start_time;
                out.duration = 0.0;
                out.is_strong = (ho.hitsound & HIT_SOUND_FINISH) != 0;
                pb.objects.push_back(out);
            }

            if (object_converted.invoke != 0) {
                object_converted.invoke(i, pb.objects.size() > first ? &pb.objects[first] : 0,
                                        pb.objects.size() - first, object_converted.context);
            }
        }

        for (size_t i = 1; i < pb.objects.size(); i++) {
            if (!(pb.objects[i - 1].time <= pb.objects[i].time)) {
                std::vector<TaikoHitObject> sorted =
                    utils::from(pb.objects).order_by(utils::bind(&TaikoHitObject::time, utils::_1)).to_list();
                pb.objects.swap(sorted);
                break;
            }
        }

        if (beatmap.mode == 0) {
            // Post processing step to transform standard slider velocity changes into scroll speed changes
            double last_scroll_speed = 1;

            for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
                const pppp::HitObject& ho = beatmap.hit_objects[i];
                if (ho.slider < 0) continue;

                double next_scroll_speed = slider_velocity_at(pb.info.difficulty_points, ho.start_time);
                const control_points::EffectControlPoint* current_effect_point =
                    pb.info.effect_point_at(ho.start_time);

                if (!utils::almost_equals(last_scroll_speed, next_scroll_speed,
                                          std::numeric_limits<double>::denorm_min())) {
                    control_points::EffectControlPoint effect_point(
                        ho.start_time, current_effect_point != 0 && current_effect_point->kiai_mode);
                    effect_point.set_scroll_speed(last_scroll_speed = next_scroll_speed);
                    pb.info.add(ho.start_time, effect_point);
                }
            }
        }

        if (beatmap.mode == 3) {
            // Post processing step to transform mania hit objects with the same start time into strong hits
            const std::vector<utils::Grouping<double, TaikoHitObject> > groups =
                utils::from(pb.objects).group_by(utils::bind(&TaikoHitObject::time, utils::_1)).to_list();

            std::vector<TaikoHitObject> firsts;
            for (size_t i = 0; i < groups.size(); i++) {
                TaikoHitObject first = groups[i].elements[0];
                if (groups[i].elements.size() > 1 && first.kind != OBJECT_SWELL) first.is_strong = true;
                firsts.push_back(first);
            }
            pb.objects.swap(firsts);
        }

        // TODO: stable makes the last tick of a drumroll non-required when the next object is too close.
        // This probably needs to be reimplemented:
        //
        // List<HitObject> hitobjects = hitObjectManager.hitObjects;
        // int ind = hitobjects.IndexOf(this);
        // if (i < hitobjects.Count - 1 && hitobjects[i + 1].HittableStartTime - (EndTime + (int)TickSpacing)
        // <= (int)TickSpacing)
        //     lastTickHittable = false;
        return StatusCode::OK;
    }
}}} // namespace pppp::taiko::internal
