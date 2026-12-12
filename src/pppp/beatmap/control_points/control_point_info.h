// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/beatmap/control_points/difficulty_control_point.h"
#include "pppp/beatmap/control_points/effect_control_point.h"
#include "pppp/beatmap/control_points/timing_control_point.h"
#include "pppp/config.h" // IWYU pragma: export

#include <vector>

namespace pppp { namespace control_points {
    enum EqualitySelection { FIRST_FOUND, LEFTMOST, RIGHTMOST };

    template <typename T>
    void add_to_group(std::vector<T>& points, double time, T point);

    class ControlPointInfo {
    public:
        std::vector<TimingControlPoint> timing_points;
        std::vector<DifficultyControlPoint> difficulty_points;
        std::vector<EffectControlPoint> effect_points;

        void build(const Beatmap& beatmap);

        /// Add a new `ControlPoint`.
        /// Note that the provided control point may not be added if the correct state is already present at
        /// the provided time.
        /// @param time The time at which the control point should be added.
        /// @param control_point The control point to add.
        /// @returns Whether the control point was added.
        bool add(double time, const TimingControlPoint& control_point) {
            if (check_already_existing(time, control_point)) return false;

            add_to_group(timing_points, time, control_point);
            return true;
        }

        /// Add a new `ControlPoint`.
        /// Note that the provided control point may not be added if the correct state is already present at
        /// the provided time.
        /// @param time The time at which the control point should be added.
        /// @param control_point The control point to add.
        /// @returns Whether the control point was added.
        bool add(double time, const DifficultyControlPoint& control_point) {
            if (check_already_existing(time, control_point)) return false;

            add_to_group(difficulty_points, time, control_point);
            return true;
        }

        /// Add a new `ControlPoint`.
        /// Note that the provided control point may not be added if the correct state is already present at
        /// the provided time.
        /// @param time The time at which the control point should be added.
        /// @param control_point The control point to add.
        /// @returns Whether the control point was added.
        bool add(double time, const EffectControlPoint& control_point) {
            if (check_already_existing(time, control_point)) return false;

            add_to_group(effect_points, time, control_point);
            return true;
        }

        /// Finds the timing control point that is active at `time`.
        /// @param time The time to find the timing control point at.
        /// @returns The timing control point.
        const TimingControlPoint* timing_point_at(double time) const {
            return binary_search_with_fallback(timing_points, time,
                                               timing_points.size() > 0 ? &timing_points[0] : 0);
        }

        /// The difficulty point in force at time.
        const DifficultyControlPoint* difficulty_point_at(double time) const {
            return binary_search(difficulty_points, time);
        }

        /// Finds the effect control point that is active at `time`.
        /// @param time The time to find the effect control point at.
        /// @returns The effect control point.
        const EffectControlPoint* effect_point_at(double time) const {
            return binary_search(effect_points, time);
        }

        ControlPointInfo deep_clone() const {
            ControlPointInfo control_point_info;
            control_point_info.timing_points.reserve(timing_points.size());
            control_point_info.difficulty_points.reserve(difficulty_points.size());
            control_point_info.effect_points.reserve(effect_points.size());

            for (size_t i = 0; i < timing_points.size(); i++)
                control_point_info.add(timing_points[i].time, timing_points[i]);
            for (size_t i = 0; i < difficulty_points.size(); i++)
                control_point_info.add(difficulty_points[i].time, difficulty_points[i]);
            for (size_t i = 0; i < effect_points.size(); i++)
                control_point_info.add(effect_points[i].time, effect_points[i]);

            return control_point_info;
        }

        /// Binary searches one of the control point lists to find the active control point at `time`.
        /// Includes logic for returning a specific point when no matching point is found.
        /// @param list The list to search.
        /// @param time The time to find the control point at.
        /// @param fallback The control point to use when `time` is before any control points.
        /// @returns The active control point at `time`, or a fallback `ControlPoint` if none found.
        template <typename T>
        static const T* binary_search_with_fallback(const std::vector<T>& list, double time,
                                                    const T* fallback) {
            const T* found = binary_search(list, time);
            return found != 0 ? found : fallback;
        }

        /// Binary searches one of the control point lists to find the active control point at `time`.
        /// @param list The list to search.
        /// @param time The time to find the control point at.
        /// @returns The active control point at `time`. Will return `null` if there are no control points, or
        /// if the time is before the first control point.
        template <typename T>
        static const T* binary_search(const std::vector<T>& list, double time) {
            int index = binary_search(list, time, RIGHTMOST);

            if (index < 0) index = ~index - 1;

            return index >= 0 ? &list[static_cast<size_t>(index)] : 0;
        }

        /// Binary searches one of the control point lists to find the active control point at `time`.
        /// @param list The list to search.
        /// @param time The time to find the control point at.
        /// @param equality_selection Determines which index to return if there are multiple exact matches.
        /// @returns The index of the control point at `time`. Will return the complement of the index of the
        /// control point after `time` if no exact match is found.
        template <typename T>
        static int binary_search(const std::vector<T>& list, double time,
                                 EqualitySelection equality_selection) {
            const int n = static_cast<int>(list.size());

            if (n == 0) return -1;

            if (time < list[0].time) return -1;

            if (time > list[list.size() - 1].time) return ~n;

            int l = 0;
            int r = n - 1;
            bool equality_found = false;

            while (l <= r) {
                const int pivot = l + ((r - l) >> 1);

                if (list[static_cast<size_t>(pivot)].time < time) {
                    l = pivot + 1;
                } else if (list[static_cast<size_t>(pivot)].time > time) {
                    r = pivot - 1;
                } else {
                    equality_found = true;

                    switch (equality_selection) {
                        case LEFTMOST: r = pivot - 1; break;

                        case RIGHTMOST: l = pivot + 1; break;

                        default:
                        case FIRST_FOUND: return pivot;
                    }
                }
            }

            if (!equality_found) return ~l;

            switch (equality_selection) {
                case LEFTMOST: return l;

                default:
                case RIGHTMOST: return l - 1;
            }
        }

