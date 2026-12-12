// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/beatmap/beatmap_converter.h"
#include "pppp/beatmap/control_points/control_point_info.h"
#include "pppp/beatmap/legacy_hit_object_type.h"
#include "pppp/mods.h"
#include "pppp/rulesets/osu/object/hit_object.h"
#include "pppp/rulesets/osu/object/playfield.h"
#include "pppp/slider_geometry.h"
#include "pppp/slider_path.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/vector2.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace pppp { namespace osu { namespace internal {
    struct OsuBeatmap {
        const pppp::Beatmap* source;
        int format_version;
        float stack_leniency;
        float circle_size;
        float approach_rate;
        float overall_difficulty;
        float drain_rate;
        double clock_rate;
        std::vector<OsuHitObject> objects;
        std::vector<PlayableSlider> sliders;
        pppp::control_points::ControlPointInfo info;
        std::vector<pppp::BreakPeriod> breaks;

        OsuBeatmap()
            : source(0),
              format_version(14),
              stack_leniency(0.7),
              circle_size(5.0),
              approach_rate(5.0),
              overall_difficulty(5.0),
              drain_rate(5.0),
              clock_rate(1.0) {}
    };

    namespace control_points = ::pppp::control_points;

    inline utils::Vector2 slider_position_at(const PlayableSlider& slider, double progress) {
        return pppp::slider_position_at(slider.path_vertices(), slider.path_lengths(), progress);
    }

    inline double object_radius(const OsuBeatmap& pb) {
        return OsuHitObject::calculate_radius(pb.circle_size);
    }

    inline const control_points::TimingControlPoint* timing_point_at(const OsuBeatmap& pb, double time) {
        return pb.info.timing_point_at(time);
    }

    inline bool kiai_at(const OsuBeatmap& pb, double time) {
        const control_points::EffectControlPoint* ep = pb.info.effect_point_at(time);
        return ep ? ep->kiai_mode : false;
    }

    inline void set_control_point(utils::Vector2& current, utils::Vector2 value) {
        if (value.x == current.x && value.y == current.y) return;
        current = value;
    }

    inline utils::Vector2 object_end_position(const OsuBeatmap& pb, size_t object_index) {
        const OsuHitObject& ho = pb.objects[object_index];
        if (ho.slider < 0) return ho.position;

        const PlayableSlider& sl = pb.sliders[ho.slider];
        for (size_t e = 0; e < sl.slider_events().size(); e++)
            if (sl.slider_events()[e].type == pppp::SLIDER_EVENT_TAIL)
                return ho.position + sl.slider_events()[e].position;
        return ho.position + slider_position_at(sl, sl.slides % 2);
    }

    inline double last_object_time(const OsuBeatmap& pb) {
        if (pb.objects.empty()) return 0.0;

        return utils::from(pb.objects).max(utils::bind(&OsuHitObject::end_time, utils::_1));
    }

    inline int max_combo(const OsuBeatmap& pb) {
        int combo = 0;
        for (size_t i = 0; i < pb.objects.size(); i++) {
            const OsuHitObject& ho = pb.objects[i];
            if (ho.slider >= 0) {
                const std::vector<pppp::SliderEventDescriptor>& events =
                    pb.sliders[ho.slider].slider_events();
                for (size_t j = 0; j < events.size(); j++)
                    if (events[j].type != pppp::SLIDER_EVENT_LEGACY_LAST_TICK) combo++;
            } else {
                combo++;
            }
        }
        return combo;
    }

    inline bool can_recompute_sliders(const OsuBeatmap& pb) { return true; }

    // Rebuilds the path from the slider's own `control_points` (head at index 0) and
    // `segments` through the selected engine, then refreshes the event positions,
    // as the reference `slider_recompute` does.
    inline Status slider_recompute(OsuBeatmap& pb, size_t slider_index) {
        if (slider_index >= pb.sliders.size()) return Status(StatusCode::INVALID_ARGUMENT);

        PlayableSlider& sl = pb.sliders[slider_index];

        // A wholesale-borrowed slider has no owned control points or segments to rebuild
        // from; its borrowed path is the decoded one. Geometry-changing mods convert to an
        // owned copy first, so leave the borrow (and its shared events) untouched.
        if (sl.borrows_geometry()) return Status(StatusCode::OK);

        // The undecimated path only matters while decoding; the calculations sample the
        // decimated one, so the undecimated outputs are dropped here.
        std::vector<utils::Vector2> undecimated_path;
        std::vector<double> undecimated_cumulative_lengths;
        pppp::internal::calculate_slider_path(sl.control_points, sl.segments, sl.curve_type, sl.length,
                                              pb.format_version, sl.path, sl.cumulative_lengths,
                                              undecimated_path, undecimated_cumulative_lengths);

        for (size_t e = 0; e < sl.events.size(); e++)
            sl.events[e].position = slider_position_at(sl, sl.events[e].path_progress);
        return Status(StatusCode::OK);
    }
}}} // namespace pppp::osu::internal

