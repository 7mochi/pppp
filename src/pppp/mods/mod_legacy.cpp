// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "pppp/mods.h"
#include "pppp/mods/generated_mods.h"

namespace pppp {
    namespace {
        struct LegacyEntry {
            unsigned bit;
            ModId mod;
            unsigned rulesets;
            unsigned suppressed_by;
        };

        const unsigned RULESET_ALL = (1u << RulesetId::OSU) | (1u << RulesetId::TAIKO) |
                                     (1u << RulesetId::FRUITS) | (1u << RulesetId::MANIA);

        const LegacyEntry LEGACY_ENTRIES[] = {
            {LEGACY_MOD_NIGHTCORE, MOD_NC, RULESET_ALL, 0},
            {LEGACY_MOD_DOUBLE_TIME, MOD_DT, RULESET_ALL, LEGACY_MOD_NIGHTCORE},
            {LEGACY_MOD_PERFECT, MOD_PF, RULESET_ALL, 0},
            {LEGACY_MOD_SUDDEN_DEATH, MOD_SD, RULESET_ALL, LEGACY_MOD_PERFECT},
            {LEGACY_MOD_AUTOPILOT, MOD_AP, 1u << RulesetId::OSU, 0},
            {LEGACY_MOD_CINEMA, MOD_CN, RULESET_ALL, 0},
            {LEGACY_MOD_AUTOPLAY, MOD_AT, RULESET_ALL, LEGACY_MOD_CINEMA},
            {LEGACY_MOD_EASY, MOD_EZ, RULESET_ALL, 0},
            {LEGACY_MOD_FADE_IN, MOD_FI, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_FLASHLIGHT, MOD_FL, RULESET_ALL, 0},
            {LEGACY_MOD_HALF_TIME, MOD_HT, RULESET_ALL, 0},
            {LEGACY_MOD_HARD_ROCK, MOD_HR, RULESET_ALL, 0},
            {LEGACY_MOD_HIDDEN, MOD_HD, RULESET_ALL, 0},
            {LEGACY_MOD_KEY1, MOD_1K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY2, MOD_2K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY3, MOD_3K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY4, MOD_4K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY5, MOD_5K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY6, MOD_6K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY7, MOD_7K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY8, MOD_8K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY9, MOD_9K, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_KEY_COOP, MOD_DS, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_NO_FAIL, MOD_NF, RULESET_ALL, 0},
            {LEGACY_MOD_RANDOM, MOD_RD, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_MIRROR, MOD_MR, 1u << RulesetId::MANIA, 0},
            {LEGACY_MOD_RELAX, MOD_RX, RULESET_ALL & ~(1u << RulesetId::MANIA), 0},
            {LEGACY_MOD_SPUN_OUT, MOD_SO, 1u << RulesetId::OSU, 0},
            {LEGACY_MOD_TARGET, MOD_TP, 1u << RulesetId::OSU, 0},
            {LEGACY_MOD_TOUCH_DEVICE, MOD_TD, 1u << RulesetId::OSU, 0},
            {LEGACY_MOD_SCORE_V2, MOD_SV2, RULESET_ALL, 0},
        };

        bool has_flag(unsigned mods, unsigned flag) { return (mods & flag) == flag; }
    } // namespace

    int mod_from_legacy(Mod* out, size_t max_count, unsigned mods, RulesetId::Value ruleset) {
        if (out == 0 || static_cast<int>(ruleset) < 0 || ruleset > RulesetId::MANIA) return -1;

        const unsigned mode = 1u << static_cast<unsigned>(ruleset);
        size_t count = 0;
        bool overflow = false;

        for (size_t i = 0; i < sizeof(LEGACY_ENTRIES) / sizeof(LEGACY_ENTRIES[0]); i++) {
            const LegacyEntry& entry = LEGACY_ENTRIES[i];
            if ((entry.rulesets & mode) == 0) continue;
            if (!has_flag(mods, entry.bit)) continue;
            if (entry.suppressed_by != 0 && has_flag(mods, entry.suppressed_by)) continue;

            if (count >= max_count) {
                overflow = true;
                break;
            }
            mod_make(&out[count], entry.mod);
            count++;
        }

        return overflow ? -1 : static_cast<int>(count);
    }

    unsigned mod_to_legacy(const Mod* mods, size_t mod_count, RulesetId::Value ruleset) {
        if (static_cast<int>(ruleset) < 0 || ruleset > RulesetId::MANIA) return 0;

        unsigned value = 0;
        for (size_t i = 0; i < mod_count; i++) {
            if (mods[i].id < 0 || mods[i].id >= MOD_COUNT) continue;
            value |= generated::mod_def(mods[i].id).legacy_bits[ruleset];
        }

        if (ruleset == RulesetId::MANIA) {
            for (size_t i = 0; i < mod_count; i++)
                if (mods[i].id == MOD_FI) value &= ~static_cast<unsigned>(LEGACY_MOD_HIDDEN);
        }

        return value;
    }
} // namespace pppp
