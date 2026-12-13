# Charts

`plot_benchmarks.py` reads one run from `../results/<run-id>/normalized` and writes PNGs to `output/<run-id>/`.

- `parse.png`, `difficulty.png`, `performance.png`, `summary.png`: osu, taiko, catch and mania are shown separately. Each section uses the average of the two maps. Bars show how many times faster than osu.
- `star_ratings.png`: compares pp++ with rosu-pp and osu. pp++ calculates all ratings together. rosu-pp and osu calculate each mod combination separately.

Every figure includes the CPU, RAM, OS and kernel. NEON was not measured. It needs an arm64 or macOS machine.

```sh
uv run --no-sync python benchmarks/charts/plot_benchmarks.py
```
