// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/shared/difficulty/skills/skill.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/csharp/search.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace pppp { namespace shared {
    /// Used to store the difficulty of a section of a map.
    struct StrainPeak {
        double value;
        double section_length;

        // Reverse sort, highest is first.
        int compare_to(const StrainPeak& other) const { return pppp::utils::compare_to(other.value, value); }
    };

    struct QueuedStrain {
        double strain_value;
        double start_time;
    };

    /// Similar to StrainSkill, but instead of strains having a fixed length, strains can be any length.
    /// A new StrainPeak is created for each DifficultyHitObject.
    /// @remarks This class intends to replace StrainSkill eventually as it fixes bugs with that
    /// implementation.
    /// Has not yet been applied globally as it changes resultant PP values in ways which may require
    /// discretion.
    class VariableLengthStrainSkill : public Skill {
    protected:
        /// The weight by which each strain value decays.
        const double decay_weight;

        /// The maximum length of each strain section.
        const int max_section_length;

    private:
        double current_section_peak; // We also keep track of the peak strain in the current section.
        double current_section_begin;
        double current_section_end;

        /// The number of `MaxSectionLength` sections calculated such that enough of the difficulty value is
        /// preserved.
        /// @remarks This variable operates under the assumption that final difficulty calculation uses a
        /// standard geometric sum,
        /// and that strain_peaks is not required for any other purpose
        const double max_stored_length;

        std::vector<StrainPeak> strain_peaks;
        double total_length;

        /// Stores previous strains so that, if a high difficulty hit object is followed by a lower
        /// difficulty hit object, the high difficulty hit object gets a full strain instead of being cut
        /// short.
        std::vector<QueuedStrain> queued_strains;
        StrainPeak* final_peak;

    public:
        /// Create a new VariableLengthStrainSkill.
        /// @param mods_in The mods.
        /// @param mod_count_in The number of mods.
        /// @param decay_weight_in The weight by which each strain value decays.
        /// @param max_section_length_in The maximum length of each strain section.
        VariableLengthStrainSkill(const pppp::Mod* mods_in, size_t mod_count_in, double decay_weight_in = 0.9,
                                  int max_section_length_in = 400)
            : Skill(mods_in, mod_count_in),
              decay_weight(decay_weight_in),
              max_section_length(max_section_length_in),
              current_section_peak(0.0),
              current_section_begin(0.0),
              current_section_end(0.0),
              max_stored_length(11 / (1 - decay_weight)),
              total_length(0.0),
              final_peak(0) {
            strain_peaks.reserve(256);
            queued_strains.reserve(256);
        }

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
            // If we're on the first object, set up the first section to end `MaxSectionLength` after it.
            if (current.index == 0) {
                current_section_begin = current.start_time;
                current_section_end = current_section_begin + max_section_length;

                // No work is required for first object after calculating difficulty
                current_section_peak = strain_value_at(current);
                return current_section_peak;
            }

            backfill_peaks(current);

            double current_strain = strain_value_at(current);

            // If the current strain is larger than the current peak, begin a new peak
            // Otherwise, add the current strain to the queue
            if (current_strain > current_section_peak) {
                // Clear the queue since none of the strains inside of it will be contributing to the
                // difficulty.
                queued_strains.clear();

                // End the current section with the new peak
                save_current_peak(current.start_time - current_section_begin);

                // Set up the new section to start at the current object with the current strain
                current_section_begin = current.start_time;
                current_section_end = current_section_begin + max_section_length;
                current_section_peak = current_strain;
            } else {
                // Empty the queue of smaller elements as they won't be relevant to difficulty
                while (!queued_strains.empty() && queued_strains.back().strain_value < current_strain)
                    queued_strains.pop_back();

                QueuedStrain qs;
                qs.strain_value = current_strain;
                qs.start_time = current.start_time;
                queued_strains.push_back(qs);
            }

            return current_strain;
        }

        /// Calculates the number of strains weighted against the top strain. The result is scaled by
        /// clock rate as it affects the total number of strains.
        virtual double count_top_weighted_strains(double difficulty_value) {
            if (object_difficulties.empty()) return 0.0;

            double consistent_top_strain =
                difficulty_value *
                (1.0 - decay_weight); // What would the top strain be if all strain values were identical

            if (consistent_top_strain == 0) return static_cast<double>(object_difficulties.size());

            // Use a weighted sum of all strains. Constants are arbitrary and give nice values
            return weighted_object_sum.calculate(object_difficulties, consistent_top_strain, 0.88, 10.0, 1.1);
        }

        /// Returns the peak strains for each MaxSectionLength section of the beatmap, including the
        /// peak of the current section.
        const std::vector<StrainPeak>& get_current_strain_peaks() {
            if (final_peak == 0) {
                StrainPeak fp;
                fp.value = current_section_peak;
                fp.section_length = utils::round_half_even(current_section_end - current_section_begin);
                size_t pos = add_in_place(fp);
                final_peak = &strain_peaks[pos];
            }

            return strain_peaks;
        }

    private:
        /// Fills the space between the end of the current section and the current object, if there is any.
        /// @param current The object who's `start_time` is backfilled to.
        void backfill_peaks(const DifficultyHitObject& current) {
            // If the current object starts after the current section ends
            // then we want to start a new section without any harsh drop-off.
            // If we have previous strains that influence the current difficulty we will prioritise those
            // first. Otherwise, start with the current object's initial strain.
            while (current.start_time > current_section_end) {
                // Save the current peak, marking the end of the section.
                save_current_peak(current_section_end - current_section_begin);
                current_section_begin = current_section_end;

                // If we have any strains queued, then we will use those until the object falls into the new
                // section.
                if (!queued_strains.empty()) {
                    QueuedStrain qs = queued_strains[0];
                    queued_strains.erase(queued_strains.begin());

                    // We want the section to end `MaxSectionLength` after the strain we're using as an
                    // influence. This effectively means the queued strain will exist in its own section if
                    // the gap between the queued strain and current object is large enough. This is required
                    // to make sure there's no harsh difficulty difference between 2 sections if there was a
                    // large gap.
                    current_section_end = qs.start_time + max_section_length;
                    start_new_section_from(current_section_begin, current);

                    // If the current object's peak was higher, we don't want to override it with a lower
                    // strain. Only use the queued strain if it contributes more difficulty.
                    current_section_peak = std::max(current_section_peak, qs.strain_value);
                }
                // If the queue is empty then we should start the section from the current object instead.
                // The queue can be empty if we're starting off of the back of a new peak, or if we drained
                // through all the queue and the current object is still later than the section end.
                else {
                    // We don't have any prior strains to take as a reference, so end the new section
                    // `MaxSectionLength` after it starts.
                    current_section_end = current_section_begin + max_section_length;
                    start_new_section_from(current_section_begin, current);
                }
            }
        }

        /// Saves the current peak strain level to the list of strain peaks, which will be used to
        /// calculate an overall difficulty.
        void save_current_peak(double section_length) {
            if (final_peak != 0) {
                for (size_t i = 0; i < strain_peaks.size(); i++) {
                    if (&strain_peaks[i] == final_peak) {
                        strain_peaks.erase(strain_peaks.begin() + static_cast<ptrdiff_t>(i));
                        break;
                    }
                }
                final_peak = 0;
            }

            StrainPeak peak;
            peak.value = current_section_peak;
            peak.section_length = utils::round_half_even(section_length);

            add_in_place(peak);
            total_length += section_length;

            // Remove from the back of our strain peaks if there's any which are too deep to contribute to
            // difficulty.
            // `maxStoredLength` dictates for us how many sections will preserve at least 99.999% of the
            // difficulty value.
            while (total_length > max_stored_length * max_section_length && !strain_peaks.empty()) {
                total_length -= strain_peaks.back().section_length;
                strain_peaks.pop_back();
            }
        }

        size_t add_in_place(const StrainPeak& peak) {
            int index = utils::binary_search(strain_peaks, peak);
            if (index < 0) index = ~index;
            strain_peaks.insert(strain_peaks.begin() + index, peak);
            return static_cast<size_t>(index);
        }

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
