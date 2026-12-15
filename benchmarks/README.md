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

## Notes

- `rosu-pp` gives different values from osu for some cases.
- `rosu-pp` returns 0 pp for 18 mania cases in the performance benchmark.
- Catch does more work in pp++, which is why pp++ is slower than `rosu-pp`.

## Charts

`plot_benchmarks.py` reads `results/normalized` and writes PNGs to `output/`.

- `parse.png`, `difficulty.png`, `performance.png`, `summary.png`: osu, taiko, catch and mania are separate. Each chart averages all cases for the mode. Bars show the time compared with osu.
- `star_ratings.png`: compares pp++ with rosu-pp and osu. pp++ calculates all ratings in one call. rosu-pp and osu calculate each mod combination separately.

Figures show CPU, RAM, OS and kernel for every host. Labels use the host label or CPU name. NEON needs an arm64 or macOS machine.

## Run

```sh
nix develop
just venv
uv run --project python --no-sync python -m benchmarks.run_benchmarks
uv run --project python --no-sync python -m benchmarks.plot_benchmarks
```

Use `--skip-cpp`, `--skip-rust`, `--skip-csharp` or `--isas` to run less.

Each run writes to `benchmarks/results/normalized`. Filenames include the hostname, so results from several machines can share the directory. Copy them there and rerun the chart script.

Set `PPPP_BENCH_HOST` to name a machine on the chart. If it is unset, the chart uses the CPU name.

## Build

All runners use release builds:
- pp++ uses `-O3`, `-DNDEBUG` and LTO
- rosu-pp uses `opt-level = 3`, `lto = "fat"` and `codegen-units = 1`
- osu! uses a Release BenchmarkDotNet build.

Warmup is 0.005 seconds and each measurement is 0.02 seconds.
The C++ runner tests `scalar`, `sse2`, `ssse3`, `avx`, `avx2` and `avx512`. `PPPP_ISA` selects a compiled engine.

It doesn't emulate missing instructions. If a component has no engine with that name, it uses the best engine the CPU supports.
