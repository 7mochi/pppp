// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/mods.h"
#include "pppp/rulesets/osu/difficulty/evaluators/aim/agility_evaluator.h"
#include "pppp/rulesets/osu/difficulty/evaluators/aim/flow_aim_evaluator.h"
#include "pppp/rulesets/osu/difficulty/evaluators/aim/snap_aim_evaluator.h"
#include "pppp/rulesets/osu/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/shared/difficulty/incremental_logistic_sum.h"
#include "pppp/rulesets/shared/difficulty/skills/variable_length_strain_skill.h"
#include "pppp/rulesets/shared/difficulty/weighted_strain_sum.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/difficulty_calculation_utils.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace pppp { namespace osu { namespace internal {
    /// Represents the skill required to correctly aim at every object in the map with a uniform CircleSize
    /// and normalized distances.
    class Aim : public pppp::shared::VariableLengthStrainSkill {
    public:
        bool include_sliders;

        Aim(const pppp::Mod* mods_in, size_t mod_count_in, bool include_sliders_in)
            : pppp::shared::VariableLengthStrainSkill(mods_in, mod_count_in, 0.9, 400),
              include_sliders(include_sliders_in),
              has_ap_mod(false),
              has_mg_mod(false),
              has_td_mod(false),
              has_rx_mod(false),
              magnetised_strength(0.0f),
              current_strain(0.0),
              max_slider_strain(0.0),
              last_adjusted_difficulty(0.0),
              reuse_adjusted_difficulty(false),
              last_agility_difficulty(0.0),
              reuse_agility_difficulty(false) {
            has_ap_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_AP);
            has_mg_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_MG);
            has_td_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_TD);
            has_rx_mod =
                utils::from(mods, mod_count).any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_RX);
            if (has_mg_mod) {
                magnetised_strength =
                    pppp::mod_magnetised(utils::from(mods, mod_count)
                                             .first(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_MG))
                        .strength;
            }
            slider_strains.reserve(64);
        }

        void process_pair(Aim& aim_no_sliders, const pppp::shared::DifficultyHitObject& base_current) {
            process(base_current);

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            const OsuDifficultyHitObject& current = static_cast<const OsuDifficultyHitObject&>(base_current);
            const OsuDifficultyHitObject* prev =
                static_cast<const OsuDifficultyHitObject*>(current.previous(0));

            // Snap and flow differ only when slider travel or the jump distances differ. Agility is shared.
            // Keep both strain histories independent, reusing only the adjusted difficulty of this object.
            if (include_sliders && !aim_no_sliders.include_sliders && mods == aim_no_sliders.mods &&
                mod_count == aim_no_sliders.mod_count && prev && !current.base_is_slider &&
                !prev->base_is_slider && current.lazy_jump_distance == current.jump_distance &&
                prev->lazy_jump_distance == prev->jump_distance) {
                aim_no_sliders.last_adjusted_difficulty = last_adjusted_difficulty;
                aim_no_sliders.reuse_adjusted_difficulty = true;
                aim_no_sliders.process(base_current);
                aim_no_sliders.reuse_adjusted_difficulty = false;
                return;
            }
            // Agility does not depend on slider inclusion, even when snap and flow must be evaluated
            // separately.
            if (include_sliders && !aim_no_sliders.include_sliders && mods == aim_no_sliders.mods &&
                mod_count == aim_no_sliders.mod_count && !has_ap_mod) {
                aim_no_sliders.last_agility_difficulty = last_agility_difficulty;
                aim_no_sliders.reuse_agility_difficulty = true;
                aim_no_sliders.process(base_current);
                aim_no_sliders.reuse_agility_difficulty = false;
                return;
            }
#endif

            // Retain the original independent evaluations on x87 and for unrelated skills.
            aim_no_sliders.process(base_current);
        }

        double strain_value_at(const pppp::shared::DifficultyHitObject& base_current) {
            const OsuDifficultyHitObject& current = static_cast<const OsuDifficultyHitObject&>(base_current);
            if (has_ap_mod) return 0;

            double decay = strain_decay(current.adjusted_delta_time);

            current_strain *= decay;
            current_strain += calculate_adjusted_difficulty(current, decay) * (1.0 - decay);

            if (current.base_is_slider) {
                if (slider_strains.empty() || max_slider_strain != max_slider_strain ||
                    current_strain > max_slider_strain) {
                    max_slider_strain = current_strain;
                }
                slider_strains.push_back(current_strain);
            }

            return current_strain;
        }
        double calculate_initial_strain(double time, const pppp::shared::DifficultyHitObject& base_current) {
            return current_strain * strain_decay(time - base_current.previous(0)->start_time);
        }
        double difficulty_value() {
            double difficulty = 0.0;
            double time = 0.0;
            double start_weight = 1.0;

            const std::vector<pppp::shared::StrainPeak>& reduced = get_reduced_strain_peaks();

            // Difficulty is a continuous weighted sum of the sorted strains
            for (size_t i = 0; i < reduced.size(); i++) {
                // Weighting function can be thought of as:
                //      b
                //      ∫ DecayWeight^x dx
                //      a
                //  where a = startTime and b = endTime
                //
                //  Technically, the function below has been slightly modified from the equation above.
                //  The real function would be
                //      double weight = pow(decay_weight, start_time) - pow(decay_weight, end_time);
                //      ...
                //      return difficulty / log(1 / decay_weight);
                //  E.g. for a decay weight of 0.9, we're multiplying by 10 instead of 9.49122...
                //
                // This change makes it so that a map composed solely of MaxSectionLength chunks will have the
                // exact same value when summed in this class and StrainSkill. Doing this ensures the
                // relationship between strain values and difficulty values remains the same between the two
                // classes.
                double end_time = time + reduced[i].section_length / max_section_length;

                double end_weight = utils::pow(decay_weight, end_time);
                double weight = start_weight - end_weight;

                difficulty += reduced[i].value * weight;
                time = end_time;
                start_weight = end_weight;
            }

            return difficulty / (1.0 - decay_weight);
        }

        double get_difficult_sliders() {
            if (slider_strains.empty()) return 0;

            if (max_slider_strain == 0) return 0;

            return difficult_slider_sum.calculate(slider_strains, max_slider_strain);
        }
        double count_top_weighted_sliders(double difficulty_value) {
            if (slider_strains.empty()) return 0;

            double consistent_top_strain =
                difficulty_value *
                (1.0 - decay_weight); // What would the top strain be if all strain values were identical

            if (consistent_top_strain == 0) return 0;

            // Use a weighted sum of all strains. Constants are arbitrary and give nice values
            return weighted_slider_sum.calculate(slider_strains, consistent_top_strain, 0.88, 10.0, 1.1);
        }

    private:
        bool has_ap_mod;
        bool has_mg_mod;
        bool has_td_mod;
        bool has_rx_mod;
        float magnetised_strength;
        double current_strain;
        double max_slider_strain;
        double last_adjusted_difficulty;
        bool reuse_adjusted_difficulty;
        double last_agility_difficulty;
        bool reuse_agility_difficulty;
        pppp::shared::WeightedStrainSum difficult_slider_sum;
        std::vector<double> slider_strains;
        shared::IncrementalLogisticSum weighted_slider_sum;

        double strain_decay(double ms) const { return utils::pow(0.2, ms / 1000.0); }
        double calculate_adjusted_difficulty(const OsuDifficultyHitObject& current, double decay) {
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            if (reuse_adjusted_difficulty) return last_adjusted_difficulty;
#endif

            const double skill_multiplier_snap = 70.9;
            const double skill_multiplier_agility = 2.35;
            const double skill_multiplier_flow = 242.0;

            double snap_difficulty = 0.0;
            double agility_difficulty = 0.0;
            double flow_difficulty = 0.0;

            snap_difficulty =
                SnapAimEvaluator::evaluate_difficulty_of(current, include_sliders) * skill_multiplier_snap;
#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            if (reuse_agility_difficulty) {
                agility_difficulty = last_agility_difficulty;
            } else {
                agility_difficulty =
                    AgilityEvaluator::evaluate_difficulty_of(current, &decay) * skill_multiplier_agility;
                last_agility_difficulty = agility_difficulty;
            }
