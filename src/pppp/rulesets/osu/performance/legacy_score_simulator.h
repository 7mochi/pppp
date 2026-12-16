// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/mods.h"
#include "pppp/rulesets/osu/beatmap.h"
#include "pppp/slider_event.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/legacy_score.h"

namespace pppp { namespace osu { namespace internal {
    double calculate_spinner_score(double duration_ms);

    const double MAXIMUM_ROTATIONS_PER_SECOND = 477.0 / 60;

    // Normally, this value depends on the final overall difficulty. For simplicity, we'll only consider
    // the worst case that maximises bonus score.
    // As we're primarily concerned with computing the maximum theoretical final score,
    // this will have the final effect of slightly underestimating bonus score achieved on stable when
    // converting from score V1.
    const double MINIMUM_ROTATIONS_PER_SECOND = 3;

    struct LegacyScoreAttributes {
        /// The accuracy portion of the legacy (ScoreV1) total score.
        double accuracy_score;

        /// The combo-multiplied portion of the legacy (ScoreV1) total score.
        double combo_score;

        /// A ratio of standardised score to legacy score for the bonus part of total score.
        double bonus_score_ratio;

        /// The bonus portion of the legacy (ScoreV1) total score.
        int bonus_score;

        /// The max combo of the legacy (ScoreV1) total score.
        int max_combo;

        LegacyScoreAttributes()
            : accuracy_score(0.0),
              combo_score(0.0),
              bonus_score_ratio(0.0),
              bonus_score(0),
              max_combo(0) {}
    };

    class NestedScore {
    public:
        NestedScore()
            : big_ticks(0),
              small_ticks(0),
              spinner_score(0.0) {}
        void add(const OsuBeatmap& pb, const OsuHitObject& ho) {
            if (ho.slider >= 0) {
                const PlayableSlider& sl = pb.sliders[ho.slider];
                // 1 for head, 1 for tail, plus repeats
                big_ticks += 2 + (sl.slides - 1);
                small_ticks += utils::from(sl.slider_events())
                                   .count(utils::bind(&pppp::SliderEventDescriptor::type, utils::_1) ==
                                          pppp::SLIDER_EVENT_TICK);
            } else if (ho.type & 8) {
                spinner_score += calculate_spinner_score(ho.duration);
            }
        }
        double per_object(int object_count) const {
            const double big_tick_score = 30;
            const double small_tick_score = 10;
            double slider_score = big_ticks * big_tick_score + small_ticks * small_tick_score;
            return (slider_score + spinner_score) / object_count;
        }

    private:
        int big_ticks, small_ticks;
        double spinner_score;
    };

    class LegacyScoreSimulator {
    public:
        explicit LegacyScoreSimulator(double multiplier)
            : legacy_bonus_score(0),
              standardised_bonus_score(0),
              combo(0),
              score_multiplier(multiplier) {}
        void add(const OsuBeatmap& pb, const OsuHitObject& ho) {
            if (ho.slider >= 0) {
                const PlayableSlider& sl = pb.sliders[ho.slider];
                for (size_t e = 0; e < sl.slider_events().size(); e++) {
                    switch (sl.slider_events()[e].type) {
                        case pppp::SLIDER_EVENT_HEAD:
                        case pppp::SLIDER_EVENT_TAIL:
                        case pppp::SLIDER_EVENT_REPEAT: simulate_hit(30, true, false, false, 0); break;
                        case pppp::SLIDER_EVENT_TICK: simulate_hit(10, true, false, false, 0); break;
                        case pppp::SLIDER_EVENT_LEGACY_LAST_TICK: break;
                    }
                }
                simulate_hit(300, false, true, false, 0);
            } else if (ho.type & 8) {
                spinner(ho.duration);
            } else {
                simulate_hit(300, true, true, false, 0);
            }
        }
        LegacyScoreAttributes result() const {
            LegacyScoreAttributes result = attributes;
            result.bonus_score_ratio =
                legacy_bonus_score == 0 ? 0
                                        : static_cast<double>(standardised_bonus_score) / legacy_bonus_score;
            result.bonus_score = legacy_bonus_score;
            result.max_combo = combo;
            return result;
        }

    private:
        int legacy_bonus_score;
        int standardised_bonus_score;
        int combo;
        double score_multiplier;
        LegacyScoreAttributes attributes;

        void simulate_hit(int score_increase, bool increase_combo, bool add_score_combo_multiplier,
                          bool is_bonus, int standardised_bonus) {
            if (add_score_combo_multiplier) {
                int c = combo - 1 > 0 ? combo - 1 : 0;
                // NOLINTNEXTLINE(bugprone-integer-division)
                attributes.combo_score += static_cast<int>(c * (score_increase / 25 * score_multiplier));
            }
            if (is_bonus) {
                legacy_bonus_score += score_increase;
                standardised_bonus_score += standardised_bonus;
            } else {
                attributes.accuracy_score += score_increase;
            }
            if (increase_combo) combo++;
        }
        void spinner(double duration_ms) {
            // The spinner object applies a lenience because gameplay mechanics differ from osu-stable.
            // We'll redo the calculations to match osu-stable here...
            double seconds = duration_ms / 1000;
            // The total amount of half spins possible for the entire spinner.
            int total_half_spins_possible = static_cast<int>(seconds * MAXIMUM_ROTATIONS_PER_SECOND * 2);
            // The amount of half spins that are required to successfully complete the spinner (i.e. get a
            // 300).
            int half_spins_required_for_completion = static_cast<int>(seconds * MINIMUM_ROTATIONS_PER_SECOND);
            // To be able to receive bonus points, the spinner must be rotated another 1.5 times.
            int half_spins_required_before_bonus = half_spins_required_for_completion + 3;
            for (int i = 0; i <= total_half_spins_possible; i++) {
                if (i > half_spins_required_before_bonus && (i - half_spins_required_before_bonus) % 2 == 0) {
                    simulate_hit(1100, false, false, true, 50);
                } else if (i > 1 && i % 2 == 0) {
                    simulate_hit(100, false, false, true, 10);
                }
            }
            simulate_hit(300, true, true, false, 0);
        }
    };

