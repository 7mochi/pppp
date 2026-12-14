using System;
using BenchmarkDotNet.Configs;
using BenchmarkDotNet.Jobs;
using BenchmarkDotNet.Running;
using Perfolizer.Horology;

namespace Pppp.Benchmarks;

internal static class Program
{
    private static int Main(string[] args)
    {
        if (args.Length == 2 && args[0] == "--values")
        {
            Calculation.WriteValues(args[1]);
            return 0;
        }

        var config = DefaultConfig.Instance
            .AddJob(Job.Default
                .WithWarmupCount(int.Parse(Environment.GetEnvironmentVariable("PPPP_BENCH_WARMUP_COUNT")!))
                .WithIterationCount(
                    int.Parse(Environment.GetEnvironmentVariable("PPPP_BENCH_ITERATION_COUNT")!))
                .WithMinIterationTime(TimeInterval.FromMilliseconds(
                    int.Parse(Environment.GetEnvironmentVariable("PPPP_BENCH_ITERATION_TIME_MS")!))));

        BenchmarkSwitcher
            .FromAssembly(typeof(Program).Assembly)
            .Run(args, config);

        return 0;
    }
}
