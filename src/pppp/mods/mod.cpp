// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/mods.h"
#include "pppp/mods/generated_mods.h"
#include "pppp/utils/csharp/math.h"

#include <algorithm>
#include <cstring>

namespace pppp {
    const char* mod_acronym(ModId id) {
        return (id >= 0 && id < MOD_COUNT) ? generated::mod_def(id).acronym : 0;
    }

    unsigned mod_rulesets(ModId id) {
        return (id >= 0 && id < MOD_COUNT) ? generated::mod_def(id).rulesets : 0;
    }

    const char* mod_name(ModId id) { return (id >= 0 && id < MOD_COUNT) ? generated::mod_def(id).name : 0; }

    int mod_from_acronym(Mod* out, const char* acronym) {
        if (out == 0 || acronym == 0) return -1;

        for (int i = 0; i < MOD_COUNT; i++)
            if (std::strcmp(generated::mod_def(static_cast<ModId>(i)).acronym, acronym) == 0)
                return mod_make(out, static_cast<ModId>(i));

        return -1;
    }

    static double time_ramp_apply_to_rate(const Mod& mod, double time, double rate) {
        double amount = (time - mod.time_ramp.begin_ramp_time) /
                        std::max(1.0, mod.time_ramp.final_rate_time - mod.time_ramp.begin_ramp_time);
        double ramp = mod_variable_rate(mod).initial_rate +
                      (mod_variable_rate(mod).final_rate - mod_variable_rate(mod).initial_rate) *
                          utils::clamp(amount, 0.0, 1.0);

        // round the end result to match the SpeedChange precision, in case this is called
        // externally
        return rate * utils::round2_to_even(ramp);
    }

    double mod_calculate_rate(const Mod* mods, size_t mod_count) {
        double rate = 1.0;
        for (size_t i = 0; i < mod_count; i++) {
            switch (mods[i].id) {
                case MOD_DT:
                case MOD_NC:
                case MOD_HT:
                case MOD_DC: rate *= mod_rate(mods[i]).speed_change; break;
                case MOD_WU:
                case MOD_WD: rate = time_ramp_apply_to_rate(mods[i], 0, rate); break;
                case MOD_AS: rate *= mod_variable_rate(mods[i]).initial_rate; break;
                default: break;
            }
        }

        return rate;
    }

    void mod_time_ramp_apply_to_beatmap(Mod* mod, bool any_objects, double first_object_start,
                                        double last_object_end) {
        double first_object = any_objects ? first_object_start : 0;
        double last_object = any_objects ? last_object_end : 0;

        mod->time_ramp.begin_ramp_time = first_object;
        mod->time_ramp.final_rate_time = first_object + FINAL_RATE_PROGRESS * (last_object - first_object);
    }

    float clamp_to_extended_limits(float value, float min_value, float max_value,
                                   nonstd::optional<float> extended_min_value,
                                   nonstd::optional<float> extended_max_value) {
        // Ensure that in the case serialisation runs in the wrong order (and limit extensions aren't applied
        // yet) the deserialised value is still propagated.
        float current_min_value =
            utils::clamp(std::min(min_value, value), extended_min_value.value_or(min_value), min_value);
        float current_max_value =
            utils::clamp(std::max(max_value, value), max_value, extended_max_value.value_or(max_value));
        return utils::clamp(value, current_min_value, current_max_value);
    }

    void mod_apply_to_difficulty(const Mod* mods, size_t mod_count, DifficultySettings* settings) {
        if (settings == 0) return;

        for (size_t i = 0; i < mod_count; i++) {
            switch (mods[i].id) {
                case MOD_DA: {
                    const DifficultyAdjustSettings& st = mod_difficulty_adjust(mods[i]);
                    if (st.drain_rate.has_value()) {
                        settings->drain_rate = clamp_to_extended_limits(st.drain_rate.value(), 0, 10,
                                                                        nonstd::optional<float>(), 11.0f);
                    }
                    if (st.overall_difficulty.has_value()) {
                        settings->overall_difficulty = clamp_to_extended_limits(
                            st.overall_difficulty.value(), 0, 10, nonstd::optional<float>(), 11.0f);
                    }
                    if (st.circle_size.has_value()) {
                        settings->circle_size = clamp_to_extended_limits(st.circle_size.value(), 0, 10,
                                                                         nonstd::optional<float>(), 11.0f);
                    }
                    if (st.approach_rate.has_value()) {
                        settings->approach_rate =
                            clamp_to_extended_limits(st.approach_rate.value(), 0, 10, -10.0f, 11.0f);
                    }
                    break;
                }
                case MOD_HR:
                    settings->drain_rate = std::min(settings->drain_rate * HARD_ROCK_ADJUST_RATIO, 10.0f);

                    settings->overall_difficulty =
                        std::min(settings->overall_difficulty * HARD_ROCK_ADJUST_RATIO, 10.0f);
                    settings->circle_size =
                        std::min(settings->circle_size * 1.3f, 10.0f); // CS uses a custom 1.3 ratio
                    settings->approach_rate =
                        std::min(settings->approach_rate * HARD_ROCK_ADJUST_RATIO, 10.0f);
                    break;
                case MOD_TP:
                    // decrease AR to increase preempt time
                    settings->approach_rate *= 0.5f;
                    break;
                case MOD_EZ:
                    settings->circle_size *= EASY_ADJUST_RATIO;
                    settings->approach_rate *= EASY_ADJUST_RATIO;
                    settings->drain_rate *= EASY_ADJUST_RATIO;

                    settings->overall_difficulty *= EASY_ADJUST_RATIO;
                    break;
                default: break;
            }
        }
    }

    bool mod_has(const Mod* mods, size_t mod_count, ModId id) {
        for (size_t i = 0; i < mod_count; i++)
            if (mods[i].id == id) return 1;

        return 0;
    }

    int mod_reflection(const Mod* mods, size_t mod_count) {
        int axes = MOD_REFLECTION_NONE;
        for (size_t i = 0; i < mod_count; i++) {
            if (mods[i].id == MOD_MR) {
                const int mirror = mod_mirror(mods[i]).axes;
                axes ^= mirror != MOD_REFLECTION_NONE ? mirror : MOD_REFLECTION_HORIZONTAL;
            } else if (mods[i].id == MOD_HR) {
                axes ^= MOD_REFLECTION_VERTICAL;
            }
        }

        return axes;
    }
} // namespace pppp
