// ЛР4, задание 3: обедающие философы
// 5 философов за круглым столом, между соседями по вилке; есть можно только двумя
// Способы: 1 - наивный (deadlock), 2 - упорядочивание вилок, 3 - официант (монитор)
// Сборка: g++ -std=c++20 -O2 -pthread main.cpp -o task3
// Запуск: ./task3 (все три способа) или ./task3 2 5 (только способ 2, 5 секунд)
 
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>
 
const int N = 5; // философов и вилок
 
// Вилки философа i: левая i, правая (i + 1) % N
int leftFork(int i) { return i; }
int rightFork(int i) { return (i + 1) % N; }
 
// Печать из многих потоков под мьютексом, иначе строки перемешаются
std::mutex printMutex;
void say(const std::string& text) {
    std::lock_guard<std::mutex> guard(printMutex);
    std::cout << text << std::endl;
}
 
void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
 
// Пауза между первой и второй вилкой - нарочно худший случай: все успевают взять первую
// без неё deadlock случался бы редко, и этим он особенно опасен
const int PAUSE_BETWEEN_FORKS_MS = 100;
 
// Стол: вилки, официант, статистика и запуск обеда
class Table {
public:
    // Способ 1, наивный: левая -> пауза -> правая
    bool takeNaive(int i) {
        forks_[leftFork(i)].lock();
        say("  Философ " + std::to_string(i) + " взял левую вилку " +
            std::to_string(leftFork(i)));
        sleepMs(PAUSE_BETWEEN_FORKS_MS);
 
        // правую ждём не вечно, а 2 секунды - чтобы заметить deadlock, а не зависнуть
        if (!forks_[rightFork(i)].try_lock_for(std::chrono::seconds(2))) {
            if (!deadlockReported_.exchange(true)) { // сообщает только первый
                say("\n  !!! ВЗАИМНАЯ БЛОКИРОВКА (deadlock): каждый держит левую вилку\n"
                    "  и 2 секунды ждёт правую, которую держит сосед. Никто не ест.\n"
                    "  Каждый сдаётся и кладёт левую вилку; кто-то из соседей может\n"
                    "  успеть ею воспользоваться и поесть один раз.\n");
            }
            forks_[leftFork(i)].unlock(); // сдаёмся: кладём левую
            stop_ = true;
            return false;
        }
        return true;
    }
    void putNaive(int i) {
        forks_[rightFork(i)].unlock();
        forks_[leftFork(i)].unlock();
    }
 
    // Способ 2: сначала вилка с меньшим номером, потом с большим
    // философ 4 берёт 0, потом 4 ("левша") - круг ожидания не замыкается
    bool takeOrdered(int i) {
        int first = std::min(leftFork(i), rightFork(i));
        int second = std::max(leftFork(i), rightFork(i));
        forks_[first].lock();
        sleepMs(PAUSE_BETWEEN_FORKS_MS);
        forks_[second].lock();
        return true;
    }
    void putOrdered(int i) {
        forks_[leftFork(i)].unlock();
        forks_[rightFork(i)].unlock();
    }
 
    // Способ 3, официант = монитор: ждём, пока свободны ОБЕ, и берём обе сразу
    // вилки здесь флаги busy_, менять их можно только под мьютексом официанта
    bool takeWithWaiter(int i) {
        std::unique_lock<std::mutex> lock(waiterMutex_);
        // пока ждём, мьютекс отпущен - другие могут положить вилки
        waiterCv_.wait(lock, [&]() { return !busy_[leftFork(i)] && !busy_[rightFork(i)]; });
        busy_[leftFork(i)] = true;
        busy_[rightFork(i)] = true;
        return true;
    }
    void putWithWaiter(int i) {
        {
            std::lock_guard<std::mutex> lock(waiterMutex_);
            busy_[leftFork(i)] = false;
            busy_[rightFork(i)] = false;
        }
        waiterCv_.notify_all(); // "вилки освободились, проверьте ещё раз"
    }
 
