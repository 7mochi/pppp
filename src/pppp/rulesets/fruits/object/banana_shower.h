// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/object/hit_object.h"

namespace pppp { namespace fruits { namespace internal {
    inline int create_bananas(CatchHitObject* shower, double start_time, double end_time) {
        // Int truncation added to match osu!stable.
        int start = static_cast<int>(start_time);
        int end = static_cast<int>(end_time);
        float spacing = static_cast<float>(end_time - start_time);
        while (spacing > 100) spacing /= 2;

        if (spacing <= 0) return 0;

        int count = 0;
        // NOLINTNEXTLINE(cert-flp30-c)
        for (float time = static_cast<float>(start); time <= static_cast<float>(end); time += spacing) {
            if (shower) {
                CatchHitObject banana;
                banana.kind = OBJECT_BANANA;
                banana.time = time;
                banana.end_time = banana.time;
                banana.original_x = 0.0;
                banana.x_offset = 0.0;
                banana.distance_to_hyper_dash = 0.0;
                banana.hyper_dash = false;
                banana.slider_index = -1;
                shower->nested.push_back(banana);
            }

            count++;
        }

        return count;
    }

    inline int banana_shower_count(double start_time, double end_time) {
        return create_bananas(0, start_time, end_time);
    }

    inline void create_banana_shower(CatchHitObject& shower, double start_time, double end_time) {
        shower.kind = OBJECT_BANANA_SHOWER;
        shower.time = start_time;
        shower.end_time = end_time;
        shower.original_x = 0.0;
        shower.x_offset = 0.0;
        shower.distance_to_hyper_dash = 0.0;
        shower.hyper_dash = false;
        shower.slider_index = -1;

        create_bananas(&shower, start_time, end_time);
    }
}}} // namespace pppp::fruits::internal
