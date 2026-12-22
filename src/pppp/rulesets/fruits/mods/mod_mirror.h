// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/beatmap.h"

namespace pppp { namespace fruits { namespace internal {
    /// Mirrors the effective X position of an object and its nested hit objects.
    inline void mirror_effective_x(CatchHitObject& object) {
        object.original_x = PLAYFIELD_WIDTH - object.original_x;
        object.x_offset = -object.x_offset;

        for (size_t i = 0; i < object.nested.size(); i++) {
            object.nested[i].original_x = PLAYFIELD_WIDTH - object.nested[i].original_x;
            object.nested[i].x_offset = -object.nested[i].x_offset;
        }
    }

    /// Mirrors X positions of all bananas in a banana shower.
    inline void mirror_banana_shower(CatchHitObject& object) {
        for (size_t i = 0; i < object.nested.size(); i++)
            object.nested[i].x_offset = PLAYFIELD_WIDTH - object.nested[i].x_offset;
    }

    inline void apply_to_hit_object(CatchHitObject& object) {
        switch (object.kind) {
            case OBJECT_FRUIT:
            case OBJECT_DROPLET:
            case OBJECT_JUICE_STREAM: mirror_effective_x(object); break;

            case OBJECT_BANANA_SHOWER: mirror_banana_shower(object); break;

            default: break;
        }
    }

    inline void apply_mirror(CatchBeatmap& pb) {
        for (size_t i = 0; i < pb.objects.size(); i++) apply_to_hit_object(pb.objects[i]);
    }
}}} // namespace pppp::fruits::internal