    // Жизнь философа: думает -> берёт вилки -> ест -> кладёт вилки
    void philosopher(int i, int method) {
        std::mt19937 gen(std::random_device{}() + i);
        std::uniform_int_distribution<int> thinkTime(10, 60);
        std::uniform_int_distribution<int> eatTime(50, 100);
 
        while (!stop_) {
            // 1. думает
            sleepMs(thinkTime(gen));
 
            // 2. берёт вилки выбранным способом
            bool got = (method == 1)   ? takeNaive(i)
                       : (method == 2) ? takeOrdered(i)
                                       : takeWithWaiter(i);
            if (!got) {
                break;
            }
 
            // 3. ест; печатаем, кто именно ест сейчас
            int now = ++eatingNow_;
            updateMax(now);
            ++meals_[i];
            startEating(i);
            sleepMs(eatTime(gen));
            stopEating(i);
            --eatingNow_;
 
            // 4. кладёт вилки
            if (method == 1) putNaive(i);
            else if (method == 2) putOrdered(i);
            else putWithWaiter(i);
        }
    }
 
    // Отмечает философа едящим и печатает список всех, кто ест сейчас (под printMutex)
    void startEating(int i) {
        std::lock_guard<std::mutex> guard(printMutex);
        eating_[i] = true;
        std::string who;
        for (int k = 0; k < N; ++k) {
            if (eating_[k]) {
                who += (who.empty() ? "" : ", ") + std::to_string(k);
            }
        }
        std::cout << "Философ " << i << " начал есть (вилки " << leftFork(i) << " и "
                  << rightFork(i) << ") -> сейчас едят: " << who << std::endl;
    }
 
    // Снимает отметку: философ поел
    void stopEating(int i) {
        std::lock_guard<std::mutex> guard(printMutex);
        eating_[i] = false;
        std::cout << "  Философ " << i << " поел, положил вилки " << leftFork(i) << " и "
                  << rightFork(i) << std::endl;
    }
 
    // Обед на seconds секунд: 5 потоков-философов, главный следит за временем
    void dinner(int method, int seconds) {
        std::vector<std::thread> philosophers;
        for (int i = 0; i < N; ++i) {
            // метод класса в поток: адрес метода, объект (this), аргументы
            philosophers.emplace_back(&Table::philosopher, this, i, method);
        }
 
        // раз в 50 мс: не вышло ли время, не было ли deadlock
        auto end = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
        while (!stop_ && std::chrono::steady_clock::now() < end) {
            sleepMs(50);
        }
        stop_ = true;
        waiterCv_.notify_all(); // будим тех, кто ждёт официанта, чтобы они вышли
 
        for (std::thread& p : philosophers) {
            p.join();
        }
 
        // итоги: сколько раз поел каждый - видно, честно ли делятся вилки
        std::cout << "\nСколько раз поел каждый:";
        int total = 0;
        for (int i = 0; i < N; ++i) {
            std::cout << "  ф" << i << " = " << meals_[i];
            total += meals_[i];
        }
        std::cout << "\nВсего обедов: " << total
                  << ", одновременно ели максимум: " << maxEating_ << " (больше "
                  << N / 2 << " не бывает: на каждого нужно 2 вилки из " << N << ")\n\n";
    }
 
private:
    // Атомарно запомнить максимум: compare_exchange повторяем, пока не получится
    void updateMax(int now) {
        int old = maxEating_;
        while (now > old && !maxEating_.compare_exchange_weak(old, now)) {
        }
    }
 
    std::timed_mutex forks_[N]; // вилки для способов 1 и 2 (timed - ради try_lock_for)
    std::mutex waiterMutex_;    // официант для способа 3
    std::condition_variable waiterCv_;
    bool busy_[N] = {};
    bool eating_[N] = {};       // кто ест сейчас, меняется только под printMutex
 
    // счётчики меняют все потоки сразу, поэтому atomic
    std::atomic<bool> stop_{false};
    std::atomic<bool> deadlockReported_{false};
    std::atomic<int> eatingNow_{0};
    std::atomic<int> maxEating_{0};
    std::atomic<int> meals_[N] = {};
};
 
// Точка входа: по очереди способы 1, 2, 3 (или один, если указан)
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    int onlyMethod = (argc > 1) ? std::stoi(argv[1]) : 0; // 0 = все три
    int seconds = (argc > 2) ? std::stoi(argv[2]) : 3;
 
    const char* titles[] = {"", "1. Наивный способ: левая, потом правая",
                            "2. Упорядочивание вилок по номеру",
                            "3. Официант (монитор)"};
 
    for (int method = 1; method <= 3; ++method) {
        if (onlyMethod != 0 && method != onlyMethod) {
            continue;
        }
        std::cout << "==================== " << titles[method] << " ====================\n";
        Table table; // новый стол: все вилки свободны, счётчики по нулям
        table.dinner(method, seconds);
    }
    return 0;
}
 