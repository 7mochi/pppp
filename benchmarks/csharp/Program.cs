using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Serialization;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Configs;
using BenchmarkDotNet.Jobs;
using BenchmarkDotNet.Running;
using Perfolizer.Horology;
using osu.Game.Beatmaps;
using osu.Game.Beatmaps.Formats;
using osu.Game.Database;
using osu.Game.IO;
using osu.Game.Rulesets;
using osu.Game.Rulesets.Catch;
using osu.Game.Rulesets.Difficulty;
using osu.Game.Rulesets.Mania;
using osu.Game.Rulesets.Mods;
using osu.Game.Rulesets.Osu;
using osu.Game.Rulesets.Osu.Difficulty;
using osu.Game.Rulesets.Scoring;
using osu.Game.Rulesets.Taiko;
using osu.Game.Scoring;

namespace Pppp.Benchmarks;

internal static class Program
{
    private static int Main(string[] args)
    {
        if (args.Length == 2 && args[0] == "--values")
        {
            Runner.WriteValues(args[1]);
            return 0;
        }

        var config = DefaultConfig.Instance
            .WithOption(ConfigOptions.DisableOptimizationsValidator, true)
            .AddJob(Job.Default
                .WithWarmupCount(EnvInt("PPPP_BENCH_WARMUP_COUNT", 1))
                .WithIterationCount(EnvInt("PPPP_BENCH_ITERATION_COUNT", 1))
                .WithMinIterationTime(TimeInterval.FromMilliseconds(
                    EnvInt("PPPP_BENCH_ITERATION_TIME_MS", 20))));

        BenchmarkSwitcher
            .FromAssembly(typeof(Program).Assembly)
            .Run(args, config);
        return 0;
    }

    private static int EnvInt(string name, int fallback)
    {
        string value = Environment.GetEnvironmentVariable(name);
        return int.TryParse(value, out int parsed) ? parsed : fallback;
    }
}

internal sealed class Case
{
    [JsonPropertyName("id")] public string Id { get; set; }
    [JsonPropertyName("map")] public string Map { get; set; }
    [JsonPropertyName("ruleset")] public int Ruleset { get; set; }
    [JsonPropertyName("mode")] public string Mode { get; set; }
    [JsonPropertyName("mods")] public string Mods { get; set; }
    [JsonPropertyName("score")] public ScoreSettings Score { get; set; } = new();
}

internal sealed class ScoreSettings
{
    [JsonPropertyName("count_miss")] public int CountMiss { get; set; }
    [JsonPropertyName("count_meh")] public int CountMeh { get; set; }
    [JsonPropertyName("count_ok")] public int CountOk { get; set; }
    [JsonPropertyName("count_good")] public int CountGood { get; set; }
    [JsonPropertyName("count_great")] public int CountGreat { get; set; }
    [JsonPropertyName("count_perfect")] public int CountPerfect { get; set; }
    [JsonPropertyName("count_small_tick_miss")] public int CountSmallTickMiss { get; set; }
    [JsonPropertyName("count_small_tick_hit")] public int CountSmallTickHit { get; set; }
    [JsonPropertyName("count_large_tick_miss")] public int CountLargeTickMiss { get; set; }
    [JsonPropertyName("count_large_tick_hit")] public int CountLargeTickHit { get; set; }
    [JsonPropertyName("count_slider_tail_hit")] public int CountSliderTailHit { get; set; }
    [JsonPropertyName("max_combo")] public int? MaxCombo { get; set; }
    [JsonPropertyName("accuracy")] public double? Accuracy { get; set; }
}

internal sealed class CaseFile
{
    [JsonPropertyName("cases")] public List<Case> Cases { get; set; } = new();
}

internal sealed class Values
{
    [JsonPropertyName("id")] public string Id { get; set; }
    [JsonPropertyName("stars")] public double Stars { get; set; }
    [JsonPropertyName("max_combo")] public int MaxCombo { get; set; }
    [JsonPropertyName("pp")] public double Pp { get; set; }
}

internal sealed class ValuesDocument
{
    [JsonPropertyName("schema_version")] public int SchemaVersion { get; set; } = 1;
    [JsonPropertyName("library")] public string Library { get; set; } = "osu";
    [JsonPropertyName("language")] public string Language { get; set; } = "csharp";
    [JsonPropertyName("version")] public string Version { get; set; } = "2026.730.0";
    [JsonPropertyName("cases")] public List<Values> Cases { get; set; } = new();
}

