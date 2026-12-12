// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include <cstddef>
#include <vector>

namespace pppp { namespace shared {
    class DifficultyHitObject {
    public:
        /// The index of this DifficultyHitObject in the list of all DifficultyHitObjects.
        int index;

        /// The start time of the HitObject this difficulty hit object wraps.
        double base_object_start_time;

        /// The start time of the last HitObject which occurs before the base object.
        double last_object_start_time;

        /// Amount of time elapsed between base_object_start_time and last_object_start_time, adjusted by
        /// clockrate.
        double delta_time;

        /// Clockrate adjusted start time of the base object.
        double start_time;

        /// Clockrate adjusted end time of the base object.
        double end_time;

        /// Beatmap playback rate.
        double clock_rate;

        double hit_window_great;

        /// Creates a new DifficultyHitObject.
        /// @param base_object_time_in The start time of the HitObject which this DifficultyHitObject wraps.
        /// @param base_object_end_time The end time of the HitObject which this DifficultyHitObject wraps.
        /// @param last_object_time_in The start time of the last HitObject which occurs before the wrapped
        /// one in the beatmap.
        /// @param clock_rate_in The rate at which the gameplay clock is run at.
        /// @param raw_hit_window_great The great hit window of the wrapped HitObject, or of its first
        /// nested object with hit windows.
        /// @param objects The list of DifficultyHitObjects in the current beatmap.
        /// @param index_in The index of this DifficultyHitObject in the objects list.
        DifficultyHitObject(double base_object_time_in, double base_object_end_time,
                            double last_object_time_in, double clock_rate_in, double raw_hit_window_great,
                            const std::vector<DifficultyHitObject*>& objects, int index_in)
            : index(index_in),
              base_object_start_time(base_object_time_in),
              last_object_start_time(last_object_time_in),
              delta_time((base_object_time_in - last_object_time_in) / clock_rate_in),
              start_time(base_object_time_in / clock_rate_in),
              end_time(base_object_end_time / clock_rate_in),
              clock_rate(clock_rate_in),
              hit_window_great(2 * raw_hit_window_great / clock_rate_in),
              difficulty_hit_objects(&objects) {}

        DifficultyHitObject* previous(int skip_count = 0) const {
            int target = index - (skip_count + 1);
            return target >= 0 && target < static_cast<int>(difficulty_hit_objects->size())
                       ? (*difficulty_hit_objects)[static_cast<std::size_t>(target)]
                       : 0;
        }

        DifficultyHitObject* next(int skip_count = 0) const {
            int target = index + (skip_count + 1);
            return target >= 0 && target < static_cast<int>(difficulty_hit_objects->size())
                       ? (*difficulty_hit_objects)[static_cast<std::size_t>(target)]
                       : 0;
        }

    private:
        const std::vector<DifficultyHitObject*>* difficulty_hit_objects;
    };
}} // namespace pppp::shared