    /// Calculates the average amount of score per object that is caused by nested judgements such as
    /// slider-ticks and spinners.
    double calculate_nested_score_per_object(const OsuBeatmap& pb, int object_count);

    /// The beatmap's legacy score base multiplier (the stable "peppy" stars): a wrapper around
    /// utils::calculate_difficulty_peppy_stars that reads the beatmap's own difficulty settings.
    int peppy_stars(const pppp::Beatmap& beatmap);

    LegacyScoreAttributes simulate(const pppp::Beatmap& beatmap, const OsuBeatmap& pb);

    double get_legacy_score_multiplier(const pppp::Mod* mods, size_t mod_count);

    inline double calculate_spinner_score(double duration_ms) {
        const int spin_score = 100;
        const int bonus_spin_score = 1000;

        // The spinner object applies a lenience because gameplay mechanics differ from osu-stable.
        // We'll redo the calculations to match osu-stable here...
        double seconds = duration_ms / 1000;

        // The total amount of half spins possible for the entire spinner.
        int total_half_spins_possible = static_cast<int>(seconds * MAXIMUM_ROTATIONS_PER_SECOND * 2);
        // The amount of half spins that are required to successfully complete the spinner (i.e. get a
        // 300).
        int half_spins_required_for_completion = static_cast<int>(seconds * MINIMUM_ROTATIONS_PER_SECOND);
        // To be able to receive bonus points, the spinner must be rotated another 1.5 times.
        int half_spins_required_before_bonus = half_spins_required_for_completion + 3;
        pppp_int64 score = 0;
        int full_spins = total_half_spins_possible / 2;

        // Normal spin score
        score += static_cast<pppp_int64>(spin_score) * full_spins;
        int bonus_spins = (total_half_spins_possible - half_spins_required_before_bonus) / 2;

        // Reduce amount of bonus spins because we want to represent the more average case, rather than
        // the best one.
        bonus_spins = bonus_spins > full_spins / 2 ? bonus_spins - full_spins / 2 : 0;
        if (bonus_spins < 0) bonus_spins = 0;
        score += static_cast<pppp_int64>(bonus_spin_score) * bonus_spins;
        return static_cast<double>(score);
    }

    inline double calculate_nested_score_per_object(const OsuBeatmap& pb, int object_count) {
        NestedScore score;
        for (size_t i = 0; i < pb.objects.size(); i++) score.add(pb, pb.objects[i]);
        return score.per_object(object_count);
    }

    inline int raw_drain_length(const pppp::Beatmap& beatmap) {
        if (beatmap.hit_objects.empty()) return 0;
        int break_length = utils::from(beatmap.breaks)
                               .select(utils::bind(&utils::round_half_even_int,
                                                   utils::bind(&pppp::BreakPeriod::end_time, utils::_1)) -
                                       utils::bind(&utils::round_half_even_int,
                                                   utils::bind(&pppp::BreakPeriod::start_time, utils::_1)))
                               .sum();
        return (utils::round_half_even_int(beatmap.hit_objects.back().start_time) -
                utils::round_half_even_int(beatmap.hit_objects.front().start_time) - break_length) /
               1000;
    }

    inline int peppy_stars(const pppp::Beatmap& beatmap) {
        int object_count = static_cast<int>(beatmap.hit_objects.size());
        int drain_length = raw_drain_length(beatmap);

        return utils::calculate_difficulty_peppy_stars(
            static_cast<float>(beatmap.difficulty.drain_rate),
            static_cast<float>(beatmap.difficulty.overall_difficulty),
            static_cast<float>(beatmap.difficulty.circle_size), object_count, drain_length);
    }

    inline LegacyScoreAttributes simulate(const pppp::Beatmap& beatmap, const OsuBeatmap& pb) {
        LegacyScoreSimulator sim(peppy_stars(beatmap));
        for (size_t i = 0; i < pb.objects.size(); i++) sim.add(pb, pb.objects[i]);
        return sim.result();
    }

    inline double get_legacy_score_multiplier(const pppp::Mod* mods, size_t mod_count) {
        bool score_v2 =
            utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_SV2);

        double multiplier = 1.0;

        for (size_t i = 0; i < mod_count; i++) {
            switch (mods[i].id) {
                case pppp::MOD_NF: multiplier *= score_v2 ? 1.0 : 0.5; break;
                case pppp::MOD_EZ: multiplier *= 0.5; break;
                case pppp::MOD_HT:
                case pppp::MOD_DC: multiplier *= 0.3; break;
                case pppp::MOD_HD: multiplier *= 1.06; break;
                case pppp::MOD_HR: multiplier *= score_v2 ? 1.10 : 1.06; break;
                case pppp::MOD_DT:
                case pppp::MOD_NC: multiplier *= score_v2 ? 1.20 : 1.12; break;
                case pppp::MOD_FL: multiplier *= 1.12; break;
                case pppp::MOD_SO: multiplier *= 0.9; break;
                case pppp::MOD_RX:
                case pppp::MOD_AP: return 0;
                default: break;
            }
        }

        return multiplier;
    }
}}} // namespace pppp::osu::internal
