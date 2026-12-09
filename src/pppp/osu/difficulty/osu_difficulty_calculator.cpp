// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/osu/difficulty/osu_difficulty_calculator.h"
#include "pppp/mods/mod.h"
#include "pppp/mods/mods.h"
#include "pppp/osu/difficulty/base_performance.h"
#include "pppp/osu/difficulty/legacy_score_simulator.h"
#include "pppp/osu/difficulty/osu_difficulty_attributes.h"
#include "pppp/osu/difficulty/preprocessing/osu_difficulty_hit_object.h"
#include "pppp/osu/difficulty/skills/aim.h"
#include "pppp/osu/difficulty/skills/flashlight.h"
#include "pppp/osu/difficulty/skills/reading.h"
#include "pppp/osu/difficulty/skills/speed.h"
#include "pppp/osu/difficulty/timed_difficulty_profile.h"
#include "pppp/osu/mods/osu_mod_hidden.h"
#include "pppp/osu/object/osu_hit_object.h"
#include "pppp/utils/difficulty_calculation_utils.h"
#include "pppp/utils/linq/csharp.h"
#include "pppp/utils/math/csharp.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pppp { namespace osu { namespace difficulty {
    namespace linq = ::pppp::utils::linq;
    namespace math = ::pppp::utils::math;

    namespace {
        double calculate_aim_difficulty_rating(double difficulty_value) {
            return utils::pow(difficulty_value, 0.63) * 0.02275;
        }

        double calculate_difficulty_rating(double difficulty_value) {
            return std::sqrt(difficulty_value) * 0.0675;
        }

        double calculate_star_rating(double base_performance) {
            return math::cbrt(base_performance * PERFORMANCE_BASE_MULTIPLIER);
        }

        void add_object_counts(OsuDifficultyAttributes& out, const OsuBeatmap& pb,
                               const object::OsuHitObject& ho, TimedDifficultyProfile::Timer& timer) {
            if (ho.slider >= 0) {
                out.slider_count++;
            } else if (ho.type & 8) {
                out.spinner_count++;
            } else {
                out.hit_circle_count++;
            }
            timer.mark(TimedDifficultyProfile::OBJECT_COUNTS);

            if (ho.slider >= 0) {
                const std::vector<beatmaps::SliderEventDescriptor>& events =
                    pb.sliders[ho.slider].slider_events();
                for (size_t j = 0; j < events.size(); j++) {
                    if (events[j].type == beatmaps::SLIDER_EVENT_TICK ||
                        events[j].type == beatmaps::SLIDER_EVENT_REPEAT) {
                        out.large_tick_count++;
                    }
                    if (events[j].type != beatmaps::SLIDER_EVENT_LEGACY_LAST_TICK) {
                        out.max_combo++;
                    }
                }
            } else {
                out.max_combo++;
            }
            timer.mark(TimedDifficultyProfile::TICKS);
        }

        void calculate_object_attributes(OsuDifficultyAttributes& out, const beatmaps::Beatmap& beatmap,
                                         const OsuBeatmap& pb) {
            TimedDifficultyProfile::Timer timer(0);
            for (size_t i = 0; i < pb.objects.size(); i++) {
                add_object_counts(out, pb, pb.objects[i], timer);
            }
            out.nested_score_per_object =
                calculate_nested_score_per_object(pb, static_cast<int>(pb.objects.size()));
            out.legacy_score_base_multiplier = peppy_stars(beatmap);
            out.maximum_legacy_combo_score = simulate(beatmap, pb).combo_score;
        }

        void create_difficulty_attributes(OsuDifficultyAttributes& out, skills::Aim& aim_with_sliders,
                                          skills::Aim& aim_no_sliders, skills::Speed& speed,
                                          skills::Reading& reading, skills::Flashlight* flashlight,
                                          TimedDifficultyProfile* profile = 0) {
            TimedDifficultyProfile::Timer timer(profile);
            double aim_dv = aim_with_sliders.difficulty_value();
            timer.mark(TimedDifficultyProfile::AIM);
            double aim_no_sliders_dv = aim_no_sliders.difficulty_value();
            timer.mark(TimedDifficultyProfile::AIM_NO_SLIDERS);
            double speed_dv = speed.difficulty_value();
            timer.mark(TimedDifficultyProfile::SPEED);
            double reading_dv = reading.difficulty_value();
            timer.mark(TimedDifficultyProfile::READING);

            double aim_difficult_strain_count = aim_with_sliders.count_top_weighted_strains(aim_dv);
            timer.mark(TimedDifficultyProfile::AIM_COUNTS);
            double speed_difficult_strain_count = speed.count_top_weighted_object_difficulties(speed_dv);
            timer.mark(TimedDifficultyProfile::SPEED_COUNTS);
            double reading_difficult_note_count = reading.count_top_weighted_object_difficulties(reading_dv);
            timer.mark(TimedDifficultyProfile::READING_COUNTS);

            double speed_note_count = speed.relevant_object_count();
            timer.mark(TimedDifficultyProfile::SPEED_RELEVANT);

            double aim_no_sliders_top_weighted_slider_count =
                aim_no_sliders.count_top_weighted_sliders(aim_no_sliders_dv);
            double aim_no_sliders_difficult_strain_count =
                aim_no_sliders.count_top_weighted_strains(aim_no_sliders_dv);
            double aim_top_weighted_slider_factor =
                aim_no_sliders_top_weighted_slider_count /
                std::max(1.0,
                         aim_no_sliders_difficult_strain_count - aim_no_sliders_top_weighted_slider_count);
            timer.mark(TimedDifficultyProfile::AIM_SLIDER_COUNTS);
            double speed_top_weighted_slider_count = speed.count_top_weighted_sliders(speed_dv);
            double speed_top_weighted_slider_factor =
                speed_top_weighted_slider_count /
                std::max(1.0, speed_difficult_strain_count - speed_top_weighted_slider_count);
            timer.mark(TimedDifficultyProfile::SPEED_SLIDER_COUNTS);
            double difficult_sliders = aim_with_sliders.get_difficult_sliders();
            timer.mark(TimedDifficultyProfile::DIFFICULT_SLIDERS);

            double aim_rating = calculate_aim_difficulty_rating(aim_dv);
            double aim_no_sliders_rating = calculate_aim_difficulty_rating(aim_no_sliders_dv);

            double slider_factor = aim_dv > 0 ? aim_no_sliders_rating / aim_rating : 1.0;

            double speed_rating = calculate_difficulty_rating(speed_dv);
            double reading_rating = calculate_difficulty_rating(reading_dv);
            timer.mark(TimedDifficultyProfile::RATINGS);

            double flashlight_rating = 0.0;
            if (flashlight) {
                flashlight_rating = calculate_difficulty_rating(flashlight->difficulty_value());
            }
            timer.mark(TimedDifficultyProfile::FLASHLIGHT);

            double base_aim_perf = difficulty_to_performance(aim_rating);
            double base_speed_perf = skills::HarmonicSkill::difficulty_to_performance(speed_rating);
            double base_reading_perf = skills::HarmonicSkill::difficulty_to_performance(reading_rating);
            double base_flashlight_perf = skills::Flashlight::difficulty_to_performance(flashlight_rating);
            double base_cognition_perf = sum_cognition_difficulty(base_reading_perf, base_flashlight_perf);

            double base_performance = utils::norm(1.1, base_aim_perf, base_speed_perf, base_cognition_perf);
            double star_rating = calculate_star_rating(base_performance);
            timer.mark(TimedDifficultyProfile::STAR_RATING);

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
            timer.mark(TimedDifficultyProfile::ASSIGN);
        }

        const double STRAIN_SECTION_LENGTH = 400;

        void build_strain_series(std::vector<double>& out, const std::vector<double>& values,
                                 const std::vector<preprocessing::OsuDifficultyHitObject>& objects,
                                 double start_time) {
            out.clear();
            if (objects.empty() || values.empty()) {
                return;
            }

            int length = std::max(1, static_cast<int>(std::floor((objects.back().start_time - start_time) /
                                                                 STRAIN_SECTION_LENGTH)) +
                                         1);
            out.assign(static_cast<size_t>(length), 0.0);

            for (size_t i = 0; i < objects.size(); i++) {
                int section = static_cast<int>(
                    std::floor((objects[i].start_time - start_time) / STRAIN_SECTION_LENGTH));

                if (section >= 0 && section < length) {
                    out[static_cast<size_t>(section)] =
                        std::max(out[static_cast<size_t>(section)], values[i]);
                }
            }
        }
    } // namespace

    void preprocessing::create_hit_objects(std::vector<preprocessing::OsuDifficultyHitObject>& out,
                                           std::vector<preprocessing::DifficultyHitObject*>& object_ptrs,
                                           const OsuBeatmap& pb) {
        out.clear();
        object_ptrs.clear();

        // The first jump is formed by the first two hitobjects of the map.
        // If the map has less than two OsuHitObjects, nothing will be returned.
        if (pb.objects.size() < 2) {
            return;
        }

        double cs = pb.circle_size;

        preprocessing::PositionCtx pos(pb);
        {
            float scale = static_cast<float>(object::OsuHitObject::calculate_scale_from_cs(cs));
            size_t n = pb.objects.size();
            pos.offset.resize(n);
            pos.stacked.resize(n);
            for (size_t i = 0; i < n; i++) {
                const object::OsuHitObject& ho = pb.objects[i];
                float off = (ho.type & 8) ? 0.0f : static_cast<float>(ho.stack_height) * scale * -6.4f;
                utils::Vector2 mod_off = {off, off};
                pos.offset[i] = mod_off;
                pos.stacked[i] = ho.position + mod_off;
            }
        }

        out.reserve(pb.objects.size() - 1);
        object_ptrs.reserve(pb.objects.size() - 1);

        for (size_t i = 1; i < pb.objects.size(); i++) {
            out.push_back(preprocessing::OsuDifficultyHitObject(pb.objects[i], pb.objects[i - 1],
                                                                pb.clock_rate, object_ptrs,
                                                                static_cast<int>(out.size()), pb, pos));
            object_ptrs.push_back(&out.back());
        }
    }

    double sum_cognition_difficulty(double reading, double flashlight) {
        if (reading <= 0) {
            return flashlight;
        }

        if (flashlight <= 0) {
            return reading;
        }

        // Nerf flashlight value in cognition sum when reading is greater than flashlight
        return utils::norm(PERFORMANCE_NORM_EXPONENT, reading,
                           flashlight * math::clamp(flashlight / reading, 0.25, 1.0));
    }

    Status calculate_difficulty(OsuDifficultyAttributes& out, const beatmaps::Beatmap& beatmap,
                                const pppp::mods::Mod* mods, size_t mod_count) {
        if (!mods && mod_count) {
            return StatusCode::INVALID_ARGUMENT;
        }

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        if (!rc.ok()) {
            return rc;
        }

        out = OsuDifficultyAttributes();

        if (pb.objects.size() < 2) {
            if (pb.objects.empty()) {
                out.slider_factor = 0.0;
                return StatusCode::OK;
            }
            calculate_object_attributes(out, beatmap, pb);
            return StatusCode::OK;
        }

        std::vector<preprocessing::OsuDifficultyHitObject> dho_list;
        std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
        preprocessing::create_hit_objects(dho_list, dho_ptrs, pb);

        if (dho_list.empty()) {
            return StatusCode::OK;
        }

        bool has_flashlight =
            linq::from(mods, mod_count).any(linq::bind(&pppp::mods::Mod::id, linq::_1) == pppp::mods::MOD_FL);

        skills::Aim aim_with_sliders(mods, mod_count, true);
        skills::Aim aim_no_sliders(mods, mod_count, false);
        skills::Speed speed(mods, mod_count);
        skills::Reading reading(mods, mod_count);
        skills::Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

        for (size_t i = 0; i < dho_list.size(); i++) {
            aim_with_sliders.process_pair(aim_no_sliders, dho_list[i]);
            speed.process(dho_list[i]);
            reading.process(dho_list[i]);
            if (has_flashlight) {
                flashlight.process(dho_list[i]);
            }
        }

        create_difficulty_attributes(out, aim_with_sliders, aim_no_sliders, speed, reading,
                                     has_flashlight ? &flashlight : 0);
        calculate_object_attributes(out, beatmap, pb);

        return StatusCode::OK;
    }

    Status calculate_stars(double& stars, int& max_combo, const beatmaps::Beatmap& beatmap,
                           const pppp::mods::Mod* mods, size_t mod_count) {
        stars = 0.0;
        max_combo = 0;
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        // Preserve the full evaluation on x87, where changes in register pressure can alter precision.
        OsuDifficultyAttributes out;
        const Status rc = calculate_difficulty(out, beatmap, mods, mod_count);
        if (rc.ok()) {
            stars = out.star_rating;
            max_combo = out.max_combo;
        }
        return rc;
#else
        if (!mods && mod_count) {
            return StatusCode::INVALID_ARGUMENT;
        }

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        if (!rc.ok()) {
            return rc;
        }

        if (pb.objects.empty()) {
            return StatusCode::OK;
        }

        if (pb.objects.size() >= 2) {
            std::vector<preprocessing::OsuDifficultyHitObject> dho_list;
            std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
            preprocessing::create_hit_objects(dho_list, dho_ptrs, pb);
            if (dho_list.empty()) {
                return StatusCode::OK;
            }

            bool has_flashlight = linq::from(mods, mod_count)
                                      .any(linq::bind(&pppp::mods::Mod::id, linq::_1) == pppp::mods::MOD_FL);
            skills::Aim aim_with_sliders(mods, mod_count, true);
            skills::Speed speed(mods, mod_count);
            skills::Reading reading(mods, mod_count);
            skills::Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

            for (size_t i = 0; i < dho_list.size(); i++) {
                aim_with_sliders.process(dho_list[i]);
                speed.process(dho_list[i]);
                reading.process(dho_list[i]);
                if (has_flashlight) {
                    flashlight.process(dho_list[i]);
                }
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
            if (has_flashlight) {
                flashlight_rating = calculate_difficulty_rating(flashlight.difficulty_value());
            }
            double base_aim_perf = difficulty_to_performance(aim_rating);
            double base_speed_perf = skills::HarmonicSkill::difficulty_to_performance(speed_rating);
            double base_reading_perf = skills::HarmonicSkill::difficulty_to_performance(reading_rating);
            double base_flashlight_perf = skills::Flashlight::difficulty_to_performance(flashlight_rating);
            double base_cognition_perf = sum_cognition_difficulty(base_reading_perf, base_flashlight_perf);
            double base_performance = utils::norm(1.1, base_aim_perf, base_speed_perf, base_cognition_perf);
            stars = calculate_star_rating(base_performance);
        }

        // Use the same combo accounting as the full calculation, without simulating legacy scores.
        OsuDifficultyAttributes counts;
        TimedDifficultyProfile::Timer timer(0);
        for (size_t i = 0; i < pb.objects.size(); i++) {
            add_object_counts(counts, pb, pb.objects[i], timer);
        }
        max_combo = counts.max_combo;
        return StatusCode::OK;
#endif
    }

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
    static void evaluate_visibility_stars(double* stars, const OsuBeatmap& pb,
                                          std::vector<preprocessing::OsuDifficultyHitObject>& objects,
                                          unsigned base_mods, bool share_reading) {
        using namespace pppp::mods;
        const Mods base = Mods::from_legacy(base_mods, 0);
        const Mods hidden = Mods::from_legacy(base_mods | LEGACY_MOD_HIDDEN, 0);
        const Mods flashlight = Mods::from_legacy(base_mods | LEGACY_MOD_FLASHLIGHT, 0);
        const Mods hidden_flashlight =
            Mods::from_legacy(base_mods | LEGACY_MOD_HIDDEN | LEGACY_MOD_FLASHLIGHT, 0);
        skills::Aim aim(base.data(), base.size(), true);
        skills::Speed speed(base.data(), base.size());
        skills::Reading reading(base.data(), base.size());
        skills::Flashlight fl(flashlight.data(), flashlight.size(), static_cast<int>(pb.objects.size()));
        for (size_t i = 0; i < objects.size(); i++) {
            aim.process(objects[i]);
            speed.process(objects[i]);
            if (!share_reading) {
                reading.process(objects[i]);
            }
            fl.process(objects[i]);
        }

        const double aim_rating = calculate_aim_difficulty_rating(aim.difficulty_value());
        const double speed_rating = calculate_difficulty_rating(speed.difficulty_value());
        const double fl_rating = calculate_difficulty_rating(fl.difficulty_value());

        // Hidden changes only fade timing in this group. Update every object before evaluating neighbours.
        for (size_t i = 0; i < objects.size(); i++) {
            if (!objects[i].base_is_slider) {
                objects[i].time_fade_in =
                    pb.objects[i + 1].time_preempt * pppp::osu::mods::FADE_IN_DURATION_MULTIPLIER;
            }
        }
        skills::Reading hd(hidden.data(), hidden.size());
        skills::Flashlight hdfl(hidden_flashlight.data(), hidden_flashlight.size(),
                                static_cast<int>(pb.objects.size()));
        for (size_t i = 0; i < objects.size(); i++) {
            if (share_reading) {
                reading.process_visibility_pair(hd, objects[i]);
            } else {
                hd.process(objects[i]);
            }
            hdfl.process(objects[i]);
        }
        const double reading_rating = calculate_difficulty_rating(reading.difficulty_value());
        const double hd_rating = calculate_difficulty_rating(hd.difficulty_value());
        const double hdfl_rating = calculate_difficulty_rating(hdfl.difficulty_value());
        const double reading_ratings[] = {reading_rating, hd_rating, reading_rating, hd_rating};
        const double flashlight_ratings[] = {0.0, 0.0, fl_rating, hdfl_rating};
        const double base_aim_perf = difficulty_to_performance(aim_rating);
        const double base_speed_perf = skills::HarmonicSkill::difficulty_to_performance(speed_rating);
        for (size_t i = 0; i < 4; i++) {
            const double base_reading_perf =
                skills::HarmonicSkill::difficulty_to_performance(reading_ratings[i]);
            const double base_flashlight_perf =
                skills::Flashlight::difficulty_to_performance(flashlight_ratings[i]);
            const double base_cognition_perf =
                sum_cognition_difficulty(base_reading_perf, base_flashlight_perf);
            const double base_performance =
                utils::norm(1.1, base_aim_perf, base_speed_perf, base_cognition_perf);
            stars[i] = calculate_star_rating(base_performance);
        }
    }
#endif

    Status calculate_visibility_stars(double* stars, const beatmaps::Beatmap& beatmap, unsigned base_mods) {
        using namespace pppp::mods;
        const unsigned allowed =
            LEGACY_MOD_EASY | LEGACY_MOD_HARD_ROCK | LEGACY_MOD_DOUBLE_TIME | LEGACY_MOD_HALF_TIME;
        if (!stars || beatmap.mode != 0 || (base_mods & ~allowed) ||
            ((base_mods & LEGACY_MOD_EASY) && (base_mods & LEGACY_MOD_HARD_ROCK)) ||
            ((base_mods & LEGACY_MOD_DOUBLE_TIME) && (base_mods & LEGACY_MOD_HALF_TIME))) {
            return StatusCode::INVALID_ARGUMENT;
        }

#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        const unsigned visibility[] = {0, LEGACY_MOD_HIDDEN, LEGACY_MOD_FLASHLIGHT,
                                       LEGACY_MOD_HIDDEN | LEGACY_MOD_FLASHLIGHT};
        for (size_t i = 0; i < 4; i++) {
            const Mods mods = Mods::from_legacy(base_mods | visibility[i], 0);
            int combo;
            const Status rc = calculate_stars(stars[i], combo, beatmap, mods.data(), mods.size());
            if (!rc.ok()) {
                return rc;
            }
        }
#else
        const Mods base = Mods::from_legacy(base_mods, 0);
        OsuBeatmap pb;
        const Status rc = build_for_difficulty(pb, beatmap, base.data(), base.size());
        if (!rc.ok()) {
            return rc;
        }
        std::fill(stars, stars + 4, 0.0);
        if (pb.objects.size() < 2) {
            return StatusCode::OK;
        }

        std::vector<preprocessing::OsuDifficultyHitObject> objects;
        std::vector<preprocessing::DifficultyHitObject*> pointers;
        preprocessing::create_hit_objects(objects, pointers, pb);
        evaluate_visibility_stars(stars, pb, objects, base_mods, false);
#endif
        return StatusCode::OK;
    }

    Status calculate_rate_visibility_stars(double* stars, const beatmaps::Beatmap& beatmap,
                                           unsigned difficulty_mod) {
        using namespace pppp::mods;
        if (!stars || beatmap.mode != 0 ||
            (difficulty_mod != 0 && difficulty_mod != LEGACY_MOD_EASY &&
             difficulty_mod != LEGACY_MOD_HARD_ROCK)) {
            return StatusCode::INVALID_ARGUMENT;
        }
        const unsigned rates[] = {0, LEGACY_MOD_DOUBLE_TIME, LEGACY_MOD_HALF_TIME};
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        for (size_t r = 0; r < 3; r++) {
            const Status rc = calculate_visibility_stars(stars + r * 4, beatmap, difficulty_mod | rates[r]);
            if (!rc.ok()) {
                return rc;
            }
        }
#else
        const Mods base = Mods::from_legacy(difficulty_mod, 0);
        OsuBeatmap pb;
        const Status rc = build_for_difficulty(pb, beatmap, base.data(), base.size());
        if (!rc.ok()) {
            return rc;
        }
        std::fill(stars, stars + 12, 0.0);
        if (pb.objects.size() < 2) {
            return StatusCode::OK;
        }
        std::vector<preprocessing::OsuDifficultyHitObject> objects;
        std::vector<preprocessing::DifficultyHitObject*> pointers;
        preprocessing::create_hit_objects(objects, pointers, pb);
        for (size_t r = 0; r < 3; r++) {
            const unsigned base_mods = difficulty_mod | rates[r];
            if (r != 0) {
                const Mods mods = Mods::from_legacy(base_mods, 0);
                pb.clock_rate = mod_calculate_rate(mods.data(), mods.size());
                for (size_t i = 0; i < objects.size(); i++) {
                    objects[i].update_clock_rate(pb);
                }
            }
            evaluate_visibility_stars(stars + r * 4, pb, objects, base_mods, true);
        }
#endif
        return StatusCode::OK;
    }

    Status calculate_timed_difficulty(std::vector<double>& times,
                                      std::vector<OsuDifficultyAttributes>& attributes,
                                      const beatmaps::Beatmap& beatmap, const pppp::mods::Mod* mods,
                                      size_t mod_count) {
        times.clear();
        attributes.clear();
        if (!mods && mod_count) {
            return StatusCode::INVALID_ARGUMENT;
        }

        TimedDifficultyProfile profile;
        TimedDifficultyProfile* active_profile = profile.enabled() ? &profile : 0;
        TimedDifficultyProfile::Timer timer(active_profile);

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        timer.mark(TimedDifficultyProfile::BUILD);
        if (!rc.ok()) {
            return rc;
        }

        if (pb.objects.empty()) {
            profile.write(0, 0, mod_count);
            return StatusCode::OK;
        }

        bool has_flashlight =
            linq::from(mods, mod_count).any(linq::bind(&pppp::mods::Mod::id, linq::_1) == pppp::mods::MOD_FL);

        skills::Aim aim_with_sliders(mods, mod_count, true);
        skills::Aim aim_no_sliders(mods, mod_count, false);
        skills::Speed speed(mods, mod_count);
        skills::Reading reading(mods, mod_count);
        skills::Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

        times.reserve(pb.objects.size());
        attributes.reserve(pb.objects.size());
        timer.mark(TimedDifficultyProfile::SETUP);

        // Object and score attributes accumulate over the beatmap prefix.
        OsuDifficultyAttributes step;
        step.legacy_score_base_multiplier = peppy_stars(beatmap);
        LegacyScoreSimulator simulator(step.legacy_score_base_multiplier);
        NestedScore nested_score;
        timer.mark(TimedDifficultyProfile::PEPPY);

        std::vector<preprocessing::OsuDifficultyHitObject> dho_list;
        std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
        preprocessing::create_hit_objects(dho_list, dho_ptrs, pb);
        timer.mark(TimedDifficultyProfile::PREPROCESS);

        size_t current = 0;

        for (size_t i = 0; i < pb.objects.size(); i++) {
            while (current < dho_list.size() && pb.objects[current + 1].end_time <= pb.objects[i].end_time) {
                TimedDifficultyProfile::Timer skill_timer(active_profile);
                aim_with_sliders.process(dho_list[current]);
                skill_timer.mark(TimedDifficultyProfile::PROCESS_AIM);
                aim_no_sliders.process(dho_list[current]);
                skill_timer.mark(TimedDifficultyProfile::PROCESS_AIM_NO_SLIDERS);
                speed.process(dho_list[current]);
                skill_timer.mark(TimedDifficultyProfile::PROCESS_SPEED);
                reading.process(dho_list[current]);
                skill_timer.mark(TimedDifficultyProfile::PROCESS_READING);
                if (has_flashlight) {
                    flashlight.process(dho_list[current]);
                    skill_timer.mark(TimedDifficultyProfile::PROCESS_FLASHLIGHT);
                }

                current++;
            }

            timer.mark(TimedDifficultyProfile::PROCESS);

            create_difficulty_attributes(step, aim_with_sliders, aim_no_sliders, speed, reading,
                                         has_flashlight ? &flashlight : 0, active_profile);
            TimedDifficultyProfile::Timer score_timer(active_profile);
            add_object_counts(step, pb, pb.objects[i], score_timer);
            nested_score.add(pb, pb.objects[i]);
            step.nested_score_per_object = nested_score.per_object(static_cast<int>(i + 1));
            score_timer.mark(TimedDifficultyProfile::NESTED_SCORE);
            simulator.add(pb, pb.objects[i]);
            step.maximum_legacy_combo_score = simulator.result().combo_score;
            score_timer.mark(TimedDifficultyProfile::SIMULATE);
            timer.mark(TimedDifficultyProfile::ATTRIBUTES);
            times.push_back(pb.objects[i].end_time);
            attributes.push_back(step);
            timer.mark(TimedDifficultyProfile::OUTPUT);
        }

        profile.write(pb.objects.size(), current, mod_count);
        return StatusCode::OK;
    }

    Status calculate_strains(OsuStrains& out, const beatmaps::Beatmap& beatmap, const pppp::mods::Mod* mods,
                             size_t mod_count) {
        out = OsuStrains();
        if (!mods && mod_count) {
            return StatusCode::INVALID_ARGUMENT;
        }

        OsuBeatmap pb;
        Status rc = build_for_difficulty(pb, beatmap, mods, mod_count);
        if (!rc.ok()) {
            return rc;
        }

        out.section_length = STRAIN_SECTION_LENGTH * pb.clock_rate;

        if (pb.objects.size() < 2) {
            return StatusCode::OK;
        }

        std::vector<preprocessing::OsuDifficultyHitObject> dho_list;
        std::vector<preprocessing::DifficultyHitObject*> dho_ptrs;
        preprocessing::create_hit_objects(dho_list, dho_ptrs, pb);

        if (dho_list.empty()) {
            return StatusCode::OK;
        }

        bool has_flashlight =
            linq::from(mods, mod_count).any(linq::bind(&pppp::mods::Mod::id, linq::_1) == pppp::mods::MOD_FL);

        skills::Aim aim_with_sliders(mods, mod_count, true);
        skills::Aim aim_no_sliders(mods, mod_count, false);
        skills::Speed speed(mods, mod_count);
        skills::Reading reading(mods, mod_count);
        skills::Flashlight flashlight(mods, mod_count, static_cast<int>(pb.objects.size()));

        for (size_t i = 0; i < dho_list.size(); i++) {
            aim_with_sliders.process(dho_list[i]);
            aim_no_sliders.process(dho_list[i]);
            speed.process(dho_list[i]);
            reading.process(dho_list[i]);
            if (has_flashlight) {
                flashlight.process(dho_list[i]);
            }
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
}}} // namespace pppp::osu::difficulty
