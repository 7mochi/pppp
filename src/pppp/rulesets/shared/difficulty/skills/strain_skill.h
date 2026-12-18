// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/attributes.h"
#include "pppp/rulesets/shared/difficulty/incremental_logistic_sum.h"
#include "pppp/rulesets/shared/difficulty/skills/skill.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace pppp { namespace shared {
    /// Used to processes strain values of DifficultyHitObjects, keep track of strain levels caused by the
    /// processed objects and to calculate a final difficulty value representing the difficulty of hitting all
    /// the processed objects.
    class StrainSkill : public Skill {
    protected:
        /// The weight by which each strain value decays.
        virtual double decay_weight() const { return 0.9; }

        /// The length of each strain section.
        virtual int section_length() const { return 400; }

    private:
        double current_section_peak; // We also keep track of the peak strain level in the current section.
        double current_section_end;

        std::vector<double> strain_peaks;

    public:
        StrainSkill(const pppp::Mod* mods_in, size_t mod_count_in)
            : Skill(mods_in, mod_count_in),
              current_section_peak(0.0),
              current_section_end(0.0) {}

        /// Returns the strain value at DifficultyHitObject. This value is calculated with or without respect
        /// to previous objects.
        virtual double strain_value_at(const DifficultyHitObject& current) = 0;

        /// Retrieves the peak strain at a point in time.
        /// @param time The time to retrieve the peak strain at.
        /// @param current The current hit object.
        /// @returns The peak strain.
        virtual double calculate_initial_strain(double time, const DifficultyHitObject& current) = 0;

        /// Process a DifficultyHitObject and update current strain values accordingly.
        double process_internal(const DifficultyHitObject& current) {
            // The first object doesn't generate a strain, so we begin with an incremented section end
            if (current.index == 0)
                current_section_end = std::ceil(current.start_time / section_length()) * section_length();

            while (current.start_time > current_section_end) {
                save_current_peak();
                start_new_section_from(current_section_end, current);
                current_section_end += section_length();
            }

            double strain = strain_value_at(current);
            current_section_peak = std::max(strain, current_section_peak);

            return strain;
        }

        /// Returns the calculated difficulty value representing all DifficultyHitObjects that have been
        /// processed up to this point.
        double difficulty_value() {
            double difficulty = 0.0;
            double weight = 1.0;

            // Sections with 0 strain are excluded to avoid worst-case time complexity of the following
            // sort (e.g. /b/2351871). These sections will not contribute to the difficulty.
            std::vector<double> strains;
            strains.reserve(strain_peaks.size() + 1);
            for (size_t i = 0; i < strain_peaks.size(); i++)
                if (strain_peaks[i] > 0) strains.push_back(strain_peaks[i]);
            if (current_section_peak > 0) strains.push_back(current_section_peak);

            // Difficulty is the weighted sum of the highest strains from every section.
            // We're sorting from highest to lowest strain.
            std::sort(strains.begin(), strains.end(), std::greater<double>());
            for (size_t i = 0; i < strains.size(); i++) {
                difficulty += strains[i] * weight;
                weight *= decay_weight();
            }

            return difficulty;
        }

        /// Calculates the number of strains weighted against the top strain. The result is scaled by
        /// clock rate as it affects the total number of strains.
        double count_top_weighted_strains(double difficulty_value) {
            if (object_difficulties.empty()) return 0.0;

            double consistent_top_strain =
                difficulty_value *
                (1.0 - decay_weight()); // What would the top strain be if all strain values were identical

            if (consistent_top_strain == 0) return static_cast<double>(object_difficulties.size());

            // Use a weighted sum of all strains. Constants are arbitrary and give nice values
            return weighted_object_sum.calculate(object_difficulties, consistent_top_strain, 0.88, 10.0, 1.1);
        }

        /// Returns the peak strains for each `section_length` section of the beatmap, including the peak
        /// of the current section.
        void get_current_strain_peaks(std::vector<double>& out) const {
            out.reserve(strain_peaks.size() + 1);
            out.assign(strain_peaks.begin(), strain_peaks.end());
            out.push_back(current_section_peak);
        }

        /// Returns the peak strains for each `section_length` section of the beatmap, including the peak
        /// of the current section.
        void get_current_strain_peaks(std::vector<pppp::StrainPeak>& out) const {
            const double length = static_cast<double>(section_length());
            out.clear();
            out.reserve(strain_peaks.size() + 1);
            for (size_t i = 0; i < strain_peaks.size(); i++) {
                pppp::StrainPeak peak;
                peak.value = strain_peaks[i];
                peak.section_length = length;
                out.push_back(peak);
            }
            pppp::StrainPeak peak;
            peak.value = current_section_peak;
            peak.section_length = length;
            out.push_back(peak);
        }

    private:
        /// Saves the current peak strain level to the list of strain peaks, which will be used to
        /// calculate an overall difficulty.
        void save_current_peak() { strain_peaks.push_back(current_section_peak); }

        /// Sets the initial strain level for a new section.
        /// @param time The beginning of the new section in milliseconds.
        /// @param current The current hit object.
        void start_new_section_from(double time, const DifficultyHitObject& current) {
            // The maximum strain of the new section is not zero by default
            // This means we need to capture the strain level at the beginning of the new section, and use
            // that as the initial peak level.
            current_section_peak = calculate_initial_strain(time, current);
        }
    };
}} // namespace pppp::shared
