#include "banker.h"
#include "stopwatch.h"

#include <mutex>

using namespace std;

static mutex bankerMutex;

BankerState buildArticleSampleState() {
    BankerState state;
    state.processCount = 4;
    state.resourceCount = 3;

    state.available = {3, 3, 2};

    state.allocation = {
        {0, 1, 0},
        {2, 0, 0},
        {4, 0, 1},
        {2, 1, 1}
    };
    state.maxDemand = {
        {7, 5, 3},
        {3, 2, 2},
        {9, 0, 4},
        {2, 2, 2}
    };
    state.need = computeNeedMatrix(state);
    return state;
}

vector<vector<int>> computeNeedMatrix(const BankerState& state) { // оставшихся
    vector<vector<int>> need(static_cast<size_t>(state.processCount), vector<int>(static_cast<size_t>(state.resourceCount), 0));

    for (int i = 0; i < state.processCount; i++) {
        for (int j = 0; j < state.resourceCount; j++) {
            size_t ui = static_cast<size_t>(i);
            size_t uj = static_cast<size_t>(j);
            need[ui][uj] = state.maxDemand[ui][uj] - state.allocation[ui][uj];
        }
    }
    return need;
}

// поиск безопасной последовательности
SafetyResult checkSafeState(const BankerState& state) {
    Stopwatch watch;
    watch.start();

    SafetyResult result;
    vector<int> work = state.available;
    vector<bool> finish(static_cast<size_t>(state.processCount), false);
    vector<vector<int>> need = computeNeedMatrix(state);

    result.safeSequence.reserve(static_cast<size_t>(state.processCount));

    while (true) {
        bool progressed = false; // завершен хотя бы один процесс на этом прохрде

        for (int p = 0; p < state.processCount; p++) {
            size_t up = static_cast<size_t>(p);
            if (finish[up]) continue;

            bool canRun = true;
            for (int r = 0; r < state.resourceCount; r++) {
                size_t ur = static_cast<size_t>(r);
                if (need[up][ur] > work[ur]) {
                    canRun = false;
                    break;
                }
            }
            if (canRun) {
                for (int r = 0; r < state.resourceCount; r++) {
                    size_t ur = static_cast<size_t>(r);
                    work[ur] += state.allocation[up][ur]; // отдаем
                }
                finish[up] = true;
                result.safeSequence.push_back(p);
                progressed = true;
            }
        }
        if (!progressed) break;
    }
    // явная проверка Finish[i] для всех процессов
    bool allFinished = true;
    for (int p = 0; p < state.processCount; p++) {
        size_t up = static_cast<size_t>(p);
        if (!finish[up]) {
            allFinished = false;
            result.unfinishedProcesses.push_back(p);
        }
    }
    result.isSafe = allFinished;
    if (!result.isSafe) {
        result.safeSequence.clear();
    }
    watch.stop();
    result.elapsedMs = watch.elapsedMilliseconds();
    return result;
}

RequestResult requestResources(BankerState& state, int processId, const vector<int>& request) {
    lock_guard<mutex> guard(bankerMutex);

    Stopwatch watch;
    watch.start();

    RequestResult result;
    size_t up = static_cast<size_t>(processId);

    if (processId < 0 || processId >= state.processCount || static_cast<int>(request.size()) != state.resourceCount) {
        watch.stop();
        result.elapsedMs = watch.elapsedMilliseconds();
        return result;
    }

    vector<vector<int>> need = computeNeedMatrix(state);

    for (int r = 0; r < state.resourceCount; r++) {
        size_t ur = static_cast<size_t>(r);
        if (request[ur] < 0 || request[ur] > need[up][ur]) {
            watch.stop();
            result.elapsedMs = watch.elapsedMilliseconds();
            return result;
        }
        if (request[ur] > state.available[ur]) { // не хватает свободных экземпляров ресурса
            watch.stop();
            result.elapsedMs = watch.elapsedMilliseconds();
            return result;
        }
    }
    BankerState backup = state;

    for (int r = 0; r < state.resourceCount; r++) {
        size_t ur = static_cast<size_t>(r);
        state.available[ur] -= request[ur];
        state.allocation[up][ur] += request[ur];
    }
    // проверяет, существует ли после такой выдачи безопасная послед-ть
    SafetyResult safety = checkSafeState(state);
    if (safety.isSafe) {
        state.need = computeNeedMatrix(state);
        result.granted = true;
        result.stateIsSafe = true;
        result.safeSequence = safety.safeSequence;
    } else {
        state = backup;
        result.granted = false;
        result.stateIsSafe = false;
    }
    watch.stop();
    result.elapsedMs = watch.elapsedMilliseconds();
    return result;
}