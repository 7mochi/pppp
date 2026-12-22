// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/rulesets/fruits/beatmap.h"
#include "pppp/utils/csharp/linq.h"
#include "pppp/utils/csharp/math.h"
#include "pppp/utils/math/precision.h"
#include "pppp/utils/osu/random.h"

#include <algorithm>
#include <cmath>

namespace pppp { namespace fruits { namespace internal {
    const int RNG_SEED = 1337;

    /// Applies an offset to a position, ensuring that the final position remains within the boundary of the
    /// playfield.
    /// @param position The position which the offset should be applied to.
    /// @param amount The amount to offset by.
    inline void apply_offset(float& position, float amount) {
        if (amount > 0) {
            // Clamp to the right bound
            if (position + amount < PLAYFIELD_WIDTH) position += amount;
        } else {
            // Clamp to the left bound
            if (position + amount > 0) position += amount;
        }
    }

    /// Applies a random offset in a random direction to a position, ensuring that the final position remains
    /// within the boundary of the playfield.
    /// @param position The position which the offset should be applied to.
    /// @param max_offset The maximum offset, cannot exceed 20px.
    /// @param rng The random number generator.
    inline void apply_random_offset(float& position, double max_offset, utils::LegacyRandom& rng) {
        bool right = rng.next_bool();
        float rand =
            std::min(20.0f, static_cast<float>(utils::f32(rng.next(0.0, std::max(0.0, max_offset)))));

        if (right) {
            // Clamp to the right bound
            if (position + rand <= PLAYFIELD_WIDTH) position += rand;
            else position -= rand;
        } else {
            // Clamp to the left bound
            if (position - rand >= 0) position -= rand;
            else position += rand;
        }
    }

    inline void apply_hard_rock_offset(CatchHitObject& object, bool& has_last, float& last_position,
                                       double& last_start_time, utils::LegacyRandom& rng) {
        float offset_position = static_cast<float>(object.original_x);
        double start_time = object.time;

        // some objects can get assigned position zero, making stable incorrectly go inside this if branch on
        // the next object. to maintain behaviour and compatibility, do the same here. reference:
        // https://github.com/peppy/osu-stable-reference/blob/3ea48705eb67172c430371dcfc8a16a002ed0d3d/osu!/GameplayElements/HitObjects/Fruits/HitFactoryFruits.cs#L45-L50
        // todo: should be revisited and corrected later probably.
        if (!has_last || last_position == 0) {
            has_last = true;
            last_position = offset_position;
            last_start_time = start_time;
            return;
        }

        float position_diff = offset_position - last_position;

        // Todo: BUG!! Stable calculated time deltas as ints, which affects randomisation. This should be
        // changed to a double.
        int time_diff = static_cast<int>(start_time - last_start_time);

        if (time_diff > 1000) {
            last_position = offset_position;
            last_start_time = start_time;
            return;
        }

        if (position_diff == 0) {
            apply_random_offset(offset_position, time_diff / 4.0, rng);
            object.x_offset = offset_position - static_cast<float>(object.original_x);
            return;
        }

        // NOLINTNEXTLINE(bugprone-integer-division)
        if (std::fabs(position_diff) < static_cast<float>(time_diff / 3))
            apply_offset(offset_position, position_diff);

        object.x_offset = offset_position - static_cast<float>(object.original_x);

        last_position = offset_position;
        last_start_time = start_time;
    }

