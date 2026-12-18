// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h" // IWYU pragma: export
#include "pppp/rulesets/osu/beatmap.h"
#include "pppp/rulesets/osu/hit_windows.h"
#include "pppp/rulesets/osu/mods/mod_hidden.h"
#include "pppp/rulesets/osu/object/hit_object.h"
#include "pppp/rulesets/shared/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/slider_event.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"
#include "pppp/utils/vector2.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <vector>

namespace pppp { namespace osu { namespace internal {
    /// A distance by which all distances should be scaled in order to assume a uniform circle size.
    const double NORMALISED_RADIUS =
        50.0; // Change radius to 50 to make 100 the diameter. Easier for mental maths.
    const double NORMALISED_DIAMETER = NORMALISED_RADIUS * 2.0;

    /// The window, in milliseconds, within which objects are considered visible.
    const double READING_WINDOW_SIZE = 3000;

    /// The distance at which a past object's difficulty stops influencing the current one.
    const double DISTANCE_INFLUENCE_THRESHOLD = NORMALISED_DIAMETER * 1.5;
    const double MIN_DELTA_TIME = 25.0;

    const float MAXIMUM_SLIDER_RADIUS = static_cast<float>(NORMALISED_RADIUS) * 2.4f;
    const float ASSUMED_SLIDER_RADIUS = static_cast<float>(NORMALISED_RADIUS) * 1.8f;

    /// The raw positions of the playable objects, with offset and stacked positions computed once
    /// and shared by the difficulty hit objects.
    struct PositionCtx {
        const OsuBeatmap& beatmap;
        std::vector<pppp::utils::Vector2> offset;
        std::vector<pppp::utils::Vector2> stacked;

        explicit PositionCtx(const OsuBeatmap& pb)
            : beatmap(pb) {}

        pppp::utils::Vector2 nested(size_t index, pppp::utils::Vector2 rel) const {
            return (beatmap.objects[index].position + rel) + offset[index];
        }
    };

    const pppp::SliderEventDescriptor* find_event(const PlayableSlider& slider, pppp::SliderEventType type);

    void compute_slider_cursor_position(const OsuBeatmap& pb, size_t ho_index, double slider_radius,
                                        const PositionCtx& pos, double clock_rate,
                                        utils::Vector2& lazy_end_out, double& lazy_travel_distance_out,
                                        double& lazy_travel_time_out, double& raw_lazy_travel_time_out);

    double raw_hit_window_great(const OsuHitObject& object, const OsuBeatmap& pb);

    struct OsuDifficultyHitObject : pppp::shared::DifficultyHitObject {
        size_t pb_object_index;
        size_t last_pb_object_index;

        pppp::utils::Vector2 base_stacked_position;
        pppp::utils::Vector2 base_stacked_end_position;
        bool base_is_slider;
        bool base_is_spinner;

        double spinner_duration;
        int spins_required;

        pppp::utils::Vector2 last_stacked_position;
        bool last_is_slider;

        /// delta_time capped to a minimum of MIN_DELTA_TIME ms.
        double adjusted_delta_time;

        /// Amount of time elapsed between the previous object's end_time and start_time, capped to
        /// a minimum of MIN_DELTA_TIME ms.
        double last_object_end_delta_time;

        /// Time (in ms) between the object first appearing and the time it needs to be clicked.
        /// time_preempt adjusted by clock rate.
        double preempt;

        double time_fade_in;

        double base_time_preempt;

        /// Normalised distance from the start position of the previous object to the start position
        /// of this object.
        double jump_distance;

        /// Normalised distance from the "lazy" end position of the previous object to the start
        /// position of this object. The "lazy" end position is the position at which the cursor
        /// ends up if the previous hitobject is followed with as minimal movement as possible (i.e.
        /// on the edge of slider follow circles).
        double lazy_jump_distance;