#include "pppp/rulesets/osu/mods/mod_hidden.h"
#include "pppp/rulesets/osu/mods/mod_random.h"
#include "pppp/rulesets/osu/mods/mod_target_practice.h"

namespace pppp { namespace osu { namespace internal {
    inline Status convert(OsuBeatmap& pb, const pppp::Beatmap& beatmap,
                          const pppp::ObjectConverted<OsuHitObject>& object_converted,
                          bool borrow_slider_geometry) {
        pb = OsuBeatmap();
        pb.source = &beatmap;
        pb.format_version = beatmap.format_version;
        pb.stack_leniency = beatmap.stack_leniency;
        pb.circle_size = beatmap.difficulty.circle_size;
        pb.approach_rate = beatmap.difficulty.approach_rate;
        pb.overall_difficulty = beatmap.difficulty.overall_difficulty;
        pb.drain_rate = beatmap.difficulty.drain_rate;

        pb.objects.resize(beatmap.hit_objects.size());
        for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
            const pppp::HitObject& ho = beatmap.hit_objects[i];
            OsuHitObject& o = pb.objects[i];
            o.type = (ho.type & pppp::HOLD) != 0 && (ho.type & pppp::SLIDER) == 0
                         ? (ho.type & ~static_cast<unsigned>(pppp::HOLD)) | pppp::SPINNER
                         : ho.type;
            o.time = ho.start_time;
            o.end_time = ho.end_time;
            o.duration = ho.duration;
            utils::Vector2 raw = ho.position;
            if (ho.type & 8) {
                raw.x = 256.0f;
                raw.y = 192.0f;
            }
            o.position = raw;
            o.new_combo = ho.new_combo;
            o.combo_offset = ho.combo_offset;
            o.combo_index = 0;
            o.index_in_current_combo = 0;
            o.last_in_combo = false;
            o.kiai = false;
            o.stack_height = 0;
            o.time_preempt = 0.0;
            o.time_fade_in = 0.0;
            o.slider = (ho.type & 2) ? ho.slider : -1;

            if (object_converted.invoke != 0)
                object_converted.invoke(i, &pb.objects[i], 1, object_converted.context);
        }

        pb.sliders.resize(beatmap.sliders.size());
        for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
            const pppp::HitObject& ho = beatmap.hit_objects[i];
            if (!(ho.type & 2) || ho.slider < 0 || static_cast<size_t>(ho.slider) >= beatmap.sliders.size()) {
                continue;
            }
            const pppp::Slider& src = beatmap.sliders[ho.slider];
            PlayableSlider& sl = pb.sliders[ho.slider];
            sl.owner_object = static_cast<unsigned>(i);
            sl.slides = src.slides;
            sl.length = src.expected_length;

            if (borrow_slider_geometry) {
                sl.borrowed_geometry = &src;
                continue;
            }

            utils::Vector2 head = pb.objects[i].position;
            sl.control_points.resize(src.control_points.size());
            for (size_t k = 0; k < src.control_points.size(); k++) {
                const utils::Vector2& p = src.control_points[k];
                sl.control_points[k].x = p.x - head.x;
                sl.control_points[k].y = p.y - head.y;
            }
            sl.segments = src.segments;
            sl.curve_type = src.curve_type;
            sl.owns_geometry = true;
            sl.path = src.path;
            sl.cumulative_lengths = src.cumulative_lengths;
            sl.events.resize(src.events.size());
            for (size_t k = 0; k < src.events.size(); k++) {
                const pppp::SliderEventDescriptor& e = src.events[k];
                sl.events[k].type = e.type;
                sl.events[k].time = e.time;
                sl.events[k].span_index = e.span_index;
                sl.events[k].span_start_time = e.span_start_time;
                sl.events[k].path_progress = e.path_progress;
                sl.events[k].position = e.position;
            }
        }

