// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/config.h" // IWYU pragma: export
#include "pppp/rulesets/shared/difficulty/preprocessing/difficulty_hit_object.h"
#include "pppp/rulesets/taiko/beatmap.h"
#include "pppp/rulesets/taiko/difficulty/preprocessing/colour/colour_data.h"
#include "pppp/rulesets/taiko/difficulty/preprocessing/rhythm/rhythm_data.h"
#include "pppp/rulesets/taiko/hit_windows.h"
#include "pppp/rulesets/taiko/object/hit_object.h"
#include "pppp/utils/csharp/linq.h"

#include <cmath>
#include <vector>

namespace pppp { namespace taiko { namespace internal {
    inline double raw_hit_window_great(const TaikoHitObject& object, const TaikoBeatmap& pb) {
        if (object.kind != OBJECT_HIT) return 0;
        TaikoHitWindows hit_windows;
        hit_windows.set_difficulty(pb.overall_difficulty);
        return hit_windows.great;
    }

    /// Represents a single hit object in taiko difficulty calculation.
    struct TaikoDifficultyHitObject : pppp::shared::DifficultyHitObject {
        ObjectKind kind;
        HitType type;

        /// The list of all TaikoDifficultyHitObjects of the same colour as this TaikoDifficultyHitObject
        /// in the beatmap.
        const std::vector<TaikoDifficultyHitObject*>* mono_objects;

        /// The list of all TaikoDifficultyHitObject that is either a regular note or finisher in the beatmap
        const std::vector<TaikoDifficultyHitObject*>* note_objects;

        /// The index of this TaikoDifficultyHitObject in mono_objects.
        int mono_index;

        /// The index of this TaikoDifficultyHitObject in note_objects.
        int note_index;

        /// Colour data used by ColourEvaluator and StaminaEvaluator.
        /// This is populated via TaikoColourDifficultyPreprocessor.
        TaikoColourData colour;

        /// Rhythm data used by RhythmEvaluator.
        /// This is populated via TaikoRhythmDifficultyPreprocessor.
        TaikoRhythmData rhythm;

        /// The adjusted BPM of this hit object, based on its slider velocity and scroll speed.
        double effective_bpm;

        /// Creates a new difficulty hit object.
        /// @param object The gameplay TaikoHitObject associated with this difficulty object.
        /// @param last The gameplay TaikoHitObject preceding object.
        /// @param rate The rate of the gameplay clock. Modified by speed-changing mods.
        /// @param objects The list of all DifficultyHitObjects in the current beatmap.
        /// @param centre_objects_in The list of centre (don) DifficultyHitObjects in the current beatmap.
        /// @param rim_objects_in The list of rim (kat) DifficultyHitObjects in the current beatmap.
        /// @param note_objects_in The list of DifficultyHitObjects that is a hit (i.e. not a drumroll or
        /// swell) in the current beatmap.
        /// @param object_index The position of this pppp::shared::DifficultyHitObject in the objects list.
        /// @param pb The control point info and the global slider velocity of the beatmap.
        TaikoDifficultyHitObject(const TaikoHitObject& object, const TaikoHitObject& last, double rate,
                                 const std::vector<pppp::shared::DifficultyHitObject*>& objects,
                                 std::vector<TaikoDifficultyHitObject*>& centre_objects_in,
                                 std::vector<TaikoDifficultyHitObject*>& rim_objects_in,
                                 std::vector<TaikoDifficultyHitObject*>& note_objects_in, int object_index,
                                 const TaikoBeatmap& pb)
            : pppp::shared::DifficultyHitObject(object.time, object.time + object.duration, last.time, rate,
                                                raw_hit_window_great(object, pb), objects, object_index),
              kind(OBJECT_HIT),
              type(HIT_TYPE_CENTRE),
              mono_objects(0),
              note_objects(&note_objects_in),
              mono_index(-1),
              note_index(0),
              effective_bpm(0.0) {
            kind = object.kind;
            type = object.type;

            if (object.kind == OBJECT_HIT) {
                std::vector<TaikoDifficultyHitObject*>& mono =
                    object.type == HIT_TYPE_CENTRE ? centre_objects_in : rim_objects_in;
                mono_objects = &mono;
                mono_index = static_cast<int>(mono.size());

                note_index = static_cast<int>(note_objects_in.size());
            }

            if (index >= 1) {
                const TaikoDifficultyHitObject* previous =
                    static_cast<const TaikoDifficultyHitObject*>(this->previous(0));
                double actual_ratio = delta_time / previous->delta_time;
                double closest_ratio = utils::from(COMMON_RATIOS)
                                           .min_by(utils::bind(static_cast<double (*)(double)>(&std::fabs),
                                                               utils::_1 - actual_ratio));

                rhythm.ratio = closest_ratio;
            }

            // Using `hitObject.StartTime` causes floating point error differences
            double normalised_start_time = start_time * rate;
            // Retrieve the timing point at the note's start time
            double beat_length = beat_length_at(pb, normalised_start_time);
            double scroll_speed = scroll_speed_at(pb, normalised_start_time);
            // Calculate the slider velocity at the note's start time.
            double slider_velocity = pb.slider_multiplier * scroll_speed * rate;
            effective_bpm = (60000.0 / beat_length) * slider_velocity;
        }

