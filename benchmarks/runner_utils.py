from __future__ import annotations

import json
import os
import platform
import re
import socket
import subprocess
import sys
from pathlib import Path
from typing import Any

import psutil  # type: ignore[import-untyped]
from cpuinfo import get_cpu_info  # type: ignore[import-untyped]  # pyright: ignore[reportMissingTypeStubs]

from benchmarks.models import BenchmarkResult, BenchmarkRow, HostInfo, Language, Library

ROOT_DIR = Path(__file__).resolve().parents[1]
BENCH_DIR = ROOT_DIR / "benchmarks"
RESULTS_DIR = BENCH_DIR / "results"
RAW_DIR = RESULTS_DIR / "raw"
NORMALIZED_DIR = RESULTS_DIR / "normalized"


def duration_to_ns(value: float, unit: str) -> float:
    to_seconds = {
        "s": 1.0,
        "ms": 1e-3,
        "us": 1e-6,
        "ns": 1e-9,
    }
    unit = "us" if unit == "µs" else unit
    return value * to_seconds[unit] * 1_000_000_000


def run_and_capture(
    command: list[str], cwd: Path = ROOT_DIR, env: dict[str, str] | None = None
) -> str:
    merged = {**os.environ, **env} if env else None
    print("$", " ".join(command), flush=True)
    completed = subprocess.run(
        command, check=False, cwd=cwd, env=merged, text=True, capture_output=True
    )
    if completed.returncode != 0:
        _ = sys.stderr.write(completed.stdout)
        _ = sys.stderr.write(completed.stderr)
        raise SystemExit(
            f"command failed ({completed.returncode}): {' '.join(command)}"
        )

    return completed.stdout


def run(
    command: list[str], cwd: Path = ROOT_DIR, env: dict[str, str] | None = None
) -> None:
    _ = run_and_capture(command, cwd, env)


def host_info() -> HostInfo:
    cpu = get_cpu_info()["brand_raw"]

    return {
        "cpu": cpu,
        "label": os.environ.get("PPPP_BENCH_HOST") or cpu,
        "logical_cores": psutil.cpu_count(logical=True),
        "physical_cores": psutil.cpu_count(logical=False),
        "os": _os_name(),
        "hostname": re.sub(r"[^A-Za-z0-9_.-]+", "-", socket.gethostname() or "unknown"),
        "kernel": platform.release(),
        "memory_bytes": psutil.virtual_memory().total,
    }


def write_benchmark_result(
    path: Path,
    library: Library,
    language: Language,
    version: str,
    variant: str,
    isa: str,
    parser_backend: str,
    math_backend: str,
    values: dict[str, Any],
    results: list[BenchmarkRow],
    host: HostInfo,
    config: dict[str, Any],
) -> None:
    output: BenchmarkResult = {
        "schema_version": 1,
        "library": library,
        "language": language,
        "version": version,
        "variant": variant,
        "isa": isa,
        "parser_backend": parser_backend,
        "math_backend": math_backend,
        "host": host,
        "config": config,
        "values": values,
        "results": sorted(results, key=lambda row: (row["case"], row["operation"])),
    }

    path.parent.mkdir(parents=True, exist_ok=True)
    _ = path.write_text(json.dumps(output, indent=2) + "\n")


def _os_name() -> str:
    try:
        release = platform.freedesktop_os_release()
        if release.get("PRETTY_NAME"):
            return release["PRETTY_NAME"]
        if release.get("NAME"):
            return (release["NAME"] + " " + release.get("VERSION", "")).strip()
    except (OSError, AttributeError):
        pass

    if platform.system() == "Darwin":
        return "macOS " + platform.mac_ver()[0]

    return platform.platform()
