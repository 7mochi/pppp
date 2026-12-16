// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/mods.h"
#include "pppp/rulesets/osu/difficulty.h"
#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/osu/difficulty/skills/aim.h"
#include "pppp/rulesets/osu/difficulty/skills/flashlight.h"
#include "pppp/rulesets/osu/difficulty/skills/reading.h"
#include "pppp/rulesets/osu/difficulty/skills/speed.h"
#include "pppp/rulesets/osu/object/hit_object.h"
#include "pppp/rulesets/osu/performance/base_performance.h"
#include "pppp/rulesets/osu/performance/legacy_score_simulator.h"
#include "pppp/slider_event.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace pppp { namespace osu { namespace internal {
    inline double sum_cognition_difficulty(double reading, double flashlight) {
        if (reading <= 0) return flashlight;

        if (flashlight <= 0) return reading;

        // Nerf flashlight value in cognition sum when reading is greater than flashlight
        return utils::norm(PERFORMANCE_NORM_EXPONENT, reading,
                           flashlight * utils::clamp(flashlight / reading, 0.25, 1.0));
    }

    inline double calculate_aim_difficulty_rating(double difficulty_value) {
        return utils::pow(difficulty_value, 0.63) * 0.02275;
    }

    inline double calculate_difficulty_rating(double difficulty_value) {
        return std::sqrt(difficulty_value) * 0.0675;
    }

    inline double calculate_star_rating(double base_performance) {
        return utils::cbrt(base_performance * PERFORMANCE_BASE_MULTIPLIER);
    }

    inline void add_object_counts(DifficultyAttributes& out, const OsuBeatmap& pb, const OsuHitObject& ho) {
        if (ho.slider >= 0) out.slider_count++;
        else if (ho.type & 8) out.spinner_count++;
        else out.hit_circle_count++;

        if (ho.slider >= 0) {
            const std::vector<pppp::SliderEventDescriptor>& events = pb.sliders[ho.slider].slider_events();
            for (size_t j = 0; j < events.size(); j++) {
                if (events[j].type == pppp::SLIDER_EVENT_TICK ||
                    events[j].type == pppp::SLIDER_EVENT_REPEAT) {
                    out.large_tick_count++;
                }
                if (events[j].type != pppp::SLIDER_EVENT_LEGACY_LAST_TICK) out.max_combo++;
            }
        } else {
            out.max_combo++;
        }
    }

    inline void calculate_object_attributes(DifficultyAttributes& out, const pppp::Beatmap& beatmap,
                                            const OsuBeatmap& pb) {
        for (size_t i = 0; i < pb.objects.size(); i++) add_object_counts(out, pb, pb.objects[i]);
        out.nested_score_per_object =
            calculate_nested_score_per_object(pb, static_cast<int>(pb.objects.size()));
        out.legacy_score_base_multiplier = peppy_stars(beatmap);
        out.maximum_legacy_combo_score = simulate(beatmap, pb).combo_score;
    }

    inline void create_difficulty_attributes(DifficultyAttributes& out, Aim& aim_with_sliders,
                                             Aim& aim_no_sliders, Speed& speed, Reading& reading,
                                             Flashlight* flashlight) {
        double aim_dv = aim_with_sliders.difficulty_value();
        double aim_no_sliders_dv = aim_no_sliders.difficulty_value();
        double speed_dv = speed.difficulty_value();
        double reading_dv = reading.difficulty_value();

        double aim_difficult_strain_count = aim_with_sliders.count_top_weighted_strains(aim_dv);
        double speed_difficult_strain_count = speed.count_top_weighted_object_difficulties(speed_dv);
        double reading_difficult_note_count = reading.count_top_weighted_object_difficulties(reading_dv);

        double speed_note_count = speed.relevant_object_count();

        double aim_no_sliders_top_weighted_slider_count =
            aim_no_sliders.count_top_weighted_sliders(aim_no_sliders_dv);
        double aim_no_sliders_difficult_strain_count =
            aim_no_sliders.count_top_weighted_strains(aim_no_sliders_dv);
        double aim_top_weighted_slider_factor =
            aim_no_sliders_top_weighted_slider_count /
            std::max(1.0, aim_no_sliders_difficult_strain_count - aim_no_sliders_top_weighted_slider_count);
        double speed_top_weighted_slider_count = speed.count_top_weighted_sliders(speed_dv);
        double speed_top_weighted_slider_factor =
            speed_top_weighted_slider_count /
            std::max(1.0, speed_difficult_strain_count - speed_top_weighted_slider_count);
        double difficult_sliders = aim_with_sliders.get_difficult_sliders();

        double aim_rating = calculate_aim_difficulty_rating(aim_dv);
        double aim_no_sliders_rating = calculate_aim_difficulty_rating(aim_no_sliders_dv);

        double slider_factor = aim_dv > 0 ? aim_no_sliders_rating / aim_rating : 1.0;

        double speed_rating = calculate_difficulty_rating(speed_dv);
        double reading_rating = calculate_difficulty_rating(reading_dv);

        double flashlight_rating = 0.0;
        if (flashlight) flashlight_rating = calculate_difficulty_rating(flashlight->difficulty_value());

        double base_aim_perf = difficulty_to_performance(aim_rating);
        double base_speed_perf = pppp::shared::HarmonicSkill::difficulty_to_performance(speed_rating);
        double base_reading_perf = pppp::shared::HarmonicSkill::difficulty_to_performance(reading_rating);
        double base_flashlight_perf = Flashlight::difficulty_to_performance(flashlight_rating);
        double base_cognition_perf = sum_cognition_difficulty(base_reading_perf, base_flashlight_perf);

        double base_performance = utils::norm(1.1, base_aim_perf, base_speed_perf, base_cognition_perf);
        double star_rating = calculate_star_rating(base_performance);

        out.star_rating = star_rating;
        out.aim_difficulty = aim_rating;
        out.speed_difficulty = speed_rating;
        out.reading_difficulty = reading_rating;
        out.flashlight_difficulty = flashlight_rating;
        out.slider_factor = slider_factor;
        out.aim_difficult_strain_count = aim_difficult_strain_count;
        out.speed_difficult_strain_count = speed_difficult_strain_count;
        out.reading_difficult_note_count = reading_difficult_note_count;
        out.aim_difficult_slider_count = difficult_sliders;
        out.aim_top_weighted_slider_factor = aim_top_weighted_slider_factor;
        out.speed_top_weighted_slider_factor = speed_top_weighted_slider_factor;
        out.speed_note_count = speed_note_count;
    }

    const double STRAIN_SECTION_LENGTH = 400;

    inline void build_strain_series(std::vector<double>& out, const std::vector<double>& values,
                                    const std::vector<OsuDifficultyHitObject>& objects, double start_time) {
        out.clear();
        if (objects.empty() || values.empty()) return;

        int length = std::max(1, static_cast<int>(std::floor((objects.back().start_time - start_time) /
                                                             STRAIN_SECTION_LENGTH)) +
                                     1);
        out.assign(static_cast<size_t>(length), 0.0);

        for (size_t i = 0; i < objects.size(); i++) {
            int section =
                static_cast<int>(std::floor((objects[i].start_time - start_time) / STRAIN_SECTION_LENGTH));

            if (section >= 0 && section < length) {
                out[static_cast<size_t>(section)] = std::max(out[static_cast<size_t>(section)], values[i]);
            }
        }
    }

    inline Status calculate_difficulty(DifficultyAttributes& out, const pppp::Beatmap& beatmap,
                                       const pppp::Mod* mods, size_t mod_count) {
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        if (!rc.ok()) return rc;

        out = DifficultyAttributes();

        if (pb.objects.size() < 2) {
            if (pb.objects.empty()) {
                out.slider_factor = 0.0;
                return StatusCode::OK;
            }

            calculate_object_attributes(out, beatmap, pb);
            return StatusCode::OK;
        }

        std::vector<OsuDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        create_hit_objects(dho_list, dho_ptrs, pb);
        if (dho_list.empty()) return StatusCode::OK;

        bool has_flashlight =
            utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_FL);

        Aim aim_with_sliders(mods, mod_count, true);
        Aim aim_no_sliders(mods, mod_count, false);
        Speed speed(mods, mod_count);
        Reading reading(mods, mod_count);
        Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

        for (size_t i = 0; i < dho_list.size(); i++) {
            aim_with_sliders.process_pair(aim_no_sliders, dho_list[i]);
            speed.process(dho_list[i]);
            reading.process(dho_list[i]);
            if (has_flashlight) flashlight.process(dho_list[i]);
        }

        create_difficulty_attributes(out, aim_with_sliders, aim_no_sliders, speed, reading,
                                     has_flashlight ? &flashlight : 0);
        calculate_object_attributes(out, beatmap, pb);

        return StatusCode::OK;
    }

    /// Calculate only the star rating and maximum combo, without PP-specific attributes.
    inline Status calculate_summary(double& stars, int& max_combo, const pppp::Beatmap& beatmap,
                                    const pppp::Mod* mods, size_t mod_count) {
        stars = 0.0;
        max_combo = 0;
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        // Preserve the full evaluation on x87, where changes in register pressure can alter precision.
        DifficultyAttributes out;
        const Status rc = calculate_difficulty(out, beatmap, mods, mod_count);
        if (rc.ok()) {
            stars = out.star_rating;
            max_combo = out.max_combo;
        }
        return rc;
#else
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        if (!rc.ok()) return rc;

        if (pb.objects.empty()) return StatusCode::OK;

        if (pb.objects.size() >= 2) {
            std::vector<OsuDifficultyHitObject> dho_list;
            std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
            create_hit_objects(dho_list, dho_ptrs, pb);
            if (dho_list.empty()) return StatusCode::OK;

            bool has_flashlight =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_FL);
            Aim aim_with_sliders(mods, mod_count, true);
            Speed speed(mods, mod_count);
            Reading reading(mods, mod_count);
            Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

            for (size_t i = 0; i < dho_list.size(); i++) {
                aim_with_sliders.process(dho_list[i]);
                speed.process(dho_list[i]);
                reading.process(dho_list[i]);
                if (has_flashlight) flashlight.process(dho_list[i]);
            }

            // Keep the rating formula and operation order in sync with create_difficulty_attributes.
            // The omitted skill and weighted counts are only needed for full difficulty attributes.
            double aim_dv = aim_with_sliders.difficulty_value();
            double speed_dv = speed.difficulty_value();
            double reading_dv = reading.difficulty_value();
            double aim_rating = calculate_aim_difficulty_rating(aim_dv);
            double speed_rating = calculate_difficulty_rating(speed_dv);
            double reading_rating = calculate_difficulty_rating(reading_dv);
            double flashlight_rating = 0.0;
            if (has_flashlight)
                flashlight_rating = calculate_difficulty_rating(flashlight.difficulty_value());
            double base_aim_perf = difficulty_to_performance(aim_rating);
            double base_speed_perf = pppp::shared::HarmonicSkill::difficulty_to_performance(speed_rating);
            double base_reading_perf = pppp::shared::HarmonicSkill::difficulty_to_performance(reading_rating);
            double base_flashlight_perf = Flashlight::difficulty_to_performance(flashlight_rating);
            double base_cognition_perf = sum_cognition_difficulty(base_reading_perf, base_flashlight_perf);
            double base_performance = utils::norm(1.1, base_aim_perf, base_speed_perf, base_cognition_perf);
            stars = calculate_star_rating(base_performance);
        }

        // Use the same combo accounting as the full calculation, without simulating legacy scores.
        DifficultyAttributes counts;
        for (size_t i = 0; i < pb.objects.size(); i++) add_object_counts(counts, pb, pb.objects[i]);
        max_combo = counts.max_combo;
        return StatusCode::OK;
