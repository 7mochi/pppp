// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/mods.h"
#include "pppp/rulesets/fruits/beatmap.h"
#include "pppp/rulesets/fruits/difficulty.h"
#include "pppp/rulesets/fruits/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/fruits/difficulty/preprocessing/flow.h"
#include "pppp/rulesets/fruits/difficulty/skills/movement.h"
#include "pppp/status.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace pppp { namespace fruits { namespace internal {
    const double DIFFICULTY_MULTIPLIER = 5.94;

    inline void flatten(std::vector<CatchHitObject*>& out, CatchHitObject& object) {
        out.push_back(&object);
        for (size_t i = 0; i < object.nested.size(); i++) flatten(out, object.nested[i]);
    }

    inline void create_difficulty_attributes(pppp::fruits::DifficultyAttributes& out, const CatchBeatmap& pb,
                                             Movement& movement) {
        out.star_rating = std::sqrt(movement.difficulty_value()) * DIFFICULTY_MULTIPLIER;
        out.max_combo = max_combo(pb);
    }

    inline Status calculate_difficulty(pppp::fruits::DifficultyAttributes& out, const pppp::Beatmap& beatmap,
                                       const pppp::Mod* mods, size_t mod_count) {
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        CatchBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        out = pppp::fruits::DifficultyAttributes();

        if (pb.objects.empty()) return StatusCode::OK;

        std::vector<CatchDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<Flow> flows;
        create_hit_objects(dho_list, dho_ptrs, pb, flows);

        Movement movement(mods, mod_count, static_cast<double>(pb.circle_size));
        for (size_t i = 0; i < dho_list.size(); i++) movement.process(dho_list[i]);

        create_difficulty_attributes(out, pb, movement);

        return StatusCode::OK;
    }

    inline Status calculate_mod_group_star_ratings(double* stars, const pppp::Beatmap& beatmap) {
        if (!stars || (beatmap.mode != 0 && beatmap.mode != 2)) return StatusCode::INVALID_ARGUMENT;

        const unsigned rates[] = {0, pppp::LEGACY_MOD_DOUBLE_TIME, pppp::LEGACY_MOD_HALF_TIME};
        const unsigned settings[] = {0, pppp::LEGACY_MOD_EASY, pppp::LEGACY_MOD_HARD_ROCK};
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        for (size_t d = 0; d < 3; d++) {
            for (size_t r = 0; r < 3; r++) {
                const pppp::Mods mods =
                    pppp::Mods::from_legacy(settings[d] | rates[r], pppp::RulesetId::FRUITS);
                pppp::fruits::DifficultyAttributes attributes;
                const Status status = calculate_difficulty(attributes, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
                stars[d * 3 + r] = attributes.star_rating;
            }
        }
#else
        const pppp::Mods base = pppp::Mods::from_legacy(0, pppp::RulesetId::FRUITS);
        CatchBeatmap pb;
        const Status status = build(pb, beatmap, base.data(), base.size());
        if (!status.ok()) return status;
        std::fill(stars, stars + 9, 0.0);
        if (pb.objects.empty()) return StatusCode::OK;

        std::vector<CatchDifficultyHitObject> dhos;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<Flow> flows;
        for (size_t d = 0; d < 3; d++) {
            const pppp::Mods difficulty_mods = pppp::Mods::from_legacy(settings[d], pppp::RulesetId::FRUITS);
            const ModdedDifficulty modded =
                modded_difficulty(beatmap, difficulty_mods.data(), difficulty_mods.size());
            pb.circle_size = modded.circle_size;
            pb.approach_rate = modded.approach_rate;
            pb.clock_rate = difficulty_mods.clock_rate();
            if (d == 1) initialise_hyper_dash(pb);
            else if (d == 2) apply_position_offsets(pb, beatmap, true);
            create_hit_objects(dhos, dho_ptrs, pb, flows);

            for (size_t r = 0; r < 3; r++) {
                const pppp::Mods mods =
                    pppp::Mods::from_legacy(settings[d] | rates[r], pppp::RulesetId::FRUITS);
                if (r != 0) {
                    const double rate = mods.clock_rate();
                    for (size_t i = 0; i < dhos.size(); i++) {
                        CatchDifficultyHitObject& object = dhos[i];
                        object.delta_time =
                            (object.base_object_start_time - object.last_object_start_time) / rate;
                        object.start_time = object.base_object_start_time / rate;
                        object.end_time = object.start_time;
                        object.clock_rate = rate;
                        object.strain_time = std::max(40.0, object.delta_time);
                    }
                    for (size_t i = 0; i < flows.size(); i++) flows[i].update_properties();
                }
                Movement movement(mods.data(), mods.size(), static_cast<double>(pb.circle_size));
                for (size_t i = 0; i < dhos.size(); i++) movement.process(dhos[i]);
                stars[d * 3 + r] = std::sqrt(movement.difficulty_value()) * DIFFICULTY_MULTIPLIER;
            }
        }
#endif
        return StatusCode::OK;
    }

    inline Status calculate_summary(double& stars, int& max_combo, const pppp::Beatmap& beatmap,
                                    const pppp::Mod* mods, size_t mod_count) {
        stars = 0.0;
        max_combo = 0;

        pppp::fruits::DifficultyAttributes out;
        const Status status = calculate_difficulty(out, beatmap, mods, mod_count);
        if (status.ok()) {
            stars = out.star_rating;
            max_combo = out.max_combo;
        }
        return status;
    }

    inline Status calculate_timed_difficulty(std::vector<double>& times,
                                             std::vector<pppp::fruits::DifficultyAttributes>& attributes,
                                             const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                             size_t mod_count) {
        times.clear();
        attributes.clear();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        CatchBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        if (pb.objects.empty()) return StatusCode::OK;

        Movement movement(mods, mod_count, static_cast<double>(pb.circle_size));

        CatchBeatmap progressive = pb;
        progressive.objects.clear();
        progressive.all_objects.clear();

        std::vector<CatchDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<Flow> flows;
        create_hit_objects(dho_list, dho_ptrs, pb, flows);

        std::vector<CatchHitObject*> palpable;
        palpable_objects(palpable, pb);
        std::vector<const CatchHitObject*> base_objects;
        for (size_t i = 0; i < palpable.size(); i++)
            if (palpable[i]->kind != OBJECT_BANANA && palpable[i]->kind != OBJECT_TINY_DROPLET)
                base_objects.push_back(palpable[i]);

        size_t current = 0;

        for (size_t i = 0; i < pb.objects.size(); i++) {
            flatten(progressive.all_objects, pb.objects[i]);

            while (current < dho_list.size() &&
                   base_objects[current + 1]->end_time <= pb.objects[i].end_time) {
                movement.process(dho_list[current]);

                current++;
            }

            pppp::fruits::DifficultyAttributes step;
            create_difficulty_attributes(step, progressive, movement);
            times.push_back(pb.objects[i].end_time);
            attributes.push_back(step);
        }

        return StatusCode::OK;
    }

    inline Status calculate_strains(pppp::fruits::Strains& out, const pppp::Beatmap& beatmap,
                                    const pppp::Mod* mods, size_t mod_count) {
        out = pppp::fruits::Strains();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        CatchBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        const double section_length = 750;

        std::vector<CatchDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<Flow> flows;
        create_hit_objects(dho_list, dho_ptrs, pb, flows);

        Movement movement(mods, mod_count, static_cast<double>(pb.circle_size));
        if (!pb.objects.empty())
            for (size_t i = 0; i < dho_list.size(); i++) movement.process(dho_list[i]);

        if (!dho_list.empty()) {
            out.start_time =
                (std::ceil(dho_list[0].start_time / section_length) * section_length - section_length) *
                pb.clock_rate;
        }
        out.section_length = section_length * pb.clock_rate;

        movement.get_current_strain_peaks(out.movement);

        return StatusCode::OK;
    }
}}} // namespace pppp::fruits::internal