        /// Normalised shortest distance to consider for a jump between the previous object and this
        /// object.
        ///
        /// This is bounded from above by lazy_jump_distance, and is smaller than the former if a more
        /// natural path is able to be taken through the previous object.
        ///
        /// Suppose a linear slider - circle pattern.
        ///
        /// Following the slider lazily (see: lazy_jump_distance) will result in underestimating the
        /// true end position of the slider as being closer towards the start position.
        /// As a result, lazy_jump_distance overestimates the jump distance because the player is able
        /// to take a more natural path by following through the slider to its end, such that the jump
        /// is felt as only starting from the slider's true end position.
        ///
        /// Now consider a slider - circle pattern where the circle is stacked along the path inside
        /// the slider. In this case, the lazy end position correctly estimates the true end position
        /// of the slider and provides the more natural movement path.
        double minimum_jump_distance;

        /// The time taken to travel through minimum_jump_distance, with a minimum value of 25ms.
        double minimum_jump_time;

        /// The position of the cursor at the point of completion of this object if it is a slider
        /// and was hit with as few movements as possible.
        nonstd::optional<pppp::utils::Vector2> lazy_end_position;

        /// The distance travelled by the cursor upon completion of this object if it is a slider and
        /// was hit with as few movements as possible.
        double lazy_travel_distance;

        /// The time taken by the cursor upon completion of this object if it is a slider and was hit
        /// with as few movements as possible.
        double lazy_travel_time;

        /// Unscaled raw lazy travel time, kept for clock-rate updates.
        double raw_lazy_travel_time;

        /// Angle the player has to take to hit this object.
        /// Calculated as the angle between the circles (current-2, current-1, current).
        nonstd::optional<double> angle;

        /// Angle of the vector created between current and current-1, normalised to consider
        /// symmetrical vectors in any axis to be the same angle.
        nonstd::optional<double> normalised_vector_angle;

        /// Selective bonus for maps with higher circle size.
        double small_circle_bonus;

        /// Object's immediate OverallDifficulty value calculated from the raw hitwindow.
        /// This is NOT safe to use for spinners.
        double overall_difficulty;

        double circle_size;
        int repeat_count;
        double slider_velocity;
        double slider_path_distance;

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        /// Invariant distance factors reused by neighbouring reading evaluations.
        double reading_distance_influence;
        double reading_stack_factor;
        double reading_alternating_angle;
        double previous_double_tap_feasibility;
#endif

