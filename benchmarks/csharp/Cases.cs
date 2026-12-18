using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Serialization;
using osu.Game.Beatmaps;
using osu.Game.Beatmaps.Formats;
using osu.Game.Database;
using osu.Game.IO;
using osu.Game.Rulesets;
using osu.Game.Rulesets.Catch;
using osu.Game.Rulesets.Mania;
using osu.Game.Rulesets.Mods;
using osu.Game.Rulesets.Osu;
using osu.Game.Rulesets.Taiko;

namespace Pppp.Benchmarks;

internal sealed class Case
{
    [JsonPropertyName("id")] public string Id { get; set; }
    [JsonPropertyName("map")] public string Map { get; set; }
    [JsonPropertyName("ruleset")] public int Ruleset { get; set; }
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

internal sealed class ValuesResult
{
    [JsonPropertyName("schema_version")] public int SchemaVersion { get; set; } = 1;
    [JsonPropertyName("library")] public string Library { get; set; } = "osu";
    [JsonPropertyName("language")] public string Language { get; set; } = "csharp";
    [JsonPropertyName("version")] public string Version { get; set; } = "279e5bf01659a32c9878c9c3df4e9a19b927a713";
    [JsonPropertyName("cases")] public List<Values> Cases { get; set; } = new();
}

internal static class Cases
{
    private static readonly AssemblyRulesetStore _rulesets = CreateRulesets();
    private static readonly Dictionary<string, Case> _cases = LoadCases();

    internal static IEnumerable<string> AllCaseIds => _cases.Keys;

    private static AssemblyRulesetStore CreateRulesets()
    {
        _ = new OsuRuleset();
        _ = new TaikoRuleset();
        _ = new CatchRuleset();
        _ = new ManiaRuleset();
        var rulesets = new AssemblyRulesetStore();
        Decoder.RegisterDependencies(rulesets);

        return rulesets;
    }

    private static string RootDirectory()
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

    private static Dictionary<string, Case> LoadCases()
    {
        string path = Path.Combine(RootDirectory(), "benchmarks", "cases.json");
        CaseFile cases = JsonSerializer.Deserialize<CaseFile>(File.ReadAllText(path),
            new JsonSerializerOptions { PropertyNameCaseInsensitive = true })!;

        return cases.Cases.ToDictionary(c => c.Id, StringComparer.Ordinal);
    }

    internal static Case FindCase(string id)
    {
        if (!_cases.TryGetValue(id, out Case value))
            throw new ArgumentException("unknown case " + id);

        return value;
    }

    internal static byte[] ReadMap(string id)
    {
        Case benchmarkCase = FindCase(id);

        return File.ReadAllBytes(Path.Combine(RootDirectory(), benchmarkCase.Map));
    }

    internal static Ruleset RulesetFor(Case benchmarkCase)
    {
        RulesetInfo info = _rulesets.GetRuleset(benchmarkCase.Ruleset);
        if (info is null || !info.Available)
            throw new ArgumentException("no ruleset for " + benchmarkCase.Id);

        return info.CreateInstance();
    }

    internal static Mod[] ParseModSpec(string specification, Ruleset ruleset)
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

    internal static Beatmap Decode(byte[] bytes)
    {
        using var stream = new MemoryStream(bytes);
        using var reader = new LineBufferedReader(stream);

        return Decoder.GetDecoder<Beatmap>(reader).Decode(reader);
    }
}
