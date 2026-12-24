// ЛР4, задание 1: замер примитивов через Google Benchmark (аналог BenchmarkDotNet)
// Сборка: g++ -std=c++20 -O2 -pthread bench_task1.cpp -lbenchmark -o bench_task1

#include <benchmark/benchmark.h>

#include <barrier>
#include <memory>
#include <mutex>

#include "../task1/sync_primitives.h"

// Замер замка: каждая итерация = зайти в критическую секцию и прибавить 1
// static - замок и счётчик общие для всех потоков замера
template <typename Lock>
void BM_Lock(benchmark::State& state) {
    static Lock lock;
    static long long counter = 0;
    for (auto _ : state) {
        std::lock_guard<Lock> guard(lock);
        ++counter;
    }
    benchmark::DoNotOptimize(counter); // чтобы компилятор не выкинул счётчик
}

// Замер барьера: итерация = все потоки дошли до барьера
// барьер создаёт поток 0; цикл все потоки начинают вместе, барьер уже готов
void BM_Barrier(benchmark::State& state) {
    static std::unique_ptr<std::barrier<>> sync;
    if (state.thread_index() == 0) {
        sync = std::make_unique<std::barrier<>>(state.threads());
    }
    for (auto _ : state) {
        sync->arrive_and_wait();
    }
}

// Регистрация замеров; ->Threads(k) - тот же замер в k потоках сразу
// барьер с одним потоком не имеет смысла, поэтому только 2 и 4
BENCHMARK(BM_Lock<MutexLock>)->Name("Mutex")->Threads(1)->Threads(2)->Threads(4);
BENCHMARK(BM_Lock<SemaphoreLock>)->Name("Semaphore")->Threads(1)->Threads(2)->Threads(4);
BENCHMARK(BM_Lock<SpinLock>)->Name("SpinLock")->Threads(1)->Threads(2)->Threads(4);
BENCHMARK(BM_Lock<SpinWaitLock>)->Name("SpinWait")->Threads(1)->Threads(2)->Threads(4);
BENCHMARK(BM_Lock<Monitor>)->Name("Monitor")->Threads(1)->Threads(2)->Threads(4);
BENCHMARK(BM_Barrier)->Name("Barrier")->Threads(2)->Threads(4);

BENCHMARK_MAIN();
