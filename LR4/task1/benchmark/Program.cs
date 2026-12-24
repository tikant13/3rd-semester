// Оболочка для двух инструментов .NET. Запуск из этой папки: dotnet run -c Release
using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

[InProcess]
[IterationTime(250)]
[WarmupCount(2)]
[IterationCount(5)]
public class RaceBenchmarks
{
    const int Threads = 4;
    const int Steps = 1000;

    [DllImport("race_native", CallingConvention = CallingConvention.Cdecl)]
    static extern int runTest(int method, int count, int steps);

    static int Run(int method)
    {
        int length = runTest(method, Threads, Steps);
        if (length != Threads * Steps)
            throw new InvalidOperationException("Ошибка при выполнении кода C++.");
        return length;
    }

    [Benchmark(Baseline = true)] public int Mutex() => Run(0);
    [Benchmark] public int Semaphore() => Run(1);
    [Benchmark] public int Barrier() => Run(2);
    [Benchmark] public int SpinLock() => Run(3);
    [Benchmark] public int SpinWait() => Run(4);
    [Benchmark] public int Monitor() => Run(5);

    public static void Main()
    {
        string[] names = { "Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor" };
        Console.WriteLine($"Stopwatch. Потоков: {Threads}, записей на поток: {Steps}");
        for (int i = 0; i < names.Length; ++i)
        {
            Run(i);
            var timer = Stopwatch.StartNew();
            Run(i);
            timer.Stop();
            Console.WriteLine($"{names[i],-12} {timer.Elapsed.TotalMilliseconds:F6} мс");
        }
        BenchmarkRunner.Run<RaceBenchmarks>();
    }
}
