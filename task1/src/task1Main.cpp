#include "input.h"
#include "race.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using namespace std;

static string formatNum(double value, int precision) {
    ostringstream oss;
    oss << fixed << setprecision(precision) << value;
    return oss.str();
}

void runTask1() {
    cout << "   Гонка потоков ASCII и сравнение примитивов\n";

    int threadCount = 8;
    int symbolsPerThread = 2000;
    int measuredRuns = 7; // прогоны

    if (!readInt("Потоки (1..32, по умолчанию 8): ", 1, 32, threadCount)) return;
    int maxSymbols = max(1, 2000000 / threadCount);
    if (!readInt("Символов на поток (1.." + to_string(maxSymbols) + "): ", 1, maxSymbols, symbolsPerThread)) return;
    if (!readInt("Число прогонов (1..50): ", 1, 50, measuredRuns)) return;

    RaceSettings settings;
    settings.threadCount = threadCount;
    settings.symbolsPerThread = symbolsPerThread;
    settings.semaphoreSlots = 1;
    settings.seed = 1337u;

    vector<SyncMethod> methods = {
        SyncMethod::UnsafeRace,
        SyncMethod::Mutex,
        SyncMethod::Semaphore,
        SyncMethod::Barrier,
        SyncMethod::SpinLock,
        SyncMethod::SpinWait,
        SyncMethod::Monitor
    };

    vector<MethodStats> results;
    results.reserve(methods.size());
    for (SyncMethod method : methods) {
        results.push_back(benchmarkMethod(method, settings, 2, measuredRuns));
    }

    cout << "\n" << alignLeft("Метод", 13) << alignRight("Среднее(мс)", 13) << alignRight("Мин(мс)", 11) << alignRight("Макс(мс)", 11)
         << alignRight("StdDev", 10) << alignRight("Записей", 15) << alignRight("Winner", 8) << "  Пример\n";
    cout << string(96, '-') << endl;

    for (const MethodStats& row : results) {
        string ratio = to_string(row.writtenCount) + "/" + to_string(row.expectedCount);
        cout << alignLeft(methodName(row.method), 13) << alignRight(formatNum(row.meanMs, 3), 13) << alignRight(formatNum(row.minMs, 3), 11)
             << alignRight(formatNum(row.maxMs, 3), 11) << alignRight(formatNum(row.stdDevMs, 3), 10) << alignRight(ratio, 15)
             << alignRight(to_string(row.winnerThread), 8) << "  " << row.sample << endl;
    }
    cout << "\nДля запуска через Google Benchmark: make bench && ./race_bench\n";
}