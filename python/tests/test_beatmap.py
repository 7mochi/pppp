from __future__ import annotations

import pathlib
from typing import cast

import pytest

from pppp import (
    Beatmap,
    Client,
    HitResult,
    ParseError,
    Ruleset,
    __version__,
    library,
    math_backend,
    native,
    parser_backend,
)
from tests.conftest import RESOURCES


def test_version_format():
    assert __version__.count(".") == 2


def test_parser_backend_name():
    assert parser_backend in {"scalar", "avx2", "neon", "sse2", "ssse3"}


def test_math_backend_name():
    assert math_backend in {"scalar", "sse2", "ssse3", "avx", "avx2", "avx512", "neon"}


def test_library_path():
    path = library.library_path()

    assert isinstance(path, pathlib.Path)
    assert path.exists()
    assert path.name.endswith((".so", ".dylib", ".dll"))


def test_success_status():
    native.check_status(0)


def test_file_metadata():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    assert beatmap.title == "re[in]flaw"
    assert beatmap.artist == "MYUKKE."
    assert beatmap.version == "toybot's Expert"
    assert beatmap.beatmap_id == 2785319
    assert beatmap.format_version == 14
    assert beatmap.mode == 0
    assert beatmap.stack_leniency == pytest.approx(0.5)
    assert beatmap.difficulty.circle_size == pytest.approx(4.5)


def test_bytes_and_text():
    data = (RESOURCES / "shared" / "2785319.osu").read_bytes()
    assert Beatmap.from_bytes(data).beatmap_id == 2785319
    assert Beatmap.from_text(data.decode()).beatmap_id == 2785319


def test_parser_client():
    data = (RESOURCES / "shared" / "2785319.osu").read_bytes()

    for client in (Client.STABLE, Client.LAZER):
        beatmap = Beatmap.from_bytes(data, client)
        assert beatmap.beatmap_id == 2785319

    with pytest.raises(ParseError):
        _ = Beatmap.from_bytes(data, cast(Client, cast(object, 99)))


def test_missing_file():
    with pytest.raises(FileNotFoundError):
        _ = Beatmap.from_file(RESOURCES / "osu" / "does-not-exist.osu")


def test_bytes_type():
    with pytest.raises(TypeError):
        _ = Beatmap.from_bytes(cast(bytes, cast(object, "osu file format v14")))


def test_text_type():
    with pytest.raises(TypeError):
        _ = Beatmap.from_text(cast(str, cast(object, b"osu file format v14")))


def test_closed_beatmap_property():
    beatmap = Beatmap.from_file(RESOURCES / "shared" / "2785319.osu")
    with beatmap as opened:
        assert opened.beatmap_id == 2785319
    with pytest.raises(ValueError):
        _ = beatmap.title


def test_ruleset_values():
    assert [int(item) for item in Ruleset] == [0, 1, 2, 3]


def test_hit_result_values():
    assert HitResult.GREAT == 5
    assert HitResult.SLIDER_TAIL_HIT == 16
    assert HitResult.LEGACY_COMBO_INCREASE == 17
