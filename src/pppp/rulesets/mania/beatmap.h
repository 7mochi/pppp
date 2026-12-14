// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/mods.h"
#include "pppp/rulesets/mania/object/hit_object.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/linq.h"

#include <cstddef>
#include <vector>

namespace pppp { namespace mania { namespace internal {
    /// The maximum number of supported keys in a single stage.
    const int MAX_STAGE_KEYS = 10;

    struct ManiaBeatmap {
        std::vector<ManiaHitObject> objects;
        int target_columns;
        bool dual;
        double clock_rate;
        bool is_for_current_ruleset;

        /// Total number of columns represented by all stages in this beatmap.
        int total_columns() const { return target_columns * (dual ? 2 : 1); }

        ManiaBeatmap()
            : target_columns(4),
              dual(false),
              clock_rate(1.0),
              is_for_current_ruleset(false) {}
    };

    Status build(ManiaBeatmap& pb, const pppp::Beatmap& beatmap, const pppp::Mod* mods, size_t mod_count);

    inline int max_combo_for_object(const ManiaHitObject& hit_object) {
        if (hit_object.hold)
            return 1 + static_cast<int>((hit_object.end_time() - hit_object.start_time) / 100);

        return 1;
    }

    inline int max_combo(const ManiaBeatmap& pb) {
        return utils::from(pb.objects).sum(utils::bind(&max_combo_for_object, utils::_1));
    }
}}} // namespace pppp::mania::internal
