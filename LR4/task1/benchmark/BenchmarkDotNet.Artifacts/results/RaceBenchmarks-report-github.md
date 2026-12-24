```

BenchmarkDotNet v0.14.0, Ubuntu 26.04.1 LTS (Resolute Raccoon)
AMD Ryzen 7 7435H, 1 CPU, 16 logical and 8 physical cores
.NET SDK 10.0.116
  [Host] : .NET 10.0.16 (10.0.1626.57010), X64 RyuJIT AVX2

Job=InProcess  Toolchain=InProcessEmitToolchain  IterationCount=5  
IterationTime=250ms  WarmupCount=2  

```
| Method    | Mean        | Error      | StdDev    | Ratio | RatioSD |
|---------- |------------:|-----------:|----------:|------:|--------:|
| Mutex     |   160.80 μs |  13.774 μs |  3.577 μs |  1.00 |    0.03 |
| Semaphore |   432.62 μs |  18.223 μs |  4.733 μs |  2.69 |    0.06 |
| Barrier   | 5,828.75 μs | 321.992 μs | 83.620 μs | 36.26 |    0.87 |
| SpinLock  |   492.38 μs |  13.615 μs |  3.536 μs |  3.06 |    0.06 |
| SpinWait  |    95.85 μs |   6.810 μs |  1.054 μs |  0.60 |    0.01 |
| Monitor   |   423.73 μs |  11.367 μs |  2.952 μs |  2.64 |    0.06 |
