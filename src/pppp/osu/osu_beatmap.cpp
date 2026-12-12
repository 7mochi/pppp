// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/osu/osu_beatmap.h"
#include "pppp/beatmaps/slider_path.h"
#include "pppp/mods/mod.h"
#include "pppp/osu/object/osu_hit_object.h"
#include "pppp/osu/osu_beatmap_converter.h"
#include "pppp/osu/osu_beatmap_processor.h"
#include "pppp/utils/linq/csharp.h"

namespace pppp { namespace osu {
    namespace control_points = ::pppp::beatmaps::control_points;
    namespace linq = ::pppp::utils::linq;

    OsuBeatmap::OsuBeatmap()
        : source(0),
          format_version(14),
          stack_leniency(0.7),
          circle_size(5.0),
          approach_rate(5.0),
          overall_difficulty(5.0),
          drain_rate(5.0),
          clock_rate(1.0) {}

    const control_points::TimingControlPoint* timing_point_at(const OsuBeatmap& pb, double time) {
        return pb.info.timing_point_at(time);
    }

    bool kiai_at(const OsuBeatmap& pb, double time) {
        const control_points::EffectControlPoint* ep = pb.info.effect_point_at(time);
        return ep ? ep->kiai_mode : false;
    }

    void set_control_point(utils::Vector2& current, utils::Vector2 value) {
        if (value.x == current.x && value.y == current.y) {
            return;
        }
        current = value;
    }

    utils::Vector2 slider_position_at(const object::PlayableSlider& slider, double progress) {
        return beatmaps::slider_position_at(slider.path_vertices(), slider.path_lengths(), progress);
    }

    utils::Vector2 object_end_position(const OsuBeatmap& pb, size_t object_index) {
        const object::OsuHitObject& ho = pb.objects[object_index];
        if (ho.slider < 0) {
            return ho.position;
        }

        const object::PlayableSlider& sl = pb.sliders[ho.slider];
        for (size_t e = 0; e < sl.slider_events().size(); e++) {
            if (sl.slider_events()[e].type == beatmaps::SLIDER_EVENT_TAIL) {
                return ho.position + sl.slider_events()[e].position;
            }
        }
        return ho.position + slider_position_at(sl, sl.slides % 2);
    }

    double object_radius(const OsuBeatmap& pb) {
        return object::OsuHitObject::calculate_radius(pb.circle_size);
    }

    double last_object_time(const OsuBeatmap& pb) {
        if (pb.objects.empty()) {
            return 0.0;
        }

        return linq::from(pb.objects).max(linq::bind(&object::OsuHitObject::end_time, linq::_1));
    }

    int max_combo(const OsuBeatmap& pb) {
        int combo = 0;
        for (size_t i = 0; i < pb.objects.size(); i++) {
            const object::OsuHitObject& ho = pb.objects[i];
            if (ho.slider >= 0) {
                const std::vector<beatmaps::SliderEventDescriptor>& events =
                    pb.sliders[ho.slider].slider_events();
                for (size_t j = 0; j < events.size(); j++) {
                    if (events[j].type != beatmaps::SLIDER_EVENT_LEGACY_LAST_TICK) {
                        combo++;
                    }
                }
            } else {
                combo++;
            }
        }
        return combo;
    }

    static Status build_internal(OsuBeatmap& pb, const beatmaps::Beatmap& beatmap,
                                 const pppp::mods::Mod* mods, size_t mod_count,
                                 const beatmaps::ObjectConverted<object::OsuHitObject>& object_converted,
                                 bool borrow_slider_geometry) {
        Status rc = convert(pb, beatmap, object_converted, borrow_slider_geometry);
        if (!rc.ok()) {
            return rc;
        }

        pppp::mods::DifficultySettings ds;
        ds.drain_rate = pb.drain_rate;
        ds.circle_size = pb.circle_size;
        ds.overall_difficulty = pb.overall_difficulty;
        ds.approach_rate = pb.approach_rate;
        ds.slider_multiplier = beatmap.difficulty.slider_multiplier;
        ds.slider_tick_rate = beatmap.difficulty.slider_tick_rate;
        pppp::mods::mod_apply_to_difficulty(mods, mod_count, &ds);
        pb.circle_size = static_cast<float>(ds.circle_size);
        pb.approach_rate = static_cast<float>(ds.approach_rate);
        pb.overall_difficulty = static_cast<float>(ds.overall_difficulty);
        pb.drain_rate = static_cast<float>(ds.drain_rate);

        update_combo_information(pb);
        apply_defaults(pb);
        rc = reflect(pb, pppp::mods::mod_reflection(mods, mod_count));
        if (!rc.ok()) {
            return rc;
        }
        apply_stacking(pb);

        std::vector<pppp::mods::Mod> playable_mods(mods, mods + mod_count);
        rc = apply_beatmap_mods(pb, playable_mods.empty() ? 0 : &playable_mods[0], playable_mods.size());
        if (!rc.ok()) {
            return rc;
        }

        pb.clock_rate = pppp::mods::mod_calculate_rate(playable_mods.empty() ? 0 : &playable_mods[0],
                                                       playable_mods.size());
        return StatusCode::OK;
    }
    Status build(OsuBeatmap& pb, const beatmaps::Beatmap& beatmap, const pppp::mods::Mod* mods,
                 size_t mod_count, const beatmaps::ObjectConverted<object::OsuHitObject>& object_converted) {
        return build_internal(pb, beatmap, mods, mod_count, object_converted, false);
    }

    Status build_for_difficulty(OsuBeatmap& pb, const beatmaps::Beatmap& beatmap, const pppp::mods::Mod* mods,
                                size_t mod_count) {
        bool borrow_slider_geometry = true;
        // Keep the original owned geometry path for all mods which may transform sliders.
        for (size_t i = 0; i < mod_count; i++) {
            switch (mods[i].id) {
            case pppp::mods::MOD_HR:
            case pppp::mods::MOD_MR:
            case pppp::mods::MOD_RD:
            case pppp::mods::MOD_TP: borrow_slider_geometry = false; break;
            default: break;
            }
            if (!borrow_slider_geometry) {
                break;
            }
        }
        return build_internal(pb, beatmap, mods, mod_count, beatmaps::ObjectConverted<object::OsuHitObject>(),
                              borrow_slider_geometry);
    }
}} // namespace pppp::osu
