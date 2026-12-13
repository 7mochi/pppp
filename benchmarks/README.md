# Benchmarks

Compares pp++ with [rosu-pp](https://github.com/MaxOhn/rosu-pp) and [ppy/osu](https://github.com/ppy/osu) on 20 maps per mode. The maps, mods and scores are in `cases.json`.

## Tests

| Test | What it does |
| --- | --- |
| `parse` | Reads the `.osu` file. |
| `difficulty` | Calculates the difficulty attributes. |
| `performance` | Calculates performance for the score in `cases.json`. |
| `summary` | Returns the star rating and maximum combo. |

The star rating tests are `osu_visibility`, `osu_rate_visibility`, `mania_rate`, `taiko_mod_group` and `catch_mod_group`. pp++ returns all ratings in one call. rosu-pp and osu calculate each mod combination separately.

## Maps

Each mode has 20 cases: 2 originals, 3 current ranked maps and 15 older ranked/loved maps. The older maps are v3, v6, v7, v8, v9, v10, v12 and v13. This covers both parsers.

The charts average every case in a mode. `cases.json` keeps each map separately.

## Run

```sh
nix develop
just venv
uv run --no-sync python benchmarks/run_benchmarks.py
uv run --no-sync python benchmarks/charts/plot_benchmarks.py
```

Use `--skip-cpp`, `--skip-rust`, `--skip-csharp` or `--isas` to run less.

Each run writes to `benchmarks/results/normalized`. Filenames include the hostname, so results from several machines can share the directory. Copy them there and rerun the chart script.

## Build

All runners use release builds:
- pp++ uses `-O3`, `-DNDEBUG` and LTO
- rosu-pp uses `opt-level = 3`, `lto = "fat"` and `codegen-units = 1`
- osu! uses a Release BenchmarkDotNet build.

Warmup is 0.005 seconds and each measurement is 0.02 seconds.
The C++ runner tests `scalar`, `sse2`, `ssse3`, `avx`, `avx2` and `avx512`. `PPPP_ISA` selects a compiled engine.

It doesn't emulate missing instructions. If a component has no engine with that name, it uses the best engine the CPU supports.
