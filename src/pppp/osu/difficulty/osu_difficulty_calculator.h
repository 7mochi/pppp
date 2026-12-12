// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#ifndef PPPP_OSU_DIFFICULTY_OSU_DIFFICULTY_CALCULATOR_H
#define PPPP_OSU_DIFFICULTY_OSU_DIFFICULTY_CALCULATOR_H

#include "pppp/beatmaps/beatmap.h"
#include "pppp/mods/mod.h"
#include "pppp/osu/difficulty/osu_difficulty_attributes.h"
#include "pppp/osu/difficulty/osu_strains.h"
#include "pppp/status.h"
#include <cstddef>
#include <vector>

namespace pppp { namespace osu { namespace difficulty {
    Status calculate_difficulty(OsuDifficultyAttributes& out, const pppp::beatmaps::Beatmap& beatmap,
                                const pppp::mods::Mod* mods, size_t mod_count);

    // Calculate only the star rating and maximum combo, without PP-specific attributes.
    Status calculate_stars(double& stars, int& max_combo, const pppp::beatmaps::Beatmap& beatmap,
                           const pppp::mods::Mod* mods, size_t mod_count);

    // Return base, HD, FL and HDFL stars for one legacy EZ/HR and DT/HT group.
    Status calculate_visibility_stars(double* stars, const beatmaps::Beatmap& beatmap, unsigned base_mods);

    // Return base, HD, FL and HDFL stars at NM, DT and HT rates for one legacy EZ/HR group.
    Status calculate_rate_visibility_stars(double* stars, const beatmaps::Beatmap& beatmap,
                                           unsigned difficulty_mod);

    Status calculate_timed_difficulty(std::vector<double>& times,
                                      std::vector<OsuDifficultyAttributes>& attributes,
                                      const pppp::beatmaps::Beatmap& beatmap, const pppp::mods::Mod* mods,
                                      size_t mod_count);

    double sum_cognition_difficulty(double reading, double flashlight);

    Status calculate_strains(OsuStrains& out, const pppp::beatmaps::Beatmap& beatmap,
                             const pppp::mods::Mod* mods, size_t mod_count);
}}} // namespace pppp::osu::difficulty

#endif