    private:
        /// Check whether `new_point` should be added.
        /// @param time The time to find the timing control point at.
        /// @param new_point A point to be added.
        /// @returns Whether the new point should be added.
        bool check_already_existing(double time, const TimingControlPoint& new_point) const {
            // Timing points are a special case and need to be added regardless of fallback availability.
            const TimingControlPoint* existing = binary_search(timing_points, time);

            return new_point.is_redundant(existing);
        }

        /// Check whether `new_point` should be added.
        /// @param time The time to find the timing control point at.
        /// @param new_point A point to be added.
        /// @returns Whether the new point should be added.
        bool check_already_existing(double time, const DifficultyControlPoint& new_point) const {
            const DifficultyControlPoint fallback(0.0, 1.0);
            const DifficultyControlPoint* existing = difficulty_point_at(time);
            return new_point.is_redundant(existing != 0 ? existing : &fallback);
        }

        /// Check whether `new_point` should be added.
        /// @param time The time to find the timing control point at.
        /// @param new_point A point to be added.
        /// @returns Whether the new point should be added.
        bool check_already_existing(double time, const EffectControlPoint& new_point) const {
            const EffectControlPoint fallback(0.0, false);
            const EffectControlPoint* existing = effect_point_at(time);
            return new_point.is_redundant(existing != 0 ? existing : &fallback);
        }
    };

    template <typename T>
    inline void add_to_group(std::vector<T>& points, double time, T point) {
        point.time = time;

        const int i = ControlPointInfo::binary_search(points, time, FIRST_FOUND);

        if (i >= 0) {
            points[static_cast<size_t>(i)] = point;
            return;
        }

        points.insert(points.begin() + static_cast<ptrdiff_t>(~i), point);
    }

    class LegacyBeatmapDecoder {
    public:
        explicit LegacyBeatmapDecoder(ControlPointInfo& control_point_info_in)
            : control_point_info(control_point_info_in),
              pending_control_points_time(0.0) {
            pending_control_points.reserve(3);
        }

        void add_control_point(
            double time,
            const nonstd::variant<TimingControlPoint, DifficultyControlPoint, EffectControlPoint>& point,
            bool timing_change) {
            if (time != pending_control_points_time) flush_pending_points();

            if (timing_change) pending_control_points.insert(pending_control_points.begin(), point);
            else pending_control_points.push_back(point);

            pending_control_points_time = time;
        }

        void flush_pending_points() {
            // Changes from non-timing-points are added to the end of the list (see addControlPoint()) and
            // should override any changes from timing-points (added to the start of the list).
            unsigned pending_control_point_types = 0;
            for (size_t i = pending_control_points.size(); i > 0; i--) {
                const nonstd::variant<TimingControlPoint, DifficultyControlPoint, EffectControlPoint>& point =
                    pending_control_points[i - 1];
                const unsigned type = 1u << point.index();
                if (pending_control_point_types & type) continue;

                pending_control_point_types |= type;
                add(pending_control_points_time, point);
            }

            pending_control_points.clear();
        }

    private:
        ControlPointInfo& control_point_info;
        std::vector<nonstd::variant<TimingControlPoint, DifficultyControlPoint, EffectControlPoint> >
            pending_control_points;
        double pending_control_points_time;

        void
        add(double time,
            const nonstd::variant<TimingControlPoint, DifficultyControlPoint, EffectControlPoint>& point) {
            if (const TimingControlPoint* timing = nonstd::get_if<TimingControlPoint>(&point)) {
                control_point_info.add(time, *timing);
            } else if (const DifficultyControlPoint* difficulty =
                           nonstd::get_if<DifficultyControlPoint>(&point)) {
                control_point_info.add(time, *difficulty);
            } else if (const EffectControlPoint* effect = nonstd::get_if<EffectControlPoint>(&point)) {
                control_point_info.add(time, *effect);
            }
        }
    };

    inline void ControlPointInfo::build(const Beatmap& beatmap) {
        timing_points.clear();
        difficulty_points.clear();
        effect_points.clear();

        LegacyBeatmapDecoder decoder(*this);

        for (size_t i = 0; i < beatmap.timing_points.size(); i++) {
            const TimingPoint& line = beatmap.timing_points[i];

            const double time = line.time;

            // beatLength is allowed to be NaN to handle an edge case in which some beatmaps use NaN slider
            // velocity to disable slider tick generation.
            const double beat_length = line.beat_length;

            // If beatLength is NaN, speedMultiplier should still be 1 because all comparisons against NaN are
            // false.
            const double speed_multiplier = beat_length < 0 ? 100.0 / -beat_length : 1;

            const bool timing_change = line.uninherited;
            const bool kiai_mode = (line.effects & 1) != 0;

            if (timing_change)
                decoder.add_control_point(time, TimingControlPoint(time, beat_length, line.meter), true);

            DifficultyControlPoint difficulty_point(time, speed_multiplier);
            difficulty_point.generate_ticks = beat_length == beat_length;
            decoder.add_control_point(time, difficulty_point, timing_change);

            EffectControlPoint effect_point(time, kiai_mode);

            // osu!taiko and osu!mania use effect points rather than difficulty points for scroll speed
            // adjustments.
            if (beatmap.mode == 1 || beatmap.mode == 3) effect_point.set_scroll_speed(speed_multiplier);

            decoder.add_control_point(time, effect_point, timing_change);
        }

        decoder.flush_pending_points();
    }

}} // namespace pppp::control_points
