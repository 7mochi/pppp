// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/fruits/difficulty/catch_difficulty_calculator.h"
#include "pppp/fruits/catch_beatmap.h"
#include "pppp/fruits/catch_beatmap_processor.h"
#include "pppp/fruits/difficulty/preprocessing/catch_difficulty_hit_object.h"
#include "pppp/fruits/difficulty/skills/movement.h"
#include "pppp/mods/mods.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pppp { namespace fruits { namespace difficulty {
    namespace {
        void flatten(std::vector<object::CatchHitObject*>& out, object::CatchHitObject& object) {
            out.push_back(&object);
            for (size_t i = 0; i < object.nested.size(); i++) {
                flatten(out, object.nested[i]);
            }
        }

        void create_difficulty_attributes(CatchDifficultyAttributes& out, const CatchBeatmap& pb,
                                          skills::Movement& movement) {
            out.star_rating = std::sqrt(movement.difficulty_value()) * DIFFICULTY_MULTIPLIER;
            out.max_combo = max_combo(pb);
        }
    } // namespace

    void preprocessing::create_hit_objects(std::vector<preprocessing::CatchDifficultyHitObject>& out,
                                           std::vector<preprocessing::DifficultyHitObject*>& object_ptrs,
                                           CatchBeatmap& pb) {
        out.clear();
        object_ptrs.clear();

        float half_catcher_width =
            static_cast<float>(object::CatchHitObject::calculate_catch_width(pb.circle_size)) * 0.5f;

        // For circle sizes above 5.5, reduce the catcher width further to simulate imperfect gameplay.
        half_catcher_width *= 1 - (std::max(0.0f, static_cast<float>(pb.circle_size) - 5.5f) * 0.0625f);

        std::vector<object::CatchHitObject*> palpable;

        // In 2B beatmaps, it is possible that a normal Fruit is placed in the middle of a JuiceStream.
        palpable_objects(palpable, pb);

        out.reserve(palpable.size());
        object_ptrs.reserve(palpable.size());

        const object::CatchHitObject* last_object = 0;
        for (size_t i = 0; i < palpable.size(); i++) {
            const object::CatchHitObject& hit_object = *palpable[i];

            // We want to only consider fruits that contribute to the combo.
            if (hit_object.kind == object::OBJECT_BANANA || hit_object.kind == object::OBJECT_TINY_DROPLET) {
                continue;
            }

            if (last_object != 0) {
                out.push_back(preprocessing::CatchDifficultyHitObject(hit_object, *last_object, pb.clock_rate,
                                                                      half_catcher_width, object_ptrs,
                                                                      static_cast<int>(out.size())));
                object_ptrs.push_back(&out.back());
            }

            last_object = &hit_object;
        }
    }

    Status calculate_difficulty(CatchDifficultyAttributes& out, const beatmaps::Beatmap& beatmap,
                                const pppp::mods::Mod* mods, size_t mod_count) {
        if (!mods && mod_count) {
            return StatusCode::INVALID_ARGUMENT;
        }

        CatchBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) {
            return status;
        }

        out = CatchDifficultyAttributes();

        if (pb.objects.empty()) {
            return StatusCode::OK;
        }

        std::vector<preprocessing::CatchDifficultyHitObject> dho_list;
        std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
        preprocessing::create_hit_objects(dho_list, dho_ptrs, pb);

        skills::Movement movement(mods, mod_count);
        for (size_t i = 0; i < dho_list.size(); i++) {
            movement.process(dho_list[i]);
        }

        create_difficulty_attributes(out, pb, movement);

        return StatusCode::OK;
    }

    Status calculate_difficulty_group_stars(double* stars, const beatmaps::Beatmap& beatmap) {
        using namespace pppp::mods;
        if (!stars || (beatmap.mode != 0 && beatmap.mode != 2)) {
            return StatusCode::INVALID_ARGUMENT;
        }

        const unsigned rates[] = {0, LEGACY_MOD_DOUBLE_TIME, LEGACY_MOD_HALF_TIME};
        const unsigned settings[] = {0, LEGACY_MOD_EASY, LEGACY_MOD_HARD_ROCK};
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        for (size_t d = 0; d < 3; d++) {
            for (size_t r = 0; r < 3; r++) {
                const Mods mods = Mods::from_legacy(settings[d] | rates[r], 2);
                CatchDifficultyAttributes attributes;
                const Status status = calculate_difficulty(attributes, beatmap, mods.data(), mods.size());
                if (!status.ok()) {
                    return status;
                }
                stars[d * 3 + r] = attributes.star_rating;
            }
        }
#else
        const Mods base = Mods::from_legacy(0, 2);
        CatchBeatmap pb;
        const Status status = build(pb, beatmap, base.data(), base.size());
        if (!status.ok()) {
            return status;
        }
        std::fill(stars, stars + 9, 0.0);
        if (pb.objects.empty()) {
            return StatusCode::OK;
        }

        std::vector<preprocessing::CatchDifficultyHitObject> dhos;
        std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
        for (size_t d = 0; d < 3; d++) {
            const Mods difficulty_mods = Mods::from_legacy(settings[d], 2);
            const ModdedDifficulty modded =
                modded_difficulty(beatmap, difficulty_mods.data(), difficulty_mods.size());
            pb.circle_size = modded.circle_size;
            pb.approach_rate = modded.approach_rate;
            pb.clock_rate = difficulty_mods.clock_rate();
            if (d == 1) {
                initialise_hyper_dash(pb);
            } else if (d == 2) {
                apply_position_offsets(pb, beatmap, true);
            }
            preprocessing::create_hit_objects(dhos, dho_ptrs, pb);

            for (size_t r = 0; r < 3; r++) {
                const Mods mods = Mods::from_legacy(settings[d] | rates[r], 2);
                if (r != 0) {
                    const double rate = mods.clock_rate();
                    for (size_t i = 0; i < dhos.size(); i++) {
                        preprocessing::CatchDifficultyHitObject& object = dhos[i];
                        object.delta_time =
                            (object.base_object_start_time - object.last_object_start_time) / rate;
                        object.start_time = object.base_object_start_time / rate;
                        object.end_time = object.start_time;
                        object.clock_rate = rate;
                        object.strain_time = std::max(40.0, object.delta_time);
                    }
                }
                skills::Movement movement(mods.data(), mods.size());
                for (size_t i = 0; i < dhos.size(); i++) {
                    movement.process(dhos[i]);
                }
                stars[d * 3 + r] = std::sqrt(movement.difficulty_value()) * DIFFICULTY_MULTIPLIER;
            }
        }
#endif
        return StatusCode::OK;
    }

    Status calculate_timed_difficulty(std::vector<double>& times,
                                      std::vector<CatchDifficultyAttributes>& attributes,
                                      const beatmaps::Beatmap& beatmap, const pppp::mods::Mod* mods,
                                      size_t mod_count) {
        times.clear();
        attributes.clear();
        if (!mods && mod_count) {
            return StatusCode::INVALID_ARGUMENT;
        }

        CatchBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) {
            return status;
        }

        if (pb.objects.empty()) {
            return StatusCode::OK;
        }

        skills::Movement movement(mods, mod_count);

        CatchBeatmap progressive = pb;
        progressive.objects.clear();
        progressive.all_objects.clear();

        std::vector<preprocessing::CatchDifficultyHitObject> dho_list;
        std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
        preprocessing::create_hit_objects(dho_list, dho_ptrs, pb);

        std::vector<object::CatchHitObject*> palpable;
        palpable_objects(palpable, pb);
        std::vector<const object::CatchHitObject*> base_objects;
        for (size_t i = 0; i < palpable.size(); i++) {
            if (palpable[i]->kind != object::OBJECT_BANANA &&
                palpable[i]->kind != object::OBJECT_TINY_DROPLET) {
                base_objects.push_back(palpable[i]);
            }
        }

        size_t current = 0;

        for (size_t i = 0; i < pb.objects.size(); i++) {
            flatten(progressive.all_objects, pb.objects[i]);

            while (current < dho_list.size() &&
                   base_objects[current + 1]->end_time <= pb.objects[i].end_time) {
                movement.process(dho_list[current]);

                current++;
            }

            CatchDifficultyAttributes step;
            create_difficulty_attributes(step, progressive, movement);
            times.push_back(pb.objects[i].end_time);
            attributes.push_back(step);
        }

        return StatusCode::OK;
    }

    Status calculate_strains(CatchStrains& out, const beatmaps::Beatmap& beatmap, const pppp::mods::Mod* mods,
                             size_t mod_count) {
        out = CatchStrains();
        if (!mods && mod_count) {
            return StatusCode::INVALID_ARGUMENT;
        }

        CatchBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) {
            return status;
        }

        const double section_length = 750;

        std::vector<preprocessing::CatchDifficultyHitObject> dho_list;
        std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
        preprocessing::create_hit_objects(dho_list, dho_ptrs, pb);

        skills::Movement movement(mods, mod_count);
        if (!pb.objects.empty()) {
            for (size_t i = 0; i < dho_list.size(); i++) {
                movement.process(dho_list[i]);
            }
        }

        if (!dho_list.empty()) {
            out.start_time =
                (std::ceil(dho_list[0].start_time / section_length) * section_length - section_length) *
                pb.clock_rate;
        }
        out.section_length = section_length * pb.clock_rate;

        movement.get_current_strain_peaks(out.movement);

        return StatusCode::OK;
    }
}}} // namespace pppp::fruits::difficulty