        pppp::control_points::ControlPointInfo original;
        original.build(beatmap);
        pb.info = original.deep_clone();

        pb.breaks.resize(beatmap.breaks.size());
        for (size_t i = 0; i < beatmap.breaks.size(); i++) {
            pb.breaks[i].start_time = beatmap.breaks[i].start_time;
            pb.breaks[i].end_time = std::max(beatmap.breaks[i].start_time, beatmap.breaks[i].end_time);
        }
        return Status(StatusCode::OK);
    }

    inline Status convert(
        OsuBeatmap& pb, const pppp::Beatmap& beatmap,
        const pppp::ObjectConverted<OsuHitObject>& object_converted = pppp::ObjectConverted<OsuHitObject>()) {
        return convert(pb, beatmap, object_converted, false);
    }

    inline void apply_defaults(OsuBeatmap& pb) {
        double preempt = OsuHitObject::time_preempt_for_ar(pb.approach_rate);
        for (size_t i = 0; i < pb.objects.size(); i++) {
            OsuHitObject& o = pb.objects[i];
            o.time_preempt = preempt;
            o.time_fade_in = OsuHitObject::time_fade_in_for_preempt(preempt);
            o.kiai = kiai_at(pb, o.time + 1.0);
        }
    }

    inline Status reflect(OsuBeatmap& pb, int axes) {
        if (axes == pppp::MOD_REFLECTION_NONE) return Status(StatusCode::OK);
        bool h = (axes & pppp::MOD_REFLECTION_HORIZONTAL) != 0;
        bool v = (axes & pppp::MOD_REFLECTION_VERTICAL) != 0;
        if (!pb.sliders.empty() && !can_recompute_sliders(pb))
            return Status(StatusCode::NO_SLIDER_PATH_BACKEND);
        for (size_t i = 0; i < pb.objects.size(); i++) {
            OsuHitObject& o = pb.objects[i];
            if (h) o.position.x = PLAYFIELD_WIDTH - o.position.x;
            if (v) o.position.y = PLAYFIELD_HEIGHT - o.position.y;
        }
        for (size_t s = 0; s < pb.sliders.size(); s++) {
            PlayableSlider& sl = pb.sliders[s];
            if (sl.control_points.empty() && sl.path.empty()) continue;
            for (size_t k = 0; k < sl.control_points.size(); k++) {
                utils::Vector2 p = sl.control_points[k];
                if (h) {
                    utils::Vector2 r = {-p.x, p.y};
                    set_control_point(sl.control_points[k], r);
                    p = sl.control_points[k];
                }
                if (v) {
                    utils::Vector2 r = {p.x, -p.y};
                    set_control_point(sl.control_points[k], r);
                }
            }

            Status rc = slider_recompute(pb, s);
            if (!rc.ok()) return rc;
        }
        return Status(StatusCode::OK);
    }

