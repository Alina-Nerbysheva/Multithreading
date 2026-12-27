#pragma once

#include <atomic> // атомарные операции
#include <chrono> // время
#include <condition_variable> // условные переменнные
#include <mutex> 
#include <thread>

using namespace std;

class SpinLock { // спин-блокировка
private:
    atomic_flag lockFlag = ATOMIC_FLAG_INIT; // гарантированная однократная инициализация

public:
    void lock() noexcept {
        // memory_order_acquire - ограничение модели памяти
        while (lockFlag.test_and_set(memory_order_acquire)) { // захват флага и правила упоряд памяти
#if defined(__x86_64__) || defined(_M_X64)
            __builtin_ia32_pause(); // подсказка процессору, что поток в spin-цикле
#endif
        }
    }

    void unlock() noexcept {
        lockFlag.clear(memory_order_release); // освобождает замок и правила упоряд памяти при выходе из критической секции
    }
};

class SpinWait { // cпин-блокировка со стадиями: pause->yield->sleep_for
private:
    atomic_flag lockFlag = ATOMIC_FLAG_INIT;

public:
    void lock() noexcept {
        int spinCount = 0;
        while (lockFlag.test_and_set(memory_order_acquire)) {
            if (spinCount < 16) { // лёгкий спин с __builtin_ia32_pause()
#if defined(__x86_64__) || defined(_M_X64)
                __builtin_ia32_pause();
#endif
            } else if (spinCount < 64) {
                this_thread::yield(); // добровольная уступка кванта планировщику ОС
            } else {
                this_thread::sleep_for(chrono::microseconds(1)); //короткий сон, снижающий нагрузку на CPU
            }
            spinCount++;
        }
    }

    void unlock() noexcept {
        lockFlag.clear(memory_order_release);
    }
};

class Monitor { // mutex + condition_variable
private:
    mutex guardMutex;
    condition_variable condition; // очередь ожидания освоб монитора
    bool isOccupied = false; // предикат

public:
    void enter() {
        unique_lock<mutex> lock(guardMutex); // condition_variable::wait умеет временно отпускать и снова захватывать мьютекс
        condition.wait(lock, [this] { return !isOccupied; }); // если занято, усыпляет поток
        isOccupied = true;
    }

    void exit() {
        {
            lock_guard<mutex> lock(guardMutex);
            isOccupied = false;
        }
        condition.notify_one(); // будит поток
    }
};