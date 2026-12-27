#pragma once

#include <cstddef>
#include <vector>

using namespace std;

struct BankerState {
    int processCount = 0;
    int resourceCount = 0;
    vector<int> available;
    vector<vector<int>> maxDemand; // матрица максимальных потребностей
    vector<vector<int>> allocation; // уже выделенных ресурсов
    vector<vector<int>> need; // оставшихся потребностей
};

struct SafetyResult {
    bool isSafe = false;
    vector<int> safeSequence; // безопасная последовательность индексов процессов
    vector<int> unfinishedProcesses; // список процессов, которые не смогли завершиться
    double elapsedMs = 0.0; 
};

struct RequestResult {
    bool granted = false; // одобрен ли запрос
    bool stateIsSafe = false;
    vector<int> safeSequence;
    double elapsedMs = 0.0;
};

BankerState buildArticleSampleState();
vector<vector<int>> computeNeedMatrix(const BankerState& state);
SafetyResult checkSafeState(const BankerState& state);
RequestResult requestResources(BankerState& state, int processId, const vector<int>& request);