#else
            (void)decay;
            agility_difficulty = AgilityEvaluator::evaluate_difficulty_of(current) * skill_multiplier_agility;
#endif
            flow_difficulty =
                FlowAimEvaluator::evaluate_difficulty_of(current, include_sliders) * skill_multiplier_flow;

            double total_difficulty =
                calculate_total_value(snap_difficulty, agility_difficulty, flow_difficulty);

            if (has_mg_mod) total_difficulty *= 1.0 - magnetised_strength;

            double od = std::max(0.0, current.overall_difficulty);
            total_difficulty *= 0.985 + utils::pow(od, 2) / 4000.0;

#if defined(__SSE2__) || (defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
            last_adjusted_difficulty = total_difficulty;
#endif
            return total_difficulty;
        }
        double calculate_total_value(double snap_difficulty, double agility_difficulty,
                                     double flow_difficulty) {
            const double skill_multiplier_total = 1.12;
            const double combined_snap_norm_exponent = 1.2;

            // We compare flow to combined snap and agility because snap by itself doesn't have enough
            // difficulty to be above flow on streams Agility on the other hand is supposed to measure the
            // rate of cursor velocity changes while snapping So snapping every circle on a stream requires an
            // enormous amount of agility at which point it's easier to flow
            double combined_snap_difficulty =
                utils::norm(combined_snap_norm_exponent, snap_difficulty, agility_difficulty);

            double p_snap = calculate_snap_flow_probability(flow_difficulty / combined_snap_difficulty);
            double p_flow = 1.0 - p_snap;

            if (has_td_mod) {
                // we don't adjust agility here since agility represents TD difficulty in a decent enough way
                snap_difficulty = utils::pow(snap_difficulty, 0.89);
                combined_snap_difficulty =
                    utils::norm(combined_snap_norm_exponent, snap_difficulty, agility_difficulty);
            }

            if (has_rx_mod) {
                combined_snap_difficulty *= 0.75;
                flow_difficulty *= 0.6;
            }

            double total_difficulty = combined_snap_difficulty * p_snap + flow_difficulty * p_flow;

            double total_strain = total_difficulty * skill_multiplier_total;

            return total_strain;
        }

        /// Returns a sorted vector of strain peaks with the highest values reduced.
        std::vector<pppp::shared::StrainPeak> get_reduced_strain_peaks() {
            const int reduced_section_time = 4000;
            const double reduced_strain_baseline = 0.727;

            // Sections with 0 strain are excluded to avoid worst-case time complexity of the following sort
            // (e.g. /b/2351871). These sections will not contribute to the difficulty.
            const std::vector<pppp::shared::StrainPeak>& peaks = get_current_strain_peaks();
            std::vector<pppp::shared::StrainPeak> strains;
            strains.reserve(peaks.size());
            for (size_t i = 0; i < peaks.size(); i++)
                if (peaks[i].value > 0) strains.push_back(peaks[i]);

            const size_t original_count = strains.size();
            const int chunk_size = 20;
            double red_time = 0.0;
            int skip_count = 0;

            // We are reducing the highest strains first to account for extreme difficulty spikes
            // Strains are split into 20ms chunks to try to mitigate inconsistencies caused by reducing
            // strains
            while (static_cast<int>(strains.size()) > skip_count && red_time < reduced_section_time) {
                pppp::shared::StrainPeak strain = strains[skip_count];

                // NOLINTNEXTLINE(cert-flp30-c)
                for (double added_time = 0.0; added_time < strain.section_length; added_time += chunk_size) {
                    double t = (red_time + added_time) / reduced_section_time;
                    t = utils::clamp(t, 0.0, 1.0);
                    double scale = std::log10(utils::lerp(1.0, 10.0, t));

                    pppp::shared::StrainPeak new_peak;
                    // intentionally add at end and sort afterwards, should be cheaper.
                    new_peak.value = strain.value * utils::lerp(reduced_strain_baseline, 1.0, scale);
                    new_peak.section_length =
                        std::min(static_cast<double>(chunk_size), strain.section_length - added_time);
                    strains.push_back(new_peak);
                }

                red_time += strain.section_length;
                skip_count++;
            }

            strains.erase(strains.begin(), strains.begin() + skip_count);
            // The surviving original peaks are already sorted. Preserve the original tie order.
            const size_t prefix = original_count > static_cast<size_t>(skip_count)
                                      ? original_count - static_cast<size_t>(skip_count)
                                      : 0;
            std::vector<pppp::shared::StrainPeak>::iterator middle = strains.begin() + prefix;
            std::stable_sort(middle, strains.end(), strain_peak_greater);
            if (middle != strains.begin() && middle != strains.end())
                std::inplace_merge(strains.begin(), middle, strains.end(), strain_peak_greater);
            return strains;
        }

        static bool strain_peak_greater(const pppp::shared::StrainPeak& a,
                                        const pppp::shared::StrainPeak& b) {
            return a.compare_to(b) < 0;
        }

        // A function that turns the ratio of snap : flow into the probability of snapping/flowing
        // It has the constraints:
        // P(snap) + P(flow) = 1 (the object is always either snapped or flowed)
        // P(snap) = f(snap/flow), P(flow) = f(flow/snap) (ie snap and flow are symmetric and reversible)
        // Therefore: f(x) + f(1/x) = 1
        // 0 <= f(x) <= 1 (cannot have negative or greater than 100% probability of snapping or flowing)
        // This logistic function is a solution, which fits nicely with the general idea of interpolation and
        // provides a tuneable constant
        static double calculate_snap_flow_probability(double ratio) {
            const double k = 7.27;

            if (ratio == 0) return 0;

            if (ratio != ratio) return 1;

            return utils::logistic(-k * std::log(ratio));
        }
    };
}}} // namespace pppp::osu::internal
