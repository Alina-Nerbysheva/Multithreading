#pragma once

#include <chrono>

using namespace std;

class Stopwatch {
private:
    bool running = false;
    bool hasStarted = false;
    chrono::steady_clock::time_point startTime;
    chrono::steady_clock::time_point endTime;

public:
    Stopwatch();

    void start();
    void stop();
    void reset();
    double elapsedMicroseconds() const;
    double elapsedMilliseconds() const;
    double elapsedSeconds() const;

};