# Charts

`plot_benchmarks.py` reads `../results/normalized` and writes PNGs to `output/`.

- `parse.png`, `difficulty.png`, `performance.png`, `summary.png`: osu, taiko, catch and mania are separate. Each chart averages all cases for the mode. Bars show the time compared with osu.
- `star_ratings.png`: compares pp++ with rosu-pp and osu. pp++ calculates all ratings in one call. rosu-pp and osu calculate each mod combination separately.

Figures show CPU, RAM, OS and kernel for every host. Labels include the hostname. NEON needs an arm64 or macOS machine.

```sh
uv run --no-sync python benchmarks/charts/plot_benchmarks.py
```
