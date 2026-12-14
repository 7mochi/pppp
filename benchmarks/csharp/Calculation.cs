using System;
using System.Collections.Generic;
using System.IO;
using System.Text.Json;
using osu.Game.Beatmaps;
using osu.Game.Rulesets;
using osu.Game.Rulesets.Difficulty;
using osu.Game.Rulesets.Mods;
using osu.Game.Rulesets.Osu.Difficulty;
using osu.Game.Rulesets.Scoring;
using osu.Game.Scoring;

namespace Pppp.Benchmarks;

internal static class Calculation
{
    internal static double CalculateStars(DifficultyCalculator calculator, IEnumerable<Mod[]> combinations)
    {
        double last = 0.0;
        foreach (Mod[] mods in combinations)
            last = calculator.Calculate(mods).StarRating;

        return last;
    }

    internal static double CalculateSummary(DifficultyCalculator calculator)
    {
        DifficultyAttributes attributes = calculator.Calculate();
        GC.KeepAlive(attributes.MaxCombo);

        return attributes.StarRating;
    }
    internal static DifficultyAttributes CalculateDifficulty(Case benchmarkCase, Beatmap map, Mod[] mods)
    {
        Ruleset ruleset = Cases.RulesetFor(benchmarkCase);
        var working = new FlatWorkingBeatmap(map);

        return ruleset.CreateDifficultyCalculator(working).Calculate(mods);
    }

    internal static ScoreInfo MakeScore(Case benchmarkCase, Beatmap map, Mod[] mods,
                                        DifficultyAttributes difficulty)
    {
        Ruleset ruleset = Cases.RulesetFor(benchmarkCase);
        var working = new FlatWorkingBeatmap(map);
        int maxCombo = benchmarkCase.Score.MaxCombo ?? difficulty.MaxCombo;

        var score = new ScoreInfo((BeatmapInfo)working.BeatmapInfo, ruleset.RulesetInfo)
        {
            Mods = mods,
            MaxCombo = maxCombo,
            Accuracy = benchmarkCase.Score.Accuracy ?? 1.0,
            Statistics =
            {
                [HitResult.Miss] = benchmarkCase.Score.CountMiss,
                [HitResult.Meh] = benchmarkCase.Score.CountMeh,
                [HitResult.Ok] = benchmarkCase.Score.CountOk,
                [HitResult.Good] = benchmarkCase.Score.CountGood,
                [HitResult.Great] = benchmarkCase.Score.CountGreat,
                [HitResult.Perfect] = benchmarkCase.Score.CountPerfect,
                [HitResult.SmallTickMiss] = benchmarkCase.Score.CountSmallTickMiss,
                [HitResult.SmallTickHit] = benchmarkCase.Score.CountSmallTickHit,
                [HitResult.LargeTickMiss] = benchmarkCase.Score.CountLargeTickMiss,
                [HitResult.LargeTickHit] = benchmarkCase.Score.CountLargeTickHit,
                [HitResult.SliderTailHit] =
                    benchmarkCase.Score.CountSliderTailHit == 0 && difficulty is OsuDifficultyAttributes osu
                        ? osu.SliderCount
                        : benchmarkCase.Score.CountSliderTailHit,
            },
        };

        return score;
    }

    internal static Values Evaluate(Case benchmarkCase)
    {
        Beatmap map = Cases.Decode(Cases.ReadMap(benchmarkCase.Id));
        Mod[] mods = Cases.ParseModSpec(benchmarkCase.Mods, Cases.RulesetFor(benchmarkCase));
        DifficultyAttributes difficulty = CalculateDifficulty(benchmarkCase, map, mods);
        ScoreInfo score = MakeScore(benchmarkCase, map, mods, difficulty);
        PerformanceAttributes performance =
            Cases.RulesetFor(benchmarkCase).CreatePerformanceCalculator()!.Calculate(score, difficulty);

        return new Values
        {
            Id = benchmarkCase.Id,
            Stars = difficulty.StarRating,
            MaxCombo = difficulty.MaxCombo,
            Pp = performance.Total,
        };
    }

    internal static void WriteValues(string path)
    {
        var values = new ValuesResult();
        foreach (string id in Cases.AllCaseIds)
            values.Cases.Add(Evaluate(Cases.FindCase(id)));

        File.WriteAllText(path, JsonSerializer.Serialize(values,
            new JsonSerializerOptions { WriteIndented = true }));
    }
}
