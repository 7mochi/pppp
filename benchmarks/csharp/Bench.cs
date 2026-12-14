using System.Collections.Generic;
using System.Linq;
using BenchmarkDotNet.Attributes;
using osu.Game.Beatmaps;
using osu.Game.Rulesets;
using osu.Game.Rulesets.Difficulty;
using osu.Game.Rulesets.Mods;
using osu.Game.Scoring;

namespace Pppp.Benchmarks;

[JsonExporterAttribute.Full]
public class BenchmarkBeatmapParsing
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds;

    private byte[] bytes;

    [GlobalSetup]
    public void Setup() => bytes = Cases.ReadMap(CaseId);

    [Benchmark(Description = "parse")]
    public Beatmap Parse() => Cases.Decode(bytes);
}

[JsonExporterAttribute.Full]
public class BenchmarkDifficultyCalculation
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds;

    private Case benchmarkCase;
    private Beatmap map;
    private Mod[] mods;

    [GlobalSetup]
    public void Setup()
    {
        benchmarkCase = Cases.FindCase(CaseId);
        map = Cases.Decode(Cases.ReadMap(benchmarkCase.Id));
        mods = Cases.ParseModSpec(benchmarkCase.Mods, Cases.RulesetFor(benchmarkCase));
    }

    [Benchmark(Description = "difficulty")]
    public DifficultyAttributes Difficulty() => Calculation.CalculateDifficulty(benchmarkCase, map, mods);
}

[JsonExporterAttribute.Full]
public class BenchmarkPerformanceCalculation
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds;

    private Case benchmarkCase;
    private Beatmap map;
    private Mod[] mods;
    private DifficultyAttributes difficulty;
    private ScoreInfo score;

    [GlobalSetup]
    public void Setup()
    {
        benchmarkCase = Cases.FindCase(CaseId);
        map = Cases.Decode(Cases.ReadMap(benchmarkCase.Id));
        mods = Cases.ParseModSpec(benchmarkCase.Mods, Cases.RulesetFor(benchmarkCase));
        difficulty = Calculation.CalculateDifficulty(benchmarkCase, map, mods);
        score = Calculation.MakeScore(benchmarkCase, map, mods, difficulty);
    }

    [Benchmark(Description = "performance")]
    public PerformanceAttributes Performance()
    {
        Ruleset ruleset = Cases.RulesetFor(benchmarkCase);
        return ruleset.CreatePerformanceCalculator()!.Calculate(score, difficulty);
    }
}

[JsonExporterAttribute.Full]
public class BenchmarkSummaryCalculation
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds;

    private DifficultyCalculator calculator;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmarkCase = Cases.FindCase(CaseId);
        calculator = Cases.RulesetFor(benchmarkCase).CreateDifficultyCalculator(
            new FlatWorkingBeatmap(Cases.Decode(Cases.ReadMap(benchmarkCase.Id))));
    }

    [Benchmark(Description = "summary")]
    public double Summary() => Calculation.CalculateSummary(calculator);
}

[JsonExporterAttribute.Full]
public class BenchmarkOsuStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds.Where(id => id.StartsWith("osu/"));

    private DifficultyCalculator calculator;
    private Mod[][] visibility;
    private Mod[][] rateVisibility;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmarkCase = Cases.FindCase(CaseId);
        Ruleset ruleset = Cases.RulesetFor(benchmarkCase);
        calculator = Cases.RulesetFor(benchmarkCase).CreateDifficultyCalculator(
            new FlatWorkingBeatmap(Cases.Decode(Cases.ReadMap(benchmarkCase.Id))));
        visibility = new[] { "NM", "HD", "FL", "HD FL" }
            .Select(spec => Cases.ParseModSpec(spec, ruleset))
            .ToArray();
        var combinations = new List<Mod[]>();
        foreach (string rate in new[] { "NM", "DT", "HT" })
            foreach (string visual in new[] { "NM", "HD", "FL", "HD FL" })
                combinations.Add(Cases.ParseModSpec(rate == "NM" ? visual : rate + " " + visual, ruleset));
        rateVisibility = combinations.ToArray();
    }

    [Benchmark(Description = "osu_visibility")] public double Visibility() => Calculation.CalculateStars(calculator, visibility);
    [Benchmark(Description = "osu_rate_visibility")] public double RateVisibility() => Calculation.CalculateStars(calculator, rateVisibility);
}

[JsonExporterAttribute.Full]
public class BenchmarkManiaStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds.Where(id => id.StartsWith("mania/"));

    private DifficultyCalculator calculator;
    private Mod[][] rates;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmarkCase = Cases.FindCase(CaseId);
        Ruleset ruleset = Cases.RulesetFor(benchmarkCase);
        calculator = Cases.RulesetFor(benchmarkCase).CreateDifficultyCalculator(
            new FlatWorkingBeatmap(Cases.Decode(Cases.ReadMap(benchmarkCase.Id))));
        rates = new[] { "NM", "DT", "HT" }
            .Select(spec => Cases.ParseModSpec(spec, ruleset))
            .ToArray();
    }

    [Benchmark(Description = "mania_rate")] public double Rates() => Calculation.CalculateStars(calculator, rates);
}

[JsonExporterAttribute.Full]
public class BenchmarkTaikoStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds.Where(id => id.StartsWith("taiko/"));

    private DifficultyCalculator calculator;
    private Mod[][] groups;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmarkCase = Cases.FindCase(CaseId);
        Ruleset ruleset = Cases.RulesetFor(benchmarkCase);
        calculator = Cases.RulesetFor(benchmarkCase).CreateDifficultyCalculator(
            new FlatWorkingBeatmap(Cases.Decode(Cases.ReadMap(benchmarkCase.Id))));
        var combinations = new List<Mod[]>();
        foreach (string setting in new[] { "NM", "EZ", "HR" })
            foreach (string rate in new[] { "NM", "DT", "HT" })
                combinations.Add(Cases.ParseModSpec(setting == "NM" ? rate : setting + " " + rate,
                                                       ruleset));
        groups = combinations.ToArray();
    }

    [Benchmark(Description = "taiko_mod_group")] public double ModGroups() => Calculation.CalculateStars(calculator, groups);
}

[JsonExporterAttribute.Full]
public class BenchmarkCatchStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Cases.AllCaseIds.Where(id => id.StartsWith("catch/"));

    private DifficultyCalculator calculator;
    private Mod[][] groups;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmarkCase = Cases.FindCase(CaseId);
        Ruleset ruleset = Cases.RulesetFor(benchmarkCase);
        calculator = Cases.RulesetFor(benchmarkCase).CreateDifficultyCalculator(
            new FlatWorkingBeatmap(Cases.Decode(Cases.ReadMap(benchmarkCase.Id))));
        var combinations = new List<Mod[]>();
        foreach (string setting in new[] { "NM", "EZ", "HR" })
            foreach (string rate in new[] { "NM", "DT", "HT" })
                combinations.Add(Cases.ParseModSpec(setting == "NM" ? rate : setting + " " + rate,
                                                       ruleset));
        groups = combinations.ToArray();
    }

    [Benchmark(Description = "catch_mod_group")] public double ModGroups() => Calculation.CalculateStars(calculator, groups);
}
