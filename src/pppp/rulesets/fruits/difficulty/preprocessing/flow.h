// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/beatmap.h"
#include "pppp/rulesets/fruits/difficulty/preprocessing/difficulty_hit_object.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace pppp { namespace fruits { namespace internal {
    /// A subsequence of consecutive objects facing the same movement direction.
    struct Flow {
        /// The list of all flows in the map.
        const std::vector<Flow>* flows;

        /// The hit objects belonging to this flow.
        std::vector<CatchDifficultyHitObject*> hit_objects;

        int index;
        Direction movement_direction;

        float distance_moved;
        double strain_time;

        Flow(CatchDifficultyHitObject* hit_object, const std::vector<Flow>* flows_in, int index_in)
            : flows(flows_in),
              hit_objects(),
              index(index_in),
              movement_direction(hit_object->movement_direction),
              distance_moved(0.0f),
              strain_time(0.0) {
            hit_objects.push_back(hit_object);
            update_properties();
        }

        void add(CatchDifficultyHitObject* hit_object) {
            hit_objects.push_back(hit_object);
            update_properties();
        }

        void update_properties() {
            float moved = 0.0f;
            double delta = 0.0;
            for (size_t i = 0; i < hit_objects.size(); i++) {
                moved += hit_objects[i]->distance_moved;
                delta += hit_objects[i]->delta_time;
            }

            distance_moved = moved;
            // Every strain interval is hard capped at the equivalent of 375 BPM streaming speed as a safety
            // measure.
            strain_time = std::max(delta, 40.0);
        }

        /// Returns whether a CatchDifficultyHitObject is the first hit object of the flow.
        /// Effectively represents whether the previous object is a direction change.
        bool is_first(const CatchDifficultyHitObject& hit_object) const {
            return hit_object.index == hit_objects[0]->index;
        }

        const Flow* previous(int backwards_index) const {
            int target = index - (backwards_index + 1);
            return target >= 0 && target < static_cast<int>(flows->size())
                       ? &(*flows)[static_cast<size_t>(target)]
                       : 0;
        }

        const Flow* next(int forwards_index) const {
            int target = index + (forwards_index + 1);
            return target >= 0 && target < static_cast<int>(flows->size())
                       ? &(*flows)[static_cast<size_t>(target)]
                       : 0;
        }
    };

    /// Assigns a CatchDifficultyHitObject to the current or a new flow on direction change.
    inline void initialize_flow(CatchDifficultyHitObject& current, std::vector<Flow>& flows) {
        const CatchDifficultyHitObject* prev =
            static_cast<const CatchDifficultyHitObject*>(current.previous(0));

        if (prev != 0 && prev->flow != 0 &&
            (prev->flow->movement_direction == current.movement_direction ||
             current.movement_direction == DIRECTION_NONE)) {
            prev->flow->add(&current);
            current.flow = prev->flow;
        } else {
            // Create a new flow on direction change (or the first object of the map).
            Flow flow(&current, &flows, static_cast<int>(flows.size()));
            flows.push_back(flow);
            current.flow = &flows.back();
        }
    }

    inline void create_hit_objects(std::vector<CatchDifficultyHitObject>& out,
                                   std::vector<pppp::shared::DifficultyHitObject*>& object_ptrs,
                                   CatchBeatmap& pb, std::vector<Flow>& flows) {
        out.clear();
        object_ptrs.clear();
        flows.clear();

        float half_catcher_width =
            static_cast<float>(CatchHitObject::calculate_catch_width(pb.circle_size)) * 0.5f;

        // For circle sizes above 6, reduce the catcher width further to simulate imperfect gameplay.
        half_catcher_width *= 1 - (std::max(0.0f, static_cast<float>(pb.circle_size) - 6.0f) * 0.0625f);

        std::vector<CatchHitObject*> palpable;

        // In 2B beatmaps, it is possible that a normal Fruit is placed in the middle of a JuiceStream.
        palpable_objects(palpable, pb);

        out.reserve(palpable.size());
        object_ptrs.reserve(palpable.size());
        flows.reserve(palpable.size());

        const CatchHitObject* last_object = 0;
        for (size_t i = 0; i < palpable.size(); i++) {
            const CatchHitObject& hit_object = *palpable[i];

            // We want to only consider fruits that contribute to the combo.
            if (hit_object.kind == OBJECT_BANANA || hit_object.kind == OBJECT_TINY_DROPLET) continue;

            if (last_object != 0) {
                out.push_back(CatchDifficultyHitObject(hit_object, *last_object, pb.clock_rate,
                                                       half_catcher_width, object_ptrs,
                                                       static_cast<int>(out.size())));
                object_ptrs.push_back(&out.back());
                initialize_flow(out.back(), flows);
            }

            last_object = &hit_object;
        }
    }
}}} // namespace pppp::fruits::internal