#endif
    }

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
    inline void evaluate_visibility_star_ratings(double* stars, const OsuBeatmap& pb,
                                                 std::vector<OsuDifficultyHitObject>& objects,
                                                 unsigned base_mods, bool share_reading) {
        const pppp::Mods base = pppp::Mods::from_legacy(base_mods, pppp::RulesetId::OSU);
        const pppp::Mods hidden =
            pppp::Mods::from_legacy(base_mods | pppp::LEGACY_MOD_HIDDEN, pppp::RulesetId::OSU);
        const pppp::Mods flashlight =
            pppp::Mods::from_legacy(base_mods | pppp::LEGACY_MOD_FLASHLIGHT, pppp::RulesetId::OSU);
        const pppp::Mods hidden_flashlight = pppp::Mods::from_legacy(
            base_mods | pppp::LEGACY_MOD_HIDDEN | pppp::LEGACY_MOD_FLASHLIGHT, pppp::RulesetId::OSU);
        Aim aim(base.data(), base.size(), true);
        Speed speed(base.data(), base.size());
        Reading reading(base.data(), base.size());
        Flashlight fl(flashlight.data(), flashlight.size(), static_cast<int>(pb.objects.size()));
        for (size_t i = 0; i < objects.size(); i++) {
            aim.process(objects[i]);
            speed.process(objects[i]);
            if (!share_reading) reading.process(objects[i]);
            fl.process(objects[i]);
        }

        const double aim_rating = calculate_aim_difficulty_rating(aim.difficulty_value());
        const double speed_rating = calculate_difficulty_rating(speed.difficulty_value());
        const double fl_rating = calculate_difficulty_rating(fl.difficulty_value());

        for (size_t i = 0; i < objects.size(); i++) {
            if (!objects[i].base_is_slider) {
                objects[i].time_fade_in =
                    pb.objects[i + 1].time_preempt * pppp::osu::internal::FADE_IN_DURATION_MULTIPLIER;
            }
        }
        Reading hd(hidden.data(), hidden.size());
        Flashlight hdfl(hidden_flashlight.data(), hidden_flashlight.size(),
                        static_cast<int>(pb.objects.size()));
        for (size_t i = 0; i < objects.size(); i++) {
            if (share_reading) reading.process_visibility_pair(hd, objects[i]);
            else hd.process(objects[i]);
            hdfl.process(objects[i]);
        }
        const double reading_rating = calculate_difficulty_rating(reading.difficulty_value());
        const double hd_rating = calculate_difficulty_rating(hd.difficulty_value());
        const double hdfl_rating = calculate_difficulty_rating(hdfl.difficulty_value());
        const double reading_ratings[] = {reading_rating, hd_rating, reading_rating, hd_rating};
        const double flashlight_ratings[] = {0.0, 0.0, fl_rating, hdfl_rating};
        const double base_aim_perf = difficulty_to_performance(aim_rating);
        const double base_speed_perf = pppp::shared::HarmonicSkill::difficulty_to_performance(speed_rating);
        for (size_t i = 0; i < 4; i++) {
            const double base_reading_perf =
                pppp::shared::HarmonicSkill::difficulty_to_performance(reading_ratings[i]);
            const double base_flashlight_perf = Flashlight::difficulty_to_performance(flashlight_ratings[i]);
            const double base_cognition_perf =
                sum_cognition_difficulty(base_reading_perf, base_flashlight_perf);
            const double base_performance =
                utils::norm(1.1, base_aim_perf, base_speed_perf, base_cognition_perf);
            stars[i] = calculate_star_rating(base_performance);
        }
    }
