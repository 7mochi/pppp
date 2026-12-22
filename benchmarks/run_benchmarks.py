#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import platform
import re
import shutil
from collections.abc import Sequence
from typing import Any

from benchmarks.models import BenchmarkRow
from benchmarks.run_utils import (
    BENCH_DIR,
    NORMALIZED_DIR,
    RAW_DIR,
    ROOT_DIR,
    duration_to_ns,
    host_info,
    run,
    run_and_capture,
    write_benchmark_result,
)

_BENCHMARK_WARMUP_SECONDS = 0.005
_BENCHMARK_MEASUREMENT_SECONDS = 0.02

_TIME_PATTERN = re.compile(r"([\d.]+)\s*(ns|µs|us|ms|s)")
_BENCH_LINE_PATTERN = re.compile(r"^\s*[├└╰]─\s*(\S+)\s+(.*)")
_COLUMN_SPLIT_PATTERN = re.compile(r"\s*│\s*")


def _cpp_isas() -> tuple[str, ...]:
    machine = platform.machine().lower()
    if machine in {"x86_64", "amd64"}:
        return ("scalar", "sse2", "ssse3", "avx", "avx2", "avx512")
    if machine in {"aarch64", "arm64"}:
        return ("scalar", "neon")

    return ("scalar",)


def _parse_cpp_benchmark(text: str) -> list[BenchmarkRow]:
    document = json.loads(text)
    rows: list[BenchmarkRow] = []
    for benchmark in document["benchmarks"]:
        if benchmark.get("skipped", False) or benchmark.get("error_occurred", False):
            continue
        if not all(key in benchmark for key in ("real_time", "time_unit")):
            continue

        name = benchmark["name"].split("/min_time:", 1)[0]
        parts = name.split("/")
        if len(parts) < 2:
            continue

        rows.append(
            {
                "case": "/".join(parts[1:]),
                "operation": parts[0],
                "ns": duration_to_ns(
                    float(benchmark["real_time"]), benchmark["time_unit"]
                ),
                "iterations": int(benchmark.get("iterations", 0)),
            }
        )

    return rows


def _parse_rust_benchmark(text: str) -> list[BenchmarkRow]:
    rows: list[BenchmarkRow] = []
    for line in text.splitlines():
        match = _BENCH_LINE_PATTERN.match(line)
        if not match:
            continue

        columns = _COLUMN_SPLIT_PATTERN.split(match.group(2))
        if len(columns) < 6:
            continue

        median = _parse_time(columns[2])
        iterations = int(columns[5])
        if median is None:
            continue

        operation, case_id = match.group(1).split("/", 1)
        rows.append(
            {
                "case": case_id,
                "operation": operation,
                "ns": median,
                "iterations": iterations,
            }
        )

    return rows


def _parse_csharp_benchmark(text: str) -> list[BenchmarkRow]:
    document = json.loads(text)
    rows: list[BenchmarkRow] = []
    for benchmark in document["Benchmarks"]:
        parameters = benchmark["Parameters"]
        statistics = benchmark["Statistics"]
        case_id = parameters.split("=", 1)[1]
        rows.append(
            {
                "case": case_id,
                "operation": benchmark["MethodTitle"].lower(),
                "ns": float(statistics["Mean"]),
                "iterations": int(statistics["N"]),
            }
        )

    return rows


def _cpp(isas: Sequence[str]) -> None:
    run(["just", "build-cpp-benchmark", "release"])

    bench = next((ROOT_DIR / "build").rglob("release/pppp_bench"))
    base_env = {"PPPP_BENCH_ROOT": str(ROOT_DIR)}
    host = host_info()
    hostname = host["hostname"]

    for isa in isas:
        env = {**base_env, "PPPP_ISA": isa}
        values_path = RAW_DIR / f"pppp-{isa}-{hostname}-values.json"
        run([str(bench), "--values", str(values_path)], env=env)

        raw_path = RAW_DIR / f"pppp-{isa}-{hostname}.json"
        run(
            [
                str(bench),
                f"--benchmark_out={raw_path}",
                "--benchmark_out_format=json",
                "--benchmark_format=json",
                "--benchmark_repetitions=1",
                f"--benchmark_min_time={_BENCHMARK_MEASUREMENT_SECONDS}s",
                f"--benchmark_min_warmup_time={_BENCHMARK_WARMUP_SECONDS}s",
            ],
            env=env,
        )

        values_document = json.loads(values_path.read_text())
        parser = values_document["parser_backend"]

        write_benchmark_result(
            path=NORMALIZED_DIR / f"pppp-{isa}-{hostname}.json",
            library="pppp",
            language="cpp",
            version=values_document["version"],
            variant=f"pppp/{parser}",
            isa=isa,
            parser_backend=parser,
            math_backend=values_document["math_backend"],
            values=_read_case_values(values_document),
            results=_parse_cpp_benchmark(raw_path.read_text()),
            host=host,
            config={
                "build": "release",
                "warmup_seconds": _BENCHMARK_WARMUP_SECONDS,
                "measurement_seconds": _BENCHMARK_MEASUREMENT_SECONDS,
                "sample_size": 10,
                "framework": "Google Benchmark",
            },
        )


