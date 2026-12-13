# PerformancePoints++

Calculate osu! difficulty and performance for all four gamemodes in standard C++98.

- All four gamemodes and all supported mods, matched against osu!lazer `2026.730.0`.
- Includes a C API, C# bindings and Python bindings.

## Build and test

The project uses [xmake](https://xmake.io). The `just` recipes wrap the common commands:

```sh
just build [mode]       # build the library (default: debug)
just test  [mode]       # build and run the C++98 and C API test suites
just venv               # create the Python tooling environment
just test-python        # test the Python bindings
just test-csharp        # test the C# bindings
just bump <core|python|csharp> [patch|minor|major]
just clean
```

Modes: `debug`, `releasedbg`, `minsizerel`, `release`.

The parser and math engines are compiled into the library. Select an engine with `PPPP_ISA` at runtime, or limit the compiled engines with `--pppp_isa=<engine>` at build time.

## Usage

```cpp
#include <pppp/pppp.h>

pppp::Beatmap beatmap;
pppp::Status status = beatmap.load_file("map.osu");    // or beatmap.load_buffer(data, size)
if (!status.ok()) { puts(status.message()); return 1; }

pppp::Mods mods;
if (!mods.parse("HDDT").ok()) return 1;                 // "DT:speed_change=1.4" for settings
// pppp::Mods::from_legacy(bits, pppp::RulesetId::OSU) for osu!stable's bitmask
// mods.push_back(pppp::MOD_HD) for a single mod

pppp::DifficultyRequest difficulty_request;
difficulty_request.beatmap = &beatmap;
difficulty_request.mods = &mods;
difficulty_request.ruleset = static_cast<pppp::RulesetId::Value>(beatmap.mode);

pppp::DifficultyResult diff_attrs;
if (!pppp::calculate_difficulty(difficulty_request, diff_attrs).ok()) return 1;
if (const pppp::osu::DifficultyAttributes* osu = diff_attrs.osu()) printf("aim %.2f\n", osu->aim_difficulty);

pppp::ScoreInfo score;
score.mods = mods;
score.statistics[pppp::HIT_RESULT_GREAT] = 600;
score.statistics[pppp::HIT_RESULT_OK] = 1;
score.max_combo = diff_attrs.max_combo();
score.accuracy = 0.9994;

pppp::PerformanceRequest performance_request;
performance_request.beatmap = &beatmap;
performance_request.difficulty = &diff_attrs;
performance_request.mods = &mods;
performance_request.score = &score;

pppp::PerformanceResult pp_attrs;
if (!pppp::calculate_performance(performance_request, pp_attrs).ok()) return 1;

printf("%.2f* %.2fpp\n", diff_attrs.star_rating(), pp_attrs.total());

// pppp::parser_backend() and pppp::math_backend() report the selected engines.
```

## Options

| xmake option | Default | What it does |
| --- | --- | --- |
| `--pppp_isa=auto\|scalar\|sse2\|ssse3\|avx2\|neon` | auto | selects the compiled parser/math engine ceiling |
| `--pppp_x86_avx2=y` | OFF | enables the 32-bit AVX2 parser |
| `--pppp_x86_baseline=sse2\|x87` | sse2 | selects the 32-bit x86 CPU baseline |
| `--pppp_legacy_windows=y` | OFF | builds for older Windows with a compatible MinGW toolchain |
| `--pppp_warnings_as_errors=y` | OFF | treats compiler warnings as errors |

Environment variables:

| Variable | Default | What it does |
| --- | --- | --- |
| `PPPP_ISA` | auto | selects `auto`, `scalar`, `sse2`, `ssse3`, `avx`, `avx2`, `avx512` or `neon` |
| `PPPP_LOGISTIC_REUSE` | 0 | set to `1` to reuse unchanged parts of logistic sums (not on x87) |

Parser order: AVX2, NEON, SSSE3, SSE2, scalar. Math uses the fastest available kernel. Unsupported requests fall back to the available kernels. The scalar setting leaves the compiler's CPU baseline unchanged. Results can differ between x87 and SSE2 or between compilers.

The x87 and legacy Windows build options are experimental.

For aarch64 NEON under qemu:

```sh
nix develop .#aarch64Cross
just test-aarch64 releasedbg
```

## Working on the project

Use the Nix development shell:

```sh
nix develop        # compilers, xmake, pkg-config, Python, .NET and pre-commit
just test          # build and run the C++98 and C API test suites
just test-python   # test the Python bindings
just test-csharp   # test the C# bindings
just check         # formatting, headers, and code checks
```

Formatting and file checks run through [pre-commit](https://pre-commit.com):

```sh
pre-commit run --all-files
```

The development shell provides `clang-format` and `nixfmt`. Outside it, the hooks use `nix develop`.

## Benchmarks

These charts compare pp++ with rosu-pp and osu. Results were measured on an Intel i5-11400 running NixOS 27.05. See [benchmarks/README.md](benchmarks/README.md) for the setup and commands.

![beatmap parsing](benchmarks/charts/output/20261212-193021-workstation/parse.png)
![difficulty calculation](benchmarks/charts/output/20261212-193021-workstation/difficulty.png)
![performance calculation](benchmarks/charts/output/20261212-193021-workstation/performance.png)
![difficulty summary](benchmarks/charts/output/20261212-193021-workstation/summary.png)
![star ratings](benchmarks/charts/output/20261212-193021-workstation/star_ratings.png)

## AI Disclaimer

The port was done with AI assistance (DeepSeek V4.1 Flash and Opus 5), working file by file against ppy/osu. I have gone through most of the code to check that it's correct and to fix what isn't. Not all of it though, some files have not been checked yet and I'm still working through the rest. If you find something, an issue is welcome.

If you would rather not use something written with AI assistance, there are other options for the same problem:

- [osu-native](https://github.com/minisbett/osu-native) with my bindings: [osu-native-py](https://github.com/7mochi/osu-native-py), [osu-native-go](https://github.com/7mochi/osu-native-go) and [osu-native-jar](https://github.com/7mochi/osu-native-jar).
- [rosu-pp](https://github.com/MaxOhn/rosu-pp) with [rosu-pp-py](https://github.com/MaxOhn/rosu-pp-py), [rosu-pp-ffi](https://github.com/MaxOhn/rosu-pp-ffi) and [rosu-pp-js](https://github.com/MaxOhn/rosu-pp-js).