    inline Status apply_beatmap_mods(OsuBeatmap& pb, pppp::Mod* mods, size_t mod_count) {
        for (size_t m = 0; m < mod_count; m++) {
            switch (mods[m].id) {
                case pppp::MOD_HD:
                    for (size_t i = 0; i < pb.objects.size(); i++) {
                        // Sliders retain their default TimeFadeIn to match Stable
                        if (!(pb.objects[i].type & 2)) {
                            pb.objects[i].time_fade_in =
                                pb.objects[i].time_preempt * FADE_IN_DURATION_MULTIPLIER;
                        }
                    }
                    break;
                case pppp::MOD_FR: {
                    double last_new_combo_time = 0.0;
                    for (size_t i = 0; i < pb.objects.size(); i++) {
                        OsuHitObject& o = pb.objects[i];
                        if (o.new_combo) last_new_combo_time = o.time;
                        if (!(o.type & 8)) o.time_preempt += o.time - last_new_combo_time;
                    }
                    break;
                }
                case pppp::MOD_RD: {
                    Status rc = apply_random(pb, mods[m]);
                    if (!rc.ok()) return rc;
                } break;
                case pppp::MOD_TP: {
                    Status rc = apply_target_practice(pb, mods[m]);
                    if (!rc.ok()) return rc;
                } break;
                case pppp::MOD_WU:
                case pppp::MOD_WD:
                    pppp::mod_time_ramp_apply_to_beatmap(
                        &mods[m], !pb.objects.empty(), pb.objects.empty() ? 0.0 : pb.objects[0].time,
                        pb.objects.empty()
                            ? 0.0
                            : utils::from(pb.objects).max(utils::bind(&OsuHitObject::end_time, utils::_1)));
                    break;
                default: break;
            }
        }

        return Status(StatusCode::OK);
    }

    // The model carries `Slider::segments`, so the path can be rebuilt without the
    // removed `SliderPathOps`: always true for a decoded map.
    /// The maximum distance between the end of one object and the start of another which allows
    /// the objects to be stacked on top of another.
    const float STACK_DISTANCE = 3.0f;

    /// Truncation of the preempt time to an int, as well as keeping the result as a float, are
    /// both done for the purposes of stable compatibility. For top-level objects the preempt
    /// time is supposed to be integral anyway; slider ticks and end circles are the exception,
    /// but they do not matter for stacking.
    inline float calculate_stack_threshold(const OsuBeatmap& pb) {
        double preempt = OsuHitObject::time_preempt_for_ar(pb.approach_rate);
        return static_cast<float>(static_cast<int>(preempt)) * static_cast<float>(pb.stack_leniency);
    }

    inline void apply_stacking_range(std::vector<OsuHitObject>& hos, const std::vector<utils::Vector2>& raw,
                                     const std::vector<utils::Vector2>& end_pos, float stack_threshold) {
        const int n = static_cast<int>(hos.size());
        int start_index = 0;
        int extended_end_index = n - 1;
        int extended_start_index = start_index;

        for (int i = extended_end_index; i > start_index; i--) {
            int idx = i;
            int nn = i;

            // We should check every note which has not yet got a stack.
            // Consider the case we have two interwound stacks and this will make sense.
            //
            // o <-1      o <-2
            //  o <-3      o <-4
            //
            // We first process starting from 4 and handle 2,
            // then we come backwards on the i loop iteration until we reach 3 and handle 1.
            // 2 and 1 will be ignored in the i loop because they already have a stack value.
            if (hos[idx].stack_height != 0 || OsuHitObject::is_spinner_type(hos[idx].type)) continue;

            // If this object is a hitcircle, then we enter this "special" case.
            // It either ends with a stack of hitcircles only, or a stack of hitcircles that are
            // underneath a slider. Any other case is handled by the "is Slider" code below this.
            if (!OsuHitObject::is_slider_type(hos[idx].type)) {
                while (--nn >= 0) {
                    if (OsuHitObject::is_spinner_type(hos[nn].type)) continue;
                    double end_time = hos[nn].end_time;

                    // We are no longer within stacking range of the previous object.
                    if (static_cast<float>(static_cast<int>(hos[idx].time) - static_cast<int>(end_time)) >
                        stack_threshold) {
                        break;
                    }

                    // HitObjects before the specified update range haven't been reset yet
                    if (nn < extended_start_index) {
                        hos[nn].stack_height = 0;
                        extended_start_index = nn;
                    }

                    // This is a special case where hticircles are moved DOWN and RIGHT (negative
                    // stacking) if they are under the *last* slider in a stacked pattern.
                    //    o==o <- slider is at original location
                    //        o <- hitCircle has stack of -1
                    //         o <- hitCircle has stack of -2
                    if (OsuHitObject::is_slider_type(hos[nn].type) &&
                        distance(end_pos[nn], raw[idx]) < STACK_DISTANCE) {
                        int offset = hos[idx].stack_height - hos[nn].stack_height + 1;
                        for (int j = nn + 1; j <= i; j++) {
                            // For each object which was declared under this slider, we will offset it to
                            // appear *below* the slider end (rather than above).
                            if (distance(end_pos[nn], raw[j]) < STACK_DISTANCE) hos[j].stack_height -= offset;
                        }

                        // We have hit a slider. We should restart calculation using this as the new base.
                        // Breaking here will mean that the slider still has StackCount of 0, so will be
                        // handled in the i-outer-loop.
                        break;
                    }

                    if (distance(raw[nn], raw[idx]) < STACK_DISTANCE) {
                        // Keep processing as if there are no sliders. If we come across a slider, this
                        // gets cancelled out.
                        // NOTE: Sliders with start positions stacking are a special case that is also
                        // handled here.
                        hos[nn].stack_height = hos[idx].stack_height + 1;
                        idx = nn;
                    }
                }
            } else {
                // We have hit the first slider in a possible stack.
                // From this point on, we ALWAYS stack positive regardless.
                while (--nn >= start_index) {
                    if (OsuHitObject::is_spinner_type(hos[nn].type)) continue;

                    // We are no longer within stacking range of the previous object.
                    if (hos[idx].time - hos[nn].time > stack_threshold) break;
                    if (distance(end_pos[nn], raw[idx]) < STACK_DISTANCE) {
                        hos[nn].stack_height = hos[idx].stack_height + 1;
                        idx = nn;
                    }
                }
            }
        }
    }

