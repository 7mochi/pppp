import pytest

from pppp import Beatmap, Difficulty
from tests.conftest import RESOURCES


def test_osu_visibility_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "2785319.osu") as beatmap:
        stars = Difficulty().calculate_osu_visibility_star_ratings(beatmap)
        assert stars == pytest.approx(
            [5.95257299780345, 6.272409425483769, 6.985258413177837, 7.437156290703704]
        )


def test_osu_rate_visibility_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "2785319.osu") as beatmap:
        stars = Difficulty().calculate_osu_rate_visibility_star_ratings(beatmap)
        assert stars[0] == pytest.approx(5.95257299780345)
        assert stars[4] == pytest.approx(8.79882844631428)
        assert stars[8] == pytest.approx(4.662334106587767)


def test_mania_rate_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "1638954.osu") as beatmap:
        stars = Difficulty().calculate_mania_rate_star_ratings(beatmap)
        assert stars == pytest.approx(
            [3.361466137439337, 4.619659202779308, 2.707905995613052]
        )


def test_taiko_mod_group_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "1028484.osu") as beatmap:
        stars = Difficulty().calculate_taiko_mod_group_star_ratings(beatmap)
        assert stars[:3] == pytest.approx(
            [2.9189442537987063, 4.05460631438147, 2.350053535960731]
        )


def test_catch_mod_group_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "2118524.osu") as beatmap:
        stars = Difficulty().calculate_catch_mod_group_star_ratings(beatmap)
        assert stars[:3] == pytest.approx(
            [3.313489905012827, 4.535268751066578, 2.681390722378241]
        )


def test_default_mania_key_count():
    with Beatmap.from_file(RESOURCES / "shared" / "2785319.osu") as beatmap:
        assert beatmap.default_mania_key_count == 7