        OsuDifficultyHitObject(const OsuHitObject& object, const OsuHitObject& last, double rate,
                               const std::vector<pppp::shared::DifficultyHitObject*>& objects,
                               int object_index, const OsuBeatmap& pb, const PositionCtx& pos,
                               size_t pb_object_index_in, size_t last_pb_object_index_in)
            : pppp::shared::DifficultyHitObject(object.time, object.end_time, last.time, rate,
                                                raw_hit_window_great(object, pb), objects, object_index),
              pb_object_index(pb_object_index_in),
              last_pb_object_index(last_pb_object_index_in),
              base_is_slider(false),
              base_is_spinner(false),
              spinner_duration(0.0),
              spins_required(0),
              last_is_slider(false),
              adjusted_delta_time(0.0),
              last_object_end_delta_time(0.0),
              preempt(0.0),
              time_fade_in(0.0),
              base_time_preempt(0.0),
              jump_distance(0.0),
              lazy_jump_distance(0.0),
              minimum_jump_distance(0.0),
              minimum_jump_time(0.0),
              lazy_end_position(),
              lazy_travel_distance(0.0),
              lazy_travel_time(0.0),
              raw_lazy_travel_time(0.0),
              angle(),
              normalised_vector_angle(),
              small_circle_bonus(0.0),
              overall_difficulty(0.0),
              circle_size(0.0),
              repeat_count(0),
              slider_velocity(0.0),
              slider_path_distance(0.0) {
            base_stacked_position = utils::vec2(0.0f, 0.0f);
            base_stacked_end_position = utils::vec2(0.0f, 0.0f);
            last_stacked_position = utils::vec2(0.0f, 0.0f);

            double cs = pb.circle_size;

            base_stacked_position = pos.stacked[pb_object_index_in];
            base_stacked_end_position = pos.stacked[pb_object_index_in];
            if (object.slider >= 0) {
                const pppp::SliderEventDescriptor* tail =
                    find_event(pb.sliders[object.slider], pppp::SLIDER_EVENT_TAIL);
                if (tail) base_stacked_end_position = pos.nested(pb_object_index_in, tail->position);
            }
            base_is_slider = (object.type & 2) != 0;
            base_is_spinner = (object.type & 8) != 0;

            spinner_duration = object.end_time - object.time;
            spins_required = base_is_spinner ? object.spins_required : 0;

            last_stacked_position = pos.stacked[last_pb_object_index_in];
            last_is_slider = (last.type & 2) != 0;

            // Capped to 25ms to prevent difficulty calculation breaking from simultaneous objects.
            adjusted_delta_time = std::max(delta_time, MIN_DELTA_TIME);

            if (object_index >= 1) {
                const pppp::shared::DifficultyHitObject* prev = previous(0);
                last_object_end_delta_time = std::max(start_time - prev->end_time, MIN_DELTA_TIME);
            } else {
                last_object_end_delta_time = adjusted_delta_time;
            }

            preempt = object.time_preempt / rate;
            time_fade_in = object.time_fade_in;
            base_time_preempt = object.time_preempt;
            small_circle_bonus = std::max(0.0, (30.0 - OsuHitObject::calculate_radius(cs)) / 70.0);
            overall_difficulty = (79.5 - hit_window_great / 2.0) / 6.0;
            circle_size = cs;

            lazy_end_position.reset();
            lazy_travel_distance = 0.0;
            lazy_travel_time = 0.0;
            raw_lazy_travel_time = 0.0;
            jump_distance = 0.0;
            lazy_jump_distance = 0.0;
            minimum_jump_distance = 0.0;
            minimum_jump_time = adjusted_delta_time;
            angle.reset();
            normalised_vector_angle.reset();
            repeat_count = (object.slider >= 0) ? pb.sliders[object.slider].slides - 1 : 0;
            slider_velocity = 0.0;
            slider_path_distance = 0.0;
            if (object.slider >= 0) {
                const PlayableSlider& slider = pb.sliders[object.slider];
                slider_velocity = slider.velocity;
                slider_path_distance = slider.path_distance();
            }

            if (object.slider >= 0) {
                utils::Vector2 lazy_end;
                double ltd, ltt, raw_ltt;
                compute_slider_cursor_position(pb, pb_object_index_in, OsuHitObject::calculate_radius(cs),
                                               pos, rate, lazy_end, ltd, ltt, raw_ltt);

                lazy_end_position = lazy_end;
                lazy_travel_distance = ltd;
                lazy_travel_time = ltt;
                raw_lazy_travel_time = raw_ltt;
            }

            if (object_index >= 1) {
                const OsuDifficultyHitObject* prev_dho =
                    static_cast<const OsuDifficultyHitObject*>(previous(0));

                last_stacked_position = prev_dho->base_stacked_position;
                if (prev_dho->lazy_end_position.has_value()) {
                    last_stacked_position.x = static_cast<float>(prev_dho->lazy_end_position.value().x);
                    last_stacked_position.y = static_cast<float>(prev_dho->lazy_end_position.value().y);
                }
            }

            set_distances(*this, pb, pos, cs);

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            reading_distance_influence =
                utils::smootherstep(lazy_jump_distance, 15, DISTANCE_INFLUENCE_THRESHOLD);
            reading_stack_factor = utils::smootherstep(lazy_jump_distance, 0, NORMALISED_RADIUS);
            previous_double_tap_feasibility = object_index >= 1
                                                  ? static_cast<const OsuDifficultyHitObject*>(previous(0))
                                                        ->calculate_double_tap_feasibility(this)
                                                  : 0.0;
            reading_alternating_angle = utils::PI_D;
            if (object_index >= 3 && angle.has_value()) {
                const OsuDifficultyHitObject& a = *static_cast<const OsuDifficultyHitObject*>(previous(2));
                const OsuDifficultyHitObject& b = *static_cast<const OsuDifficultyHitObject*>(previous(1));
                const OsuDifficultyHitObject& c = *static_cast<const OsuDifficultyHitObject*>(previous(0));
                if (a.angle.has_value() && b.angle.has_value() && c.angle.has_value()) {
                    double difference = std::fabs(c.angle.value() - a.angle.value());
                    difference += std::fabs(angle.value() - b.angle.value());

                    double weight = 1.0;
                    weight *= utils::reverse_lerp(
                        std::min(a.angle.value(), b.angle.value()) * 180.0 / utils::PI_D, 20, 5);
                    weight *= utils::reverse_lerp(
                        std::max(a.angle.value(), b.angle.value()) * 180.0 / utils::PI_D, 60, 120);
                    reading_alternating_angle = utils::lerp_dotnet(utils::PI_D, 0.1 * difference, weight);
                }
            }
#endif
        }

