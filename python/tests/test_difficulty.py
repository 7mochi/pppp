from __future__ import annotations

from typing import cast

import pytest

from pppp import Beatmap, Difficulty, Error, ModsError, OsuStrains, Ruleset, mods
from tests.conftest import RESOURCES


def test_mods_parse():
    with mods.parse("HD,DT", 0, False):
        pass


def test_invalid_mods():
    with pytest.raises(ModsError):
        with mods.parse("XX", 0, False):
            pass


@pytest.mark.parametrize(
    ("name", "stars", "combo"),
    [
        ("shared/2785319.osu", 6.004027372552197, 909),
        ("shared/1028484.osu", 2.9144215641617333, 289),
        ("shared/2118524.osu", 3.2340182503279706, 730),
        ("shared/1638954.osu", 3.358304846842773, 956),
    ],
)
def test_difficulty_values(name: str, stars: float, combo: int):
    beatmap = Beatmap.from_file(RESOURCES / name)
    attributes = Difficulty().calculate(beatmap)
    assert attributes.ruleset == Ruleset(beatmap.mode)
    assert attributes.star_rating == pytest.approx(stars)
    assert attributes.max_combo == combo


def test_difficulty_summary():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    summary = Difficulty().calculate_summary(beatmap)
    attributes = Difficulty().calculate(beatmap)
    assert summary.star_rating == pytest.approx(attributes.star_rating)
    assert summary.max_combo == attributes.max_combo


def test_mods_change_difficulty():
    attributes = Difficulty(mods="HR").calculate(
        Beatmap.from_file(RESOURCES / "shared" / "2118524.osu")
    )
    assert attributes.star_rating == pytest.approx(4.308291009137178)


def test_stable_mod_bits():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2118524.osu")
    assert Difficulty(mods=16).calculate(beatmap) == Difficulty(mods="HR").calculate(
        beatmap
    )


def test_forced_ruleset():
    attributes = Difficulty(ruleset=Ruleset.TAIKO).calculate(
        Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    )
    assert attributes.ruleset is Ruleset.TAIKO
    assert attributes.star_rating == pytest.approx(4.752572620626138)


def test_clock_rate():
    beatmap = Beatmap.from_file(RESOURCES / "osu" / "diffcalc-test.osu")
    normal = Difficulty(mods="DT").calculate(beatmap)
    faster = Difficulty(mods="DT", clock_rate=2.0).calculate(beatmap)
    assert normal.star_rating == pytest.approx(9.467769487798352)
    assert faster.star_rating == pytest.approx(12.120899066435245)


def test_unknown_mods():
    with pytest.raises(ModsError):
        _ = Difficulty(mods="XX").calculate(
            Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
        )


def test_unknown_ruleset():
    with pytest.raises(Error):
        _ = Difficulty(ruleset=9).calculate(
            Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
        )


def test_beatmap_required():
    with pytest.raises(TypeError):
        _ = Difficulty().calculate(cast(Beatmap, cast(object, "not a beatmap")))


def test_closed_beatmap_calculation():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    beatmap.close()
    with pytest.raises(ValueError):
        _ = Difficulty().calculate(beatmap)


def test_timed_values():
    timed = Difficulty().calculate_timed(
        Beatmap.from_file(RESOURCES / "osu" / "diffcalc-test.osu")
    )
    assert len(timed) == 124
    assert timed[62].time == 18000
    assert timed[62].attributes.star_rating == pytest.approx(5.727266936277771)
    assert timed[62].attributes.max_combo == 63
    assert timed[-1].time == 103000
    assert timed[-1].attributes.max_combo == 239


def test_timed_empty():
    text = "osu file format v14\n[General]\nMode: 0\n"
    assert Difficulty().calculate_timed(Beatmap.from_text(text)) == []


@pytest.mark.parametrize("ruleset", list(Ruleset))
def test_timed_rulesets(ruleset: Ruleset):
    timed = Difficulty(ruleset=ruleset).calculate_timed(
        Beatmap.from_file(RESOURCES / "osu" / "diffcalc-test.osu")
    )
    assert timed
    assert timed[0].attributes.ruleset is ruleset


def test_osu_strains():
    strains = Difficulty(mods="HD,FL").calculate_strains(
        Beatmap.from_file(RESOURCES / "osu" / "diffcalc-test.osu")
    )
    assert isinstance(strains, OsuStrains)
    assert len(strains.aim) == 143
    assert len(strains.flashlight) == 254
    assert strains.aim[0].value == pytest.approx(565.9124611595682)
    assert strains.aim[0].section_length == 400
    assert strains.flashlight[18].value == pytest.approx(42.27047667030382)


@pytest.mark.parametrize(
    ("name", "ruleset", "series"),
    [
        ("taiko/diffcalc-test.osu", Ruleset.TAIKO, "single_colour_stamina"),
        ("fruits/diffcalc-test.osu", Ruleset.CATCH, "movement"),
        ("shared/mania-diffcalc-test.osu", Ruleset.MANIA, "strain"),
    ],
)
def test_strain_records(name: str, ruleset: Ruleset, series: str):
    strains = Difficulty(ruleset=ruleset).calculate_strains(
        Beatmap.from_file(RESOURCES / name)
    )
    assert strains.ruleset is ruleset
    assert getattr(strains, series)


def test_strains_empty():
    text = "osu file format v14\n[General]\nMode: 0\n"
    strains = Difficulty().calculate_strains(Beatmap.from_text(text))
    assert isinstance(strains, OsuStrains)
    assert strains.aim == []
    assert strains.speed == []
