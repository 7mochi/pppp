#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

import matplotlib
import numpy as np

matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[2]
RESULTS = ROOT / "benchmarks" / "results"

BASE_OPERATIONS = ("parse", "difficulty", "performance", "summary")
MODE_ORDER = ("osu", "taiko", "catch", "mania")
STAR_OPERATIONS = (
    "osu_visibility",
    "osu_rate_visibility",
    "mania_rate",
    "taiko_mod_group",
    "catch_mod_group",
)
STAR_MODES = {
    "osu_visibility": "osu",
    "osu_rate_visibility": "osu",
    "mania_rate": "mania",
    "taiko_mod_group": "taiko",
    "catch_mod_group": "catch",
}
STAR_COMBINATIONS = {
    "osu_visibility": "4 combinations: NM, HD, FL, HD+FL",
    "osu_rate_visibility": "12 combinations: NM/DT/HT x NM/HD/FL/HDFL",
    "mania_rate": "3 combinations: NM, DT, HT",
    "taiko_mod_group": "9 combinations: NM/EZ/HR x NM/DT/HT",
    "catch_mod_group": "9 combinations: NM/EZ/HR x NM/DT/HT",
}
OPERATION_TITLES = {
    "parse": "beatmap parsing speedup vs osu",
    "difficulty": "difficulty calculation speedup vs osu",
    "performance": "performance calculation speedup vs osu",
    "summary": "difficulty summary speedup vs osu",
}
OPERATION_METHODS = {
    "parse": "pp++ Beatmap::load_buffer | rosu-pp Beatmap::from_bytes | osu Decoder.Decode",
    "difficulty": "pp++ Difficulty::calculate | rosu-pp Difficulty::calculate | osu DifficultyCalculator.Calculate",
    "performance": "pp++ Performance::calculate | rosu-pp Performance::calculate | osu PerformanceCalculator.Calculate",
    "summary": "pp++ Difficulty::calculate_summary (stars + max combo) | rosu-pp Difficulty::calculate (stars + max combo)\nosu DifficultyCalculator.Calculate (stars + max combo)",
}


def load(path: Path) -> list[dict[str, Any]]:
    documents = []
    for file in sorted(path.glob("*.json")):
        document = json.loads(file.read_text())
        if document.get("results"):
            documents.append(document)
    return documents


def host_name(document: dict[str, Any]) -> str:
    return str(document.get("host", {}).get("hostname") or "unknown")


def label(document: dict[str, Any]) -> str:
    prefix = f"{host_name(document)}: "
    if document["library"] != "pppp":
        return prefix + document["library"]

    requested = document["isa"]
    parser = document.get("parser_backend", requested)
    math = document.get("math_backend", requested)
    if parser == requested and math == requested:
        return prefix + f"pp++/{requested}"
    return prefix + f"pp++/{requested} (parser {parser}, math {math})"


def unique_documents(documents: list[dict[str, Any]]) -> list[dict[str, Any]]:
    selected: list[dict[str, Any]] = []
    pppp_by_backend: dict[tuple[str, str, str], dict[str, Any]] = {}
    for document in documents:
        if document["library"] != "pppp":
            selected.append(document)
            continue
        key = (
            host_name(document),
            document.get("parser_backend", ""),
            document.get("math_backend", ""),
        )
        previous = pppp_by_backend.get(key)
        if previous is None or document.get("isa") == "avx512":
            pppp_by_backend[key] = document
    return selected + list(pppp_by_backend.values())


def host_caption(documents: list[dict[str, Any]]) -> str:
    hosts: dict[str, dict[str, Any]] = {}
    for document in documents:
        host = document.get("host", {})
        _ = hosts.setdefault(host_name(document), host)

    lines = []
    multiple = len(hosts) > 1
    for name, host in hosts.items():
        memory = host.get("memory_bytes", 0)
        memory_text = f"{memory / (1024**3):.1f} GiB" if memory else "unknown"
        line = (
            f"CPU: {host.get('cpu', 'unknown')} | "
            f"cores: {host.get('physical_cores', '?')} physical / "
            f"{host.get('logical_cores', '?')} logical | "
            f"RAM: {memory_text}\n"
            f"OS: {host.get('os', 'unknown')} | "
            f"kernel: {host.get('kernel', 'unknown')}"
        )
        lines.append(f"{name}: {line}" if multiple else line)
    return "\n".join(lines)

def mode_speedups_for(
    documents: list[dict[str, Any]], operation: str
) -> tuple[list[str], list[str], np.ndarray]:
    series = [label(document) for document in documents]
    modes = [
        mode
        for mode in MODE_ORDER
        if any(
            row["operation"] == operation and row["case"].startswith(mode + "/")
            for document in documents
            for row in document["results"]
        )
    ]
    values = np.full((len(series), len(modes)), np.nan)
    for row_index, document in enumerate(documents):
        for column_index, mode in enumerate(modes):
            times = [
                row["ns"]
                for row in document["results"]
                if row["operation"] == operation and row["case"].startswith(mode + "/")
            ]
            if times:
                values[row_index, column_index] = float(np.mean(times))
    osu_by_host: dict[str, np.ndarray] = {}
    for index, document in enumerate(documents):
        if document["library"] == "osu":
            osu_by_host[host_name(document)] = values[index]

    speedups = np.full_like(values, np.nan)
    for index, document in enumerate(documents):
        baseline = osu_by_host.get(host_name(document))
        if baseline is not None:
            speedups[index] = baseline / values[index]
    return series, modes, speedups