    inline void initialise_hyper_dash_objects(const std::vector<CatchHitObject*>& palpable,
                                              double circle_size) {
        double half_catcher_width = CatchHitObject::calculate_catch_width(circle_size) / 2;

        // Todo: This is wrong. osu!stable calculated hyperdashes using the full catcher size, excluding the
        // margins. This should theoretically cause impossible scenarios, but practically, likely due to the
        // size of the playfield, it doesn't seem possible. For now, to bring gameplay (and diffcalc!)
        // completely in-line with stable, this code also uses the full catcher size.
        half_catcher_width /= CATCHER_ALLOWED_CATCH_RANGE;

        int last_direction = 0;
        double last_excess = half_catcher_width;

        for (size_t i = 0; i + 1 < palpable.size(); i++) {
            CatchHitObject& current = *palpable[i];
            const CatchHitObject& next = *palpable[i + 1];

            // Reset variables in-case values have changed (e.g. after applying HR)
            current.hyper_dash = false;
            current.distance_to_hyper_dash = 0.0;

            int this_direction = next.effective_x() > current.effective_x() ? 1 : -1;

            // Int truncation added to match osu!stable.
            double time_to_next =
                static_cast<float>(static_cast<int>(next.time) - static_cast<int>(current.time)) -
                (1000.0f / 60.0f / 4); // 1/4th of a frame of grace time, taken from osu-stable
            float position_gap =
                static_cast<float>(next.effective_x()) - static_cast<float>(current.effective_x());
            double distance_to_next = (position_gap < 0 ? -position_gap : position_gap) -
                                      (last_direction == this_direction ? last_excess : half_catcher_width);
            double distance_to_hyper = utils::f32(time_to_next * CATCHER_BASE_DASH_SPEED - distance_to_next);

            if (distance_to_hyper < 0) {
                current.hyper_dash = true;
                last_excess = half_catcher_width;
            } else {
                current.distance_to_hyper_dash = distance_to_hyper;
                last_excess = utils::clamp(distance_to_hyper, 0.0, half_catcher_width);
            }

            last_direction = this_direction;
        }
    }

    inline void initialise_hyper_dash(CatchBeatmap& pb) {
        std::vector<CatchHitObject*> all_palpable_objects;
        palpable_objects(all_palpable_objects, pb);

        const std::vector<CatchHitObject*> palpable =
            utils::from(all_palpable_objects)
                .where(utils::bind(&CatchHitObject::kind, utils::_1) == OBJECT_FRUIT ||
                       utils::bind(&CatchHitObject::kind, utils::_1) == OBJECT_DROPLET)
                .to_list();

        initialise_hyper_dash_objects(palpable, pb.circle_size);
    }

    inline void apply_position_offsets(CatchBeatmap& pb, const pppp::Beatmap& beatmap,
                                       bool hard_rock_offsets) {
        utils::LegacyRandom rng(RNG_SEED);

        bool has_last = false;
        float last_position = 0.0f;
        double last_start_time = 0.0;

        for (size_t i = 0; i < pb.objects.size(); i++) {
            CatchHitObject& object = pb.objects[i];
            object.x_offset = 0.0;

            switch (object.kind) {
                case OBJECT_FRUIT:
                    if (hard_rock_offsets)
                        apply_hard_rock_offset(object, has_last, last_position, last_start_time, rng);
                    break;

                case OBJECT_BANANA_SHOWER:
                    for (size_t k = 0; k < object.nested.size(); k++) {
                        object.nested[k].x_offset = static_cast<float>(rng.next_double() * PLAYFIELD_WIDTH);
                        rng.next(); // osu!stable retrieved a random banana type
                        rng.next(); // osu!stable retrieved a random banana rotation
                        rng.next(); // osu!stable retrieved a random banana colour
                    }
                    break;

                case OBJECT_JUICE_STREAM: {
                    const pppp::Slider& slider = beatmap.sliders[object.slider_index];

                    if (!slider.control_points.empty()) {
                        has_last = true;
                        // Todo: BUG!! Stable used the last control point as the final position of the path, but
                        // it should use the computed path instead.
                        last_position =
                            static_cast<float>(slider.control_points[slider.control_points.size() - 1].x);
                    }
                    // Todo: BUG!! Stable attempted to use the end time of the stream, but referenced it too early
                    // in execution and used the start time instead.
                    last_start_time = object.time;

                    for (size_t k = 0; k < object.nested.size(); k++) {
                        CatchHitObject& nested = object.nested[k];
                        nested.x_offset = 0.0;

                        if (nested.kind == OBJECT_TINY_DROPLET) {
                            nested.x_offset =
                                utils::clamp(static_cast<double>(rng.next(-20, 20)), -nested.original_x,
                                             PLAYFIELD_WIDTH - nested.original_x);
                        } else if (nested.kind == OBJECT_DROPLET) {
                            rng.next(); // osu!stable retrieved a random droplet rotation
                        }
                    }
                    break;
                }

                default: break;
            }
        }

        initialise_hyper_dash(pb);
    }