        static double calculate_angle(utils::Vector2 current, utils::Vector2 last, utils::Vector2 last_last) {
            utils::Vector2 v1 = last_last - last;
            utils::Vector2 v2 = current - last;

            float dot = utils::dot(v1, v2);
            float det = v1.x * v2.y - v1.y * v2.x;

            return std::fabs(std::atan2(static_cast<double>(det), static_cast<double>(dot)));
        }

        static void set_distances(OsuDifficultyHitObject& dho, const OsuBeatmap& pb, const PositionCtx& pos,
                                  double cs) {
            const OsuHitObject& ho = pb.objects[dho.pb_object_index];
            const OsuHitObject& last_ho = pb.objects[dho.last_pb_object_index];

            double radius = OsuHitObject::calculate_radius(cs);

            dho.minimum_jump_time = dho.adjusted_delta_time;

            // We will scale distances by this factor, so we can assume a uniform CircleSize among beatmaps.
            float scaling_factor = static_cast<float>(NORMALISED_RADIUS / static_cast<float>(radius));

            utils::Vector2 last_cursor_pos = dho.last_stacked_position;

            utils::Vector2 last_raw_pos = pos.stacked[dho.last_pb_object_index];

            utils::Vector2 base_pos = dho.base_stacked_position;

            dho.jump_distance = length(base_pos - last_raw_pos) * scaling_factor;
            dho.lazy_jump_distance = length(base_pos - last_cursor_pos) * scaling_factor;
            dho.minimum_jump_distance = dho.lazy_jump_distance;

            if (dho.last_is_slider && dho.index > 0) {
                const OsuDifficultyHitObject* prev_dho =
                    static_cast<const OsuDifficultyHitObject*>(dho.previous(0));
                double last_travel_time =
                    std::max(prev_dho ? prev_dho->lazy_travel_time : 0.0, MIN_DELTA_TIME);
                dho.minimum_jump_time = std::max(dho.adjusted_delta_time - last_travel_time, MIN_DELTA_TIME);

                utils::Vector2 tail_pos = last_raw_pos;
                if (last_ho.slider >= 0) {
                    const pppp::SliderEventDescriptor* tail =
                        find_event(pb.sliders[last_ho.slider], pppp::SLIDER_EVENT_TAIL);
                    if (tail) tail_pos = pos.nested(dho.last_pb_object_index, tail->position);
                }

                //
                // There are two types of slider-to-object patterns to consider in order to better approximate the real movement a player will take to jump between the hitobjects.
                //
                // 1. The anti-flow pattern, where players cut the slider short in order to move to the next hitobject.
                //
                //      <======o==>  ← slider
                //             |     ← most natural jump path
                //             o     ← a follow-up hitcircle
                //
                // In this case the most natural jump path is approximated by LazyJumpDistance.
                //
                // 2. The flow pattern, where players follow through the slider to its visual extent into the next hitobject.
                //
                //      <======o==>---o
                //                  ↑
                //        most natural jump path
                //
                // In this case the most natural jump path is better approximated by a new distance called "tailJumpDistance" - the distance between the slider's tail and the next hitobject.
                //
                // Thus, the player is assumed to jump the minimum of these two distances in all cases.
                //

                float tail_jump_dist = length(tail_pos - base_pos) * scaling_factor;

                dho.minimum_jump_distance = std::max(
                    0.0, std::min(dho.lazy_jump_distance - (MAXIMUM_SLIDER_RADIUS - ASSUMED_SLIDER_RADIUS),
                                  static_cast<double>(tail_jump_dist - MAXIMUM_SLIDER_RADIUS)));
            }

            {
                const OsuDifficultyHitObject* prev2_dho =
                    static_cast<const OsuDifficultyHitObject*>(dho.previous(1));

                if (prev2_dho != 0) {
                    utils::Vector2 last_last_pos;
                    if (prev2_dho->lazy_end_position.has_value()) {
                        last_last_pos.x = static_cast<float>(prev2_dho->lazy_end_position.value().x);
                        last_last_pos.y = static_cast<float>(prev2_dho->lazy_end_position.value().y);
                    } else {
                        last_last_pos = prev2_dho->base_stacked_position;
                    }

                    utils::Vector2 angle_cursor_pos = last_cursor_pos;
                    utils::Vector2 slider_angle_last_last_pos = last_last_pos;

                    if (dho.last_is_slider) {
                        const OsuDifficultyHitObject* prev_dho =
                            static_cast<const OsuDifficultyHitObject*>(dho.previous(0));
                        if (prev_dho && prev_dho->lazy_travel_distance > 0) {
                            angle_cursor_pos = last_raw_pos;

                            if (last_ho.slider >= 0) {
                                const std::vector<pppp::SliderEventDescriptor>& events =
                                    pb.sliders[last_ho.slider].slider_events();
                                int last_non_tail_idx = -1;
                                for (int e = static_cast<int>(events.size()) - 1; e >= 0; e--) {
                                    pppp::SliderEventType t = events[e].type;
                                    if (t != pppp::SLIDER_EVENT_TAIL &&
                                        t != pppp::SLIDER_EVENT_LEGACY_LAST_TICK) {
                                        last_non_tail_idx = e;
                                        break;
                                    }
                                }
                                if (last_non_tail_idx >= 0) {
                                    slider_angle_last_last_pos = pos.nested(
                                        dho.last_pb_object_index, events[last_non_tail_idx].position);
                                }
                            }
                        }
                    }

                    double ang = calculate_angle(base_pos, angle_cursor_pos, last_last_pos);
                    double slider_ang =
                        calculate_angle(base_pos, last_cursor_pos, slider_angle_last_last_pos);
                    dho.angle = std::min(ang, slider_ang);

                    utils::Vector2 v = base_pos - angle_cursor_pos;
                    dho.normalised_vector_angle =
                        std::atan2(static_cast<double>(std::fabs(v.y)), static_cast<double>(std::fabs(v.x)));
                }
            }
        }

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        void update_clock_rate(const OsuBeatmap& pb) {
            const OsuHitObject& object = pb.objects[pb_object_index];
            const OsuHitObject& last = pb.objects[last_pb_object_index];
            clock_rate = pb.clock_rate;
            delta_time = (object.time - last.time) / clock_rate;
            start_time = object.time / clock_rate;
            end_time = object.end_time / clock_rate;
            hit_window_great = 2 * raw_hit_window_great(object, pb) / clock_rate;
            adjusted_delta_time = std::max(delta_time, MIN_DELTA_TIME);
            if (index >= 1) {
                const pppp::shared::DifficultyHitObject* prev = previous(0);
                last_object_end_delta_time = std::max(start_time - prev->end_time, MIN_DELTA_TIME);
            } else {
                last_object_end_delta_time = adjusted_delta_time;
            }
            preempt = object.time_preempt / clock_rate;
            time_fade_in = object.time_fade_in;
            overall_difficulty = (79.5 - hit_window_great / 2.0) / 6.0;
            if (object.slider >= 0)
                lazy_travel_time = std::max(raw_lazy_travel_time / clock_rate, MIN_DELTA_TIME);
            if (last_is_slider && index > 0) {
                const OsuDifficultyHitObject* prev = static_cast<const OsuDifficultyHitObject*>(previous(0));
                double last_travel_time = std::max(prev->lazy_travel_time, MIN_DELTA_TIME);
                minimum_jump_time = std::max(adjusted_delta_time - last_travel_time, MIN_DELTA_TIME);
            } else {
                minimum_jump_time = adjusted_delta_time;
            }
            if (index >= 1) {
                const OsuDifficultyHitObject* prev = static_cast<const OsuDifficultyHitObject*>(previous(0));
                previous_double_tap_feasibility = prev->calculate_double_tap_feasibility(this);
            } else {
                previous_double_tap_feasibility = 0.0;
            }
        }
#endif