internal static class Runner
{
    private static readonly AssemblyRulesetStore Rulesets = create_rulesets();
    private static readonly Dictionary<string, Case> Cases = load_cases();

    internal static IEnumerable<string> AllCaseIds => Cases.Keys;

    private static AssemblyRulesetStore create_rulesets()
    {
        _ = new OsuRuleset();
        _ = new TaikoRuleset();
        _ = new CatchRuleset();
        _ = new ManiaRuleset();
        var rulesets = new AssemblyRulesetStore();
        Decoder.RegisterDependencies(rulesets);
        return rulesets;
    }

    private static string root_directory()
    {
        string root = Environment.GetEnvironmentVariable("PPPP_BENCH_ROOT");
        if (!string.IsNullOrEmpty(root))
            return root;

        for (DirectoryInfo directory = new DirectoryInfo(AppContext.BaseDirectory);
             directory is not null;
             directory = directory.Parent)
        {
            if (File.Exists(Path.Combine(directory.FullName, "benchmarks", "cases.json")))
                return directory.FullName;
        }

        return Directory.GetCurrentDirectory();
    }

    private static Dictionary<string, Case> load_cases()
    {
        string path = Path.Combine(root_directory(), "benchmarks", "cases.json");
        CaseFile cases = JsonSerializer.Deserialize<CaseFile>(File.ReadAllText(path),
            new JsonSerializerOptions { PropertyNameCaseInsensitive = true })!;
        return cases.Cases.ToDictionary(c => c.Id, StringComparer.Ordinal);
    }

    internal static Case find_case(string id)
    {
        if (!Cases.TryGetValue(id, out Case value))
            throw new ArgumentException("unknown case " + id);

        return value;
    }

    internal static byte[] read_map(string id)
    {
        Case benchmark_case = find_case(id);
        return File.ReadAllBytes(Path.Combine(root_directory(), benchmark_case.Map));
    }

    internal static Ruleset ruleset_for(Case benchmark_case)
    {
        RulesetInfo info = Rulesets.GetRuleset(benchmark_case.Ruleset);
        if (info is null || !info.Available)
            throw new ArgumentException("no ruleset for " + benchmark_case.Id);

        return info.CreateInstance();
    }

    internal static Mod[] parse_mod_spec(string specification, Ruleset ruleset)
    {
        if (string.IsNullOrWhiteSpace(specification) || specification == "NM")
            return Array.Empty<Mod>();

        return specification
            .Split(new[] { ',', ' ' }, StringSplitOptions.RemoveEmptyEntries)
            .Select(acronym =>
            {
                if (acronym == "NM")
                    return null;

                var mod = ruleset.AllMods.FirstOrDefault(m => m.Acronym == acronym);
                if (mod is null)
                    throw new InvalidOperationException("unknown mod acronym: " + acronym);
                return mod.CreateInstance();
            })
            .Where(mod => mod is not null)
            .ToArray();
    }

    internal static Mod[] parse_mods(Case benchmark_case, Ruleset ruleset)
    {
        return parse_mod_spec(benchmark_case.Mods, ruleset);
    }

    internal static DifficultyCalculator create_calculator(Case benchmark_case, Beatmap map)
    {
        return ruleset_for(benchmark_case).CreateDifficultyCalculator(new FlatWorkingBeatmap(map));
    }

    internal static double calculate_stars(DifficultyCalculator calculator, IEnumerable<Mod[]> combinations)
    {
        double last = 0.0;
        foreach (Mod[] mods in combinations)
            last = calculator.Calculate(mods).StarRating;

        return last;
    }

    internal static double calculate_summary(DifficultyCalculator calculator)
    {
        DifficultyAttributes attributes = calculator.Calculate();
        GC.KeepAlive(attributes.MaxCombo);
        return attributes.StarRating;
    }

    internal static Beatmap decode(byte[] bytes)
    {
        using var stream = new MemoryStream(bytes);
        using var reader = new LineBufferedReader(stream);
        return Decoder.GetDecoder<Beatmap>(reader).Decode(reader);
    }

    internal static Beatmap decode(Case benchmark_case)
    {
        return decode(read_map(benchmark_case.Id));
    }

    internal static DifficultyAttributes calculate_difficulty(Case benchmark_case, Beatmap map, Mod[] mods)
    {
        Ruleset ruleset = ruleset_for(benchmark_case);
        var working = new FlatWorkingBeatmap(map);
        return ruleset.CreateDifficultyCalculator(working).Calculate(mods);
    }

