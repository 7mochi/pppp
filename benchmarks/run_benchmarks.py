#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import os
import platform
import re
import shutil
import socket
import subprocess
import sys
from datetime import datetime
from importlib import import_module
from pathlib import Path
from typing import Any, cast

ROOT_DIR = Path(__file__).resolve().parents[1]
BENCH_DIR = ROOT_DIR / "benchmarks"
RESULTS_DIR = BENCH_DIR / "results"

BASE_OPERATIONS: tuple[str, ...] = ("parse", "difficulty", "performance", "summary")

BENCHMARK_WARMUP_SECONDS = 0.005
BENCHMARK_MEASUREMENT_SECONDS = 0.02

RUST_SAMPLE_COUNT = 3

CSHARP_WARMUP_COUNT = 1
CSHARP_ITERATION_COUNT = 1
CSHARP_ITERATION_TIME_MS = int(BENCHMARK_MEASUREMENT_SECONDS * 1000)

raw_dir = RESULTS_DIR / "raw"
normalized_dir = RESULTS_DIR / "normalized"

def default_run_id() -> str:
    stamp = datetime.now().strftime("%Y%m%d-%H%M%S")
    host = re.sub(r"[^A-Za-z0-9_.-]+", "-", socket.gethostname() or "host")
    return f"{stamp}-{host}"


def run(
    command: list[str], cwd: Path = ROOT_DIR, env: dict[str, str] | None = None
) -> str:
    merged = os.environ.copy()
    if env:
        merged.update(env)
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


def os_name() -> str:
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


def host_info() -> dict[str, Any]:
    cpu = platform.processor() or platform.machine()
    try:
        cpuinfo = cast(Any, import_module("cpuinfo"))
        cpu = cpuinfo.get_cpu_info().get("brand_raw", cpu)
    except ImportError:
        pass

    physical = os.cpu_count()
    logical = os.cpu_count()
    memory = 0
    try:
        psutil = cast(Any, import_module("psutil"))
        physical = psutil.cpu_count(logical=False)
        logical = psutil.cpu_count(logical=True)
        memory = psutil.virtual_memory().total
    except ImportError:
        pass

    return {
        "cpu": cpu,
        "architecture": platform.machine(),
        "logical_cores": logical,
        "physical_cores": physical,
        "os": os_name(),
        "kernel": platform.release(),
        "memory_bytes": memory,
    }


def load_cases() -> dict[str, Any]:
    return json.loads((BENCH_DIR / "cases.json").read_text())


def read_values(path: Path) -> dict[str, Any]:
    document = json.loads(path.read_text())
    return {
        row["id"]: {key: row[key] for key in ("stars", "max_combo", "pp")}
        for row in document["cases"]
    }


def operation_for(case: dict[str, Any]) -> list[str]:
    return list(BASE_OPERATIONS) + list(case.get("operations", []))


def duration_to_ns(value: float, unit: str) -> float:
    factors = {
        "ns": 1.0,
        "us": 1_000.0,
        "µs": 1_000.0,
        "ms": 1_000_000.0,
        "s": 1_000_000_000.0,
    }
    return value * factors[unit]


