# pp++ python bindings

Python bindings for [PerformancePoints++](../README.md). Requires Python 3.10 or newer.

## Install

PyPI publication is still pending. For now, build the wheel and install it:

```sh
just pack-python release   # Package both Python distributions
pip install dist/pppp_py-*.whl
```

## Usage

```python
from pppp import (
    Beatmap,
    Difficulty,
    HitResult,
    Performance,
    math_backend,
    parser_backend,
)

with Beatmap.from_file("map.osu") as beatmap:  # or Beatmap.from_bytes(data)
    # "HDDT" is a mod specification, "DT:speed_change=1.4" sets options
    # mods=72 is stable's HDDT bitmask
    attributes = Difficulty(mods="HDDT").calculate(beatmap)
    performance = Performance(
        mods="HDDT",
        max_combo=attributes.max_combo,
        accuracy=0.9994,
        statistics={HitResult.GREAT: 600, HitResult.OK: 1},
    ).calculate(beatmap, attributes)

print(f"{attributes.star_rating:.2f}* {performance.total:.2f}pp")

# parser_backend and math_backend report the selected engines
```

## Build and test

```sh
just venv                              # Create the project Python environment
just test-python                       # Test the Python bindings
just format-python                     # Format the Python sources
just check-python-format               # Check the Python formatting
just check-python                      # Check Python types
just pack-python release               # Package both Python distributions
just bump python [patch|minor|major]   # Bump and tag a release
just docs-python                       # Generate Python documentation
```
