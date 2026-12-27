#include "race.h"
#include "primitives.h"
#include "stopwatch.h"

#include <algorithm>
#include <atomic>
#include <barrier>
#include <cmath>
#include <limits>
#include <mutex>
#include <random>
#include <semaphore>
#include <thread>
#include <vector>

using namespace std;

static unsigned int makeSeed(unsigned int baseSeed, int threadIndex, int runOffset) { // уникальный
    return baseSeed ^ (static_cast<unsigned int>(threadIndex + 1) * 2654435761u) ^ static_cast<unsigned int>(runOffset * 977);
}

static string makeSample(const string& buffer, size_t limit = 20) { // берёт первые limit символов из буфера
    size_t len = min(buffer.size(), limit);
    return buffer.substr(0, len);
}

// шаблон запуска
template <typename WriteAction>
static SingleRunResult executeRace(const RaceSettings& settings, WriteAction writeAction) {
    SingleRunResult result;
    result.expectedCount = static_cast<size_t>(settings.threadCount) * static_cast<size_t>(settings.symbolsPerThread);

    string buffer; // сюда потоки будут писать символы
    buffer.reserve(result.expectedCount);

    barrier readyGate(settings.threadCount + 1); // все + 1 главный
    barrier startGate(settings.threadCount + 1); // одновременно отпустить
    atomic<int> winner(-1);

    Stopwatch watch; // секундомер
    {
        vector<jthread> threads;
        threads.reserve(static_cast<size_t>(settings.threadCount));

        for (int threadIndex = 0; threadIndex < settings.threadCount; threadIndex++) {
            threads.emplace_back([&, threadIndex] {
                mt19937 generator(makeSeed(settings.seed, threadIndex, 1));
                uniform_int_distribution<int> asciiDist(33, 126); // равномерное распределение по печатаемым ASCII-символам

                readyGate.arrive_and_wait();
                startGate.arrive_and_wait();

                for (int step = 0; step < settings.symbolsPerThread; step++) {
                    char symbol = static_cast<char>(asciiDist(generator));
                    writeAction(symbol, buffer); // переданная примитива
                }

                int expectedWinner = -1;
                winner.compare_exchange_strong(expectedWinner, threadIndex, memory_order_acq_rel); // победитель пока стоит -1
            });
        }
        readyGate.arrive_and_wait();
        watch.start();
        startGate.arrive_and_wait();
    }
    watch.stop();

    result.elapsedMs = watch.elapsedMilliseconds();
    result.writtenCount = buffer.size(); // число символов в буфере
    result.winnerThread = winner.load(memory_order_acquire);
    result.sample = makeSample(buffer); // берет часть символов для вывода
    return result;
}

string methodName(SyncMethod method) {
    switch (method) {
        case SyncMethod::UnsafeRace: return "UnsafeRace";
        case SyncMethod::Mutex: return "Mutex";
        case SyncMethod::Semaphore: return "Semaphore";
        case SyncMethod::Barrier: return "Barrier";
        case SyncMethod::SpinLock: return "SpinLock";
        case SyncMethod::SpinWait: return "SpinWait";
        case SyncMethod::Monitor: return "Monitor";
    }
    return "Unknown";
}

