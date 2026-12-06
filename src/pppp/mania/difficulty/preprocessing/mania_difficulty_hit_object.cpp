// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/mania/difficulty/preprocessing/mania_difficulty_hit_object.h"

namespace pppp { namespace mania { namespace difficulty { namespace preprocessing {
    ManiaDifficultyHitObject::ManiaDifficultyHitObject(
        const ManiaHitObject& object, const ManiaHitObject& last_object, double rate,
        const std::vector<DifficultyHitObject*>& objects,
        const ManiaDifficultyHitObject* const* previous_in_column, size_t column_count, int object_index)
        : DifficultyHitObject(object.start_time, object.end_time(), last_object.start_time, rate, 0, objects,
                              object_index),
          column(0),
          column_strain_time(0.0),
          previous_in_columns(previous_in_column),
          previous_in_column_count(column_count) {
        column = object.column;
        const ManiaDifficultyHitObject* previous_in_column_object =
            previous_in_column[static_cast<size_t>(object.column)];
        column_strain_time =
            previous_in_column_object ? start_time - previous_in_column_object->start_time : start_time;

    }
}}}} // namespace pppp::mania::difficulty::preprocessing
