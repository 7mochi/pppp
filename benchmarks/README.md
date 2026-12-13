# Benchmarks

This folder compares pp++ with [rosu-pp](https://github.com/MaxOhn/rosu-pp) and [ppy/osu](https://github.com/ppy/osu) on two real beatmaps per mode. The maps, mods and scores are in `cases.json`.

## Tests

| Test | What it does |
| --- | --- |
| `parse` | Reads the `.osu` file. |
| `difficulty` | Calculates the difficulty attributes. |
| `performance` | Calculates performance for the score in `cases.json`. |
| `summary` | Returns the star rating and maximum combo. |

The star rating tests are `osu_visibility`, `osu_rate_visibility`, `mania_rate`, `taiko_mod_group` and `catch_mod_group`. pp++ exposes these as `Difficulty` methods that return all ratings together; rosu-pp and osu must calculate each mod combination separately.

## Maps

| Mode | Maps |
| --- | --- |
| osu | `re[in]flaw` (2785319), beatmap 801165 |
| taiko | `Inferno` (1028484), `E.T. (Nightcore Mix)` (v9) |
| catch | `trappola bewitching` (2118524), `World's End Dancehall` (v12) |
| mania | `Future Son` (1638954), `SAS, SSS, ASA, AAS` (keys_4_holds) |

The charts show the average of the two maps for each mode. The JSON keeps each map separately.

## Run

```sh
nix develop
just venv
uv run --no-sync python benchmarks/run_benchmarks.py
uv run --no-sync python benchmarks/charts/plot_benchmarks.py
```

Use `--skip-cpp`, `--skip-rust`, `--skip-csharp` or `--isas` to run less. `--run-id` is optional; the default includes the date and hostname. Each run writes to `benchmarks/results/<run-id>`; charts read the latest run by default.

## Build

All runners use release mode. 
- pp++ uses `-O3`, `-DNDEBUG` and LTO
- rosu-pp uses `opt-level = 3`, `lto = "fat"` and `codegen-units = 1`\
- osu! uses a Release BenchmarkDotNet build. 

Warmup is 0.01 seconds and each measurement is 0.05 seconds. 
The C++ runner tests `scalar`, `sse2`, `ssse3`, `avx`, `avx2` and `avx512`. `PPPP_ISA` selects a compiled engine. 

It doesn't emulate missing instructions. If a component has no engine with that name, it uses the best engine the CPU supports.