    inline void apply_stacking_old(std::vector<OsuHitObject>& hos, const std::vector<utils::Vector2>& raw,
                                   const std::vector<utils::Vector2>& path_end_pos, float stack_threshold) {
        const int n = static_cast<int>(hos.size());

        for (int i = 0; i < n; i++) {
            if (hos[i].stack_height != 0 && !OsuHitObject::is_slider_type(hos[i].type)) continue;
            double start_time = hos[i].end_time;
            int slider_stack = 0;
            for (int j = i + 1; j < n; j++) {
                if (hos[j].time - stack_threshold > start_time) break;
                utils::Vector2 position2 =
                    OsuHitObject::is_slider_type(hos[i].type) ? path_end_pos[i] : raw[i];

                // Note the use of StartTime in the code below doesn't match stable's use of EndTime.
                // This is because in the stable implementation, `UpdateCalculations` is not called on the
                // inner-loop hitobject (j) and therefore it does not have a correct `EndTime`, but
                // instead the default of `EndTime = StartTime`.
                //
                // Effects of this can be seen on https://osu.ppy.sh/beatmapsets/243#osu/1146 at sliders
                // around 86647 ms, where if we use `EndTime` here it would result in unexpected stacking.

                if (distance(raw[j], raw[i]) < STACK_DISTANCE) {
                    hos[i].stack_height++;
                    start_time = hos[j].time;
                } else if (distance(raw[j], position2) < STACK_DISTANCE) {
                    // Case for sliders - bump notes down and right, rather than up and left.
                    slider_stack++;
                    hos[j].stack_height -= slider_stack;
                    start_time = hos[j].time;
                }
            }
        }
    }
    inline void update_combo_information(OsuBeatmap& pb) {
        const OsuHitObject* last = 0;
        for (size_t i = 0; i < pb.objects.size(); i++) {
            OsuHitObject& o = pb.objects[i];

            // For sanity, ensures that both the first hitobject and the first hitobject after a spinner
            // start a new combo. This is normally enforced by the legacy decoder, but is not enforced by
            // the editor.
            bool spinner = (o.type & 8) != 0;
            bool last_spinner = last && (last->type & 8) != 0;
            if (!spinner && (!last || last_spinner)) o.new_combo = true;

            int index = last ? last->combo_index : 0;
            int in_current = last ? last->index_in_current_combo + 1 : 0;

            // - For the purpose of combo colours, spinners never start a new combo even if they are flagged
            //   as doing so.
            // - At decode time, the first hitobject in the beatmap and the first hitobject after a spinner
            //   are both enforced to be a new combo, but this isn't directly enforced by the editor so the
            //   extra checks against the last hitobject are duplicated here.
            if (!spinner && (o.new_combo || !last || last_spinner)) {
                in_current = 0;
                index++;
                if (last) pb.objects[i - 1].last_in_combo = true;
            }
            o.combo_index = index;
            o.index_in_current_combo = in_current;
            o.last_in_combo = false;
            last = &pb.objects[i];
        }
    }

