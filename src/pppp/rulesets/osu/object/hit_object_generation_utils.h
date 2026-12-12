// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/osu/beatmap.h"
#include "pppp/rulesets/osu/object/hit_object.h"
#include "pppp/rulesets/osu/object/playfield.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/csharp/random.h"
#include "pppp/utils/math/precision.h"
#include "pppp/utils/vector2.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace pppp { namespace osu { namespace internal {
    // The relative distance to the edge of the playfield before objects' positions should start to "turn
    // around" and curve towards the middle.
    // The closer the hit objects draw to the border, the sharper the turn
    const float PLAYFIELD_EDGE_RATIO = 0.375f;
    const float BORDER_DISTANCE_X = PLAYFIELD_WIDTH * PLAYFIELD_EDGE_RATIO;
    const float BORDER_DISTANCE_Y = PLAYFIELD_HEIGHT * PLAYFIELD_EDGE_RATIO;

    /// Number of previous hitobjects to be shifted together when an object is being moved.
    const int PRECEDING_HITOBJECTS_TO_SHIFT = 10;

    struct ObjectPositionInfo {
        /// The jump angle from the previous hit object to this one, relative to the previous hit object's
        /// jump angle.
        /// @remarks relative_angle of the first hit object in a beatmap represents the absolute angle
        /// from playfield center to the object.
        /// @example If relative_angle is 0, the player's cursor doesn't need to change its direction of
        /// movement when passing the previous object to reach this one.
        float relative_angle;

        /// The jump distance from the previous hit object to this one.
        /// @remarks distance_from_previous of the first hit object in a beatmap is relative to the
        /// playfield center.
        float distance_from_previous;

        /// The rotation of the hit object, relative to its jump angle.
        /// For sliders, this is defined as the angle from the slider's start position to the end of its
        /// path, relative to its jump angle. For hit circles and spinners, this property is ignored.
        float rotation;

        /// The hit object associated with this ObjectPositionInfo.
        size_t object;
    };

    /// Rotates vector "initial" towards vector "destination".
    /// @param initial The vector to be rotated.
    /// @param destination The vector that "initial" should be rotated towards.
    /// @param rotation_ratio How much "initial" should be rotated. 0 means no rotation. 1 means "initial"
    /// is fully rotated to equal "destination".
    /// @returns The rotated vector.
    pppp::utils::Vector2 rotate_vector_towards_vector(pppp::utils::Vector2 initial,
                                                      pppp::utils::Vector2 destination, float rotation_ratio);

    /// Rotate a hit object away from the playfield edge, while keeping a constant distance
    /// from the previous object.
    /// @remarks The extent of rotation depends on the position of the hit object. Hit objects
    /// closer to the playfield edge will be rotated to a larger extent.
    /// @param prev_object_pos Position of the previous hit object.
    /// @param pos_relative_to_prev Position of the hit object to be rotated, relative to the previous hit
    /// object.
    /// @param rotation_ratio The extent of rotation. 0 means the hit object is never rotated. 1 means the
    /// hit object will be fully rotated towards playfield center when it is originally at playfield edge.
    /// @returns The new position of the hit object, relative to the previous one.
    pppp::utils::Vector2 rotate_away_from_edge(pppp::utils::Vector2 prev_object_pos,
                                               pppp::utils::Vector2 pos_relative_to_prev,
                                               float rotation_ratio);

    /// Flips the position of the Slider around its start position horizontally.
    /// @param pb The beatmap whose slider is flipped.
    /// @param slider_index The slider to be flipped.
    void flip_slider_in_place_horizontally(OsuBeatmap& pb, int slider_index);

    /// Rotate a slider about its start position by the specified angle.
    /// @param pb The beatmap whose slider is rotated.
    /// @param slider_index The slider to be rotated.
    /// @param rotation The angle, measured in radians, to rotate the slider by.
    void rotate_slider(OsuBeatmap& pb, int slider_index, float rotation);

    /// @param pb The beatmap ho is a part of.
    /// @param ho The OsuHitObject that should be checked.
    /// @param downbeats_only If true, this method only returns true if ho is on a downbeat.
    /// If false, it returns true if ho is on any beat.
    /// @returns true if ho is on a (down-)beat, false otherwise.
    bool is_hit_object_on_beat(const OsuBeatmap& pb, const OsuHitObject& ho, bool downbeats_only);

    /// Generates a random number from a normal distribution using the Box-Muller transform.
    float random_gaussian(pppp::utils::DotNetRandom& rng, float mean, float std_dev);

    /// Generate a list of ObjectPositionInfos containing information for how the given list of
    /// OsuHitObjects are positioned.
    /// @param pb The beatmap whose hit objects are processed.
    /// @returns A list of ObjectPositionInfos describing how each hit object is positioned relative to
    /// the previous one.
    std::vector<ObjectPositionInfo> generate_position_infos(const OsuBeatmap& pb);

    /// Reposition the hit objects according to the information in `infos`.
    /// @param pb The beatmap whose hit objects are repositioned.
    /// @param infos Position information for each hit object.
    void reposition_hit_objects(OsuBeatmap& pb, const std::vector<ObjectPositionInfo>& infos);

    /// Rotate a vector by the specified angle.
    /// @param v The vector to be rotated.
    /// @param rotation The angle, measured in radians, to rotate the vector by.
    /// @returns The rotated vector.
    inline utils::Vector2 rotate_vector(utils::Vector2 v, float rotation) {
        float angle = utils::atan2f(v.y, v.x) + rotation;
        float len = length(v);
        return utils::vec2(len * utils::cosf(angle), len * utils::sinf(angle));
    }

    struct WorkingObject {
        float rotation_original;
        utils::Vector2 position_modified;
        utils::Vector2 end_position_modified;
        size_t info;
    };

    struct Bounds {
        float left, top, width, height;
        float right() const { return left + width; }
        float bottom() const { return top + height; }
    };

    /// Get the absolute rotation of a slider, defined as the angle from its start position to the end of
    /// its path.
    /// @param sl The slider to process.
    /// @returns The angle in radians.
    inline float get_slider_rotation(const PlayableSlider& sl) {
        utils::Vector2 end = slider_position_at(sl, 1);
        return utils::atan2f(end.y, end.x);
    }

    /// Get the absolute difference between 2 angles measured in Radians.
    /// @param a1 The first angle
    /// @param a2 The second angle
    /// @returns The absolute difference with interval [0, PI)
    inline float get_angle_difference(float a1, float a2) {
        float diff = std::fmod(std::fabs(a1 - a2), utils::PI_F * 2);
        return std::min(diff, utils::PI_F * 2 - diff);
    }

    /// Clamp a position to playfield, keeping a specified distance from the edges.
    /// @param position The position to be clamped.
    /// @param padding The minimum distance allowed from playfield edges.
    /// @returns The clamped position.
    inline utils::Vector2 clamp_to_playfield_with_padding(utils::Vector2 position, float padding) {
        return utils::vec2(static_cast<float>(utils::clamp(position.x, padding, PLAYFIELD_WIDTH - padding)),
                           static_cast<float>(utils::clamp(position.y, padding, PLAYFIELD_HEIGHT - padding)));
    }

    /// Estimate the centre of mass of a slider relative to its start position.
    /// @param sl The slider to process.
    /// @returns The centre of mass of the slider.
    inline utils::Vector2 calculate_centre_of_mass(const PlayableSlider& sl) {
        const double sample_step = 50;
        double path_distance = sl.cumulative_lengths.empty() ? 0.0 : sl.cumulative_lengths.back();
        if (path_distance <= sample_step) {
            utils::Vector2 end = slider_position_at(sl, 1);
            return utils::vec2(end.x / 2, end.y / 2);
        }
        int count = 0;
        utils::Vector2 sum = utils::vec2(0.0f, 0.0f);
        // NOLINTNEXTLINE(cert-flp30-c)
        for (double i = 0; i < path_distance; i += sample_step) {
            sum = sum + slider_position_at(sl, i / path_distance);
            count++;
        }
        return utils::vec2(sum.x / static_cast<float>(count), sum.y / static_cast<float>(count));
    }

    /// Calculates a rectangle which contains all of the possible movements of the slider (in relative X/Y
    /// coordinates) such that the entire slider is inside the playfield.
    /// @param pb The beatmap the slider belongs to, for its hit object radius.
    /// @param sl The slider for which to calculate a movement bounding box.
    /// @returns A rectangle which contains all of the possible movements of the slider such that the
    /// entire slider is inside the playfield.
    /// @remarks If the slider is larger than the playfield, the returned rectangle may have negative
    /// width/height.
    inline Bounds calculate_possible_movement_bounds(const OsuBeatmap& pb, const PlayableSlider& sl) {
        float min_x = INFINITY, max_x = -INFINITY, min_y = INFINITY, max_y = -INFINITY;
        for (size_t i = 0; i < sl.path.size(); i++) {
            min_x = std::min(min_x, sl.path[i].x);
            max_x = std::max(max_x, sl.path[i].x);
            min_y = std::min(min_y, sl.path[i].y);
            max_y = std::max(max_y, sl.path[i].y);
        }
        float radius = static_cast<float>(object_radius(pb));
        min_x -= radius;
        min_y -= radius;
        max_x += radius;
        max_y += radius;
        float left = -min_x, right = PLAYFIELD_WIDTH - max_x, top = -min_y, bottom = PLAYFIELD_HEIGHT - max_y;
        Bounds b = {left, top, right - left, bottom - top};
        return b;
    }
    inline utils::Vector2 rotate_vector_towards_vector(utils::Vector2 initial, utils::Vector2 destination,
                                                       float rotation_ratio) {
        float initial_angle = utils::atan2f(initial.y, initial.x);
        float dest_angle = utils::atan2f(destination.y, destination.x);
        float diff = dest_angle - initial_angle;
        while (diff < -utils::PI_F) diff += 2 * utils::PI_F;
        while (diff > utils::PI_F) diff -= 2 * utils::PI_F;
        float final_angle = initial_angle + rotation_ratio * diff;
        float len = length(initial);
        return utils::vec2(len * utils::cosf(final_angle), len * utils::sinf(final_angle));
    }

    inline utils::Vector2 rotate_away_from_edge(utils::Vector2 prev_object_pos,
                                                utils::Vector2 pos_relative_to_prev, float rotation_ratio) {
        float relative_rotation_distance = 0.0f;
        utils::Vector2 middle = playfield_centre();
        if (prev_object_pos.x < middle.x) {
            relative_rotation_distance = std::max((BORDER_DISTANCE_X - prev_object_pos.x) / BORDER_DISTANCE_X,
                                                  relative_rotation_distance);
        } else {
            relative_rotation_distance =
                std::max((prev_object_pos.x - (PLAYFIELD_WIDTH - BORDER_DISTANCE_X)) / BORDER_DISTANCE_X,
                         relative_rotation_distance);
        }
        if (prev_object_pos.y < middle.y) {
            relative_rotation_distance = std::max((BORDER_DISTANCE_Y - prev_object_pos.y) / BORDER_DISTANCE_Y,
                                                  relative_rotation_distance);
        } else {
            relative_rotation_distance =
                std::max((prev_object_pos.y - (PLAYFIELD_HEIGHT - BORDER_DISTANCE_Y)) / BORDER_DISTANCE_Y,
                         relative_rotation_distance);
        }
        return rotate_vector_towards_vector(pos_relative_to_prev, middle - prev_object_pos,
                                            std::min(1.0f, relative_rotation_distance * rotation_ratio));
    }

    inline void compute_modified_position(OsuBeatmap& pb, const std::vector<ObjectPositionInfo>& infos,
                                          WorkingObject& current, const WorkingObject* previous,
                                          const WorkingObject* before_previous) {
        const ObjectPositionInfo& pi = infos[current.info];
        OsuHitObject& ho = pb.objects[pi.object];

        float previous_absolute_angle = 0.0f;
        if (previous) {
            const OsuHitObject& prev_ho = pb.objects[infos[previous->info].object];
            if (prev_ho.slider >= 0) {
                previous_absolute_angle = get_slider_rotation(pb.sliders[prev_ho.slider]);
            } else {
                utils::Vector2 earliest = before_previous
                                              ? object_end_position(pb, infos[before_previous->info].object)
                                              : playfield_centre();
                utils::Vector2 relative = prev_ho.position - earliest;
                previous_absolute_angle = utils::atan2f(relative.y, relative.x);
            }
        }

        float absolute_angle = previous_absolute_angle + pi.relative_angle;
        utils::Vector2 pos_relative_to_prev =
            utils::vec2(pi.distance_from_previous * utils::cosf(absolute_angle),
                        pi.distance_from_previous * utils::sinf(absolute_angle));
        utils::Vector2 last_end_position = previous ? previous->end_position_modified : playfield_centre();
        pos_relative_to_prev = rotate_away_from_edge(last_end_position, pos_relative_to_prev, 0.5f);
        current.position_modified = last_end_position + pos_relative_to_prev;

        if (ho.slider < 0) return;

        absolute_angle = utils::atan2f(pos_relative_to_prev.y, pos_relative_to_prev.x);
        const PlayableSlider& sl = pb.sliders[ho.slider];
        utils::Vector2 com_original = calculate_centre_of_mass(sl);
        utils::Vector2 com_modified =
            rotate_vector(com_original, pi.rotation + absolute_angle - get_slider_rotation(sl));
        com_modified = rotate_away_from_edge(current.position_modified, com_modified, 0.5f);
        float relative_rotation =
            utils::atan2f(com_modified.y, com_modified.x) - utils::atan2f(com_original.y, com_original.x);
        if (!utils::almost_equals(relative_rotation, 0.0f)) rotate_slider(pb, ho.slider, relative_rotation);
    }

    inline utils::Vector2 clamp_hit_circle_to_playfield(OsuBeatmap& pb,
                                                        const std::vector<ObjectPositionInfo>& infos,
                                                        WorkingObject& wo) {
        OsuHitObject& ho = pb.objects[infos[wo.info].object];
        utils::Vector2 previous_position = wo.position_modified;
        wo.end_position_modified = wo.position_modified =
            clamp_to_playfield_with_padding(wo.position_modified, static_cast<float>(object_radius(pb)));
        ho.position = wo.position_modified;
        return wo.position_modified - previous_position;
    }

    inline utils::Vector2 clamp_slider_to_playfield(OsuBeatmap& pb,
                                                    const std::vector<ObjectPositionInfo>& infos,
                                                    WorkingObject& wo) {
        size_t obj = infos[wo.info].object;
        OsuHitObject& ho = pb.objects[obj];
        int s = ho.slider;
        Bounds bounds = calculate_possible_movement_bounds(pb, pb.sliders[s]);

        if (bounds.width < 0 || bounds.height < 0) {
            float current_rotation = get_slider_rotation(pb.sliders[s]);
            float diff1 = get_angle_difference(wo.rotation_original, current_rotation);
            float diff2 = get_angle_difference(wo.rotation_original + utils::PI_F, current_rotation);
            if (diff1 < diff2) {
                rotate_slider(pb, s, wo.rotation_original - get_slider_rotation(pb.sliders[s]));
            } else {
                rotate_slider(pb, s, wo.rotation_original + utils::PI_F - get_slider_rotation(pb.sliders[s]));
            }
            bounds = calculate_possible_movement_bounds(pb, pb.sliders[s]);
        }

        utils::Vector2 previous_position = wo.position_modified;
        float new_x =
            bounds.width < 0
                ? static_cast<float>(utils::clamp(bounds.left, 0.0f, PLAYFIELD_WIDTH))
                : static_cast<float>(utils::clamp(previous_position.x, bounds.left, bounds.right()));
        float new_y =
            bounds.height < 0
                ? static_cast<float>(utils::clamp(bounds.top, 0.0f, PLAYFIELD_HEIGHT))
                : static_cast<float>(utils::clamp(previous_position.y, bounds.top, bounds.bottom()));
        ho.position = wo.position_modified = utils::vec2(new_x, new_y);
        wo.end_position_modified = object_end_position(pb, obj);
        return wo.position_modified - previous_position;
    }

    inline void apply_decreasing_shift(OsuBeatmap& pb, const std::vector<size_t>& objects,
                                       utils::Vector2 shift) {
        float radius = static_cast<float>(object_radius(pb));
        int count = static_cast<int>(objects.size());
        for (int i = 0; i < count; i++) {
            OsuHitObject& ho = pb.objects[objects[i]];
            utils::Vector2 position =
                ho.position + shift * (static_cast<float>(count - i) / static_cast<float>(count + 1));
            ho.position = clamp_to_playfield_with_padding(position, radius);
        }
    }

    inline void flip_slider_in_place_horizontally(OsuBeatmap& pb, int slider_index) {
        PlayableSlider& sl = pb.sliders[slider_index];
        for (size_t k = 0; k < sl.control_points.size(); k++) {
            utils::Vector2 flipped = {-sl.control_points[k].x, sl.control_points[k].y};
            set_control_point(sl.control_points[k], flipped);
        }
        slider_recompute(pb, slider_index);
    }

    inline void rotate_slider(OsuBeatmap& pb, int slider_index, float rotation) {
        PlayableSlider& sl = pb.sliders[slider_index];
        for (size_t k = 0; k < sl.control_points.size(); k++)
            set_control_point(sl.control_points[k], rotate_vector(sl.control_points[k], rotation));
        slider_recompute(pb, slider_index);
    }

    inline bool is_hit_object_on_beat(const OsuBeatmap& pb, const OsuHitObject& ho, bool downbeats_only) {
        const pppp::control_points::TimingControlPoint* tp = timing_point_at(pb, ho.time);
        double tp_time = tp ? tp->time : 0.0;
        double beat_length = tp ? tp->beat_length() : 1000.0;
        int meter = tp ? tp->time_signature : 4;
        double time_since = ho.time - tp_time;
        if (downbeats_only) beat_length *= meter;

        return std::fmod(std::fabs(time_since + 1), beat_length) < 2;
    }

    inline float random_gaussian(utils::DotNetRandom& rng, float mean, float std_dev) {
        double x1 = 1 - rng.next_double();
        double x2 = 1 - rng.next_double();
        double std_normal = std::sqrt(-2 * std::log(x1)) * std::sin(2 * utils::PI_D * x2);
        return mean + std_dev * static_cast<float>(std_normal);
    }

    inline std::vector<ObjectPositionInfo> generate_position_infos(const OsuBeatmap& pb) {
        std::vector<ObjectPositionInfo> infos;
        utils::Vector2 previous_position = playfield_centre();
        float previous_angle = 0.0f;
        for (size_t i = 0; i < pb.objects.size(); i++) {
            const OsuHitObject& ho = pb.objects[i];
            utils::Vector2 relative = ho.position - previous_position;
            float absolute_angle = utils::atan2f(relative.y, relative.x);
            float relative_angle = absolute_angle - previous_angle;
            ObjectPositionInfo info;
            info.relative_angle = relative_angle;
            info.distance_from_previous = length(relative);
            info.rotation = 0.0f;
            info.object = i;
            if (ho.slider >= 0) {
                float absolute_rotation = get_slider_rotation(pb.sliders[ho.slider]);
                info.rotation = absolute_rotation - absolute_angle;
                absolute_angle = absolute_rotation;
            }
            infos.push_back(info);
            previous_position = object_end_position(pb, i);
            previous_angle = absolute_angle;
        }
        return infos;
    }

    inline void reposition_hit_objects(OsuBeatmap& pb, const std::vector<ObjectPositionInfo>& infos) {
        std::vector<WorkingObject> working(infos.size());
        for (size_t i = 0; i < infos.size(); i++) {
            const OsuHitObject& ho = pb.objects[infos[i].object];
            working[i].info = i;
            working[i].rotation_original = ho.slider >= 0 ? get_slider_rotation(pb.sliders[ho.slider]) : 0.0f;
            working[i].position_modified = ho.position;
            working[i].end_position_modified = object_end_position(pb, infos[i].object);
        }

        WorkingObject* previous = 0;
        for (size_t i = 0; i < working.size(); i++) {
            WorkingObject& current = working[i];
            OsuHitObject& ho = pb.objects[infos[i].object];
            if (ho.type & 8) {
                previous = &current;
                continue;
            }
            compute_modified_position(pb, infos, current, previous, i > 1 ? &working[i - 2] : 0);

            utils::Vector2 shift = utils::vec2(0.0f, 0.0f);
            if (ho.slider >= 0) shift = clamp_slider_to_playfield(pb, infos, current);
            else shift = clamp_hit_circle_to_playfield(pb, infos, current);

            if (shift.x != 0.0f || shift.y != 0.0f) {
                std::vector<size_t> to_be_shifted;
                for (int j = static_cast<int>(i) - 1;
                     j >= static_cast<int>(i) - PRECEDING_HITOBJECTS_TO_SHIFT && j >= 0; j--) {
                    const OsuHitObject& pj = pb.objects[infos[j].object];
                    // only shift hit circles
                    if (pj.slider >= 0 || (pj.type & 8)) break;
                    to_be_shifted.push_back(infos[j].object);
                }
                if (!to_be_shifted.empty()) apply_decreasing_shift(pb, to_be_shifted, shift);
            }
            previous = &current;
        }
    }
}}} // namespace pppp::osu::internal