def _rust() -> None:
    sample_count = 3
    rust_dir = BENCH_DIR / "rust"
    run(["cargo", "build", "--release", "--bins"], cwd=rust_dir)

    binary = rust_dir / "target/release/bench"
    if not binary.is_file():
        raise SystemExit("cannot find the Divan benchmark binary")
    host = host_info()
    hostname = host["hostname"]

    values_path = RAW_DIR / f"rosu-values-{hostname}.json"
    run(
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
    output = run_and_capture(
        [
            str(binary),
            "--bench",
            "bench",
            "--color",
            "never",
            "--sample-count",
            str(sample_count),
            "--min-time",
            str(_BENCHMARK_MEASUREMENT_SECONDS),
        ]
    )

    write_benchmark_result(
        path=NORMALIZED_DIR / f"rosu-pp-{hostname}.json",
        library="rosu-pp",
        language="rust",
        version=values_document["version"],
        variant="akatsuki-pp-rs/vanilla",
        isa="native",
        parser_backend="native",
        math_backend="native",
        values=_read_case_values(values_document),
        results=_parse_rust_benchmark(output),
        host=host,
        config={
            "build": "release",
            "warmup_seconds": None,
            "measurement_seconds": _BENCHMARK_MEASUREMENT_SECONDS,
            "sample_size": sample_count,
            "framework": "Divan",
        },
    )


def _csharp() -> None:
    warmup_count = 1
    iteration_count = 1
    iteration_time_ms = int(_BENCHMARK_MEASUREMENT_SECONDS * 1000)

    project = BENCH_DIR / "csharp"
    run(["dotnet", "build", "-c", "Release"], cwd=project)

    assembly = project / "bin/Release/net10.0/Benchmarks.dll"
    host = host_info()
    hostname = host["hostname"]

    values_path = RAW_DIR / f"osu-values-{hostname}.json"
    run(
        ["dotnet", "exec", str(assembly), "--values", str(values_path)],
        cwd=ROOT_DIR,
        env={"PPPP_BENCH_ROOT": str(ROOT_DIR)},
    )
    values_document = json.loads(values_path.read_text())

    artifacts = project / "BenchmarkDotNet.Artifacts"
    if artifacts.exists():
        shutil.rmtree(artifacts)

    run(
        ["dotnet", "exec", str(assembly), "--filter", "*"],
        cwd=project,
        env={
            "PPPP_BENCH_ROOT": str(ROOT_DIR),
            "PPPP_BENCH_WARMUP_COUNT": str(warmup_count),
            "PPPP_BENCH_ITERATION_COUNT": str(iteration_count),
            "PPPP_BENCH_ITERATION_TIME_MS": str(iteration_time_ms),
        },
    )

    results = []
    for path in sorted(artifacts.glob("results/*-full.json")):
        results.extend(_parse_csharp_benchmark(path.read_text()))

    write_benchmark_result(
        path=NORMALIZED_DIR / f"osu-{hostname}.json",
        library="osu",
        language="csharp",
        version=values_document["version"],
        variant="osu",
        isa="native",
        parser_backend="native",
        math_backend="native",
        values=_read_case_values(values_document),
        results=results,
        host=host,
        config={
            "build": "release",
            "warmup_seconds": None,
            "warmup_count": warmup_count,
            "measurement_seconds": _BENCHMARK_MEASUREMENT_SECONDS,
            "sample_size": 10,
            "framework": "BenchmarkDotNet",
        },
    )


def _parse_time(value: str) -> float | None:
    match = _TIME_PATTERN.match(value.strip())
    if not match:
        return None

    return duration_to_ns(float(match.group(1)), match.group(2))


def _read_case_values(document: dict[str, Any]) -> dict[str, Any]:
    return {
        row["id"]: {key: row[key] for key in ("stars", "max_combo", "pp")}
        for row in document["cases"]
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    _ = parser.add_argument("--isas", nargs="*", default=None)
    _ = parser.add_argument("--skip-cpp", action="store_true")
    _ = parser.add_argument("--skip-rust", action="store_true")
    _ = parser.add_argument("--skip-csharp", action="store_true")
    args = parser.parse_args()

    RAW_DIR.mkdir(parents=True, exist_ok=True)
    NORMALIZED_DIR.mkdir(parents=True, exist_ok=True)

    if not args.skip_cpp:
        _cpp(args.isas or _cpp_isas())
    if not args.skip_rust:
        _rust()
    if not args.skip_csharp:
        _csharp()

    print(f"wrote {NORMALIZED_DIR.relative_to(ROOT_DIR)}")


if __name__ == "__main__":
    main()