#endif

    inline Status calculate_visibility_star_ratings(double* stars, const pppp::Beatmap& beatmap,
                                                    unsigned base_mods) {
        const unsigned allowed = pppp::LEGACY_MOD_EASY | pppp::LEGACY_MOD_HARD_ROCK |
                                 pppp::LEGACY_MOD_DOUBLE_TIME | pppp::LEGACY_MOD_HALF_TIME;
        if (!stars || beatmap.mode != 0 || (base_mods & ~allowed) ||
            ((base_mods & pppp::LEGACY_MOD_EASY) && (base_mods & pppp::LEGACY_MOD_HARD_ROCK)) ||
            ((base_mods & pppp::LEGACY_MOD_DOUBLE_TIME) && (base_mods & pppp::LEGACY_MOD_HALF_TIME))) {
            return StatusCode::INVALID_ARGUMENT;
        }

#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        const unsigned visibility[] = {0, pppp::LEGACY_MOD_HIDDEN, pppp::LEGACY_MOD_FLASHLIGHT,
                                       pppp::LEGACY_MOD_HIDDEN | pppp::LEGACY_MOD_FLASHLIGHT};
        for (size_t i = 0; i < 4; i++) {
            const pppp::Mods mods = pppp::Mods::from_legacy(base_mods | visibility[i], pppp::RulesetId::OSU);
            int combo;
            const Status rc = calculate_summary(stars[i], combo, beatmap, mods.data(), mods.size());
            if (!rc.ok()) return rc;
        }
