from __future__ import annotations

from typing import Any, Literal, TypedDict

Library = Literal["pppp", "rosu-pp", "osu"]
Language = Literal["cpp", "rust", "csharp"]


class BenchmarkRow(TypedDict):
    case: str
    operation: str
    ns: float
    iterations: int


class HostInfo(TypedDict):
    cpu: str
    label: str
    logical_cores: int | None
    physical_cores: int | None
    os: str
    hostname: str
    kernel: str
    memory_bytes: int


class BenchmarkResult(TypedDict):
    schema_version: int
    library: Library
    language: Language
    version: str
    variant: str
    isa: str
    parser_backend: str
    math_backend: str
    host: HostInfo
    config: dict[str, Any]
    values: dict[str, Any]
    results: list[BenchmarkRow]
