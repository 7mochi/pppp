// Copyright (c) ppy Pty Ltd <contact@ppy.sh>. Licensed under the MIT Licence.
// See the LICENCE file in the repository root for full licence text.

#include "common.h"
#include "maps.h"
#include "pppp/difficulty.h"
#include "pppp/mods/generated_mods.h"
#include "pppp/performance.h"

#include <cstddef>
#include <cstring>
#include <doctest.h>
#include <string>

namespace pppp { namespace test {
    TEST_CASE("performance uses the mods stored in the score") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/1028484.osu");

        const pppp::Mods mods = pppp::test::parse_mods("HR");

        const pppp::DifficultyAttributes attributes =
            pppp::test::calculate(pppp::RulesetId::TAIKO, beatmap, mods);

        pppp::ScoreInfo score;
        score.mods = mods;
        score.statistics[pppp::HIT_RESULT_GREAT] = 289;
        score.max_combo = attributes.max_combo();
        score.accuracy = 1.0;

        const pppp::PerformanceAttributes from_score =
            pppp::test::calculate(attributes, beatmap, score, pppp::Mods());
        const pppp::PerformanceAttributes given = pppp::test::calculate(attributes, beatmap, score, mods);

        CHECK(from_score.total() == given.total());
    }

    TEST_CASE("adding classic to legacy mods matches the classic mod") {
        pppp::Beatmap beatmap;
        pppp::test::load(beatmap, PPPP_TEST_RESOURCES "/shared/2785319.osu");

        pppp::Mods from_bits = pppp::Mods::from_legacy(0u, pppp::RulesetId::OSU);
        REQUIRE_FALSE(from_bits.contains(pppp::MOD_CL));

        from_bits.add_classic();
        REQUIRE(from_bits.contains(pppp::MOD_CL));

        const size_t size = from_bits.size();
        from_bits.add_classic();
        CHECK(from_bits.size() == size);

        const pppp::DifficultyAttributes attributes =
            pppp::test::calculate(pppp::RulesetId::OSU, beatmap, from_bits);

        pppp::ScoreInfo score;
        score.mods = from_bits;
        score.statistics[pppp::HIT_RESULT_GREAT] = 601;
        score.statistics[pppp::HIT_RESULT_SLIDER_TAIL_HIT] = attributes.osu()->slider_count;
        score.max_combo = 909;
        score.accuracy = pppp::test::classic_accuracy(601, 0, 0, 0);

        const pppp::PerformanceAttributes actual =
            pppp::test::calculate(attributes, beatmap, score, from_bits);
        CHECK(actual.osu()->total == pppp::test::pp_approx(293.03278626136455));

        const pppp::PerformanceAttributes expected =
            pppp::test::calculate(attributes, beatmap, score, pppp::test::parse_mods("CL"));
        CHECK(actual.osu()->total == expected.osu()->total);
    }

    struct LegacyCase {
        unsigned legacy;
        pppp::ModId mods[2];
        int count;
    };

