// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/mods.h"
#include "pppp/rulesets/taiko/beatmap.h"
#include "pppp/rulesets/taiko/difficulty.h"
#include "pppp/rulesets/taiko/difficulty/preprocessing/colour/colour_difficulty_preprocessor.h"
#include "pppp/rulesets/taiko/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/taiko/difficulty/preprocessing/rhythm/rhythm_difficulty_preprocessor.h"
#include "pppp/rulesets/taiko/difficulty/skills/colour.h"
#include "pppp/rulesets/taiko/difficulty/skills/reading.h"
#include "pppp/rulesets/taiko/difficulty/skills/rhythm.h"
#include "pppp/rulesets/taiko/difficulty/skills/stamina.h"
#include "pppp/rulesets/taiko/hit_windows.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace pppp { namespace taiko { namespace internal {
    const double DIFFICULTY_MULTIPLIER = 0.084375;
    const double RHYTHM_SKILL_MULTIPLIER = 0.770 * DIFFICULTY_MULTIPLIER;
    const double READING_SKILL_MULTIPLIER = 0.100 * DIFFICULTY_MULTIPLIER;
    const double COLOUR_SKILL_MULTIPLIER = 0.375 * DIFFICULTY_MULTIPLIER;
    const double STAMINA_SKILL_MULTIPLIER = 0.445 * DIFFICULTY_MULTIPLIER;

    /// Applies a final re-scaling of the star rating.
    /// @param star_rating The raw star rating value before re-scaling.
    inline double rescale(double star_rating) {
        if (star_rating < 0) return star_rating;

        return 10.43 * std::log(star_rating / 8.0 + 1.0);
    }

    struct TaikoDifficultyCalculator {
        double strain_length_bonus;
        double pattern_multiplier;
        bool is_relax;
        bool is_convert;

        TaikoDifficultyCalculator()
            : strain_length_bonus(0.0),
              pattern_multiplier(0.0),
              is_relax(false),
              is_convert(false) {}

        void create_difficulty_attributes(pppp::taiko::DifficultyAttributes& out, const TaikoBeatmap& pb,
                                          Rhythm& rhythm, Reading& reading, Colour& colour, Stamina& stamina,
                                          Stamina& single_colour_stamina) {
            double stamina_difficulty_value = stamina.difficulty_value();

            double rhythm_skill = rhythm.difficulty_value() * RHYTHM_SKILL_MULTIPLIER;
            double reading_skill = reading.difficulty_value() * READING_SKILL_MULTIPLIER;
            double colour_skill = colour.difficulty_value() * COLOUR_SKILL_MULTIPLIER;
            double stamina_skill = stamina_difficulty_value * STAMINA_SKILL_MULTIPLIER;
            double mono_stamina_skill = single_colour_stamina.difficulty_value() * STAMINA_SKILL_MULTIPLIER;
            double mono_stamina_factor =
                stamina_skill == 0 ? 1.0 : utils::pow(mono_stamina_skill / stamina_skill, 5);

            double stamina_difficult_strains = stamina.count_top_weighted_strains(stamina_difficulty_value);

            // As we don't have pattern integration in osu!taiko, we apply the other two skills relative
            // to rhythm.
            pattern_multiplier = utils::pow(stamina_skill * colour_skill, 0.10);
            strain_length_bonus = 1.0 + 0.15 * utils::reverse_lerp(stamina_difficult_strains, 1000.0, 1555.0);

            double consistency_factor = 0.0;
            double combined_rating =
                combined_difficulty_value(consistency_factor, rhythm, reading, colour, stamina);

            double star_rating = rescale(combined_rating * 1.4);

            // Calculate proportional contribution of each skill to the combinedRating.
            double skill_rating = star_rating / (rhythm_skill + reading_skill + colour_skill + stamina_skill);

            out.star_rating = star_rating;
            out.rhythm_difficulty = rhythm_skill * skill_rating;
            out.reading_difficulty = reading_skill * skill_rating;
            out.colour_difficulty = colour_skill * skill_rating;
            out.stamina_difficulty = stamina_skill * skill_rating;
            // Mechanical difficulty is the sum of colour and stamina difficulties.
            out.mechanical_difficulty = out.colour_difficulty + out.stamina_difficulty;
            out.mono_stamina_factor = mono_stamina_factor;
            out.stamina_top_strains = stamina_difficult_strains;
            out.consistency_factor = consistency_factor;
            out.max_combo = max_combo(pb);
        }

        /// Returns the combined star rating of the beatmap, calculated using peak strains from
        /// all sections of the map. For each section, the peak strains of all separate skills
        /// are combined into a single peak strain for the section. The resulting partial rating
        /// of the beatmap is a weighted sum of the combined peaks, higher peaks weighted more.
        double combined_difficulty_value(double& consistency_factor, const Rhythm& rhythm,
                                         const Reading& reading, const Colour& colour, const Stamina& stamina,
                                         bool stars_only = false) {
            std::vector<double> rhythm_peaks, reading_peaks, colour_peaks, stamina_peaks;
            rhythm.get_current_strain_peaks(rhythm_peaks);
            reading.get_current_strain_peaks(reading_peaks);
            colour.get_current_strain_peaks(colour_peaks);
            stamina.get_current_strain_peaks(stamina_peaks);

            std::vector<double> peaks;
            combine_peaks(peaks, rhythm_peaks, reading_peaks, colour_peaks, stamina_peaks);

            consistency_factor = 0.0;

            if (peaks.empty()) return 0.0;

            double combined_rating = 0.0;
            double weight = 1.0;

            const std::vector<double> strains = utils::from(peaks).order_descending().to_list();
            for (size_t i = 0; i < strains.size(); i++) {
                combined_rating += strains[i] * weight;
                weight *= 0.9;
            }

            std::vector<double> object_peaks;
            combine_peaks(object_peaks, rhythm.get_object_difficulties(), reading.get_object_difficulties(),
                          colour.get_object_difficulties(), stamina.get_object_difficulties(), stars_only);

            if (object_peaks.empty()) return 0.0;

            // The rating only needs to know whether any positive object peak exists.
            // Consistency is a separate performance attribute.
            if (stars_only) return combined_rating;

            // The average of the top 5% of strain peaks from hit objects.
            double top_average_hit_object_strain = utils::from(object_peaks)
                                                       .order_descending()
                                                       .take(1 + static_cast<int>(object_peaks.size()) / 20)
                                                       .average();

            // Calculates a consistency factor as the sum of difficulty from hit objects compared to if
            // every object were as hard as the hardest.
            // The top average strain is used instead of the very hardest to prevent exceptionally hard
            // objects lowering the factor.
            consistency_factor = utils::from(object_peaks).sum() /
                                 (top_average_hit_object_strain * static_cast<double>(object_peaks.size()));

            return combined_rating;
        }

        /// Combines lists of peak strains from multiple skills into a list of single peak
        /// strains for each section.
        void combine_peaks(std::vector<double>& out, const std::vector<double>& rhythm_peaks,
                           const std::vector<double>& reading_peaks, const std::vector<double>& colour_peaks,
                           const std::vector<double>& stamina_peaks, bool first_positive_only = false) {
            out.clear();

            for (size_t i = 0; i < colour_peaks.size(); i++) {
                double rhythm_peak = rhythm_peaks[i] * RHYTHM_SKILL_MULTIPLIER * pattern_multiplier;
                double reading_peak = reading_peaks[i] * READING_SKILL_MULTIPLIER;
                // There is no colour difficulty in relax.
                double colour_peak = is_relax ? 0.0 : colour_peaks[i] * COLOUR_SKILL_MULTIPLIER;
                double stamina_peak = stamina_peaks[i] * STAMINA_SKILL_MULTIPLIER * strain_length_bonus;
                // Available finger count is increased by 150%, thus we adjust accordingly.
                stamina_peak /= is_convert || is_relax ? 1.5 : 1.0;

                double peak =
                    utils::norm(2.0, utils::norm(1.5, colour_peak, stamina_peak), rhythm_peak, reading_peak);

                // Sections with 0 strain are excluded to avoid worst-case time complexity of the
                // following sort (e.g. /b/2351871).
                // These sections will not contribute to the difficulty.
                if (peak > 0) {
                    out.push_back(peak);
                    if (first_positive_only) return;
                }
            }
        }
    };

    inline Status calculate_difficulty(pppp::taiko::DifficultyAttributes& out, const pppp::Beatmap& beatmap,
                                       const pppp::Mod* mods, size_t mod_count) {
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        TaikoBeatmap pb;
        TaikoDifficultyCalculator c;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        out = pppp::taiko::DifficultyAttributes();

        if (pb.objects.empty()) return StatusCode::OK;

        std::vector<TaikoDifficultyHitObject> dhos;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<TaikoDifficultyHitObject*> centre_objects;
        std::vector<TaikoDifficultyHitObject*> rim_objects;
        std::vector<TaikoDifficultyHitObject*> note_objects;
        create_hit_objects(dhos, dho_ptrs, centre_objects, rim_objects, note_objects, pb);

        std::vector<MonoStreak> mono_streaks;
        std::vector<AlternatingMonoPattern> alternating_mono_patterns;
        std::vector<RepeatingHitPatterns> repeating_hit_patterns;
        process_and_assign(dhos, mono_streaks, alternating_mono_patterns, repeating_hit_patterns);

        std::vector<SameRhythmHitObjectGrouping> rhythm_groupings;
        std::vector<SamePatternsGroupedHitObjects> pattern_groupings;
        process_and_assign(note_objects, rhythm_groupings, pattern_groupings);

        c.is_relax = utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX);
        c.is_convert = pb.is_convert;

        Rhythm rhythm(mods, mod_count);
        Reading reading(mods, mod_count);
        Colour colour(mods, mod_count);
        Stamina stamina(mods, mod_count, false, pb.is_convert);
        Stamina single_colour_stamina(mods, mod_count, true, pb.is_convert);

        for (size_t i = 0; i < dhos.size(); i++) {
            rhythm.process(dhos[i]);
            reading.process(dhos[i]);
            colour.process(dhos[i]);
            stamina.process(dhos[i]);
            single_colour_stamina.process(dhos[i]);
        }

        c.create_difficulty_attributes(out, pb, rhythm, reading, colour, stamina, single_colour_stamina);

        return StatusCode::OK;
    }

    // Calculate only the star rating and maximum combo, without PP-specific attributes.
    inline Status calculate_summary(double& stars, int& max_combo, const pppp::Beatmap& beatmap,
                                    const pppp::Mod* mods, size_t mod_count) {
        stars = 0.0;
        max_combo = 0;
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        // Preserve the full evaluation on x87, where changes in register pressure can alter precision.
        pppp::taiko::DifficultyAttributes out;
        const Status rc = calculate_difficulty(out, beatmap, mods, mod_count);
        if (rc.ok()) {
            stars = out.star_rating;
            max_combo = out.max_combo;
        }
        return rc;
#else
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        TaikoBeatmap pb;
        TaikoDifficultyCalculator c;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        if (pb.objects.empty()) return StatusCode::OK;

        std::vector<TaikoDifficultyHitObject> dhos;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<TaikoDifficultyHitObject*> centre_objects;
        std::vector<TaikoDifficultyHitObject*> rim_objects;
        std::vector<TaikoDifficultyHitObject*> note_objects;
        create_hit_objects(dhos, dho_ptrs, centre_objects, rim_objects, note_objects, pb);

        std::vector<MonoStreak> mono_streaks;
        std::vector<AlternatingMonoPattern> alternating_mono_patterns;
        std::vector<RepeatingHitPatterns> repeating_hit_patterns;
        process_and_assign(dhos, mono_streaks, alternating_mono_patterns, repeating_hit_patterns);

        std::vector<SameRhythmHitObjectGrouping> rhythm_groupings;
        std::vector<SamePatternsGroupedHitObjects> pattern_groupings;
        process_and_assign(note_objects, rhythm_groupings, pattern_groupings);

        c.is_relax = utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX);
        c.is_convert = pb.is_convert;

        Rhythm rhythm(mods, mod_count);
        Reading reading(mods, mod_count);
        Colour colour(mods, mod_count);
        Stamina stamina(mods, mod_count, false, pb.is_convert);

        for (size_t i = 0; i < dhos.size(); i++) {
            rhythm.process(dhos[i]);
            reading.process(dhos[i]);
            colour.process(dhos[i]);
            stamina.process(dhos[i]);
        }

        // Keep the pattern and length multipliers identical to the full calculation.
        double stamina_difficulty_value = stamina.difficulty_value();
        double colour_skill = colour.difficulty_value() * COLOUR_SKILL_MULTIPLIER;
        double stamina_skill = stamina_difficulty_value * STAMINA_SKILL_MULTIPLIER;
        double stamina_difficult_strains = stamina.count_top_weighted_strains(stamina_difficulty_value);
        c.pattern_multiplier = utils::pow(stamina_skill * colour_skill, 0.10);
        c.strain_length_bonus = 1.0 + 0.15 * utils::reverse_lerp(stamina_difficult_strains, 1000.0, 1555.0);
        double consistency_factor = 0.0;
        double combined_rating =
            c.combined_difficulty_value(consistency_factor, rhythm, reading, colour, stamina, true);
        stars = rescale(combined_rating * 1.4);
        max_combo = internal::max_combo(pb);

        return StatusCode::OK;
