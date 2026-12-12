import sys
import sysconfig
from pathlib import Path

import pytest

from pppp import library


@pytest.mark.parametrize(
    "platform, arch", [("win32", "x86"), ("win-amd64", "x64"), ("win-arm64", "arm64")]
)
def test_windows_build_matches_python_architecture(
    monkeypatch: pytest.MonkeyPatch, tmp_path: Path, platform: str, arch: str
):
    monkeypatch.delenv("PPPP_LIBRARY", raising=False)
    monkeypatch.setattr(
        library, "__file__", str(tmp_path / "python" / "pppp" / "library.py")
    )

    for target_arch in ("x86", "x64", "arm64"):
        for mode in ("debug", "release"):
            dll = tmp_path / "build" / "windows" / target_arch / mode / "pppp_c.dll"
            dll.parent.mkdir(parents=True)
            dll.touch()

    expected = tmp_path / "build" / "windows" / arch / "release" / "pppp_c.dll"

    # Do not change sys.platform for pytest itself outside the library call.
    with monkeypatch.context() as m:
        m.setattr(sys, "platform", "win32")
        m.setattr(sysconfig, "get_platform", lambda: platform)
        assert library.library_path() == expected
