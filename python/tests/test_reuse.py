import pytest

from pppp import Beatmap, Difficulty
from tests.conftest import RESOURCES


def test_osu_visibility_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "2785319.osu") as beatmap:
        stars = Difficulty().calculate_osu_visibility_star_ratings(beatmap)
        assert stars == pytest.approx(
            [6.004027372552197, 6.308336834596954, 7.036258413665859, 7.47402836368438]
        )


def test_osu_rate_visibility_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "2785319.osu") as beatmap:
        stars = Difficulty().calculate_osu_rate_visibility_star_ratings(beatmap)
        assert stars[0] == pytest.approx(6.004027372552197)
        assert stars[4] == pytest.approx(8.762958976840826)
        assert stars[8] == pytest.approx(4.698100146276796)


def test_mania_rate_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "1638954.osu") as beatmap:
        stars = Difficulty().calculate_mania_rate_star_ratings(beatmap)
        assert stars == pytest.approx(
            [3.358304846842773, 4.6072892053157295, 2.704055491145084]
        )


def test_taiko_mod_group_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "1028484.osu") as beatmap:
        stars = Difficulty().calculate_taiko_mod_group_star_ratings(beatmap)
        assert stars[:3] == pytest.approx(
            [2.9144215641617333, 4.051329399964723, 2.3460829873688636]
        )


def test_catch_mod_group_star_ratings():
    with Beatmap.from_file(RESOURCES / "shared" / "2118524.osu") as beatmap:
        stars = Difficulty().calculate_catch_mod_group_star_ratings(beatmap)
        assert stars[:3] == pytest.approx(
            [3.2340182503279706, 4.6192881825873275, 2.5302148320272413]
        )


def test_default_mania_key_count():
    with Beatmap.from_file(RESOURCES / "shared" / "2785319.osu") as beatmap:
        assert beatmap.default_mania_key_count == 7
