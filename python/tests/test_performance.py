from __future__ import annotations

from collections.abc import Mapping
from typing import TypedDict, cast

import pytest

from pppp import (
    Beatmap,
    Difficulty,
    DifficultyAttributes,
    HitResult,
    ManiaPerformanceAttributes,
    OsuDifficultyAttributes,
    OsuPerformanceAttributes,
    Performance,
    TaikoPerformanceAttributes,
)
from tests.conftest import RESOURCES


class _OsuScore(TypedDict):
    max_combo: int
    accuracy: float
    statistics: dict[HitResult, int]


def _osu_score(difficulty: DifficultyAttributes) -> _OsuScore:
    assert isinstance(difficulty, OsuDifficultyAttributes)
    return {
        "max_combo": 909,
        "accuracy": 1.0,
        "statistics": {
            HitResult.GREAT: 601,
            HitResult.SLIDER_TAIL_HIT: difficulty.slider_count,
        },
    }


def test_osu_performance():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    difficulty = Difficulty().calculate(beatmap)
    play = Performance(**_osu_score(difficulty)).calculate(beatmap)
    assert isinstance(play, OsuPerformanceAttributes)
    assert play.total == pytest.approx(316.5901855625614)
    assert play.aim == pytest.approx(148.75278891878943)
    assert play.speed == pytest.approx(61.34653468094172)
    assert play.accuracy == pytest.approx(98.99847982709288)
    assert play.reading == pytest.approx(2.2291238201795176)
    assert play.score_based_estimated_miss_count is None


def test_taiko_performance():
    play = Performance(
        max_combo=289, accuracy=1.0, statistics={HitResult.GREAT: 289}
    ).calculate(Beatmap.from_file(RESOURCES / "shared" / "1028484.osu"))
    assert isinstance(play, TaikoPerformanceAttributes)
    assert play.total == pytest.approx(130.26636361095524)
    assert play.difficulty == pytest.approx(33.48488833057447)
    assert play.accuracy == pytest.approx(96.78147528038076)
    assert play.estimated_unstable_rate == pytest.approx(146.3238357972284)


def test_catch_performance():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2118524.osu")
    difficulty = Difficulty().calculate(beatmap)
    play = Performance(
        max_combo=difficulty.max_combo,
        accuracy=1.0,
        statistics={
            HitResult.GREAT: 728,
            HitResult.LARGE_TICK_HIT: 2,
            HitResult.SMALL_TICK_HIT: 263,
        },
    ).calculate(beatmap)
    assert play.total == pytest.approx(112.72215339177879)


def test_mania_performance():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "1638954.osu")
    difficulty = Difficulty().calculate(beatmap)
    play = Performance(
        max_combo=difficulty.max_combo,
        accuracy=1.0,
        statistics={HitResult.PERFECT: 715},
    ).calculate(beatmap)
    assert isinstance(play, ManiaPerformanceAttributes)
    assert play.total == pytest.approx(108.92297471705167)
    assert play.difficulty == pytest.approx(108.92297471705167)


def test_classic_lazer():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    difficulty = Difficulty().calculate(beatmap)
    score = _osu_score(difficulty)
    classic = Performance(mods="CL", **score).calculate(beatmap)
    twice = Performance(mods="CL,CL", **score).calculate(beatmap)
    lazer = Performance(**score).calculate(beatmap)
    assert classic.total == pytest.approx(298.5325815982227)
    assert twice.total == pytest.approx(classic.total)
    assert lazer.total == pytest.approx(316.5901855625614)


def test_classic_option():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    difficulty = Difficulty().calculate(beatmap)
    score = _osu_score(difficulty)
    assert Performance(classic=True, **score).calculate(beatmap).total == pytest.approx(
        298.5325815982227
    )


def test_performance_attributes():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    difficulty = Difficulty().calculate(beatmap)
    performance = Performance(**_osu_score(difficulty))
    assert performance.calculate(beatmap, difficulty) == performance.calculate(beatmap)


def test_statistics_key_outside_abi():
    with pytest.raises(ValueError):
        _ = Performance(
            statistics=cast(Mapping[HitResult, int], cast(object, {99: 1}))
        ).calculate(Beatmap.from_file(RESOURCES / "shared" / "2785319.osu"))


def test_misses_override_statistics():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    base = Performance(max_combo=909, accuracy=1.0, misses=0).calculate(beatmap)
    override = Performance(
        max_combo=909, accuracy=1.0, misses=0, statistics={HitResult.MISS: 4}
    ).calculate(beatmap)
    assert override == base


@pytest.mark.parametrize("key", [True, 5.7, "5"])
def test_statistics_key_types(key: object):
    with pytest.raises(ValueError):
        _ = Performance(
            statistics=cast(Mapping[HitResult, int], cast(object, {key: 1}))
        ).calculate(Beatmap.from_file(RESOURCES / "shared" / "2785319.osu"))
