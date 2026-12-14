#!/usr/bin/env python3
from __future__ import annotations

import argparse
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.axes import Axes
from matplotlib.colors import to_hex

from benchmarks.models import BenchmarkResult
from benchmarks.plot_utils import (
    BASE_OPERATIONS,
    STAR_COMBINATIONS,
    STAR_MODES,
    STAR_OPERATIONS,
    host_caption,
    load_results,
    series_label,
    times_by_mode,
    unique_results,
)

THEME_BACKGROUND = "#1e1e1e"
THEME_FOREGROUND = "#e6e6e6"
THEME_BORDER = "#8a8a8a"
THEME_GRID = "#4d4d4d"

plt.style.use(
    [
        "dark_background",
        {
            "figure.facecolor": THEME_BACKGROUND,
            "axes.facecolor": THEME_BACKGROUND,
            "savefig.facecolor": THEME_BACKGROUND,
            "savefig.edgecolor": THEME_BACKGROUND,
            "text.color": THEME_FOREGROUND,
            "axes.labelcolor": THEME_FOREGROUND,
            "xtick.color": THEME_FOREGROUND,
            "ytick.color": THEME_FOREGROUND,
            "axes.edgecolor": THEME_BORDER,
            "grid.color": THEME_GRID,
        },
    ]
)

ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "benchmarks" / "results"

OPERATION_METHODS = {
    "parse": "pp++ Beatmap::load_buffer | rosu-pp Beatmap::from_bytes | osu Decoder.Decode",
    "difficulty": "pp++ Difficulty::calculate | rosu-pp Difficulty::calculate | osu DifficultyCalculator.Calculate",
    "performance": "pp++ Performance::calculate | rosu-pp Performance::calculate | osu PerformanceCalculator.Calculate",
    "summary": "pp++ Difficulty::calculate_summary (stars + max combo) | rosu-pp Difficulty::calculate (stars + max combo)\nosu DifficultyCalculator.Calculate (stars + max combo)",
}


def _format_ns(value: float) -> str:
    if not math.isfinite(value):
        return ""

    if value >= 1_000_000:
        return f"{value / 1_000_000:.2f} ms"
    if value >= 1_000:
        return f"{value / 1_000:.2f} us"
    return f"{value:.0f} ns"


def _log_axis(axis: Axes) -> None:
    axis.set_xscale("log")
    axis.tick_params(axis="x", which="both", labelbottom=False)


def _series_colors(series: list[str]) -> list[str]:
    # saturated colors first, then their lighter variants
    order = list(range(0, 20, 2)) + list(range(1, 20, 2))
    color_map = plt.get_cmap("tab20")
    return [
        to_hex(color_map(order[index % len(order)])) for index in range(len(series))
    ]


def _absolute_chart(
    results: list[BenchmarkResult], operation: str, output: Path
) -> None:
    series, modes, times = times_by_mode(results, operation)
    if not modes:
        return

    figure, axes = plt.subplots(2, 2, figsize=(14, 8), squeeze=False)
    colors = _series_colors(series)

    for axis, mode, column in zip(axes.flat, modes, range(len(modes))):
        order = sorted(
            range(len(series)),
            key=lambda index: (
                not math.isfinite(times[index][column]),
                times[index][column] if math.isfinite(times[index][column]) else 0.0,
            ),
        )
        for position, index in enumerate(order):
            value = times[index][column]
            bars = axis.barh(
                position, value, 0.72, color=colors[index], label=series[index]
            )
            _ = axis.bar_label(
                bars,
                labels=[_format_ns(value)],
                padding=2,
                fontsize=6,
            )

        finite = [
            value for value in (row[column] for row in times) if math.isfinite(value)
        ]
        if finite:
            low = max(min(finite) * 0.8, 1.0)
            high = max(finite) * 1.2
            if low < high:
                _ = axis.set_xlim(low, high)
        _log_axis(axis)
        _ = axis.set_title(mode)
        _ = axis.set_yticks(range(len(order)))
        _ = axis.set_yticklabels([series[index] for index in order], fontsize=6)
        axis.invert_yaxis()
        axis.grid(axis="x", alpha=0.25)

    _ = figure.suptitle(
        f"{operation}: absolute time\n{OPERATION_METHODS[operation]}",
        fontsize=9,
    )
    _ = figure.text(
        0.5, 0.015, host_caption(results), ha="center", va="bottom", fontsize=7
    )
    figure.tight_layout(rect=(0, 0.14, 1, 0.92))
    figure.savefig(output, dpi=160)
    plt.close(figure)


def _star_absolute_chart(results: list[BenchmarkResult], output: Path) -> None:
    operations = [
        operation
        for operation in STAR_OPERATIONS
        if any(
            row["operation"] == operation
            for result in results
            for row in result["results"]
        )
    ]
    if not operations:
        return

    series = [series_label(result) for result in results]
    colors = _series_colors(series)
    times = [[math.nan for _ in operations] for _ in series]
    for column, operation in enumerate(operations):
        _, _, values = times_by_mode(results, operation)
        for row, value in enumerate(values):
            times[row][column] = value[0]

    figure, axis = plt.subplots(figsize=(12, 2.2 * len(operations) + 1.5))
    height = 0.8 / max(len(series), 1)
    for index, name in enumerate(series):
        offset = (index - (len(series) - 1) / 2) * height
        bars = axis.barh(
            [value + offset for value in range(len(operations))],
            times[index],
            height,
            color=colors[index],
            label=name,
        )
        _ = axis.bar_label(
            bars,
            labels=[_format_ns(value) for value in times[index]],
            padding=2,
            fontsize=6,
        )

    finite = [value for row in times for value in row if math.isfinite(value)]
    if finite:
        low = max(min(finite) * 0.8, 1.0)
        high = max(finite) * 1.2
        if low < high:
            _ = axis.set_xlim(low, high)
    _log_axis(axis)
    _ = axis.set_yticks(range(len(operations)))
    _ = axis.set_yticklabels(
        [
            f"{operation} [{STAR_MODES[operation]}]\n{STAR_COMBINATIONS[operation]}"
            for operation in operations
        ]
    )
    axis.invert_yaxis()
    _ = axis.set_title(
        "Star ratings: absolute time\npp++ calculates all ratings together. rosu-pp and osu calculate each mod combination separately.",
        fontsize=9,
    )
    axis.grid(axis="x", alpha=0.25)
    _ = axis.legend(fontsize=7, ncol=2)
    _ = figure.text(
        0.5, 0.015, host_caption(results), ha="center", va="bottom", fontsize=7
    )
    figure.tight_layout(rect=(0, 0.07, 1, 1))
    figure.savefig(output, dpi=160)
    plt.close(figure)


def _plot_charts(results: list[BenchmarkResult], output: Path) -> None:
    output.mkdir(parents=True, exist_ok=True)

    for operation in BASE_OPERATIONS:
        _absolute_chart(results, operation, output / f"{operation}.png")
    _star_absolute_chart(results, output / "star_ratings.png")


def main() -> None:
    parser = argparse.ArgumentParser(description="Plot normalized benchmark results")
    _ = parser.add_argument("--results", default=None)
    _ = parser.add_argument("-o", "--out", default=None)
    args = parser.parse_args()

    path = Path(args.results) if args.results else RESULTS / "normalized"
    results = unique_results(load_results(path))
    if not results:
        raise SystemExit(f"no results in {path}")

    output = Path(args.out) if args.out else Path(__file__).resolve().parent / "output"
    _plot_charts(results, output)

    print(f"wrote charts to {output}")


if __name__ == "__main__":
    main()