#else
        const pppp::Mods base = pppp::Mods::from_legacy(base_mods, pppp::RulesetId::OSU);
        OsuBeatmap pb;
        const Status rc = build_for_difficulty(pb, beatmap, base.data(), base.size());
        if (!rc.ok()) return rc;
        std::fill(stars, stars + 4, 0.0);
        if (pb.objects.size() < 2) return StatusCode::OK;

        std::vector<OsuDifficultyHitObject> objects;
        std::vector<pppp::shared::DifficultyHitObject*> pointers;
        create_hit_objects(objects, pointers, pb);
        evaluate_visibility_star_ratings(stars, pb, objects, base_mods, false);
#endif
        return StatusCode::OK;
    }

    inline Status calculate_rate_visibility_star_ratings(double* stars, const pppp::Beatmap& beatmap,
                                                         unsigned difficulty_mod) {
        if (!stars || beatmap.mode != 0 ||
            (difficulty_mod != 0 && difficulty_mod != pppp::LEGACY_MOD_EASY &&
             difficulty_mod != pppp::LEGACY_MOD_HARD_ROCK)) {
            return StatusCode::INVALID_ARGUMENT;
        }
        const unsigned rates[] = {0, pppp::LEGACY_MOD_DOUBLE_TIME, pppp::LEGACY_MOD_HALF_TIME};
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        for (size_t r = 0; r < 3; r++) {
            const Status rc =
                calculate_visibility_star_ratings(stars + r * 4, beatmap, difficulty_mod | rates[r]);
            if (!rc.ok()) return rc;
        }
#else
        const pppp::Mods base = pppp::Mods::from_legacy(difficulty_mod, pppp::RulesetId::OSU);
        OsuBeatmap pb;
        const Status rc = build_for_difficulty(pb, beatmap, base.data(), base.size());
        if (!rc.ok()) return rc;
        std::fill(stars, stars + 12, 0.0);
        if (pb.objects.size() < 2) return StatusCode::OK;
        std::vector<OsuDifficultyHitObject> objects;
        std::vector<pppp::shared::DifficultyHitObject*> pointers;
        create_hit_objects(objects, pointers, pb);
        for (size_t r = 0; r < 3; r++) {
            const unsigned base_mods = difficulty_mod | rates[r];
            if (r != 0) {
                const pppp::Mods mods = pppp::Mods::from_legacy(base_mods, pppp::RulesetId::OSU);
                pb.clock_rate = pppp::mod_calculate_rate(mods.data(), mods.size());
                for (size_t i = 0; i < objects.size(); i++) objects[i].update_clock_rate(pb);
            }
            evaluate_visibility_star_ratings(stars + r * 4, pb, objects, base_mods, true);
        }
#endif
        return StatusCode::OK;
    }

    inline Status calculate_timed_difficulty(std::vector<double>& times,
                                             std::vector<DifficultyAttributes>& attributes,
                                             const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                             size_t mod_count) {
        times.clear();
        attributes.clear();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        if (!rc.ok()) return rc;

        if (pb.objects.empty()) return StatusCode::OK;

        bool has_flashlight =
            utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_FL);

        Aim aim_with_sliders(mods, mod_count, true);
        Aim aim_no_sliders(mods, mod_count, false);
        Speed speed(mods, mod_count);
        Reading reading(mods, mod_count);
        Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

        times.reserve(pb.objects.size());
        attributes.reserve(pb.objects.size());

        // Object and score attributes accumulate over the beatmap prefix.
        DifficultyAttributes step;
        step.legacy_score_base_multiplier = peppy_stars(beatmap);
        LegacyScoreSimulator simulator(step.legacy_score_base_multiplier);
        NestedScore nested_score;

        std::vector<OsuDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        create_hit_objects(dho_list, dho_ptrs, pb);

        size_t current = 0;

        for (size_t i = 0; i < pb.objects.size(); i++) {
            while (current < dho_list.size() && pb.objects[current + 1].end_time <= pb.objects[i].end_time) {
                aim_with_sliders.process(dho_list[current]);
                aim_no_sliders.process(dho_list[current]);
                speed.process(dho_list[current]);
                reading.process(dho_list[current]);
                if (has_flashlight) flashlight.process(dho_list[current]);

                current++;
            }

            create_difficulty_attributes(step, aim_with_sliders, aim_no_sliders, speed, reading,
                                         has_flashlight ? &flashlight : 0);
            add_object_counts(step, pb, pb.objects[i]);
            nested_score.add(pb, pb.objects[i]);
            step.nested_score_per_object = nested_score.per_object(static_cast<int>(i + 1));
            simulator.add(pb, pb.objects[i]);
            step.maximum_legacy_combo_score = simulator.result().combo_score;
            times.push_back(pb.objects[i].end_time);
            attributes.push_back(step);
        }

        return StatusCode::OK;
    }

    inline Status calculate_strains(Strains& out, const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                    size_t mod_count) {
        out = Strains();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        if (!rc.ok()) return rc;

        out.section_length = STRAIN_SECTION_LENGTH * pb.clock_rate;

        if (pb.objects.size() < 2) return StatusCode::OK;

        std::vector<OsuDifficultyHitObject> dho_list;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        create_hit_objects(dho_list, dho_ptrs, pb);

        if (dho_list.empty()) return StatusCode::OK;

        bool has_flashlight =
            utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_FL);

        Aim aim_with_sliders(mods, mod_count, true);
        Aim aim_no_sliders(mods, mod_count, false);
        Speed speed(mods, mod_count);
        Reading reading(mods, mod_count);
        Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

        for (size_t i = 0; i < dho_list.size(); i++) {
            aim_with_sliders.process(dho_list[i]);
            aim_no_sliders.process(dho_list[i]);
            speed.process(dho_list[i]);
            reading.process(dho_list[i]);
            if (has_flashlight) flashlight.process(dho_list[i]);
        }

        double start_time =
            std::ceil(dho_list[0].start_time / STRAIN_SECTION_LENGTH) * STRAIN_SECTION_LENGTH -
            STRAIN_SECTION_LENGTH;
        out.start_time = start_time * pb.clock_rate;

        build_strain_series(out.aim, aim_with_sliders.get_object_difficulties(), dho_list, start_time);
        build_strain_series(out.aim_no_sliders, aim_no_sliders.get_object_difficulties(), dho_list,
                            start_time);
        build_strain_series(out.speed, speed.get_object_difficulties(), dho_list, start_time);
        build_strain_series(out.reading, reading.get_object_difficulties(), dho_list, start_time);
        if (has_flashlight) {
            build_strain_series(out.flashlight, flashlight.get_object_difficulties(), dho_list, start_time);
        }

        return StatusCode::OK;
    }
}}} // namespace pppp::osu::internal
