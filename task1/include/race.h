#pragma once

#include <cstddef>
#include <string>

using namespace std;

enum class SyncMethod {
    UnsafeRace,
    Mutex,
    Semaphore,
    Barrier,
    SpinLock,
    SpinWait,
    Monitor
};

struct RaceSettings {
    int threadCount = 8;
    int symbolsPerThread = 2000;
    int semaphoreSlots = 1;
    unsigned seed = 1337u;
};

struct SingleRunResult {
    double elapsedMs = 0.0;
    size_t writtenCount = 0;
    size_t expectedCount = 0;
    int winnerThread = -1;
    string sample;
};

struct MethodStats {
    SyncMethod method = SyncMethod::Mutex;
    double meanMs = 0.0;
    double minMs = 0.0;
    double maxMs = 0.0;
    double stdDevMs = 0.0;
    size_t writtenCount = 0;
    size_t expectedCount = 0;
    int winnerThread = -1;
    string sample;
};

string methodName(SyncMethod method);
SingleRunResult runSingleRace(SyncMethod method, const RaceSettings& settings); 
MethodStats benchmarkMethod(SyncMethod method, const RaceSettings& settings, int warmupRuns, int measuredRuns);