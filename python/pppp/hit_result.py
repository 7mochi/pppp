"""Hit results used by score statistics."""

from __future__ import annotations

from enum import IntEnum


class HitResult(IntEnum):
    """A score judgement."""

    NONE = 0
    """Indicates that the object has not been judged yet."""

    MISS = 1
    """Indicates that the object has been judged as a miss. This miss window should determine how early a hit can be before it is considered for judgement (as opposed to being ignored as "too far in the future"). It should also define when a forced miss should be triggered (as a result of no user input in time)."""

    MEH = 2
    OK = 3
    GOOD = 4
    GREAT = 5

    PERFECT = 6
    """This is an optional timing window tighter than GREAT. By default it gives no bonus accuracy or score; to have it affect scoring, consider adding a nested bonus object."""

    SMALL_TICK_MISS = 7
    """Indicates small tick miss."""

    SMALL_TICK_HIT = 8
    """Indicates a small tick hit."""

    LARGE_TICK_MISS = 9
    """Indicates a large tick miss."""

    LARGE_TICK_HIT = 10
    """Indicates a large tick hit."""

    SMALL_BONUS = 11
    """Indicates a small bonus."""

    LARGE_BONUS = 12
    """Indicates a large bonus."""

    IGNORE_MISS = 13
    """Indicates a miss that should be ignored for scoring purposes."""

    IGNORE_HIT = 14
    """Indicates a hit that should be ignored for scoring purposes."""

    COMBO_BREAK = 15
    """Indicates that a combo break should occur, but does not otherwise affect score. May be paired with IGNORE_HIT."""

    SLIDER_TAIL_HIT = 16
    """A special tick judgement to increase the valuation of the final tick of a slider. The default minimum result is IGNORE_MISS, but may be overridden to LARGE_TICK_MISS."""

    LEGACY_COMBO_INCREASE = 17
    """A special result used as a padding value for legacy rulesets. It is a hit type and affects combo, but does not affect the base score, so it does not affect accuracy. DO NOT USE FOR ANYTHING EVER. This is used when dealing with legacy scores, which historically only have counts stored for 300/100/50/miss. For these scores, we pad the hit statistics with LEGACY_COMBO_INCREASE to meet the correct max combo for the score."""
