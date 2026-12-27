#include "banker.h"
#include "input.h"

#include <iostream>
#include <thread>
#include <vector>

using namespace std;

static void printMatrices(const BankerState& state) {
    vector<vector<int>> need = computeNeedMatrix(state);

    cout << "\nAvailable: ";
    for (int v : state.available) {
        cout << v << " ";
    }
    cout << "\n\n";

    cout << "PROCESS | ALLOCATION | MAX_DEMAND | NEED\n";
    cout << "--------+------------+------------+------\n";
    for (int i = 0; i < state.processCount; i++) {
        size_t ui = static_cast<size_t>(i);
        cout << "P" << (i + 1) << "      | ";
        for (int v : state.allocation[ui]) cout << v << " ";
        cout << "     | ";
        for (int v : state.maxDemand[ui]) cout << v << " ";
        cout << "     | ";
        for (int v : need[ui]) cout << v << " ";
        cout << endl;
    }
}

static void printSequence(const vector<int>& seq) {
    for (size_t i = 0; i < seq.size(); i++) {
        cout << "P" << (seq[i] + 1);
        if (i + 1 < seq.size()) {
            cout << " -> ";
        }
    }
}

void runTask3() {
    cout << "\n   Алгоритм банкира Дейкстры\n";

    BankerState state = buildArticleSampleState();
    printMatrices(state);

    SafetyResult initialSafety = checkSafeState(state);
    cout << "\nПроверка безопасности (время: " << formatFixed(initialSafety.elapsedMs, 3) << " мс)\n";
    if (initialSafety.isSafe) {
        cout << "Безопасная последовательность: ";
        printSequence(initialSafety.safeSequence);
        cout << "\nРезультат: система в безопасном состоянии, deadlock невозможен\n";
    } else {
        cout << "Незавершённые процессы: ";
        printSequence(initialSafety.unfinishedProcesses);
        cout << "\nРезультат: система НЕ в безопасном состоянии, возможен deadlock\n";
    }

    int processNum = 2;
    if (!readInt("\nВыберите процесс для запроса (1.." + to_string(state.processCount) + "): ", 1, state.processCount, processNum)) return;

    vector<int> request(static_cast<size_t>(state.resourceCount), 0);
    for (int r = 0; r < state.resourceCount; r++) {
        string prompt = "Запрос ресурса R" + to_string(r + 1) + " (0..10): ";
        if (!readInt(prompt, 0, 10, request[static_cast<size_t>(r)])) return;
    }

    RequestResult reqResult = requestResources(state, processNum - 1, request);
    cout << "\nЗапрос от P" << processNum << ": " << (reqResult.granted ? "ОДОБРЕН" : "ОТКЛОНЁН") << " (время: " << formatFixed(reqResult.elapsedMs, 3) << " мс)\n";
    if (reqResult.granted) {
        cout << "Новая безопасная последовательность: ";
        printSequence(reqResult.safeSequence);
        cout << endl;
        printMatrices(state);
    }

    vector<thread> workers;
    
    workers.emplace_back([&] {
        vector<int> req = {0, 1, 0};
        RequestResult res = requestResources(state, 0, req);
        cout << "[Поток P1] запрос {0,1,0} -> " << (res.granted ? "ОДОБРЕН" : "ОТКЛОНЁН") << " (" << formatFixed(res.elapsedMs, 3) << " мс)\n";
    });
    
    workers.emplace_back([&] {
        vector<int> req = {0, 0, 1};
        RequestResult res = requestResources(state, 3, req);
        cout << "[Поток P4] запрос {0,0,1} -> " << (res.granted ? "ОДОБРЕН" : "ОТКЛОНЁН") << " (" << formatFixed(res.elapsedMs, 3) << " мс)\n";
    });

    for (thread& t : workers) {
        t.join();
    }
}