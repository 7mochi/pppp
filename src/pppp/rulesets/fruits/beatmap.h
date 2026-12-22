// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#pragma once

#include "pppp/beatmap.h"
#include "pppp/mods.h"
#include "pppp/rulesets/fruits/object/hit_object.h"
#include "pppp/status.h"
#include "pppp/utils/csharp/linq.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace pppp { namespace fruits { namespace internal {
    struct CatchBeatmap {
        double clock_rate;
        float circle_size;
        float approach_rate;
        bool is_convert;

        std::vector<CatchHitObject> objects;
        std::vector<CatchHitObject*> all_objects;

        CatchBeatmap()
            : clock_rate(1.0),
              circle_size(5.0),
              approach_rate(5.0),
              is_convert(false) {}
    };

    struct ModdedDifficulty {
        float circle_size;
        float approach_rate;
        float overall_difficulty;
        float drain_rate;
    };

    inline int max_combo(const CatchBeatmap& pb) {
        int combo = 0;
        for (size_t i = 0; i < pb.all_objects.size(); i++)
            if (pb.all_objects[i]->kind == OBJECT_FRUIT || pb.all_objects[i]->kind == OBJECT_DROPLET) combo++;
        return combo;
    }

    /// Enumerate all palpable catch hit objects, sorted by their start times.
    /// If multiple objects have the same start time, the ordering is preserved (it is a stable
    /// sorting).
    inline void palpable_objects(std::vector<CatchHitObject*>& out, CatchBeatmap& pb) {
        std::vector<CatchHitObject*> objects =
            utils::from(pb.all_objects)
                .where(utils::bind(&CatchHitObject::kind, utils::_1) == OBJECT_FRUIT ||
                       utils::bind(&CatchHitObject::kind, utils::_1) == OBJECT_DROPLET ||
                       utils::bind(&CatchHitObject::kind, utils::_1) == OBJECT_TINY_DROPLET ||
                       utils::bind(&CatchHitObject::kind, utils::_1) == OBJECT_BANANA)
                .order_by(utils::bind(&CatchHitObject::time, utils::_1))
                .to_list();
        out.swap(objects);
    }

    inline ModdedDifficulty modded_difficulty(const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                              size_t mod_count) {
        ModdedDifficulty out;
        out.circle_size = beatmap.difficulty.circle_size;
        out.approach_rate = beatmap.difficulty.approach_rate;
        out.overall_difficulty = beatmap.difficulty.overall_difficulty;
        out.drain_rate = beatmap.difficulty.drain_rate;

        for (size_t i = 0; i < mod_count; i++) {
            switch (mods[i].id) {
                case pppp::MOD_EZ:
                    out.circle_size *= pppp::EASY_ADJUST_RATIO;
                    out.approach_rate *= pppp::EASY_ADJUST_RATIO;
                    out.drain_rate *= pppp::EASY_ADJUST_RATIO;

                    out.overall_difficulty *= pppp::EASY_ADJUST_RATIO;
                    break;
                case pppp::MOD_HR:
                    out.drain_rate = std::min(out.drain_rate * pppp::HARD_ROCK_ADJUST_RATIO, 10.0f);

                    out.overall_difficulty =
                        std::min(out.overall_difficulty * pppp::HARD_ROCK_ADJUST_RATIO, 10.0f);
                    out.circle_size = std::min(out.circle_size * 1.3f, 10.0f); // CS uses a custom 1.3 ratio.
                    out.approach_rate = std::min(out.approach_rate * pppp::HARD_ROCK_ADJUST_RATIO, 10.0f);
                    break;
                case pppp::MOD_DA: {
                    const pppp::DifficultyAdjustSettings& st = pppp::mod_difficulty_adjust(mods[i]);
                    if (st.drain_rate.has_value()) {
                        out.drain_rate = pppp::clamp_to_extended_limits(st.drain_rate.value(), 0, 10,
                                                                        nonstd::optional<float>(), 11.0f);
                    }
                    if (st.overall_difficulty.has_value()) {
                        out.overall_difficulty = pppp::clamp_to_extended_limits(
                            st.overall_difficulty.value(), 0, 10, nonstd::optional<float>(), 11.0f);
                    }
                    if (st.circle_size.has_value()) {
                        out.circle_size = pppp::clamp_to_extended_limits(st.circle_size.value(), 0, 10,
                                                                         nonstd::optional<float>(), 11.0f);
                    }
                    if (st.approach_rate.has_value()) {
                        out.approach_rate = pppp::clamp_to_extended_limits(st.approach_rate.value(), 0, 10,
                                                                           nonstd::optional<float>(), 11.0f);
                    }
                    break;
                }
                default: break;
            }
        }

        return out;
    }
}}} // namespace pppp::fruits::internal