    inline void apply_stacking(OsuBeatmap& pb) {
        const int n = static_cast<int>(pb.objects.size());

        // Reset stacking
        for (int i = 0; i < n; i++) pb.objects[i].stack_height = 0;
        if (n == 0) return;

        std::vector<utils::Vector2> raw(n), end_pos(n);
        for (int i = 0; i < n; i++) raw[i] = pb.objects[i].position;

        const float stack_threshold = calculate_stack_threshold(pb);

        if (pb.format_version >= 6) {
            for (int i = 0; i < n; i++) end_pos[i] = object_end_position(pb, i);
            apply_stacking_range(pb.objects, raw, end_pos, stack_threshold);
        } else {
            for (int i = 0; i < n; i++) {
                end_pos[i] = pb.objects[i].slider >= 0
                                 ? raw[i] + slider_position_at(pb.sliders[pb.objects[i].slider], 1)
                                 : raw[i];
            }
            apply_stacking_old(pb.objects, raw, end_pos, stack_threshold);
        }
    }

    inline static Status build_internal(OsuBeatmap& pb, const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                        size_t mod_count,
                                        const pppp::ObjectConverted<OsuHitObject>& object_converted,
                                        bool borrow_slider_geometry) {
        Status rc = convert(pb, beatmap, object_converted, borrow_slider_geometry);
        if (!rc.ok()) return rc;

        pppp::DifficultySettings ds;
        ds.drain_rate = pb.drain_rate;
        ds.circle_size = pb.circle_size;
        ds.overall_difficulty = pb.overall_difficulty;
        ds.approach_rate = pb.approach_rate;
        ds.slider_multiplier = beatmap.difficulty.slider_multiplier;
        ds.slider_tick_rate = beatmap.difficulty.slider_tick_rate;
        pppp::mod_apply_to_difficulty(mods, mod_count, &ds);
        pb.circle_size = static_cast<float>(ds.circle_size);
        pb.approach_rate = static_cast<float>(ds.approach_rate);
        pb.overall_difficulty = static_cast<float>(ds.overall_difficulty);
        pb.drain_rate = static_cast<float>(ds.drain_rate);

        update_combo_information(pb);
        apply_defaults(pb);
        rc = reflect(pb, pppp::mod_reflection(mods, mod_count));
        if (!rc.ok()) return rc;
        apply_stacking(pb);

        std::vector<pppp::Mod> playable_mods(mods, mods + mod_count);
        rc = apply_beatmap_mods(pb, playable_mods.empty() ? 0 : &playable_mods[0], playable_mods.size());
        if (!rc.ok()) return rc;

        pb.clock_rate =
            pppp::mod_calculate_rate(playable_mods.empty() ? 0 : &playable_mods[0], playable_mods.size());
        return StatusCode::OK;
    }

    inline Status build(
        OsuBeatmap& pb, const pppp::Beatmap& beatmap, const pppp::Mod* mods, size_t mod_count,
        const pppp::ObjectConverted<OsuHitObject>& object_converted = pppp::ObjectConverted<OsuHitObject>()) {
        return build_internal(pb, beatmap, mods, mod_count, object_converted, false);
    }

    // The source beatmap remains alive and immutable throughout a difficulty calculation.
    inline Status build_for_difficulty(OsuBeatmap& pb, const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                       size_t mod_count) {
        bool borrow_slider_geometry = true;
        // Keep the original owned geometry path for all mods which may transform sliders.
        for (size_t i = 0; i < mod_count; i++) {
            switch (mods[i].id) {
                case pppp::MOD_HR:
                case pppp::MOD_MR:
                case pppp::MOD_RD:
                case pppp::MOD_TP: borrow_slider_geometry = false; break;
                default: break;
            }
            if (!borrow_slider_geometry) break;
        }

        return build_internal(pb, beatmap, mods, mod_count, pppp::ObjectConverted<OsuHitObject>(),
                              borrow_slider_geometry);
    }
}}} // namespace pppp::osu::internal