    internal static ScoreInfo make_score(Case benchmark_case, Beatmap map, Mod[] mods,
                                        DifficultyAttributes difficulty)
    {
        Ruleset ruleset = ruleset_for(benchmark_case);
        var working = new FlatWorkingBeatmap(map);
        int max_combo = benchmark_case.Score.MaxCombo ?? difficulty.MaxCombo;

        var score = new ScoreInfo((BeatmapInfo)working.BeatmapInfo, ruleset.RulesetInfo)
        {
            Mods = mods,
            MaxCombo = max_combo,
            Accuracy = benchmark_case.Score.Accuracy ?? 1.0,
            Statistics =
            {
                [HitResult.Miss] = benchmark_case.Score.CountMiss,
                [HitResult.Meh] = benchmark_case.Score.CountMeh,
                [HitResult.Ok] = benchmark_case.Score.CountOk,
                [HitResult.Good] = benchmark_case.Score.CountGood,
                [HitResult.Great] = benchmark_case.Score.CountGreat,
                [HitResult.Perfect] = benchmark_case.Score.CountPerfect,
                [HitResult.SmallTickMiss] = benchmark_case.Score.CountSmallTickMiss,
                [HitResult.SmallTickHit] = benchmark_case.Score.CountSmallTickHit,
                [HitResult.LargeTickMiss] = benchmark_case.Score.CountLargeTickMiss,
                [HitResult.LargeTickHit] = benchmark_case.Score.CountLargeTickHit,
                [HitResult.SliderTailHit] =
                    benchmark_case.Score.CountSliderTailHit == 0 && difficulty is OsuDifficultyAttributes osu
                        ? osu.SliderCount
                        : benchmark_case.Score.CountSliderTailHit,
            },
        };

        return score;
    }

    internal static PerformanceAttributes calculate_performance(Case benchmark_case, Beatmap map, Mod[] mods,
                                                                 DifficultyAttributes difficulty,
                                                                 ScoreInfo score)
    {
        Ruleset ruleset = ruleset_for(benchmark_case);
        return ruleset.CreatePerformanceCalculator()!.Calculate(score, difficulty);
    }

    internal static Values evaluate(Case benchmark_case)
    {
        Beatmap map = decode(benchmark_case);
        Mod[] mods = parse_mods(benchmark_case, ruleset_for(benchmark_case));
        DifficultyAttributes difficulty = calculate_difficulty(benchmark_case, map, mods);
        ScoreInfo score = make_score(benchmark_case, map, mods, difficulty);
        PerformanceAttributes performance = calculate_performance(benchmark_case, map, mods, difficulty, score);

        return new Values
        {
            Id = benchmark_case.Id,
            Stars = difficulty.StarRating,
            MaxCombo = difficulty.MaxCombo,
            Pp = performance.Total,
        };
    }

    internal static void WriteValues(string path)
    {
        var document = new ValuesDocument();
        foreach (string id in Cases.Keys)
            document.Cases.Add(evaluate(find_case(id)));

        File.WriteAllText(path, JsonSerializer.Serialize(document,
            new JsonSerializerOptions { WriteIndented = true }));
    }
}

[JsonExporterAttribute.Full]
public class BenchmarkBeatmapParsing
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds;

    private byte[] bytes;

    [GlobalSetup]
    public void Setup() => bytes = Runner.read_map(CaseId);

    [Benchmark]
    public Beatmap Parse() => Runner.decode(bytes);
}

[JsonExporterAttribute.Full]
public class BenchmarkDifficultyCalculation
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds;

    private Case benchmark_case;
    private Beatmap map;
    private Mod[] mods;

    [GlobalSetup]
    public void Setup()
    {
        benchmark_case = Runner.find_case(CaseId);
        map = Runner.decode(benchmark_case);
        mods = Runner.parse_mods(benchmark_case, Runner.ruleset_for(benchmark_case));
    }

    [Benchmark]
    public DifficultyAttributes Difficulty() => Runner.calculate_difficulty(benchmark_case, map, mods);
}

[JsonExporterAttribute.Full]
public class BenchmarkPerformanceCalculation
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds;

    private Case benchmark_case;
    private Beatmap map;
    private Mod[] mods;
    private DifficultyAttributes difficulty;
    private ScoreInfo score;

    [GlobalSetup]
    public void Setup()
    {
        benchmark_case = Runner.find_case(CaseId);
        map = Runner.decode(benchmark_case);
        mods = Runner.parse_mods(benchmark_case, Runner.ruleset_for(benchmark_case));
        difficulty = Runner.calculate_difficulty(benchmark_case, map, mods);
        score = Runner.make_score(benchmark_case, map, mods, difficulty);
    }

    [Benchmark]
    public PerformanceAttributes Performance() =>
        Runner.calculate_performance(benchmark_case, map, mods, difficulty, score);
}

