#pragma once
#include <string>
#include <mutex>
#include <atomic>
#include <condition_variable>
using namespace std;

// Двоичный семафор: одновременно писать может один поток
struct Semaphore {
private:
    mutex m;
    condition_variable ready;
    bool available = true;
public:
    void acquire();
    void release();
};

// Барьер можно использовать много раз, по одному разу на каждый шаг
struct Barrier {
private:
    mutex m;
    condition_variable ready;
    int total;
    int arrived = 0;
    int round = 0;
    bool stopped = false;
public:
    Barrier(int n);
    bool wait();
    void stop();
};

struct Test {
private:
    int type, n, steps;
    string res; // общая строка для всех потоков
    mutex m;
    Semaphore sem;
    Barrier line;
    atomic_flag busy = ATOMIC_FLAG_INIT;
    condition_variable wait;
    bool freePlace = true;

    void addMonitor(char c);
    void work(int id);
public:
    Test(int type, int n, int steps);
    int Run(); // сколько символов записали все потоки
};
