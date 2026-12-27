#include "race.h"

#include <benchmark/benchmark.h>
#include <cstdint>

using namespace std;

static void runBenchCase(benchmark::State& state, SyncMethod method, unsigned int baseSeed) {
    RaceSettings settings;
    settings.threadCount = static_cast<int>(state.range(0));
    settings.symbolsPerThread = static_cast<int>(state.range(1));
    settings.semaphoreSlots = 1; // режим взаимного исключения
    settings.seed = baseSeed;

    for (auto _ : state) { // цикл замера
        (void)_; // убирает предупреждение о неиспользуемой переменной
        settings.seed += 1u;
        SingleRunResult result = runSingleRace(method, settings);
        benchmark::DoNotOptimize(result.writtenCount); // не даёт компилятору выбросить «ненужный» результат
        benchmark::ClobberMemory();
    }
    // пропускная способность
    int64_t totalOps = static_cast<int64_t>(state.iterations()) * static_cast<int64_t>(settings.threadCount) * static_cast<int64_t>(settings.symbolsPerThread);
    state.SetItemsProcessed(totalOps);
}

// тесты
void BM_UnsafeRace(benchmark::State& state) { // без синхронизации
    runBenchCase(state, SyncMethod::UnsafeRace, 100u);
}

void BM_Mutex(benchmark::State& state) {
    runBenchCase(state, SyncMethod::Mutex, 200u);
}

void BM_Semaphore(benchmark::State& state) {
    runBenchCase(state, SyncMethod::Semaphore, 300u);
}

void BM_Barrier(benchmark::State& state) {
    runBenchCase(state, SyncMethod::Barrier, 400u);
}

void BM_SpinLock(benchmark::State& state) {
    runBenchCase(state, SyncMethod::SpinLock, 500u);
}

void BM_SpinWait(benchmark::State& state) {
    runBenchCase(state, SyncMethod::SpinWait, 600u);
}

void BM_Monitor(benchmark::State& state) {
    runBenchCase(state, SyncMethod::Monitor, 700u);
}
// 2, 4, 8 потоков и 2000 символов
BENCHMARK(BM_UnsafeRace)->Args({2, 2000})->Args({4, 2000})->Args({8, 2000})->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Mutex)->Args({2, 2000})->Args({4, 2000})->Args({8, 2000})->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Semaphore)->Args({2, 2000})->Args({4, 2000})->Args({8, 2000})->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Barrier)->Args({2, 2000})->Args({4, 2000})->Args({8, 2000})->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK(BM_SpinLock)->Args({2, 2000})->Args({4, 2000})->Args({8, 2000})->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK(BM_SpinWait)->Args({2, 2000})->Args({4, 2000})->Args({8, 2000})->UseRealTime()->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Monitor)->Args({2, 2000})->Args({4, 2000})->Args({8, 2000})->UseRealTime()->Unit(benchmark::kMillisecond);

BENCHMARK_MAIN();