    const LegacyCase OSU_FROM_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_TOUCH_DEVICE, {pppp::MOD_TD, pppp::MOD_TD}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_RELAX, {pppp::MOD_RX, pppp::MOD_RX}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_SPUN_OUT, {pppp::MOD_SO, pppp::MOD_SO}, 1},
        {pppp::LEGACY_MOD_AUTOPILOT, {pppp::MOD_AP, pppp::MOD_AP}, 1},
        {pppp::LEGACY_MOD_TARGET, {pppp::MOD_TP, pppp::MOD_TP}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT, {pppp::MOD_PF, pppp::MOD_PF}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
    };

    const LegacyCase OSU_TO_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_TOUCH_DEVICE, {pppp::MOD_TD, pppp::MOD_TD}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_RELAX, {pppp::MOD_RX, pppp::MOD_RX}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_SPUN_OUT, {pppp::MOD_SO, pppp::MOD_SO}, 1},
        {pppp::LEGACY_MOD_AUTOPILOT, {pppp::MOD_AP, pppp::MOD_AP}, 1},
        {pppp::LEGACY_MOD_TARGET, {pppp::MOD_TP, pppp::MOD_TP}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
    };

    const LegacyCase TAIKO_FROM_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_RELAX, {pppp::MOD_RX, pppp::MOD_RX}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT, {pppp::MOD_PF, pppp::MOD_PF}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
    };

    const LegacyCase TAIKO_TO_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_RELAX, {pppp::MOD_RX, pppp::MOD_RX}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
    };

    const LegacyCase CATCH_FROM_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_RELAX, {pppp::MOD_RX, pppp::MOD_RX}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT, {pppp::MOD_PF, pppp::MOD_PF}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
    };

    const LegacyCase CATCH_TO_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_RELAX, {pppp::MOD_RX, pppp::MOD_RX}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
    };

    const LegacyCase MANIA_FROM_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_KEY4, {pppp::MOD_4K, pppp::MOD_4K}, 1},
        {pppp::LEGACY_MOD_KEY5, {pppp::MOD_5K, pppp::MOD_5K}, 1},
        {pppp::LEGACY_MOD_KEY6, {pppp::MOD_6K, pppp::MOD_6K}, 1},
        {pppp::LEGACY_MOD_KEY7, {pppp::MOD_7K, pppp::MOD_7K}, 1},
        {pppp::LEGACY_MOD_KEY8, {pppp::MOD_8K, pppp::MOD_8K}, 1},
        {pppp::LEGACY_MOD_FADE_IN, {pppp::MOD_FI, pppp::MOD_FI}, 1},
        {pppp::LEGACY_MOD_RANDOM, {pppp::MOD_RD, pppp::MOD_RD}, 1},
        {pppp::LEGACY_MOD_KEY9, {pppp::MOD_9K, pppp::MOD_9K}, 1},
        {pppp::LEGACY_MOD_KEY_COOP, {pppp::MOD_DS, pppp::MOD_DS}, 1},
        {pppp::LEGACY_MOD_KEY1, {pppp::MOD_1K, pppp::MOD_1K}, 1},
        {pppp::LEGACY_MOD_KEY3, {pppp::MOD_3K, pppp::MOD_3K}, 1},
        {pppp::LEGACY_MOD_KEY2, {pppp::MOD_2K, pppp::MOD_2K}, 1},
        {pppp::LEGACY_MOD_MIRROR, {pppp::MOD_MR, pppp::MOD_MR}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT, {pppp::MOD_PF, pppp::MOD_PF}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
    };

    const LegacyCase MANIA_TO_LEGACY[] = {
        {pppp::LEGACY_MOD_NO_FAIL, {pppp::MOD_NF, pppp::MOD_NF}, 1},
        {pppp::LEGACY_MOD_EASY, {pppp::MOD_EZ, pppp::MOD_EZ}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_HD, pppp::MOD_HD}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK, {pppp::MOD_HR, pppp::MOD_HR}, 1},
        {pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_SD, pppp::MOD_SD}, 1},
        {pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_DT, pppp::MOD_DT}, 1},
        {pppp::LEGACY_MOD_HALF_TIME, {pppp::MOD_HT, pppp::MOD_HT}, 1},
        {pppp::LEGACY_MOD_FLASHLIGHT, {pppp::MOD_FL, pppp::MOD_FL}, 1},
        {pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_AT, pppp::MOD_AT}, 1},
        {pppp::LEGACY_MOD_KEY4, {pppp::MOD_4K, pppp::MOD_4K}, 1},
        {pppp::LEGACY_MOD_KEY5, {pppp::MOD_5K, pppp::MOD_5K}, 1},
        {pppp::LEGACY_MOD_KEY6, {pppp::MOD_6K, pppp::MOD_6K}, 1},
        {pppp::LEGACY_MOD_KEY7, {pppp::MOD_7K, pppp::MOD_7K}, 1},
        {pppp::LEGACY_MOD_KEY8, {pppp::MOD_8K, pppp::MOD_8K}, 1},
        {pppp::LEGACY_MOD_FADE_IN, {pppp::MOD_FI, pppp::MOD_FI}, 1},
        {pppp::LEGACY_MOD_RANDOM, {pppp::MOD_RD, pppp::MOD_RD}, 1},
        {pppp::LEGACY_MOD_KEY9, {pppp::MOD_9K, pppp::MOD_9K}, 1},
        {pppp::LEGACY_MOD_KEY_COOP, {pppp::MOD_DS, pppp::MOD_DS}, 1},
        {pppp::LEGACY_MOD_KEY1, {pppp::MOD_1K, pppp::MOD_1K}, 1},
        {pppp::LEGACY_MOD_KEY3, {pppp::MOD_3K, pppp::MOD_3K}, 1},
        {pppp::LEGACY_MOD_KEY2, {pppp::MOD_2K, pppp::MOD_2K}, 1},
        {pppp::LEGACY_MOD_MIRROR, {pppp::MOD_MR, pppp::MOD_MR}, 1},
        {pppp::LEGACY_MOD_HARD_ROCK | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_HR, pppp::MOD_DT}, 2},
        {pppp::LEGACY_MOD_SCORE_V2, {pppp::MOD_SV2, pppp::MOD_SV2}, 1},
        {pppp::LEGACY_MOD_CINEMA | pppp::LEGACY_MOD_AUTOPLAY, {pppp::MOD_CN, pppp::MOD_CN}, 1},
        {pppp::LEGACY_MOD_NIGHTCORE | pppp::LEGACY_MOD_DOUBLE_TIME, {pppp::MOD_NC, pppp::MOD_NC}, 1},
        {pppp::LEGACY_MOD_PERFECT | pppp::LEGACY_MOD_SUDDEN_DEATH, {pppp::MOD_PF, pppp::MOD_PF}, 1},
        {pppp::LEGACY_MOD_HIDDEN, {pppp::MOD_CO, pppp::MOD_CO}, 1},
    };

    void test_from_legacy(const LegacyCase* cases, size_t count, pppp::RulesetId::Value ruleset) {
        for (size_t i = 0; i < count; i++) {
            const pppp::Mods mods = pppp::Mods::from_legacy(cases[i].legacy, ruleset);
            INFO(cases[i].legacy);
            REQUIRE(mods.size() == static_cast<size_t>(cases[i].count));
            for (int j = 0; j < cases[i].count; j++) CHECK(mods.contains(cases[i].mods[j]));
        }
    }

    void test_to_legacy(const LegacyCase* cases, size_t count, pppp::RulesetId::Value ruleset) {
        for (size_t i = 0; i < count; i++) {
            pppp::Mods mods;
            for (int j = 0; j < cases[i].count; j++) mods.push_back(cases[i].mods[j]);
            INFO(cases[i].legacy);
            CHECK(mods.to_legacy(ruleset) == cases[i].legacy);
        }
    }

    TEST_CASE("osu! legacy mod conversion matches the ruleset") {
        pppp::test::test_from_legacy(pppp::test::OSU_FROM_LEGACY,
                                     sizeof(pppp::test::OSU_FROM_LEGACY) /
                                         sizeof(pppp::test::OSU_FROM_LEGACY[0]),
                                     pppp::RulesetId::OSU);
        pppp::test::test_to_legacy(pppp::test::OSU_TO_LEGACY,
                                   sizeof(pppp::test::OSU_TO_LEGACY) / sizeof(pppp::test::OSU_TO_LEGACY[0]),
                                   pppp::RulesetId::OSU);
    }

    TEST_CASE("osu!taiko legacy mod conversion matches the ruleset") {
        pppp::test::test_from_legacy(pppp::test::TAIKO_FROM_LEGACY,
                                     sizeof(pppp::test::TAIKO_FROM_LEGACY) /
                                         sizeof(pppp::test::TAIKO_FROM_LEGACY[0]),
                                     pppp::RulesetId::TAIKO);
        pppp::test::test_to_legacy(pppp::test::TAIKO_TO_LEGACY,
                                   sizeof(pppp::test::TAIKO_TO_LEGACY) /
                                       sizeof(pppp::test::TAIKO_TO_LEGACY[0]),
                                   pppp::RulesetId::TAIKO);
    }

    TEST_CASE("osu!catch legacy mod conversion matches the ruleset") {
        pppp::test::test_from_legacy(pppp::test::CATCH_FROM_LEGACY,
                                     sizeof(pppp::test::CATCH_FROM_LEGACY) /
                                         sizeof(pppp::test::CATCH_FROM_LEGACY[0]),
                                     pppp::RulesetId::FRUITS);
        pppp::test::test_to_legacy(pppp::test::CATCH_TO_LEGACY,
                                   sizeof(pppp::test::CATCH_TO_LEGACY) /
                                       sizeof(pppp::test::CATCH_TO_LEGACY[0]),
                                   pppp::RulesetId::FRUITS);
    }

    TEST_CASE("osu!mania legacy mod conversion matches the ruleset") {
        pppp::test::test_from_legacy(pppp::test::MANIA_FROM_LEGACY,
                                     sizeof(pppp::test::MANIA_FROM_LEGACY) /
                                         sizeof(pppp::test::MANIA_FROM_LEGACY[0]),
                                     pppp::RulesetId::MANIA);
        pppp::test::test_to_legacy(pppp::test::MANIA_TO_LEGACY,
                                   sizeof(pppp::test::MANIA_TO_LEGACY) /
                                       sizeof(pppp::test::MANIA_TO_LEGACY[0]),
                                   pppp::RulesetId::MANIA);
    }

    struct SettingCase {
        pppp::ModId id;
        double given;
        double expected;
    };

    const SettingCase SETTING_CASES[] = {
        {pppp::MOD_DT, 1.234, 1.23}, {pppp::MOD_DT, 1.245, 1.24}, {pppp::MOD_DT, 1.255, 1.26},
        {pppp::MOD_DT, 2.5, 2},      {pppp::MOD_DT, 1, 1.01},
    };

    pppp::Mod hand_built(const SettingCase& c) {
        pppp::Mod mod;
        pppp::mod_make(&mod, c.id);
        pppp::mod_rate(mod).speed_change = c.given;
        return mod;
    }

    TEST_CASE("a hand-built mod uses the clamped setting value") {
        for (size_t i = 0; i < sizeof(pppp::test::SETTING_CASES) / sizeof(pppp::test::SETTING_CASES[0]);
             i++) {
            CAPTURE(pppp::test::SETTING_CASES[i].given);
            const pppp::Mod mod = pppp::test::hand_built(pppp::test::SETTING_CASES[i]);

            pppp::Mods pushed;
            pushed.push_back(mod);
            CHECK(pppp::mod_rate(pushed[0]).speed_change == pppp::test::SETTING_CASES[i].expected);

            const pppp::Mods ranged(&mod, &mod + 1);
            CHECK(pppp::mod_rate(ranged[0]).speed_change == pppp::test::SETTING_CASES[i].expected);
        }

        pppp::Mod magnetised;
        pppp::mod_make(&magnetised, pppp::MOD_MG);
        pppp::mod_magnetised(magnetised).strength = 0.63f;
        pppp::Mods pushed;
        pushed.push_back(magnetised);
        CHECK(pppp::mod_magnetised(pushed[0]).strength == 0.65f);
    }

    TEST_CASE("an empty ignored setting is rejected") {
        pppp::Mods mods;
        CHECK_FALSE(mods.parse("CO:coverage=").ok());
    }

    TEST_CASE("a mod list with more than 64 entries is rejected") {
        std::string specification;
        for (int i = 0; i < 65; i++) {
            if (i != 0) specification += ",";
            specification += "HD";
        }
        pppp::Mods mods;
        CHECK_FALSE(mods.parse(specification.c_str()).ok());
    }

    TEST_CASE("the generated mod table matches the mod ids") {
        for (int i = 0; i < pppp::MOD_COUNT; i++) {
            const pppp::ModId id = static_cast<pppp::ModId>(i);
            const pppp::generated::ModDefRow& row = pppp::generated::mod_def(id);
            pppp::Mod m;

            REQUIRE(row.acronym[0] != '\0');
            REQUIRE(row.name[0] != '\0');
            REQUIRE(pppp::mod_acronym(id)[0] != '\0');
            REQUIRE(std::strcmp(pppp::mod_acronym(id), row.acronym) == 0);
            REQUIRE(pppp::mod_from_acronym(&m, row.acronym) == 0);
            REQUIRE(m.id == id);
        }
    }

    TEST_CASE("each mod id selects the matching settings type") {
        pppp::Mod m;
        pppp::mod_make(&m, pppp::MOD_MG);
        CHECK(m.settings.index() == pppp::ModSettings(pppp::MagnetisedSettings()).index());
        CHECK(pppp::mod_magnetised(m).strength == 0.5f);

        pppp::mod_make(&m, pppp::MOD_NF);
        CHECK(m.settings.index() == pppp::ModSettings(pppp::NoSettings()).index());
        CHECK(m.settings.index() != pppp::ModSettings(pppp::MagnetisedSettings()).index());
    }

    TEST_CASE("the generated parser accepts every upstream setting key") {
        pppp::Mods mods;
        CHECK(mods.parse("CL:no_slider_head_accuracy=true:classic_health=true").ok());
        CHECK(mods.parse("DT:speed_change=1.234:adjust_pitch=false").ok());
        CHECK(mods.parse("DA:circle_size=5:extended_limits=true").ok());
        CHECK(mods.parse("MR:reflection=Vertical").ok());
        CHECK(mods.parse("NS:hidden_combo_count=10").ok());
        CHECK(mods.parse("RX:perfect_timing=true").ok());
        CHECK(mods.parse("RF").ok());
        CHECK_FALSE(mods.parse("DT:not_a_setting=1").ok());
    }
}} // namespace pppp::test
