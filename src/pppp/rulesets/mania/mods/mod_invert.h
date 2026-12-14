// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap/control_points/control_point_info.h"
#include "pppp/rulesets/mania/beatmap.h"
#include "pppp/utils/csharp/linq.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace pppp { namespace mania { namespace internal {
    namespace control_points = ::pppp::control_points;

    inline void apply_invert(ManiaBeatmap& pb, const control_points::ControlPointInfo& info) {
        std::vector<ManiaHitObject> new_objects;

        const std::vector<utils::Grouping<int, ManiaHitObject> > columns =
            utils::from(pb.objects).group_by(utils::bind(&ManiaHitObject::column, utils::_1)).to_list();
        for (size_t c = 0; c < columns.size(); c++) {
            const utils::Grouping<int, ManiaHitObject>& column = columns[c];
            std::vector<ManiaHitObject> new_column_objects;

            const std::vector<double> locations =
                utils::from(column.elements)
                    .where(!utils::bind(&ManiaHitObject::hold, utils::_1))
                    .select(utils::bind(&ManiaHitObject::start_time, utils::_1))
                    .concat(utils::from(column.elements)
                                .where(utils::bind(&ManiaHitObject::hold, utils::_1))
                                .select(utils::bind(&ManiaHitObject::start_time, utils::_1))
                                .to_list())
                    .order_by(utils::_1)
                    .to_list();

            for (int i = 0; i < static_cast<int>(locations.size()) - 1; i++) {
                // Full duration of the hold note.
                double duration = locations[i + 1] - locations[i];

                // Beat length at the end of the hold note.
                const double beat_length = (info.timing_point_at(locations[i + 1]) != 0
                                                ? info.timing_point_at(locations[i + 1])->beat_length()
                                                : control_points::DEFAULT_BEAT_LENGTH);

                // Decrease the duration by at most a 1/4 beat to ensure there's no instantaneous notes.
                duration = std::max(duration / 2, duration - beat_length / 4);

                ManiaHitObject hold;
                hold.column = column.key;
                hold.start_time = locations[i];
                hold.duration = duration;
                hold.hold = true;
                new_column_objects.push_back(hold);
            }

            new_objects.insert(new_objects.end(), new_column_objects.begin(), new_column_objects.end());
        }

        std::vector<ManiaHitObject> objects =
            utils::from(new_objects).order_by(utils::bind(&ManiaHitObject::start_time, utils::_1)).to_list();
        pb.objects.swap(objects);
    }
}}} // namespace pppp::mania::internal
