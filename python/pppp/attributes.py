"""Difficulty and performance results."""

from __future__ import annotations

from dataclasses import dataclass, fields
from typing import Any, ClassVar, TypeAlias

from pppp._ctypes import _native
from pppp.ruleset import Ruleset


@dataclass(frozen=True)
class _DifficultyAttributesBase:
    star_rating: float
    """The combined star rating of all skills."""

    max_combo: int
    """The maximum achievable combo."""


@dataclass(frozen=True)
class _PerformanceAttributesBase:
    total: float
    """Calculated score performance points."""


@dataclass(frozen=True)
class OsuDifficultyAttributes(_DifficultyAttributesBase):
    """Difficulty attributes for osu!standard maps."""

    ruleset: ClassVar[Ruleset] = Ruleset.OSU
    aim_difficulty: float
    """The difficulty corresponding to the aim skill."""

    speed_difficulty: float
    """The difficulty corresponding to the speed skill."""

    reading_difficulty: float
    """The difficulty corresponding to the reading skill."""

    flashlight_difficulty: float
    """The difficulty corresponding to the flashlight skill."""

    slider_factor: float
    """Describes how much of aim_difficulty is contributed to by hitcircles or sliders. A value closer to 1.0 indicates most of aim_difficulty is contributed by hitcircles. A value closer to 0.0 indicates most of aim_difficulty is contributed by sliders."""

    aim_difficult_strain_count: float
    speed_difficult_strain_count: float
    reading_difficult_note_count: float

    aim_difficult_slider_count: float
    """The number of sliders weighted by difficulty."""

    aim_top_weighted_slider_factor: float
    """Describes how much of aim_difficult_strain_count is contributed to by hitcircles or sliders. A value closer to 0.0 indicates most of aim_difficult_strain_count is contributed by hitcircles. A value closer to Infinity indicates most of aim_difficult_strain_count is contributed by sliders."""

    speed_top_weighted_slider_factor: float
    """Describes how much of speed_difficult_strain_count is contributed to by hitcircles or sliders. A value closer to 0.0 indicates most of speed_difficult_strain_count is contributed by hitcircles. A value closer to Infinity indicates most of speed_difficult_strain_count is contributed by sliders."""

    speed_note_count: float
    """The number of clickable objects weighted by difficulty."""

    hit_circle_count: int
    """The number of hitcircles in the beatmap."""

    slider_count: int
    """The number of sliders in the beatmap."""

    large_tick_count: int

    spinner_count: int
    """The number of spinners in the beatmap."""

    nested_score_per_object: float
    legacy_score_base_multiplier: float
    maximum_legacy_combo_score: float


@dataclass(frozen=True)
class TaikoDifficultyAttributes(_DifficultyAttributesBase):
    """Difficulty attributes for osu!taiko maps."""

    ruleset: ClassVar[Ruleset] = Ruleset.TAIKO
    mechanical_difficulty: float
    """The difficulty corresponding to the mechanical skills in osu!taiko. This includes colour and stamina combined."""

    rhythm_difficulty: float
    """The difficulty corresponding to the rhythm skill."""

    reading_difficulty: float
    """The difficulty corresponding to the reading skill."""

    colour_difficulty: float
    """The difficulty corresponding to the colour skill."""

    stamina_difficulty: float
    """The difficulty corresponding to the stamina skill."""

    mono_stamina_factor: float
    """The ratio of stamina difficulty from mono-color (single colour) streams to total stamina difficulty."""

    consistency_factor: float
    """The factor corresponding to the consistency of a map."""

    stamina_top_strains: float


@dataclass(frozen=True)
class CatchDifficultyAttributes(_DifficultyAttributesBase):
    """Difficulty attributes for osu!catch maps."""

    ruleset: ClassVar[Ruleset] = Ruleset.CATCH


@dataclass(frozen=True)
class ManiaDifficultyAttributes(_DifficultyAttributesBase):
    """Difficulty attributes for osu!mania maps."""

    ruleset: ClassVar[Ruleset] = Ruleset.MANIA


@dataclass(frozen=True)
class TimedDifficultyAttributes:
    """A difficulty result with its timestamp."""

    time: float
    """The time of this result."""

    attributes: DifficultyAttributes
    """The difficulty attributes at this time."""


@dataclass(frozen=True)
class OsuPerformanceAttributes(_PerformanceAttributesBase):
    """Performance attributes for osu!standard scores."""

    ruleset: ClassVar[Ruleset] = Ruleset.OSU
    aim: float
    """The performance value of the aim skill."""

    speed: float
    """The performance value of the speed skill."""

    accuracy: float
    """The performance value of accuracy."""

    flashlight: float
    """The performance value of the flashlight skill."""

    reading: float
    """The performance value of the reading skill."""

    effective_miss_count: float
    """The effective miss count."""

    combo_based_estimated_miss_count: float
    """The estimated miss count based on combo."""

    score_based_estimated_miss_count: float | None
    """The estimated miss count based on score."""

    aim_estimated_slider_breaks: float
    """The estimated slider breaks from the aim skill."""

    speed_estimated_slider_breaks: float
    """The estimated slider breaks from the speed skill."""

    speed_deviation: float | None
    """The estimated speed deviation."""


@dataclass(frozen=True)
class TaikoPerformanceAttributes(_PerformanceAttributesBase):
    """Performance attributes for osu!taiko scores."""

    ruleset: ClassVar[Ruleset] = Ruleset.TAIKO
    difficulty: float
    """The performance value of difficulty."""

    accuracy: float
    """The performance value of accuracy."""

    estimated_unstable_rate: float | None
    """The estimated unstable rate."""


