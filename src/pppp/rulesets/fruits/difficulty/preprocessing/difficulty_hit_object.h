// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/difficulty/preprocessing/direction.h"
#include "pppp/rulesets/fruits/object/hit_object.h"
#include "pppp/rulesets/shared/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/utils/csharp/math.h"

#include <algorithm>
#include <vector>

namespace pppp { namespace fruits { namespace internal {
    const float ABSOLUTE_PLAYER_POSITIONING_ERROR = 16.0f;
    const float NORMALIZED_HALF_CATCHER_WIDTH = 41.0f;

    struct Flow;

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

        /// Normalized distance between the last normalized position and the current normalized
        /// position.
        float distance;

        /// Milliseconds elapsed since the start time of the previous difficulty hit object, with a
        /// minimum of 40ms.
        double strain_time;

        /// The direction of player movement between previous and current difficulty hit object.
        Direction movement_direction;

        /// Subsequence of consecutive objects facing the same movement direction that the current
        /// difficulty hit object is part of. If movement_direction is DIRECTION_NONE, it is added
        /// to the previous flow instead of making a new flow. The last difficulty hit object of
        /// each flow is a direction change.
        Flow* flow;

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
              distance(0.0),
              strain_time(0.0),
              movement_direction(DIRECTION_NONE),
              flow(0),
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
            const CatchDifficultyHitObject* previous_obj =
                static_cast<const CatchDifficultyHitObject*>(previous(0));

            last_player_position =
                previous_obj != 0 ? previous_obj->player_position : last_normalized_position;

            player_position = utils::clamp(
                last_player_position,
                normalized_position - (NORMALIZED_HALF_CATCHER_WIDTH - ABSOLUTE_PLAYER_POSITIONING_ERROR),
                normalized_position + (NORMALIZED_HALF_CATCHER_WIDTH - ABSOLUTE_PLAYER_POSITIONING_ERROR));

            distance_moved = player_position - last_player_position;
            distance = normalized_position - last_normalized_position;

            // After a hyperdash we ARE in the correct position. Always!
            if (last_hyper_dash) player_position = normalized_position;

            movement_direction = static_cast<Direction>(utils::sign(distance_moved));
        }
    };
}}} // namespace pppp::fruits::internal