#include "pppp/rulesets/fruits/beatmap_converter.h"
#include "pppp/rulesets/fruits/beatmap_processor.h"
#include "pppp/rulesets/fruits/mods/mod_mirror.h"

namespace pppp { namespace fruits { namespace internal {
    inline static Status build_internal(CatchBeatmap& pb, const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                        size_t mod_count,
                                        const pppp::ObjectConverted<CatchHitObject>& object_converted,
                                        bool palpable_only) {
        pb = CatchBeatmap();
        pb.is_convert = beatmap.mode == 0;

        ModdedDifficulty modded = modded_difficulty(beatmap, mods, mod_count);
        pb.circle_size = modded.circle_size;
        pb.approach_rate = modded.approach_rate;

        bool hard_rock_offsets = false;
        for (size_t i = 0; i < mod_count; i++) {
            if (mods[i].id == pppp::MOD_HR) hard_rock_offsets = true;
            if (mods[i].id == pppp::MOD_DA)
                hard_rock_offsets = pppp::mod_difficulty_adjust(mods[i]).hard_rock_offsets;
        }

        bool any_top_level = false;
        double first_top_level_time = 0.0;
        double last_top_level_end_time = 0.0;

        if (palpable_only) {
            const Status status = convert_palpable(pb, beatmap, hard_rock_offsets, any_top_level,
                                                   first_top_level_time, last_top_level_end_time);
            if (!status.ok()) return status;
        } else {
            convert(pb, beatmap, object_converted);
            apply_position_offsets(pb, beatmap, hard_rock_offsets);

            if (!pb.objects.empty()) {
                any_top_level = true;
                first_top_level_time = pb.objects[0].time;
                last_top_level_end_time =
                    utils::from(pb.objects).max(utils::bind(&CatchHitObject::end_time, utils::_1));
            }
        }

        std::vector<pppp::Mod> playable_mods(mods, mods + mod_count);
        for (size_t i = 0; i < playable_mods.size(); i++) {
            if (playable_mods[i].id == pppp::MOD_MR) apply_mirror(pb);
            if (playable_mods[i].id == pppp::MOD_WU || playable_mods[i].id == pppp::MOD_WD) {
                pppp::mod_time_ramp_apply_to_beatmap(&playable_mods[i], any_top_level,
                                                     any_top_level ? first_top_level_time : 0.0,
                                                     any_top_level ? last_top_level_end_time : 0.0);
            }
        }

        pb.clock_rate =
            pppp::mod_calculate_rate(playable_mods.empty() ? 0 : &playable_mods[0], playable_mods.size());

        return StatusCode::OK;
    }

    inline Status build(CatchBeatmap& pb, const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                        size_t mod_count,
                        const pppp::ObjectConverted<CatchHitObject>& object_converted =
                            pppp::ObjectConverted<CatchHitObject>()) {
        return build_internal(pb, beatmap, mods, mod_count, object_converted, false);
    }

    inline Status build_for_difficulty(CatchBeatmap& pb, const pppp::Beatmap& beatmap, const pppp::Mod* mods,
                                       size_t mod_count) {
        return build_internal(pb, beatmap, mods, mod_count, pppp::ObjectConverted<CatchHitObject>(), true);
    }
}}} // namespace pppp::fruits::internal
