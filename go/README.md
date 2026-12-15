# pp++ go bindings

Go bindings for [PerformancePoints++](../README.md). Requires Go 1.26 or newer.

## Install

```sh
go get github.com/7mochi/pppp/go
```

The native libraries for Windows, Linux and macOS are included in the module.

## Usage

```go
package main

import (
    "fmt"

    "github.com/7mochi/pppp/go"
)

func main() {
    beatmap, err := pppp.NewBeatmapFromFile("map.osu", pppp.ClientLazer) // or pppp.NewBeatmapFromBytes(data, pppp.ClientLazer)
    if err != nil {
        panic(err)
    }
    defer beatmap.Close()

    // "HDDT" is a mod specification, "DT:speed_change=1.4" sets options
    // pppp.NewModsFromLegacy(72, pppp.RulesetOsu) is stable's HDDT bitmask
    mods, err := pppp.NewModsFromSpec("HDDT")
    if err != nil {
        panic(err)
    }
    defer mods.Close()

    attributes, err := (pppp.Difficulty{Mods: mods}).Calculate(beatmap)
    if err != nil {
        panic(err)
    }
    osu := attributes.(*pppp.OsuDifficultyAttributes)

    performance, err := (pppp.Performance{
        Mods:     mods,
        MaxCombo: osu.MaxCombo,
        Accuracy: 0.9994,
        Statistics: map[pppp.HitResult]int32{
            pppp.HitResultGreat: 600,
            pppp.HitResultOk:    1,
        },
    }).Calculate(beatmap, attributes)
    if err != nil {
        panic(err)
    }

    total := performance.(*pppp.OsuPerformanceAttributes).Total
    fmt.Printf("%.2f* %.2fpp\n", osu.StarRating, total)

    // pppp.ParserBackend() and pppp.MathBackend() report the selected engines
}
```

## Build and test

```sh
just test-go           # Test the Go bindings
just format-go         # Format the Go sources
just check-go-format   # Check the Go formatting
just docs-go           # Generate Go documentation
```
