// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/taiko/beatmap.h"

#include <cstddef>

namespace pppp { namespace taiko { namespace internal {
    inline void apply_swap(TaikoBeatmap& pb) {
        for (size_t i = 0; i < pb.objects.size(); i++) {
            if (pb.objects[i].kind == OBJECT_HIT) {
                pb.objects[i].type = pb.objects[i].type == HIT_TYPE_CENTRE ? HIT_TYPE_RIM : HIT_TYPE_CENTRE;
            }
        }
    }
}}} // namespace pppp::taiko::internal
