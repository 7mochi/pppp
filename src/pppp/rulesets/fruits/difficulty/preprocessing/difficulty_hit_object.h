// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/beatmap.h"
#include "pppp/rulesets/shared/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/csharp/math.h"

#include <algorithm>
#include <vector>

namespace pppp { namespace fruits { namespace internal {

    const float ABSOLUTE_PLAYER_POSITIONING_ERROR = 16.0f;
    const float NORMALIZED_HALF_CATCHER_WIDTH = 41.0f;

    struct CatchDifficultyHitObject : pppp::shared::DifficultyHitObject {
        /// Normalized position of the base object.
        float normalized_position;

        /// Normalized position of LastObject.
        float last_normalized_position;

        /// Normalized position of the player required to catch the base object, assuming the player
        /// moves as little as possible.
        float player_position;

        /// Normalized position of the player after catching the last object.
        float last_player_position;

        /// Normalized distance between the last player position and the current player position.
        /// The sign of the value indicates the direction of the movement: negative is left and
        /// positive is right.
        float distance_moved;

        /// Normalized distance the player has to move from the last player position in order to catch
        /// the base object at its normalized position.
        /// The sign of the value indicates the direction of the movement: negative is left and
        /// positive is right.
        float exact_distance_moved;

        /// Milliseconds elapsed since the start time of the previous difficulty hit object, with a
        /// minimum of 40ms.
        double strain_time;

        float last_distance_to_hyper_dash;
        bool last_hyper_dash;

        CatchDifficultyHitObject(const CatchHitObject& object, const CatchHitObject& last, double rate,
                                 float half_catcher_width,
                                 const std::vector<pppp::shared::DifficultyHitObject*>& objects,
                                 int object_index)
            : pppp::shared::DifficultyHitObject(object.time, object.time, last.time, rate, 0, objects,
                                                object_index),
              normalized_position(0.0),
              last_normalized_position(0.0),
              player_position(0.0),
              last_player_position(0.0),
              distance_moved(0.0),
              exact_distance_moved(0.0),
              strain_time(0.0),
              last_distance_to_hyper_dash(0.0f),
              last_hyper_dash(false) {
            // We will scale everything by this factor, so we can assume a uniform CircleSize among beatmaps.
            float scaling_factor = NORMALIZED_HALF_CATCHER_WIDTH / half_catcher_width;

            normalized_position = static_cast<float>(object.effective_x()) * scaling_factor;
            last_normalized_position = static_cast<float>(last.effective_x()) * scaling_factor;

            // Every strain interval is hard capped at the equivalent of 375 BPM streaming speed as a safety
            // measure
            strain_time = std::max(40.0, delta_time);

            last_distance_to_hyper_dash = static_cast<float>(last.distance_to_hyper_dash);
            last_hyper_dash = last.hyper_dash;

            set_movement_state();
        }

        void set_movement_state() {
            last_player_position =
                index == 0 ? last_normalized_position
                           : static_cast<const CatchDifficultyHitObject*>(previous(0))->player_position;

            player_position = static_cast<float>(utils::clamp(
                last_player_position,
                normalized_position - (NORMALIZED_HALF_CATCHER_WIDTH - ABSOLUTE_PLAYER_POSITIONING_ERROR),
                normalized_position + (NORMALIZED_HALF_CATCHER_WIDTH - ABSOLUTE_PLAYER_POSITIONING_ERROR)));

            distance_moved = player_position - last_player_position;

            // For the exact position we consider that the catcher is in the correct position for both objects
            exact_distance_moved = normalized_position - last_player_position;

            // After a hyperdash we ARE in the correct position. Always!
            if (last_hyper_dash) player_position = normalized_position;
        }
    };

    inline void create_hit_objects_from_palpable(std::vector<CatchDifficultyHitObject>& out,
                                                 std::vector<pppp::shared::DifficultyHitObject*>& object_ptrs,
                                                 const std::vector<CatchHitObject*>& palpable,
                                                 double clock_rate, float circle_size) {
        out.clear();
        object_ptrs.clear();

        float half_catcher_width =
            static_cast<float>(CatchHitObject::calculate_catch_width(circle_size)) * 0.5f;

        // For circle sizes above 5.5, reduce the catcher width further to simulate imperfect gameplay.
        half_catcher_width *= 1 - (std::max(0.0f, static_cast<float>(circle_size) - 5.5f) * 0.0625f);

        out.reserve(palpable.size());
        object_ptrs.reserve(palpable.size());

        const CatchHitObject* last_object = 0;
        for (size_t i = 0; i < palpable.size(); i++) {
            const CatchHitObject& hit_object = *palpable[i];

            // We want to only consider fruits that contribute to the combo.
            if (hit_object.kind == OBJECT_BANANA || hit_object.kind == OBJECT_TINY_DROPLET) continue;

            if (last_object != 0) {
                out.push_back(CatchDifficultyHitObject(hit_object, *last_object, clock_rate,
                                                       half_catcher_width, object_ptrs,
                                                       static_cast<int>(out.size())));
                object_ptrs.push_back(&out.back());
            }

            last_object = &hit_object;
        }
    }

    inline void create_hit_objects(std::vector<CatchDifficultyHitObject>& out,
                                   std::vector<pppp::shared::DifficultyHitObject*>& object_ptrs,
                                   CatchBeatmap& pb) {
        std::vector<CatchHitObject*> palpable;

        // In 2B beatmaps, it is possible that a normal Fruit is placed in the middle of a JuiceStream.
        palpable_objects(palpable, pb);

        create_hit_objects_from_palpable(out, object_ptrs, palpable, pb.clock_rate, pb.circle_size);
    }
}}} // namespace pppp::fruits::internal
