from __future__ import annotations

import json
import math
from pathlib import Path
from statistics import mean
from typing import cast

from benchmarks.models import BenchmarkResult, HostInfo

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


def load_results(path: Path) -> list[BenchmarkResult]:
    results: list[BenchmarkResult] = []
    for file in sorted(path.glob("*.json")):
        result = cast(BenchmarkResult, json.loads(file.read_text()))
        if result["results"]:
            results.append(result)

    return results


def series_label(result: BenchmarkResult) -> str:
    prefix = f"{result['host']['label']}: "
    library = result["library"]
    if library != "pppp":
        return prefix + library

    requested = str(result["isa"])
    parser = str(result["parser_backend"])
    math = str(result["math_backend"])
    if parser == requested and math == requested:
        return prefix + f"pp++/{requested}"

    return prefix + f"pp++/{requested} (parser {parser}, math {math})"


def unique_results(results: list[BenchmarkResult]) -> list[BenchmarkResult]:
    selected: list[BenchmarkResult] = []
    pppp_by_host_backend: dict[tuple[str, str, str], BenchmarkResult] = {}
    for result in results:
        if result["library"] != "pppp":
            selected.append(result)
            continue

        key = (
            result["host"]["label"],
            result["parser_backend"],
            result["math_backend"],
        )
        if key not in pppp_by_host_backend or result["isa"] == "avx512":
            pppp_by_host_backend[key] = result

    return selected + list(pppp_by_host_backend.values())


def host_caption(results: list[BenchmarkResult]) -> str:
    hosts: dict[str, HostInfo] = {}
    for result in results:
        _ = hosts.setdefault(result["host"]["label"], result["host"])

    lines = []
    multiple = len(hosts) > 1

    for name, host in hosts.items():
        memory = host["memory_bytes"]
        memory_text = f"{memory / (1024**3):.1f} GiB" if memory else "unknown"
        details = (
            f"cores: {host['physical_cores']} physical / "
            f"{host['logical_cores']} logical | "
            f"RAM: {memory_text}\n"
            f"OS: {host['os']} | "
            f"kernel: {host['kernel']}"
        )
        lines.append(
            f"{name}: {details}" if multiple else f"CPU: {host['cpu']} | {details}"
        )

    return "\n".join(lines)


def _modes_by_operation(results: list[BenchmarkResult], operation: str) -> list[str]:
    return [
        mode
        for mode in MODE_ORDER
        if any(
            row["operation"] == operation and row["case"].startswith(mode + "/")
            for result in results
            for row in result["results"]
        )
    ]


def _mean_ns(result: BenchmarkResult, operation: str, mode: str) -> float | None:
    times = [
        row["ns"]
        for row in result["results"]
        if row["operation"] == operation and row["case"].startswith(mode + "/")
    ]
    return mean(times) if times else None


def times_by_mode(
    results: list[BenchmarkResult], operation: str
) -> tuple[list[str], list[str], list[list[float]]]:
    series = [series_label(result) for result in results]
    modes = _modes_by_operation(results, operation)
    times = []

    for result in results:
        row = []
        for mode in modes:
            value = _mean_ns(result, operation, mode)
            row.append(value if value is not None else math.nan)

        times.append(row)

    return series, modes, times
