// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/mania/beatmap.h"
#include "pppp/rulesets/shared/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/csharp/sort_legacy.h"

#include <algorithm>
#include <vector>

namespace pppp { namespace mania { namespace internal {
    struct ManiaDifficultyHitObject : pppp::shared::DifficultyHitObject {
        int column;
        double column_strain_time;
        const ManiaDifficultyHitObject* const* previous_in_columns;
        size_t previous_in_column_count;

        ManiaDifficultyHitObject(const ManiaHitObject& object, const ManiaHitObject& last_object, double rate,
                                 const std::vector<pppp::shared::DifficultyHitObject*>& objects,
                                 const ManiaDifficultyHitObject* const* previous_in_column,
                                 size_t column_count, int object_index)
            : pppp::shared::DifficultyHitObject(object.start_time, object.end_time(), last_object.start_time,
                                                rate, 0, objects, object_index),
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
    };

    inline Status create_hit_objects(std::vector<ManiaDifficultyHitObject>& out,
                                     std::vector<pppp::shared::DifficultyHitObject*>& object_ptrs,
                                     std::vector<const ManiaDifficultyHitObject*>& column_history,
                                     const ManiaBeatmap& pb, std::vector<ManiaHitObject>* sorted_objects) {
        out.clear();
        object_ptrs.clear();
        column_history.clear();

        std::vector<ManiaHitObject> local_sorted;
        std::vector<ManiaHitObject>& sorted = sorted_objects ? *sorted_objects : local_sorted;
        sorted = pb.objects;
        if (!sorted.empty()) utils::legacy_sort(&sorted[0], sorted.size(), hit_object_start_time_rounded);

        const int total_columns = pb.total_columns();
        if (sorted.size() < 2 || total_columns <= 0) return StatusCode::OK;

        const size_t columns = static_cast<size_t>(total_columns);
        const size_t count = sorted.size() - 1;
        if (count > column_history.max_size() / columns) return StatusCode::ALLOCATION;
        column_history.resize(count * columns, 0);
        out.reserve(count);
        object_ptrs.reserve(count);

        for (size_t i = 1; i < sorted.size(); i++) {
            const ManiaHitObject& object = sorted[i];
            const ManiaHitObject& last_object = sorted[i - 1];
            if (object.column < 0 || static_cast<size_t>(object.column) >= columns)
                return StatusCode::INVALID_ARGUMENT;

            const ManiaDifficultyHitObject** row = &column_history[(i - 1) * columns];
            if (i > 1) {
                std::copy(row - columns, row, row);
                const ManiaDifficultyHitObject& prev_note = out.back();
                // intentionally depends on processing order to match live.
                row[static_cast<size_t>(prev_note.column)] = &prev_note;
            }

            out.push_back(ManiaDifficultyHitObject(object, last_object, pb.clock_rate, object_ptrs, row,
                                                   columns, static_cast<int>(out.size())));
            object_ptrs.push_back(&out.back());
        }
        return StatusCode::OK;
    }
}}} // namespace pppp::mania::internal