@dataclass(frozen=True)
class CatchPerformanceAttributes(_PerformanceAttributesBase):
    """Performance attributes for osu!catch scores."""

    ruleset: ClassVar[Ruleset] = Ruleset.CATCH


@dataclass(frozen=True)
class ManiaPerformanceAttributes(_PerformanceAttributesBase):
    """Performance attributes for osu!mania scores."""

    ruleset: ClassVar[Ruleset] = Ruleset.MANIA
    difficulty: float
    """The performance value of difficulty."""


DifficultyAttributes: TypeAlias = (
    OsuDifficultyAttributes
    | TaikoDifficultyAttributes
    | CatchDifficultyAttributes
    | ManiaDifficultyAttributes
)

PerformanceAttributes: TypeAlias = (
    OsuPerformanceAttributes
    | TaikoPerformanceAttributes
    | CatchPerformanceAttributes
    | ManiaPerformanceAttributes
)


def osu_difficulty_from_native(native: Any) -> OsuDifficultyAttributes:
    return OsuDifficultyAttributes(
        star_rating=float(native.star_rating),
        max_combo=int(native.max_combo),
        aim_difficulty=float(native.aim_difficulty),
        speed_difficulty=float(native.speed_difficulty),
        reading_difficulty=float(native.reading_difficulty),
        flashlight_difficulty=float(native.flashlight_difficulty),
        slider_factor=float(native.slider_factor),
        aim_difficult_strain_count=float(native.aim_difficult_strain_count),
        speed_difficult_strain_count=float(native.speed_difficult_strain_count),
        reading_difficult_note_count=float(native.reading_difficult_note_count),
        aim_difficult_slider_count=float(native.aim_difficult_slider_count),
        aim_top_weighted_slider_factor=float(native.aim_top_weighted_slider_factor),
        speed_top_weighted_slider_factor=float(native.speed_top_weighted_slider_factor),
        speed_note_count=float(native.speed_note_count),
        hit_circle_count=int(native.hit_circle_count),
        slider_count=int(native.slider_count),
        large_tick_count=int(native.large_tick_count),
        spinner_count=int(native.spinner_count),
        nested_score_per_object=float(native.nested_score_per_object),
        legacy_score_base_multiplier=float(native.legacy_score_base_multiplier),
        maximum_legacy_combo_score=float(native.maximum_legacy_combo_score),
    )


def taiko_difficulty_from_native(native: Any) -> TaikoDifficultyAttributes:
    return TaikoDifficultyAttributes(
        star_rating=float(native.star_rating),
        max_combo=int(native.max_combo),
        mechanical_difficulty=float(native.mechanical_difficulty),
        rhythm_difficulty=float(native.rhythm_difficulty),
        reading_difficulty=float(native.reading_difficulty),
        colour_difficulty=float(native.colour_difficulty),
        stamina_difficulty=float(native.stamina_difficulty),
        mono_stamina_factor=float(native.mono_stamina_factor),
        consistency_factor=float(native.consistency_factor),
        stamina_top_strains=float(native.stamina_top_strains),
    )


def catch_difficulty_from_native(native: Any) -> CatchDifficultyAttributes:
    return CatchDifficultyAttributes(
        star_rating=float(native.star_rating), max_combo=int(native.max_combo)
    )


def mania_difficulty_from_native(native: Any) -> ManiaDifficultyAttributes:
    return ManiaDifficultyAttributes(
        star_rating=float(native.star_rating), max_combo=int(native.max_combo)
    )


def _require_numbers(attributes: Any) -> None:
    for attribute in fields(attributes):
        if not isinstance(getattr(attributes, attribute.name), (int, float)):
            raise TypeError(f"{attribute.name} must be a number")


def osu_difficulty_to_native(attributes: OsuDifficultyAttributes) -> object:
    _require_numbers(attributes)
    native = _native.PpppOsuDifficultyAttributes()
    for name in (
        "star_rating",
        "max_combo",
        "aim_difficulty",
        "speed_difficulty",
        "reading_difficulty",
        "flashlight_difficulty",
        "slider_factor",
        "aim_difficult_strain_count",
        "speed_difficult_strain_count",
        "reading_difficult_note_count",
        "aim_difficult_slider_count",
        "aim_top_weighted_slider_factor",
        "speed_top_weighted_slider_factor",
        "speed_note_count",
        "hit_circle_count",
        "slider_count",
        "large_tick_count",
        "spinner_count",
        "nested_score_per_object",
        "legacy_score_base_multiplier",
        "maximum_legacy_combo_score",
    ):
        setattr(native, name, getattr(attributes, name))

    return native


def taiko_difficulty_to_native(attributes: TaikoDifficultyAttributes) -> object:
    _require_numbers(attributes)
    native = _native.PpppTaikoDifficultyAttributes()
    for name in (
        "star_rating",
        "max_combo",
        "mechanical_difficulty",
        "rhythm_difficulty",
        "reading_difficulty",
        "colour_difficulty",
        "stamina_difficulty",
        "mono_stamina_factor",
        "consistency_factor",
        "stamina_top_strains",
    ):
        setattr(native, name, getattr(attributes, name))

    return native


def catch_difficulty_to_native(attributes: CatchDifficultyAttributes) -> object:
    _require_numbers(attributes)
    native = _native.PpppCatchDifficultyAttributes()
    native.star_rating = attributes.star_rating
    native.max_combo = attributes.max_combo

    return native


def mania_difficulty_to_native(attributes: ManiaDifficultyAttributes) -> object:
    _require_numbers(attributes)
    native = _native.PpppManiaDifficultyAttributes()
    native.star_rating = attributes.star_rating
    native.max_combo = attributes.max_combo

    return native
