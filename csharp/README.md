# pp++ C# bindings

C# bindings for [PerformancePoints++](../README.md).

## Install

```sh
dotnet add package pppp-dotnet
```

The package targets .NET Framework 2.0 and .NET Standard 2.0. Native libraries are included for Windows, Linux and macOS.

## Usage

```csharp
using System;
using Pppp;

using (Beatmap beatmap = Beatmap.FromFile("map.osu")) {  // or Beatmap.FromBytes(data)
    // "HDDT" is a mod specification; "DT:speed_change=1.4" sets options
    // LegacyMods.Hidden | LegacyMods.DoubleTime is stable's HDDT bitmask
    DifficultyAttributes attributes = new Difficulty { Mods = "HDDT" }.Calculate(beatmap);
    PerformanceAttributes performance = new Performance {
        Mods = "HDDT",
        MaxCombo = attributes.MaxCombo,
        Accuracy = 0.9994,
        Statistics = {
            { HitResult.Great, 600 },
            { HitResult.Ok, 1 },
        },
    }.Calculate(beatmap, attributes);

    Console.WriteLine("{0:0.00}* {1:0.00}pp", attributes.StarRating, performance.Total);

    // Backend.Parser and Backend.Math report the selected engines
}
```

## Build and test

```sh
just build-csharp                      # Build the C# bindings
just test-csharp                       # Test the C# bindings
just pack-csharp release               # Package the C# bindings
just bump csharp [patch|minor|major]   # Bump and tag a release
just docs-csharp                       # Generate C# documentation
```