    inline bool compare_catch_hit_object_time(const CatchHitObject* a, const CatchHitObject* b) {
        return utils::compare_to(a->time, b->time) < 0;
    }

    inline Status convert_palpable(CatchBeatmap& pb, const pppp::Beatmap& beatmap, bool hard_rock_offsets,
                                   bool& any_top_level, double& first_top_level_time,
                                   double& last_top_level_end_time) {
        const pppp::SliderCache* cache_ptr = 0;
        const Status cache_status = beatmap.ensure_slider_cache(cache_ptr);
        if (!cache_status.ok()) return cache_status;

        const pppp::SliderCache& cache = *cache_ptr;

        pb.objects.reserve(beatmap.hit_objects.size());

        utils::LegacyRandom rng(RNG_SEED);
        bool has_last = false;
        float last_position = 0.0f;
        double last_start_time = 0.0;
        bool have_top_level_end = false;
        CatchHitObject stream;

        for (size_t i = 0; i < beatmap.hit_objects.size(); i++) {
            const pppp::HitObject& ho = beatmap.hit_objects[i];
            double top_level_end_time = ho.start_time;

            if (ho.slider >= 0 && static_cast<size_t>(ho.slider) < beatmap.sliders.size()) {
                const pppp::Slider& slider = beatmap.sliders[ho.slider];
                const pppp::internal::CachedSlider& cached = cache.sliders[ho.slider];
                const std::vector<pppp::SliderEventDescriptor>& events =
                    cached.catch_events.empty() ? cached.events : cached.catch_events;

                const double head_x = utils::clamp(static_cast<double>(ho.position.x), 0.0, PLAYFIELD_WIDTH);

                create_juice_stream(stream, events, cached.path, cached.cumulative_lengths,
                                    cached.undecimated_path, cached.undecimated_cumulative_lengths, head_x,
                                    ho.start_time, cached.timing.end_time, static_cast<int>(ho.slider),
                                    &pb.objects, &rng);

                top_level_end_time = cached.timing.end_time;

                if (!slider.control_points.empty()) {
                    has_last = true;
                    last_position =
                        static_cast<float>(slider.control_points[slider.control_points.size() - 1].x);
                }
                last_start_time = ho.start_time;
            } else if ((ho.type & (pppp::SPINNER | pppp::HOLD)) != 0) {
                const int banana_count = banana_shower_count(ho.start_time, ho.end_time);
                for (int k = 0; k < banana_count; k++) {
                    (void)rng.next_double();
                    (void)rng.next();
                    (void)rng.next();
                    (void)rng.next();
                }

                top_level_end_time = ho.end_time;
            } else {
                CatchHitObject fruit;
                fruit.kind = OBJECT_FRUIT;
                fruit.time = ho.start_time;
                fruit.end_time = fruit.time;
                fruit.original_x = ho.position.x;
                fruit.x_offset = 0.0;
                fruit.distance_to_hyper_dash = 0.0;
                fruit.hyper_dash = false;
                fruit.slider_index = -1;

                if (hard_rock_offsets)
                    apply_hard_rock_offset(fruit, has_last, last_position, last_start_time, rng);

                pb.objects.push_back(fruit);
                top_level_end_time = fruit.end_time;
            }

            if (!any_top_level) {
                any_top_level = true;
                first_top_level_time = ho.start_time;
            }

            if (!have_top_level_end) {
                last_top_level_end_time = top_level_end_time;
                have_top_level_end = true;
            } else if (last_top_level_end_time != last_top_level_end_time) {
                if (top_level_end_time == top_level_end_time) last_top_level_end_time = top_level_end_time;
            } else if (top_level_end_time > last_top_level_end_time) {
                last_top_level_end_time = top_level_end_time;
            }
        }

        pb.all_objects.reserve(pb.objects.size());
        for (size_t i = 0; i < pb.objects.size(); i++) pb.all_objects.push_back(&pb.objects[i]);

        std::stable_sort(pb.all_objects.begin(), pb.all_objects.end(), compare_catch_hit_object_time);
        initialise_hyper_dash_objects(pb.all_objects, pb.circle_size);

        return StatusCode::OK;
    }
}}} // namespace pppp::fruits::internal
