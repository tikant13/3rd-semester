// Примитивы синхронизации для задания 1.
// У всех есть lock() и unlock(), поэтому любой можно отдать в std::lock_guard (RAII)

#pragma once

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <semaphore>
#include <thread>

// Mutex: занят -> поток засыпает, ОС разбудит, когда освободят
class MutexLock {
public:
    void lock() { m_.lock(); }
    void unlock() { m_.unlock(); }

private:
    std::mutex m_;
};

// Semaphore: счётчик разрешений; acquire забирает одно (если 0 - ждём), release возвращает
// разрешение одно, поэтому работает как замок; с 3 зашли бы три потока сразу
class SemaphoreLock {
public:
    void lock() { sem_.acquire(); }
    void unlock() { sem_.release(); }

private:
    std::counting_semaphore<1> sem_{1};
};

// SpinLock: не засыпает, а крутится в цикле, пока флаг поднят (активное ожидание)
class SpinLock {
public:
    void lock() {
        // test_and_set: поднять флаг и вернуть старое значение; false - замок наш
        while (flag_.test_and_set(std::memory_order_acquire)) {
        }
    }
    void unlock() { flag_.clear(std::memory_order_release); }

private:
    std::atomic_flag flag_ = ATOMIC_FLAG_INIT;
};

// SpinWait: сначала крутится, после 50 оборотов уступает процессор (как SpinWait в C#)
class SpinWaitLock {
public:
    void lock() {
        int spins = 0;
        while (flag_.test_and_set(std::memory_order_acquire)) {
            ++spins;
            if (spins > 50) {
                std::this_thread::yield(); // пропустить другие потоки вперёд
            }
        }
    }
    void unlock() { flag_.clear(std::memory_order_release); }

private:
    std::atomic_flag flag_ = ATOMIC_FLAG_INIT;
};

// Monitor: мьютекс (вход по одному) + условная переменная (ждать события)
// в C# это Monitor.Enter / Exit / Wait / PulseAll
class Monitor {
public:
    void lock() { m_.lock(); }     // Enter
    void unlock() { m_.unlock(); } // Exit

    // Ждать, пока condition() не станет true; пока ждём, мьютекс отпущен
    template <typename Condition>
    void wait(Condition condition) {
        std::unique_lock<std::mutex> guard(m_);
        cv_.wait(guard, condition);
    }

    // Разбудить всех ждущих (PulseAll)
    void pulseAll() { cv_.notify_all(); }

private:
    std::mutex m_;
    std::condition_variable cv_;
};

// Barrier берём готовый, std::barrier: не замок, а точка сбора - ждёт, пока дойдут все