def write_document(
    path: Path,
    library: str,
    language: str,
    version: str,
    variant: str,
    isa: str,
    parser_backend: str,
    math_backend: str,
    values: dict[str, Any],
    results: list[dict[str, Any]],
    host: dict[str, Any],
    config: dict[str, Any],
) -> None:
    document = {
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
    _ = path.parent.mkdir(parents=True, exist_ok=True)
    _ = path.write_text(json.dumps(document, indent=2) + "\n")


def cpp_isas() -> list[str]:
    machine = platform.machine().lower()
    if machine in {"x86_64", "amd64"}:
        return ["scalar", "sse2", "ssse3", "avx", "avx2", "avx512"]
    if machine in {"aarch64", "arm64"}:
        return ["scalar", "neon"]
    return ["scalar"]


def parse_google_benchmark(path: Path) -> list[dict[str, Any]]:
    document = json.loads(path.read_text())
    rows: list[dict[str, Any]] = []
    for benchmark in document["benchmarks"]:
        name = benchmark["name"].split("/min_time:", 1)[0]
        parts = name.split("/")
        if len(parts) < 2:
            continue
        operation = parts[0]
        case = "/".join(parts[1:])
        rows.append(
            {
                "case": case,
                "operation": operation,
                "ns": duration_to_ns(
                    float(benchmark["real_time"]), benchmark["time_unit"]
                ),
                "iterations": int(benchmark.get("iterations", 0)),
            }
        )
    return rows


def cpp(isas: list[str]) -> None:
    _ = run(["xmake", "f", "-y", "-m", "release"])
    _ = run(["xmake", "-y", "pppp", "pppp_c"])

    lib_dir = next((ROOT_DIR / "build").rglob("release/libpppp_c.*")).parent
    bench_dir = BENCH_DIR / "cpp"
    base_env = {"PPPP_LIB_DIR": str(lib_dir), "PPPP_BENCH_ROOT": str(ROOT_DIR)}
    _ = run(["xmake", "-P", str(bench_dir), "-y"], env=base_env)
    bench = next((ROOT_DIR / "build").rglob("release/pppp_bench"))

    for isa in isas:
        env = {**base_env, "PPPP_ISA": isa}
        values_path = raw_dir / f"pppp-{isa}-values.json"
        _ = run([str(bench), "--values", str(values_path)], env=env)

        raw_path = raw_dir / f"pppp-{isa}.json"
        _ = run(
            [
                str(bench),
                f"--benchmark_out={raw_path}",
                "--benchmark_out_format=json",
                "--benchmark_format=json",
                "--benchmark_repetitions=1",
                f"--benchmark_min_time={BENCHMARK_MEASUREMENT_SECONDS}s",
                f"--benchmark_min_warmup_time={BENCHMARK_WARMUP_SECONDS}s",
            ],
            env=env,
        )

        values_document = json.loads(values_path.read_text())
        values = read_values(values_path)
        results = parse_google_benchmark(raw_path)
        actual = values_document.get("parser_backend", isa)
        write_document(
            normalized_dir / f"pppp-{isa}.json",
            "pppp",
            "cpp",
            values_document.get("version", "0.0.0"),
            f"pppp/{actual}",
            isa,
            values_document.get("parser_backend", actual),
            values_document.get("math_backend", actual),
            values,
            results,
            host_info(),
            {
                "build": "release",
                "warmup_seconds": BENCHMARK_WARMUP_SECONDS,
                "measurement_seconds": BENCHMARK_MEASUREMENT_SECONDS,
                "sample_size": 10,
                "framework": "Google Benchmark",
            },
        )


def rust_bench_name(operation: str, case_id: str) -> str:
    mode, map_id = case_id.split("/", 1)
    return f"{operation}_{mode}_{map_id.replace('-', '_')}"


def divan_names(cases: dict[str, Any]) -> list[tuple[str, str, str]]:
    rows: list[tuple[str, str, str]] = []
    for case in cases["cases"]:
        for operation in operation_for(case):
            if operation in {
                "osu_visibility",
                "osu_rate_visibility",
                "mania_rate",
                "taiko_mod_group",
                "catch_mod_group",
            }:
                rows.append(
                    (
                        operation,
                        f"{operation}_{case['mode']}_{case['id'].split('/', 1)[1].replace('-', '_')}",
                        case["id"],
                    )
                )
            else:
                rows.append(
                    (operation, rust_bench_name(operation, case["id"]), case["id"])
                )
    return rows


def divan_parse(text: str) -> tuple[float, int, int] | None:
    for line in reversed(text.splitlines()):
        if "│" not in line:
            continue
        parts = [part.strip() for part in line.split("│")]
        if len(parts) < 6:
            continue
        match = re.search(r"([0-9]+(?:\.[0-9]+)?)\s*(ns|µs|us|ms|s)\s*$", parts[0])
        if not match:
            continue
        median_match = re.search(r"([0-9]+(?:\.[0-9]+)?)\s*(ns|µs|us|ms|s)", parts[2])
        if not median_match:
            continue

        median = duration_to_ns(float(median_match.group(1)), median_match.group(2))
        sample_match = re.search(r"\d+", parts[4])
        iteration_match = re.search(r"\d+", parts[5])
        samples = int(sample_match.group(0)) if sample_match else 0
        iterations = int(iteration_match.group(0)) if iteration_match else 0
        return median, samples, iterations

    return None


def rust(cases: dict[str, Any]) -> None:
    rust_dir = BENCH_DIR / "rust"
    _ = run(["cargo", "bench", "--no-run"], cwd=rust_dir)
    bin_dir = rust_dir / "target/release/deps"
    candidates = [
        path
        for path in bin_dir.glob("bench-*")
        if path.is_file() and os.access(path, os.X_OK)
    ]
    if not candidates:
        raise SystemExit("cannot find the Divan benchmark binary")
    binary = max(candidates, key=lambda path: path.stat().st_mtime)

    values_path = raw_dir / "rosu-values.json"
    _ = run(
        [
            "cargo",
            "run",
            "--release",
            "--bin",
            "values",
            "--",
            "--values",
            str(values_path),
        ],
        cwd=rust_dir,
    )
    values_document = json.loads(values_path.read_text())
    values = read_values(values_path)

    results: list[dict[str, Any]] = []
    for operation, name, case_id in divan_names(cases):
        output = run(
            [
                str(binary),
                "--bench",
                f"bench::{name}",
                "--exact",
                "--color",
                "never",
                "--sample-count",
                str(RUST_SAMPLE_COUNT),
                "--min-time",
                str(BENCHMARK_MEASUREMENT_SECONDS),
            ]
        )
        parsed = divan_parse(output)
        if parsed is None:
            raise SystemExit(f"cannot parse Divan output for {name}")
        median, _samples, iterations = parsed
        results.append(
            {
                "case": case_id,
                "operation": operation,
                "ns": median,
                "iterations": iterations,
            }
        )

    write_document(
        normalized_dir / "rosu-pp.json",
        "rosu-pp",
        "rust",
        values_document.get("version", "4.0.1"),
        "rosu-pp/pp-update",
        "native",
        "native",
        "native",
        values,
        results,
        host_info(),
        {
            "build": "release",
            "warmup_seconds": None,
            "measurement_seconds": BENCHMARK_MEASUREMENT_SECONDS,
            "sample_size": RUST_SAMPLE_COUNT,
            "framework": "Divan",
        },
    )


def csharp_result_row(benchmark: dict[str, Any]) -> dict[str, Any] | None:
    title = benchmark.get("MethodTitle", "")
    parameters = benchmark.get("Parameters") or ""
    case_id = parameters.split("=", 1)[1] if "=" in parameters else None

    if title in {"Parse", "Difficulty", "Performance"}:
        if case_id is None:
            return None
        operation = title.lower()
    elif title == "Summary":
        if case_id is None:
            return None
        operation = "summary"
    elif title == "Visibility":
        if case_id is None:
            return None
        operation = "osu_visibility"
    elif title == "RateVisibility":
        if case_id is None:
            return None
        operation = "osu_rate_visibility"
    elif title == "Rates":
        if case_id is None:
            return None
        operation = "mania_rate"
    elif title == "ModGroups" and "Taiko" in benchmark.get("Type", ""):
        if case_id is None:
            return None
        operation = "taiko_mod_group"
    elif title == "ModGroups" and "Catch" in benchmark.get("Type", ""):
        if case_id is None:
            return None
        operation = "catch_mod_group"
    else:
        return None

    statistics = benchmark.get("Statistics") or {}
    value = statistics.get("Median", statistics.get("Mean"))
    if value is None:
        return None

    return {
        "case": case_id,
        "operation": operation,
        "ns": float(value),
        "iterations": int(statistics.get("N", 0)),
    }


def csharp() -> None:
    project = BENCH_DIR / "csharp"
    _ = run(["dotnet", "build", "-c", "Release"], cwd=project)
    assembly = project / "bin/Release/net10.0/Benchmarks.dll"

    values_path = raw_dir / "osu-values.json"
    _ = run(
        ["dotnet", "exec", str(assembly), "--values", str(values_path)],
        cwd=ROOT_DIR,
        env={"PPPP_BENCH_ROOT": str(ROOT_DIR)},
    )
    values_document = json.loads(values_path.read_text())
    values = read_values(values_path)

    artifacts = project / "BenchmarkDotNet.Artifacts"
    if artifacts.exists():
        _ = shutil.rmtree(artifacts)
    _ = run(
        ["dotnet", "exec", str(assembly), "--filter", "*"],
        cwd=project,
        env={
            "PPPP_BENCH_ROOT": str(ROOT_DIR),
            "PPPP_BENCH_WARMUP_COUNT": str(CSHARP_WARMUP_COUNT),
            "PPPP_BENCH_ITERATION_COUNT": str(CSHARP_ITERATION_COUNT),
            "PPPP_BENCH_ITERATION_TIME_MS": str(CSHARP_ITERATION_TIME_MS),
        },
    )

    results: list[dict[str, Any]] = []
    for path in sorted(artifacts.glob("results/*-full.json")):
        document = json.loads(path.read_text())
        for benchmark in document.get("Benchmarks", []):
            row = csharp_result_row(benchmark)
            if row is not None:
                results.append(row)

    write_document(
        normalized_dir / "osu.json",
        "osu",
        "csharp",
        values_document.get("version", "2026.730.0"),
        "osu",
        "native",
        "native",
        "native",
        values,
        results,
        host_info(),
        {
            "build": "release",
            "warmup_seconds": None,
            "warmup_count": CSHARP_WARMUP_COUNT,
            "measurement_seconds": BENCHMARK_MEASUREMENT_SECONDS,
            "sample_size": 10,
            "framework": "BenchmarkDotNet",
        },
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    _ = parser.add_argument("--isas", nargs="*", default=None)
    _ = parser.add_argument("--skip-cpp", action="store_true")
    _ = parser.add_argument("--skip-rust", action="store_true")
    _ = parser.add_argument("--skip-csharp", action="store_true")
    _ = parser.add_argument("--run-id", default=None)
    args = parser.parse_args()

    run_id = args.run_id or default_run_id()
    if not re.fullmatch(r"[A-Za-z0-9_.-]+", run_id):
        raise SystemExit("run id may only contain letters, numbers, ., _ and -")

    global raw_dir, normalized_dir
    run_dir = RESULTS_DIR / run_id
    raw_dir = run_dir / "raw"
    normalized_dir = run_dir / "normalized"
    _ = raw_dir.mkdir(parents=True, exist_ok=True)
    _ = normalized_dir.mkdir(parents=True, exist_ok=True)

    cases = load_cases()
    if not args.skip_cpp:
        cpp(args.isas or cpp_isas())
    if not args.skip_rust:
        rust(cases)
    if not args.skip_csharp:
        csharp()

    print(f"wrote {run_dir.relative_to(ROOT_DIR)}")


if __name__ == "__main__":
    main()