[JsonExporterAttribute.Full]
public class BenchmarkSummaryCalculation
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds;

    private DifficultyCalculator calculator;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmark_case = Runner.find_case(CaseId);
        calculator = Runner.create_calculator(benchmark_case, Runner.decode(benchmark_case));
    }

    [Benchmark]
    public double Summary() => Runner.calculate_summary(calculator);
}

[JsonExporterAttribute.Full]
public class BenchmarkOsuStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds.Where(id => id.StartsWith("osu/"));

    private DifficultyCalculator calculator;
    private Mod[][] visibility;
    private Mod[][] rateVisibility;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmark_case = Runner.find_case(CaseId);
        Ruleset ruleset = Runner.ruleset_for(benchmark_case);
        calculator = Runner.create_calculator(benchmark_case, Runner.decode(benchmark_case));
        visibility = new[] { "NM", "HD", "FL", "HD FL" }
            .Select(spec => Runner.parse_mod_spec(spec, ruleset))
            .ToArray();
        var combinations = new List<Mod[]>();
        foreach (string rate in new[] { "NM", "DT", "HT" })
            foreach (string visual in new[] { "NM", "HD", "FL", "HD FL" })
                combinations.Add(Runner.parse_mod_spec(rate == "NM" ? visual : rate + " " + visual, ruleset));
        rateVisibility = combinations.ToArray();
    }

    [Benchmark] public double Visibility() => Runner.calculate_stars(calculator, visibility);
    [Benchmark] public double RateVisibility() => Runner.calculate_stars(calculator, rateVisibility);
}

[JsonExporterAttribute.Full]
public class BenchmarkManiaStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds.Where(id => id.StartsWith("mania/"));

    private DifficultyCalculator calculator;
    private Mod[][] rates;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmark_case = Runner.find_case(CaseId);
        Ruleset ruleset = Runner.ruleset_for(benchmark_case);
        calculator = Runner.create_calculator(benchmark_case, Runner.decode(benchmark_case));
        rates = new[] { "NM", "DT", "HT" }
            .Select(spec => Runner.parse_mod_spec(spec, ruleset))
            .ToArray();
    }

    [Benchmark] public double Rates() => Runner.calculate_stars(calculator, rates);
}

[JsonExporterAttribute.Full]
public class BenchmarkTaikoStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds.Where(id => id.StartsWith("taiko/"));

    private DifficultyCalculator calculator;
    private Mod[][] groups;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmark_case = Runner.find_case(CaseId);
        Ruleset ruleset = Runner.ruleset_for(benchmark_case);
        calculator = Runner.create_calculator(benchmark_case, Runner.decode(benchmark_case));
        var combinations = new List<Mod[]>();
        foreach (string setting in new[] { "NM", "EZ", "HR" })
            foreach (string rate in new[] { "NM", "DT", "HT" })
                combinations.Add(Runner.parse_mod_spec(setting == "NM" ? rate : setting + " " + rate,
                                                       ruleset));
        groups = combinations.ToArray();
    }

    [Benchmark] public double ModGroups() => Runner.calculate_stars(calculator, groups);
}

[JsonExporterAttribute.Full]
public class BenchmarkCatchStarRatings
{
    [ParamsSource(nameof(CaseIds))]
    public string CaseId { get; set; }

    public static IEnumerable<string> CaseIds => Runner.AllCaseIds.Where(id => id.StartsWith("catch/"));

    private DifficultyCalculator calculator;
    private Mod[][] groups;

    [GlobalSetup]
    public void Setup()
    {
        Case benchmark_case = Runner.find_case(CaseId);
        Ruleset ruleset = Runner.ruleset_for(benchmark_case);
        calculator = Runner.create_calculator(benchmark_case, Runner.decode(benchmark_case));
        var combinations = new List<Mod[]>();
        foreach (string setting in new[] { "NM", "EZ", "HR" })
            foreach (string rate in new[] { "NM", "DT", "HT" })
                combinations.Add(Runner.parse_mod_spec(setting == "NM" ? rate : setting + " " + rate,
                                                       ruleset));
        groups = combinations.ToArray();
    }

    [Benchmark] public double ModGroups() => Runner.calculate_stars(calculator, groups);
}