        double opacity_at(double time, bool hidden) const {
            if (time > base_object_start_time) {
                // Consider a hitobject as being invisible when its start time is passed.
                // In reality the hitobject will be visible beyond its start time up until its hittable window
                // has passed, but this is an approximation and such a case is unlikely to be hit where this
                // function is used.
                return 0.0;
            }

            double fade_in_start_time = base_object_start_time - base_time_preempt;

            // Equal to `OsuHitObject.TimeFadeIn` minus any adjustments from the HD mod.
            double fade_in_duration = 400 * std::min(1.0, base_time_preempt / PREEMPT_MIN);

            if (hidden) {
                // Taken from OsuModHidden.
                double fade_out_start_time = base_object_start_time - base_time_preempt + time_fade_in;
                double fade_out_duration = base_time_preempt * FADE_OUT_DURATION_MULTIPLIER;

                return std::min(utils::clamp((time - fade_in_start_time) / fade_in_duration, 0.0, 1.0),
                                1.0 -
                                    utils::clamp((time - fade_out_start_time) / fade_out_duration, 0.0, 1.0));
            }

            return utils::clamp((time - fade_in_start_time) / fade_in_duration, 0.0, 1.0);
        }

        /// Returns how possible is it to doubletap this object together with the next one and get perfect
        /// judgement in range from 0 to 1
        double calculate_double_tap_feasibility(const OsuDifficultyHitObject* next_obj) const {
            if (next_obj == 0) return 0;

            double curr_delta_time = std::max(1.0, delta_time);
            double next_delta_time = std::max(1.0, next_obj->delta_time);

            double delta_difference = std::fabs(next_delta_time - curr_delta_time);

            double speed_ratio = curr_delta_time / std::max(curr_delta_time, delta_difference);
            double window_ratio = utils::pow(std::min(1.0, curr_delta_time / hit_window_great), 5);

            // Can't doubletap if circles don't intersect
            double distance_factor = utils::pow(
                utils::reverse_lerp(lazy_jump_distance, NORMALISED_DIAMETER, NORMALISED_RADIUS), 2);

            return 1.0 - utils::pow(speed_ratio, distance_factor * (1 - window_ratio));
        }
    };

