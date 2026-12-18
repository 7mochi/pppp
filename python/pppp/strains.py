"""Strain series for each ruleset."""

from __future__ import annotations

from dataclasses import dataclass
from typing import ClassVar, TypeAlias

from pppp.ruleset import Ruleset


@dataclass(frozen=True)
class StrainPeak:
    """A strain peak produced by a skill."""

    value: float
    """The strain value of this peak."""

    section_length: float
    """The length of the strain section in ms."""


@dataclass(frozen=True)
class OsuStrains:
    """The result of calculating the strains on an osu! map."""

    ruleset: ClassVar[Ruleset] = Ruleset.OSU
    aim: list[StrainPeak]
    """Strain peaks of the aim skill."""

    aim_no_sliders: list[StrainPeak]
    """Strain peaks of the aim skill without sliders."""

    speed: list[StrainPeak]
    """Strain peaks of the speed skill."""

    reading: list[StrainPeak]
    """Strain peaks of the reading skill."""

    flashlight: list[StrainPeak]
    """Strain peaks of the flashlight skill."""


@dataclass(frozen=True)
class TaikoStrains:
    """The result of calculating the strains on an osu!taiko map."""

    ruleset: ClassVar[Ruleset] = Ruleset.TAIKO
    colour: list[StrainPeak]
    """Strain peaks of the color skill."""

    reading: list[StrainPeak]
    """Strain peaks of the reading skill."""

    rhythm: list[StrainPeak]
    """Strain peaks of the rhythm skill."""

    stamina: list[StrainPeak]
    """Strain peaks of the stamina skill."""

    single_colour_stamina: list[StrainPeak]
    """Strain peaks of the single color stamina skill."""


@dataclass(frozen=True)
class CatchStrains:
    """The result of calculating the strains on an osu!catch map."""

    ruleset: ClassVar[Ruleset] = Ruleset.CATCH
    movement: list[StrainPeak]
    """Strain peaks of the movement skill."""


@dataclass(frozen=True)
class ManiaStrains:
    """The result of calculating the strains on an osu!mania map."""

    ruleset: ClassVar[Ruleset] = Ruleset.MANIA
    strain: list[StrainPeak]
    """Strain peaks of the strain skill."""


Strains: TypeAlias = OsuStrains | TaikoStrains | CatchStrains | ManiaStrains
