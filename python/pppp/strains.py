"""Strain series for each ruleset."""

from __future__ import annotations

from dataclasses import dataclass
from typing import ClassVar, TypeAlias

from pppp.ruleset import Ruleset


@dataclass(frozen=True)
class _StrainsBase:
    start_time: float
    """The start time of the strain series."""

    section_length: float
    """Time between two strains in ms."""


@dataclass(frozen=True)
class OsuStrains(_StrainsBase):
    """The result of calculating the strains on an osu! map. Suitable to plot the difficulty of a map over time."""

    ruleset: ClassVar[Ruleset] = Ruleset.OSU
    aim: list[float]
    """Strain peaks of the aim skill."""

    aim_no_sliders: list[float]
    """Strain peaks of the aim skill without sliders."""

    speed: list[float]
    """Strain peaks of the speed skill."""

    reading: list[float]
    """Strain peaks of the reading skill."""

    flashlight: list[float]
    """Strain peaks of the flashlight skill."""


@dataclass(frozen=True)
class TaikoStrains(_StrainsBase):
    """The result of calculating the strains on an osu!taiko map. Suitable to plot the difficulty of a map over time."""

    ruleset: ClassVar[Ruleset] = Ruleset.TAIKO
    colour: list[float]
    """Strain peaks of the color skill."""

    reading: list[float]
    """Strain peaks of the reading skill."""

    rhythm: list[float]
    """Strain peaks of the rhythm skill."""

    stamina: list[float]
    """Strain peaks of the stamina skill."""

    single_colour_stamina: list[float]
    """Strain peaks of the single color stamina skill."""


@dataclass(frozen=True)
class CatchStrains(_StrainsBase):
    """The result of calculating the strains on an osu!catch map. Suitable to plot the difficulty of a map over time."""

    ruleset: ClassVar[Ruleset] = Ruleset.CATCH
    movement: list[float]
    """Strain peaks of the movement skill."""


@dataclass(frozen=True)
class ManiaStrains(_StrainsBase):
    """The result of calculating the strains on an osu!mania map. Suitable to plot the difficulty of a map over time."""

    ruleset: ClassVar[Ruleset] = Ruleset.MANIA
    strain: list[float]
    """Strain peaks of the strain skill."""


Strains: TypeAlias = OsuStrains | TaikoStrains | CatchStrains | ManiaStrains