    inline const pppp::SliderEventDescriptor* find_event(const PlayableSlider& slider,
                                                         pppp::SliderEventType type) {
        for (size_t j = 0; j < slider.slider_events().size(); j++)
            if (slider.slider_events()[j].type == type) return &slider.slider_events()[j];

        return 0;
    }

    inline void compute_slider_cursor_position(const OsuBeatmap& pb, size_t ho_index, double slider_radius,
                                               const PositionCtx& pos, double clock_rate,
                                               utils::Vector2& lazy_end_out, double& lazy_travel_distance_out,
                                               double& lazy_travel_time_out,
                                               double& raw_lazy_travel_time_out) {
        const OsuHitObject& ho = pb.objects[ho_index];
        const PlayableSlider& slider = pb.sliders[ho.slider];
        utils::Vector2 stacked_pos = pos.stacked[ho_index];

        double duration = ho.end_time - ho.time;
        double tail_leniency = pppp::TAIL_LENIENCY;

        // TODO: This commented version is actually correct by the new lazer implementation, but
        // intentionally held back from difficulty calculator to preserve known behaviour.
        // double trackingEndTime = Math.Max(
        //     // SliderTailCircle always occurs at the final end time of the slider, but the player
        //     // only needs to hold until within a lenience before it.
        //     slider.Duration + SliderEventGenerator.TAIL_LENIENCY,
        //     // There's an edge case where one or more ticks/repeats fall within that leniency range.
        //     // In such a case, the player needs to track until the final tick or repeat.
        //     slider.NestedHitObjects.LastOrDefault(n => n is not SliderTailCircle)?.StartTime ??
        //     double.MinValue
        // );

        double tracking_end_time = std::max(ho.time + duration + tail_leniency, ho.time + duration / 2.0);

        std::vector<const pppp::SliderEventDescriptor*> nested;
        const pppp::SliderEventDescriptor* last_real_tick = 0;
        for (size_t j = 0; j < slider.slider_events().size(); j++) {
            const pppp::SliderEventDescriptor& evt = slider.slider_events()[j];
            if (evt.type == pppp::SLIDER_EVENT_LEGACY_LAST_TICK) continue;
            nested.push_back(&evt);
            if (evt.type == pppp::SLIDER_EVENT_TICK) last_real_tick = &evt;
        }

        if (last_real_tick && last_real_tick->time > tracking_end_time) {
            tracking_end_time = last_real_tick->time;

            // When the last tick falls after the tracking end time, we need to re-sort the nested objects
            // based on time. This creates a somewhat weird ordering which is counter to how a user would
            // understand the slider, but allows a zero-diff with known diffcalc output.
            //
            // To reiterate, this is definitely not correct from a difficulty calculation perspective
            // and should be revisited at a later date (likely by replacing this whole code with the
            // commented version above).
            nested.erase(std::find(nested.begin(), nested.end(), last_real_tick));
            nested.push_back(last_real_tick);
        }

        double travel_time = tracking_end_time - ho.time;

        double span_duration = duration / slider.slides;
        double end_time_min = travel_time / span_duration;
        if (fmod(end_time_min, 2.0) >= 1.0) end_time_min = 1.0 - fmod(end_time_min, 1.0);
        else end_time_min = fmod(end_time_min, 1.0);

        utils::Vector2 lazy_end = slider_position_at(slider, end_time_min);

        // lazySliderDistance is coded to be sensitive to scaling, this makes the maths easier with the
        // thresholds being used.
        double scaling_factor = NORMALISED_RADIUS / slider_radius;

        lazy_end = stacked_pos + lazy_end; // temporary lazy end position until a real result can be derived.

        utils::Vector2 curr_cursor = stacked_pos;
        double lazy_travel_distance = 0.0;

        for (size_t i = 1; i < nested.size(); i++) {
            const pppp::SliderEventDescriptor& evt = *nested[i];

            utils::Vector2 evt_pos = pos.nested(ho_index, evt.position);
            utils::Vector2 movement = evt_pos - curr_cursor;
            double movement_length = length(movement) * scaling_factor;

            // Amount of movement required so that the cursor position needs to be updated.
            double required_movement = ASSUMED_SLIDER_RADIUS;

            if (i == nested.size() - 1) {
                // The end of a slider has special aim rules due to the relaxed time constraint on
                // position. There is both a lazy end position as well as the actual end slider position.
                // We assume the player takes the simpler movement. For sliders that are circular, the
                // lazy end position may actually be farther away than the sliders true end. This code is
                // designed to prevent buffing situations where lazy end is actually a less efficient
                // movement.
                utils::Vector2 lazy_movement = lazy_end - curr_cursor;
                if (length(lazy_movement) < length(movement)) {
                    movement = lazy_movement;
                    movement_length = length(movement) * scaling_factor;
                }
            } else if (evt.type == pppp::SLIDER_EVENT_REPEAT) {
                // For a slider repeat, assume a tighter movement threshold to better assess repeat
                // sliders.
                required_movement = NORMALISED_RADIUS;
            }

            if (movement_length > required_movement) {
                // this finds the positional delta from the required radius and the current position, and
                // updates the currCursorPosition accordingly, as well as rewarding distance.
                double fraction = (movement_length - required_movement) / movement_length;

                curr_cursor = curr_cursor + movement * static_cast<float>(fraction);
                lazy_travel_distance += movement_length * fraction;
            }
        }

        lazy_end_out = curr_cursor;
        lazy_travel_distance_out = lazy_travel_distance;
        lazy_travel_time_out = std::max(travel_time / clock_rate, MIN_DELTA_TIME);
        raw_lazy_travel_time_out = travel_time;
    }