def grouped_chart(
    documents: list[dict[str, Any]], operation: str, output: Path
) -> None:
    series, modes, speedups = mode_speedups_for(documents, operation)
    if not modes:
        return

    figure, axes = plt.subplots(2, 2, figsize=(14, 8), squeeze=False)
    y = np.arange(len(series))
    colors = plt.get_cmap("tab10")(np.linspace(0, 1, len(series)))
    for axis, mode, column in zip(axes.flat, modes, range(len(modes))):
        for index, name in enumerate(series):
            bars = axis.barh(
                y[index], speedups[index, column], 0.72, color=colors[index], label=name
            )
            _ = axis.bar_label(
                bars,
                labels=[
                    f"{speedups[index, column]:.1f}x"
                    if np.isfinite(speedups[index, column])
                    else ""
                ],
                padding=2,
                fontsize=6,
            )
        _ = axis.axvline(1.0, color="black", linewidth=0.8, linestyle="--", alpha=0.6)
        finite = speedups[:, column][np.isfinite(speedups[:, column])]
        if finite.size:
            _ = axis.set_xlim(0, float(finite.max()) * 1.18)
        _ = axis.set_title(mode)
        _ = axis.set_yticks(y)
        _ = axis.set_yticklabels(series, fontsize=6)
        _ = axis.invert_yaxis()
        _ = axis.set_xlabel("speedup vs osu (x)")
        _ = axis.grid(axis="x", alpha=0.25)
    handles, labels = axes[0, 0].get_legend_handles_labels()
    _ = figure.legend(
        handles,
        labels,
        loc="upper center",
        ncol=4,
        fontsize=7,
        bbox_to_anchor=(0.5, 0.92),
    )
    _ = figure.suptitle(
        f"{OPERATION_TITLES[operation]} (mean of the maps per mode)\n{OPERATION_METHODS[operation]}",
        fontsize=9,
    )
    _ = figure.text(
        0.5, 0.01, host_caption(documents), ha="center", va="bottom", fontsize=7
    )
    _ = figure.tight_layout(rect=(0, 0.08, 1, 0.86))
    _ = figure.savefig(output, dpi=160)
    plt.close(figure)


def star_chart(documents: list[dict[str, Any]], output: Path) -> None:
    operations = [
        operation
        for operation in STAR_OPERATIONS
        if any(
            row["operation"] == operation
            for document in documents
            for row in document["results"]
        )
    ]
    if not operations:
        return

    series = [label(document) for document in documents]
    speedups = np.full((len(series), len(operations)), np.nan)
    for column, operation in enumerate(operations):
        _, _, values = mode_speedups_for(documents, operation)
        speedups[:, column] = values[:, 0]

    labels = series

    figure, axis = plt.subplots(figsize=(12, 7))
    y = np.arange(len(operations))
    height = 0.8 / max(len(series), 1)
    for index, name in enumerate(labels):
        bars = axis.barh(
            y + (index - (len(series) - 1) / 2) * height,
            speedups[index],
            height,
            label=name,
        )
        _ = axis.bar_label(
            bars,
            labels=[
                f"{value:.1f}x" if np.isfinite(value) else ""
                for value in speedups[index]
            ],
            padding=2,
            fontsize=6,
        )
    _ = axis.axvline(1.0, color="black", linewidth=0.8, linestyle="--", alpha=0.6)
    finite = speedups[np.isfinite(speedups)]
    if finite.size:
        _ = axis.set_xlim(0, float(finite.max()) * 1.18)
    _ = axis.set_xlabel("speedup vs osu (x, higher is better)")
    _ = axis.set_yticks(y)
    _ = axis.set_yticklabels(
        [
            f"{operation} [{STAR_MODES[operation]}]\n{STAR_COMBINATIONS[operation]}"
            for operation in operations
        ]
    )
    _ = axis.invert_yaxis()
    _ = axis.set_title(
        "Star ratings: pp++ vs rosu-pp/osu\npp++ calculates all ratings together. rosu-pp and osu calculate each mod combination separately.",
        fontsize=9,
    )
    _ = axis.grid(axis="x", alpha=0.25)
    _ = axis.legend(fontsize=7, ncol=2)
    _ = figure.text(
        0.5, 0.01, host_caption(documents), ha="center", va="bottom", fontsize=7
    )
    _ = figure.tight_layout(rect=(0, 0.08, 1, 1))
    _ = figure.savefig(output, dpi=160)
    plt.close(figure)


def main() -> None:
    parser = argparse.ArgumentParser()
    _ = parser.add_argument("--results", default=None)
    _ = parser.add_argument("--out", default=None)
    args = parser.parse_args()

    results = Path(args.results) if args.results else RESULTS / "normalized"
    documents = unique_documents(load(results))
    if not documents:
        raise SystemExit(f"no results in {results}")

    output = (
        Path(args.out) if args.out else Path(__file__).resolve().parent / "output"
    )
    _ = output.mkdir(parents=True, exist_ok=True)
    for operation in BASE_OPERATIONS:
        grouped_chart(documents, operation, output / f"{operation}.png")
    star_chart(documents, output / "star_ratings.png")
    print(f"wrote charts to {output}")


if __name__ == "__main__":
    main()
