// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/taiko/beatmap.h"
#include "pppp/utils/csharp/random.h"

#include <cstddef>

namespace pppp { namespace taiko { namespace internal {
    inline void apply_random(TaikoBeatmap& pb, int seed) {
        utils::DotNetRandom rng(seed);

        for (size_t i = 0; i < pb.objects.size(); i++)
            if (pb.objects[i].kind == OBJECT_HIT)
                pb.objects[i].type = rng.next(2) == 0 ? HIT_TYPE_CENTRE : HIT_TYPE_RIM;
    }
}}} // namespace pppp::taiko::internal
