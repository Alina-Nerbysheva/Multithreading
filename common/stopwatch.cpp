#include "stopwatch.h"

using namespace std;

Stopwatch::Stopwatch() : running(false), hasStarted(false) {}

void Stopwatch::start() {
    hasStarted = true;
    running = true;
    startTime = chrono::steady_clock::now();
}

void Stopwatch::stop() {
    if (running) {
        endTime = chrono::steady_clock::now();
        running = false;
    }
}

void Stopwatch::reset() {
    running = false;
    hasStarted = false;
}

double Stopwatch::elapsedMicroseconds() const {
    if (!hasStarted) return 0.0;
    auto finish = running ? chrono::steady_clock::now() : endTime;
    return chrono::duration<double, micro>(finish - startTime).count();
}

double Stopwatch::elapsedMilliseconds() const {
    return elapsedMicroseconds() / 1000.0;
}

double Stopwatch::elapsedSeconds() const {
    return elapsedMicroseconds() / 1000000.0;
}