// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/mods.h"
#include "pppp/rulesets/mania/beatmap.h"
#include "pppp/rulesets/mania/beatmap_converter.h"
#include "pppp/rulesets/mania/difficulty.h"
#include "pppp/rulesets/mania/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/mania/difficulty/skills/strain.h"
#include "pppp/status.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace pppp { namespace mania { namespace internal {
    const double DIFFICULTY_MULTIPLIER = 0.019;

    inline void create_difficulty_attributes(pppp::mania::DifficultyAttributes& out, const ManiaBeatmap& pb,
                                             Strain& strain) {
        out.star_rating = strain.difficulty_value() * DIFFICULTY_MULTIPLIER;
        out.max_combo = max_combo(pb);
    }

    inline Status calculate_difficulty(pppp::mania::DifficultyAttributes& out, const pppp::Beatmap& beatmap,
                                       const pppp::Mod* mods, size_t mod_count) {
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        ManiaBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        out = pppp::mania::DifficultyAttributes();

        if (pb.objects.empty()) return StatusCode::OK;

        std::vector<const ManiaDifficultyHitObject*> column_history;
        std::vector<ManiaDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        status = create_hit_objects(dho_list, dho_ptrs, column_history, pb, 0);
        if (!status.ok()) return status;

        Strain strain(mods, mod_count, pb.total_columns());
        for (size_t i = 0; i < dho_list.size(); i++) strain.process(dho_list[i]);

        create_difficulty_attributes(out, pb, strain);

        return StatusCode::OK;
    }

    inline Status calculate_summary(double& stars, int& max_combo, const pppp::Beatmap& beatmap,
                                    const pppp::Mod* mods, size_t mod_count) {
        stars = 0.0;
        max_combo = 0;

        pppp::mania::DifficultyAttributes out;
        const Status status = calculate_difficulty(out, beatmap, mods, mod_count);
        if (status.ok()) {
            stars = out.star_rating;
            max_combo = out.max_combo;
        }
        return status;
    }

    struct RoundedObjectIndex {
        int time;
        size_t index;
    };

    inline int compare_rounded_objects(const RoundedObjectIndex& a, const RoundedObjectIndex& b) {
        return a.time - b.time;
    }

    inline const std::vector<ManiaHitObject>& sort_hit_objects(const ManiaBeatmap& pb,
                                                               std::vector<ManiaHitObject>& sorted) {
        const std::vector<ManiaHitObject>& objects = pb.objects;
        if (objects.size() < 2) return objects;

        int previous_time = 0;
        bool strictly_increasing = true;
        for (size_t i = 0; i < objects.size(); i++) {
            const double time = objects[i].start_time;
            if (!(time >= -1000000000.0 && time <= 1000000000.0)) {
                sorted = objects;
                utils::legacy_sort(&sorted[0], sorted.size(), hit_object_start_time_rounded);
                return sorted;
            }
            const int rounded = utils::round_half_even_int(time);
            if (i != 0 && rounded <= previous_time) strictly_increasing = false;
            previous_time = rounded;
        }
        if (strictly_increasing) return objects;

        std::vector<RoundedObjectIndex> indices;
        indices.reserve(objects.size());
        for (size_t i = 0; i < objects.size(); i++) {
            RoundedObjectIndex entry;
            entry.time = utils::round_half_even_int(objects[i].start_time);
            entry.index = i;
            indices.push_back(entry);
        }
        utils::legacy_sort(&indices[0], indices.size(), compare_rounded_objects);
        sorted.clear();
        sorted.reserve(objects.size());
        for (size_t i = 0; i < indices.size(); i++) sorted.push_back(objects[indices[i].index]);
        return sorted;
    }

    inline Status process_hit_objects(Strain& strain, const std::vector<ManiaHitObject>& sorted,
                                      int total_columns, double clock_rate) {
        if (sorted.size() < 2 || total_columns <= 0) return StatusCode::OK;

        const size_t columns = static_cast<size_t>(total_columns);
        const size_t count = sorted.size() - 1;
        std::vector<const ManiaDifficultyHitObject*> column_history;
        if (count > column_history.max_size() / columns) return StatusCode::ALLOCATION;
        column_history.resize(columns, 0);
        std::vector<ManiaDifficultyHitObject> objects;
        std::vector<pppp::shared::DifficultyHitObject*> object_ptrs;
        objects.reserve(count);
        object_ptrs.reserve(count);

        for (size_t i = 1; i < sorted.size(); i++) {
            const ManiaHitObject& object = sorted[i];
            if (object.column < 0 || static_cast<size_t>(object.column) >= columns)
                return StatusCode::INVALID_ARGUMENT;
            objects.push_back(ManiaDifficultyHitObject(object, sorted[i - 1], clock_rate, object_ptrs,
                                                       &column_history[0], columns,
                                                       static_cast<int>(objects.size())));
            ManiaDifficultyHitObject& current = objects.back();
            object_ptrs.push_back(&current);
            strain.process_internal(current);
            column_history[static_cast<size_t>(current.column)] = &current;
        }
        return StatusCode::OK;
    }

    inline Status calculate_rate_star_ratings(double* stars, const pppp::Beatmap& beatmap, unsigned key_mod) {
        const unsigned keys = pppp::LEGACY_MOD_KEY1 | pppp::LEGACY_MOD_KEY2 | pppp::LEGACY_MOD_KEY3 |
                              pppp::LEGACY_MOD_KEY4 | pppp::LEGACY_MOD_KEY5 | pppp::LEGACY_MOD_KEY6 |
                              pppp::LEGACY_MOD_KEY7 | pppp::LEGACY_MOD_KEY8 | pppp::LEGACY_MOD_KEY9;
        if (!stars || (beatmap.mode != 0 && beatmap.mode != 3) || (key_mod & ~keys) ||
            (key_mod && (key_mod & (key_mod - 1)))) {
            return StatusCode::INVALID_ARGUMENT;
        }

        const unsigned rates[] = {0, pppp::LEGACY_MOD_DOUBLE_TIME, pppp::LEGACY_MOD_HALF_TIME};
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        for (size_t i = 0; i < 3; i++) {
            const pppp::Mods mods = pppp::Mods::from_legacy(key_mod | rates[i], pppp::RulesetId::MANIA);
            pppp::mania::DifficultyAttributes attributes;
            const Status status = calculate_difficulty(attributes, beatmap, mods.data(), mods.size());
            if (!status.ok()) return status;
            stars[i] = attributes.star_rating;
        }
#else
        const pppp::Mods base = pppp::Mods::from_legacy(key_mod, pppp::RulesetId::MANIA);
        ManiaBeatmap pb;
        Status status = build(pb, beatmap, base.data(), base.size());
        if (!status.ok()) return status;
        std::fill(stars, stars + 3, 0.0);
        if (pb.objects.empty()) return StatusCode::OK;

        std::vector<ManiaHitObject> sorted_storage;
        const std::vector<ManiaHitObject>& sorted = sort_hit_objects(pb, sorted_storage);
        for (size_t i = 0; i < 3; i++) {
            const pppp::Mods mods = pppp::Mods::from_legacy(key_mod | rates[i], pppp::RulesetId::MANIA);
            Strain strain(mods.data(), mods.size(), pb.total_columns());
            status = process_hit_objects(strain, sorted, pb.total_columns(), mods.clock_rate());
            if (!status.ok()) return status;
            stars[i] = strain.difficulty_value() * DIFFICULTY_MULTIPLIER;
        }
#endif
        return StatusCode::OK;
    }

    inline Status calculate_timed_difficulty(std::vector<double>& times,
                                             std::vector<pppp::mania::DifficultyAttributes>& attributes,
                                             const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                             size_t mod_count) {
        times.clear();
        attributes.clear();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        ManiaBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        if (pb.objects.empty()) return StatusCode::OK;

        Strain strain(mods, mod_count, pb.total_columns());

        ManiaBeatmap progressive = pb;
        progressive.objects.clear();

        std::vector<const ManiaDifficultyHitObject*> column_history;
        std::vector<ManiaDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<ManiaHitObject> sorted;
        status = create_hit_objects(dho_list, dho_ptrs, column_history, pb, &sorted);
        if (!status.ok()) return status;

        size_t current = 0;

        for (size_t i = 0; i < pb.objects.size(); i++) {
            progressive.objects.push_back(pb.objects[i]);

            while (current < dho_list.size() && sorted[current + 1].end_time() <= pb.objects[i].end_time()) {
                strain.process(dho_list[current]);

                current++;
            }

            pppp::mania::DifficultyAttributes step;
            create_difficulty_attributes(step, progressive, strain);
            times.push_back(pb.objects[i].end_time());
            attributes.push_back(step);
        }

        return StatusCode::OK;
    }

    inline Status calculate_strains(pppp::mania::Strains& out, const pppp::Beatmap& beatmap,
                                    const pppp::Mod* mods, size_t mod_count) {
        out = pppp::mania::Strains();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        ManiaBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        const double section_length = 400;

        std::vector<const ManiaDifficultyHitObject*> column_history;
        std::vector<ManiaDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        status = create_hit_objects(dho_list, dho_ptrs, column_history, pb, 0);
        if (!status.ok()) return status;

        Strain strain(mods, mod_count, pb.total_columns());
        if (!pb.objects.empty())
            for (size_t i = 0; i < dho_list.size(); i++) strain.process(dho_list[i]);

        if (!dho_list.empty()) {
            out.start_time =
                (std::ceil(dho_list[0].start_time / section_length) * section_length - section_length) *
                pb.clock_rate;
        }
        out.section_length = section_length * pb.clock_rate;

        const std::vector<pppp::shared::StrainPeak>& peaks = strain.get_current_strain_peaks();
        out.strain.clear();
        out.strain.reserve(peaks.size());
        for (size_t i = 0; i < peaks.size(); i++) out.strain.push_back(peaks[i].value);

        return StatusCode::OK;
    }
}}} // namespace pppp::mania::internal
