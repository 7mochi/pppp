// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/utils/vector2.h"

namespace pppp { namespace osu { namespace internal {
    const float PLAYFIELD_WIDTH = 512.0f;
    const float PLAYFIELD_HEIGHT = 384.0f;

    pppp::utils::Vector2 playfield_centre();
    inline utils::Vector2 playfield_centre() {
        return utils::vec2(PLAYFIELD_WIDTH / 2, PLAYFIELD_HEIGHT / 2);
    }
}}} // namespace pppp::osu::internal