SingleRunResult runSingleRace(SyncMethod method, const RaceSettings& settings) { // один полный прогон гонки
    switch (method) {
        case SyncMethod::UnsafeRace: {
            return executeRace(settings, [](char symbol, string& buffer) {
                buffer.push_back(symbol);
            });
        }
        case SyncMethod::Mutex: {
            mutex sharedMutex;
            return executeRace(settings, [&](char symbol, string& buffer) {
                lock_guard<mutex> lock(sharedMutex);
                buffer.push_back(symbol);
            });
        }
        case SyncMethod::Semaphore: {
            int slots = max(1, settings.semaphoreSlots);
            counting_semaphore<> semaphore(slots);
            mutex bufferMutex;
            return executeRace(settings, [&](char symbol, string& buffer) {
                semaphore.acquire();
                if (slots == 1) {
                    buffer.push_back(symbol);
                } else {
                    lock_guard<mutex> lock(bufferMutex);
                    buffer.push_back(symbol);
                }
                semaphore.release();
            });
        }
        case SyncMethod::SpinLock: {
            SpinLock spinLock;
            return executeRace(settings, [&](char symbol, string& buffer) {
                spinLock.lock();
                buffer.push_back(symbol);
                spinLock.unlock();
            });
        }
        case SyncMethod::SpinWait: {
            SpinWait spinWait;
            return executeRace(settings, [&](char symbol, string& buffer) {
                spinWait.lock();
                buffer.push_back(symbol);
                spinWait.unlock();
            });
        }
        case SyncMethod::Monitor: {
            Monitor monitor;
            return executeRace(settings, [&](char symbol, string& buffer) {
                monitor.enter();
                buffer.push_back(symbol);
                monitor.exit();
            });
        }
        case SyncMethod::Barrier: {
            SingleRunResult result;
            result.expectedCount = static_cast<size_t>(settings.threadCount) * static_cast<size_t>(settings.symbolsPerThread);

            string buffer(result.expectedCount, ' ');
            barrier phaseBarrier(settings.threadCount + 1);
            atomic<int> winner(-1);

            Stopwatch watch;
            {
                vector<jthread> threads;
                threads.reserve(static_cast<size_t>(settings.threadCount));

                for (int threadIndex = 0; threadIndex < settings.threadCount; threadIndex++) {
                    threads.emplace_back([&, threadIndex] {
                        mt19937 generator(makeSeed(settings.seed, threadIndex, 1));
                        uniform_int_distribution<int> asciiDist(33, 126);

                        phaseBarrier.arrive_and_wait();
                        for (int step = 0; step < settings.symbolsPerThread; step++) {
                            size_t index = static_cast<size_t>(step) * static_cast<size_t>(settings.threadCount) + static_cast<size_t>(threadIndex);
                            buffer[index] = static_cast<char>(asciiDist(generator));
                            phaseBarrier.arrive_and_wait();
                        }

                        int expectedWinner = -1;
                        winner.compare_exchange_strong(expectedWinner, threadIndex, memory_order_acq_rel);
                    });
                }

                watch.start();
                phaseBarrier.arrive_and_wait();
                for (int step = 0; step < settings.symbolsPerThread; step++) {
                    phaseBarrier.arrive_and_wait();
                }
            }
            watch.stop();

            result.elapsedMs = watch.elapsedMilliseconds();
            result.writtenCount = buffer.size();
            result.winnerThread = winner.load(memory_order_acquire);
            result.sample = makeSample(buffer);
            return result;
        }
    }
    return {};
}

// для ручного замера времени
MethodStats benchmarkMethod(SyncMethod method, const RaceSettings& settings, int warmupRuns, int measuredRuns) {
    for (int i = 0; i < warmupRuns; i++) {
        RaceSettings warmSettings = settings;
        warmSettings.seed = settings.seed + static_cast<unsigned>(i + 1) * 101u; // чтобы прогоны не были одинаковыми
        (void)runSingleRace(method, warmSettings);
    }

    vector<double> samples; // длительность каждого прогона
    samples.reserve(static_cast<size_t>(measuredRuns));

    double sumMs = 0.0;
    double minMs = numeric_limits<double>::max();
    double maxMs = 0.0;
    SingleRunResult lastRun;

    for (int run = 0; run < measuredRuns; run++) { // основной цикл измерений   
        RaceSettings runSettings = settings;
        runSettings.seed = settings.seed + static_cast<unsigned>(run + 1) * 997u; // другой сид, чтобы не совпадал с прогревом
        lastRun = runSingleRace(method, runSettings);

        samples.push_back(lastRun.elapsedMs);
        sumMs += lastRun.elapsedMs;
        minMs = min(minMs, lastRun.elapsedMs);
        maxMs = max(maxMs, lastRun.elapsedMs);
    }

    double meanMs = measuredRuns > 0 ? sumMs / static_cast<double>(measuredRuns) : 0.0; // ср арифм
    double variance = 0.0;
    for (double value : samples) {
        double diff = value - meanMs;
        variance += diff * diff;
    }
    double stdDevMs = measuredRuns > 1 ? sqrt(variance / static_cast<double>(measuredRuns - 1)) : 0.0; // вычисляет выборочное стандартное отклонение

    MethodStats stats;
    stats.method = method;
    stats.meanMs = meanMs;
    stats.minMs = measuredRuns > 0 ? minMs : 0.0;
    stats.maxMs = measuredRuns > 0 ? maxMs : 0.0;
    stats.stdDevMs = stdDevMs;
    stats.writtenCount = lastRun.writtenCount;
    stats.expectedCount = lastRun.expectedCount;
    stats.winnerThread = lastRun.winnerThread;
    stats.sample = lastRun.sample;
    return stats;
}