    inline double raw_hit_window_great(const OsuHitObject& object, const OsuBeatmap& pb) {
        if ((object.type & 8) != 0) return 0;
        OsuHitWindows hit_windows;
        hit_windows.set_difficulty(pb.overall_difficulty);
        return hit_windows.window_for(HIT_RESULT_GREAT);
    }

    inline void create_hit_objects(std::vector<OsuDifficultyHitObject>& out,
                                   std::vector<pppp::shared::DifficultyHitObject*>& object_ptrs,
                                   const OsuBeatmap& pb) {
        out.clear();
        object_ptrs.clear();

        // The first jump is formed by the first two hitobjects of the map.
        // If the map has less than two OsuHitObjects, nothing will be returned.
        if (pb.objects.size() < 2) return;

        double cs = pb.circle_size;

        PositionCtx pos(pb);
        {
            float scale = static_cast<float>(OsuHitObject::calculate_scale_from_cs(cs));
            size_t n = pb.objects.size();
            pos.offset.resize(n);
            pos.stacked.resize(n);
            for (size_t i = 0; i < n; i++) {
                const OsuHitObject& ho = pb.objects[i];
                float off = (ho.type & 8) ? 0.0f : static_cast<float>(ho.stack_height) * scale * -6.4f;
                utils::Vector2 mod_off = {off, off};
                pos.offset[i] = mod_off;
                pos.stacked[i] = ho.position + mod_off;
            }
        }

        out.reserve(pb.objects.size());
        object_ptrs.reserve(pb.objects.size());

        int previous_index = -1;
        const OsuHitObject& first = pb.objects[0];
        if (!OsuHitObject::is_spinner_type(first.type) || first.spins_required > 0) previous_index = 0;

        for (size_t i = 1; i < pb.objects.size(); i++) {
            const OsuHitObject& current = pb.objects[i];

            // Skip instant spinners since they don't affect the difficulty in any way
            if (OsuHitObject::is_spinner_type(current.type) && current.spins_required <= 0) continue;

            if (previous_index >= 0) {
                int object_index = static_cast<int>(out.size());
                out.push_back(OsuDifficultyHitObject(current, pb.objects[static_cast<size_t>(previous_index)],
                                                     pb.clock_rate, object_ptrs, object_index, pb, pos, i,
                                                     static_cast<size_t>(previous_index)));
                object_ptrs.push_back(&out.back());
            }

            previous_index = static_cast<int>(i);
        }
    }
}}} // namespace pppp::osu::internal