        bool is_hit() const { return kind == OBJECT_HIT; }

        TaikoDifficultyHitObject* previous_mono(int backwards) const {
            if (mono_objects == 0) return 0;
            return utils::from(*mono_objects).element_at_or_default(mono_index - (backwards + 1));
        }
        TaikoDifficultyHitObject* previous_note(int backwards) const {
            return utils::from(*note_objects).element_at_or_default(note_index - (backwards + 1));
        }
        TaikoDifficultyHitObject* next_note(int forwards) const {
            return utils::from(*note_objects).element_at_or_default(note_index + (forwards + 1));
        }
    };

    inline double SameRhythmHitObjectGrouping::start_time() const { return hit_objects[0]->start_time; }

    inline double SameRhythmHitObjectGrouping::duration() const {
        return hit_objects[hit_objects.size() - 1]->start_time - hit_objects[0]->start_time;
    }

    inline void create_hit_objects(std::vector<TaikoDifficultyHitObject>& out,
                                   std::vector<pppp::shared::DifficultyHitObject*>& object_ptrs,
                                   std::vector<TaikoDifficultyHitObject*>& centre_objects,
                                   std::vector<TaikoDifficultyHitObject*>& rim_objects,
                                   std::vector<TaikoDifficultyHitObject*>& note_objects,
                                   const TaikoBeatmap& pb) {
        out.clear();
        object_ptrs.clear();
        centre_objects.clear();
        rim_objects.clear();
        note_objects.clear();

        if (pb.objects.size() < 3) return;

        double clock_rate = pb.clock_rate;
        out.reserve(pb.objects.size() - 2);
        object_ptrs.reserve(pb.objects.size() - 2);

        // Generate TaikoDifficultyHitObjects from the beatmap's hit objects.
        for (size_t i = 2; i < pb.objects.size(); i++) {
            const TaikoHitObject& ho = pb.objects[i];
            const TaikoHitObject& last_ho = pb.objects[i - 1];

            out.push_back(TaikoDifficultyHitObject(ho, last_ho, clock_rate, object_ptrs, centre_objects,
                                                   rim_objects, note_objects, static_cast<int>(out.size()),
                                                   pb));
            TaikoDifficultyHitObject* object = &out.back();
            object_ptrs.push_back(object);

            if (ho.kind == OBJECT_HIT) {
                std::vector<TaikoDifficultyHitObject*>& mono =
                    ho.type == HIT_TYPE_CENTRE ? centre_objects : rim_objects;
                mono.push_back(object);
                note_objects.push_back(object);
            }
        }
    }
}}} // namespace pppp::taiko::internal