#endif
    }

    inline Status calculate_mod_group_star_ratings(double* stars, const pppp::Beatmap& beatmap) {
        if (!stars || (beatmap.mode != 0 && beatmap.mode != 1)) return StatusCode::INVALID_ARGUMENT;

        const unsigned rates[] = {0, pppp::LEGACY_MOD_DOUBLE_TIME, pppp::LEGACY_MOD_HALF_TIME};
        const unsigned settings[] = {0, pppp::LEGACY_MOD_EASY, pppp::LEGACY_MOD_HARD_ROCK};
#if !defined(__SSE2__) && !(defined(_M_X64) && !defined(_M_ARM64EC)) &&                                      \
    !(defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        for (size_t d = 0; d < 3; d++) {
            for (size_t r = 0; r < 3; r++) {
                const pppp::Mods mods =
                    pppp::Mods::from_legacy(settings[d] | rates[r], pppp::RulesetId::TAIKO);
                int combo;
                const Status status =
                    calculate_summary(stars[d * 3 + r], combo, beatmap, mods.data(), mods.size());
                if (!status.ok()) return status;
            }
        }
#else
        const pppp::Mods base = pppp::Mods::from_legacy(0, pppp::RulesetId::TAIKO);
        TaikoBeatmap pb;
        const Status status = build(pb, beatmap, base.data(), base.size());
        if (!status.ok()) return status;
        std::fill(stars, stars + 9, 0.0);
        if (pb.objects.empty()) return StatusCode::OK;

        for (size_t r = 0; r < 3; r++) {
            const pppp::Mods rate_mods = pppp::Mods::from_legacy(rates[r], pppp::RulesetId::TAIKO);
            pb.clock_rate = rate_mods.clock_rate();
            pb.overall_difficulty = beatmap.difficulty.overall_difficulty;
            pb.slider_multiplier = beatmap.difficulty.slider_multiplier;
            std::vector<TaikoDifficultyHitObject> dhos;
            std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
            std::vector<TaikoDifficultyHitObject*> centre_objects, rim_objects, note_objects;
            create_hit_objects(dhos, dho_ptrs, centre_objects, rim_objects, note_objects, pb);

            std::vector<MonoStreak> mono_streaks;
            std::vector<AlternatingMonoPattern> alternating_mono_patterns;
            std::vector<RepeatingHitPatterns> repeating_hit_patterns;
            process_and_assign(dhos, mono_streaks, alternating_mono_patterns, repeating_hit_patterns);
            std::vector<SameRhythmHitObjectGrouping> rhythm_groupings;
            std::vector<SamePatternsGroupedHitObjects> pattern_groupings;
            process_and_assign(note_objects, rhythm_groupings, pattern_groupings);

            Colour colour(rate_mods.data(), rate_mods.size());
            Stamina stamina(rate_mods.data(), rate_mods.size(), false, pb.is_convert);
            for (size_t i = 0; i < dhos.size(); i++) {
                colour.process(dhos[i]);
                stamina.process(dhos[i]);
            }

            TaikoDifficultyCalculator c;
            c.is_convert = pb.is_convert;
            double stamina_difficulty_value = stamina.difficulty_value();
            double colour_skill = colour.difficulty_value() * COLOUR_SKILL_MULTIPLIER;
            double stamina_skill = stamina_difficulty_value * STAMINA_SKILL_MULTIPLIER;
            double stamina_difficult_strains = stamina.count_top_weighted_strains(stamina_difficulty_value);
            c.pattern_multiplier = utils::pow(stamina_skill * colour_skill, 0.10);
            c.strain_length_bonus =
                1.0 + 0.15 * utils::reverse_lerp(stamina_difficult_strains, 1000.0, 1555.0);

            for (size_t d = 0; d < 3; d++) {
                const pppp::Mods mods =
                    pppp::Mods::from_legacy(settings[d] | rates[r], pppp::RulesetId::TAIKO);
                if (d != 0) {
                    const ModdedDifficulty modded = modded_difficulty(beatmap, mods.data(), mods.size());
                    TaikoHitWindows hit_windows;
                    hit_windows.set_difficulty(modded.overall_difficulty);
                    for (size_t i = 0; i < dhos.size(); i++) {
                        TaikoDifficultyHitObject& object = dhos[i];
                        object.hit_window_great =
                            2 * (object.is_hit() ? hit_windows.great : 0.0) / pb.clock_rate;
                        double normalised_start_time = object.start_time * pb.clock_rate;
                        double beat_length = beat_length_at(pb, normalised_start_time);
                        double scroll_speed = scroll_speed_at(pb, normalised_start_time);
                        double slider_velocity = modded.slider_multiplier * scroll_speed * pb.clock_rate;
                        object.effective_bpm = (60000.0 / beat_length) * slider_velocity;
                    }
                }
                Rhythm rhythm(mods.data(), mods.size());
                Reading reading(mods.data(), mods.size());
                for (size_t i = 0; i < dhos.size(); i++) {
                    rhythm.process(dhos[i]);
                    reading.process(dhos[i]);
                }
                double consistency_factor = 0.0;
                double combined_rating =
                    c.combined_difficulty_value(consistency_factor, rhythm, reading, colour, stamina, true);
                stars[d * 3 + r] = rescale(combined_rating * 1.4);
            }
        }
#endif
        return StatusCode::OK;
    }

    inline Status calculate_timed_difficulty(std::vector<double>& times,
                                             std::vector<pppp::taiko::DifficultyAttributes>& attributes,
                                             const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                             size_t mod_count) {
        times.clear();
        attributes.clear();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        TaikoBeatmap pb;
        TaikoDifficultyCalculator c;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        if (pb.objects.empty()) return StatusCode::OK;

        c.is_relax = utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX);
        c.is_convert = pb.is_convert;

        Rhythm rhythm(mods, mod_count);
        Reading reading(mods, mod_count);
        Colour colour(mods, mod_count);
        Stamina stamina(mods, mod_count, false, pb.is_convert);
        Stamina single_colour_stamina(mods, mod_count, true, pb.is_convert);

        TaikoBeatmap progressive = pb;
        progressive.objects.clear();

        std::vector<TaikoDifficultyHitObject> dhos;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<TaikoDifficultyHitObject*> centre_objects;
        std::vector<TaikoDifficultyHitObject*> rim_objects;
        std::vector<TaikoDifficultyHitObject*> note_objects;
        create_hit_objects(dhos, dho_ptrs, centre_objects, rim_objects, note_objects, pb);

        std::vector<MonoStreak> mono_streaks;
        std::vector<AlternatingMonoPattern> alternating_mono_patterns;
        std::vector<RepeatingHitPatterns> repeating_hit_patterns;
        process_and_assign(dhos, mono_streaks, alternating_mono_patterns, repeating_hit_patterns);

        std::vector<SameRhythmHitObjectGrouping> rhythm_groupings;
        std::vector<SamePatternsGroupedHitObjects> pattern_groupings;
        process_and_assign(note_objects, rhythm_groupings, pattern_groupings);

        size_t current = 0;

        for (size_t i = 0; i < pb.objects.size(); i++) {
            progressive.objects.push_back(pb.objects[i]);
            const double end_time = pb.objects[i].time + pb.objects[i].duration;

            while (current < dhos.size() &&
                   pb.objects[current + 2].time + pb.objects[current + 2].duration <= end_time) {
                rhythm.process(dhos[current]);
                reading.process(dhos[current]);
                colour.process(dhos[current]);
                stamina.process(dhos[current]);
                single_colour_stamina.process(dhos[current]);

                current++;
            }

            pppp::taiko::DifficultyAttributes step;
            c.create_difficulty_attributes(step, progressive, rhythm, reading, colour, stamina,
                                           single_colour_stamina);
            times.push_back(end_time);
            attributes.push_back(step);
        }

        return StatusCode::OK;
    }

    inline Status calculate_strains(pppp::taiko::Strains& out, const pppp::Beatmap& beatmap,
                                    const pppp::Mod* mods, size_t mod_count) {
        out = pppp::taiko::Strains();
        if (!mods && mod_count) return StatusCode::INVALID_ARGUMENT;

        TaikoBeatmap pb;
        Status status = build(pb, beatmap, mods, mod_count);
        if (!status.ok()) return status;

        const double section_length = 400;

        std::vector<TaikoDifficultyHitObject> dhos;
        std::vector<pppp::shared::DifficultyHitObject*> dho_ptrs;
        std::vector<TaikoDifficultyHitObject*> centre_objects;
        std::vector<TaikoDifficultyHitObject*> rim_objects;
        std::vector<TaikoDifficultyHitObject*> note_objects;
        create_hit_objects(dhos, dho_ptrs, centre_objects, rim_objects, note_objects, pb);

        std::vector<MonoStreak> mono_streaks;
        std::vector<AlternatingMonoPattern> alternating_mono_patterns;
        std::vector<RepeatingHitPatterns> repeating_hit_patterns;
        process_and_assign(dhos, mono_streaks, alternating_mono_patterns, repeating_hit_patterns);

        std::vector<SameRhythmHitObjectGrouping> rhythm_groupings;
        std::vector<SamePatternsGroupedHitObjects> pattern_groupings;
        process_and_assign(note_objects, rhythm_groupings, pattern_groupings);

        Rhythm rhythm(mods, mod_count);
        Reading reading(mods, mod_count);
        Colour colour(mods, mod_count);
        Stamina stamina(mods, mod_count, false, pb.is_convert);
        Stamina single_colour_stamina(mods, mod_count, true, pb.is_convert);

        if (!pb.objects.empty()) {
            for (size_t i = 0; i < dhos.size(); i++) {
                rhythm.process(dhos[i]);
                reading.process(dhos[i]);
                colour.process(dhos[i]);
                stamina.process(dhos[i]);
                single_colour_stamina.process(dhos[i]);
            }
        }

        if (!dhos.empty()) {
            out.start_time =
                (std::ceil(dhos[0].start_time / section_length) * section_length - section_length) *
                pb.clock_rate;
        }
        out.section_length = section_length * pb.clock_rate;

        colour.get_current_strain_peaks(out.colour);
        reading.get_current_strain_peaks(out.reading);
        rhythm.get_current_strain_peaks(out.rhythm);
        stamina.get_current_strain_peaks(out.stamina);
        single_colour_stamina.get_current_strain_peaks(out.single_colour_stamina);

        return StatusCode::OK;
    }
}}} // namespace pppp::taiko::internal
