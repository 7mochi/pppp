// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/mods.h"
#include "pppp/utils/csharp/linq.h"

#include <cstddef>

namespace pppp { namespace osu { namespace internal {
    const double FADE_IN_DURATION_MULTIPLIER = 0.4;
    const double FADE_OUT_DURATION_MULTIPLIER = 0.3;

    inline bool has_hidden_body_fade(const pppp::Mod* mods, size_t mod_count) {
        const pppp::HiddenSettings& (*hidden)(const pppp::Mod&) = &pppp::mod_hidden;

        return utils::from(mods, mod_count)
            .any(utils::bind(&pppp::Mod::id, utils::_1) == pppp::MOD_HD &&
                 !utils::bind(&pppp::HiddenSettings::only_fade_approach_circles,
                              utils::bind(hidden, utils::_1)));
    }
}}} // namespace pppp::osu::internal
