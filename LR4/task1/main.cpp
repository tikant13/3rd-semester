// ЛР4, задание 1: гонка потоков со случайными символами ASCII
// и сравнение Mutex, Semaphore, Barrier, SpinLock, SpinWait, Monitor
// Сборка: g++ -std=c++20 -O2 -pthread main.cpp -o task1
// Запуск: ./task1 [потоков] [символов на поток], например ./task1 5 15

//Mutex и monitor быстрее всех.
//Спинлоки выгодны без конкуренции.
//Семафор нужен, когда мест больше одного.
//Барьер — для работы по этапам, поэтому он самый медленный».
#include <barrier>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>
#include "sync_primitives.h"

// Итог гонки: общая дорожка, порядок финиша, символы каждого потока
struct RaceResult {
    std::string track;
    std::vector<int> finishOrder;
    std::vector<std::string> charsOf;
};

// Случайный печатный символ ASCII: коды 33..126 ('!'..'~')
char randomChar(std::mt19937& gen) {
    std::uniform_int_distribution<int> dist(33, 126);
    return static_cast<char>(dist(gen));
}

// Пауза 1-6 мс: у "бегунов" разная скорость на каждом шаге
void randomPause(std::mt19937& gen) {
    std::uniform_int_distribution<int> ms(1, 6);
    std::this_thread::sleep_for(std::chrono::milliseconds(ms(gen)));
}

// Гонка: общая дорожка защищена замком Lock (любым из sync_primitives.h)
// show = true - печать и паузы (показ), false - без них (замер скорости)
template <typename Lock>
RaceResult raceWithLock(Lock& lock, int threads, int length, bool show) {
    RaceResult result;
    result.charsOf.resize(threads);
    bool started = false; // только для монитора: сигнал "марш"

    std::vector<std::thread> runners;
    for (int id = 0; id < threads; ++id) {
        // [&, id]: всё по ссылке, а id по значению - у каждого потока свой номер
        runners.emplace_back([&, id]() {
            std::mt19937 gen(std::random_device{}() + id);

            // монитор: все ждут на старте, пока главный поток не даст сигнал
            if constexpr (std::is_same_v<Lock, Monitor>) {
                lock.wait([&]() { return started; });
            }

            for (int step = 0; step < length; ++step) {
                char c = randomChar(gen);
                result.charsOf[id] += c; // своя строка, замок не нужен

                {   // критическая секция: общая дорожка и экран
                    // lock_guard - RAII: lock в конструкторе, unlock сам при выходе из { }
                    std::lock_guard<Lock> guard(lock);
                    result.track += c;
                    if (show) {
                        std::cout << id << ':' << c << ' ' << std::flush;
                    }
                }   // guard сам вызвал unlock()

                if (show) {
                    randomPause(gen);
                }
            }

            std::lock_guard<Lock> guard(lock);
            result.finishOrder.push_back(id); // финишировал
        });
    }

    // монитор: поднять флаг под замком и разбудить всех
    if constexpr (std::is_same_v<Lock, Monitor>) {
        {
            std::lock_guard<Lock> guard(lock);
            started = true;
        }
        lock.pulseAll();
    }

    for (std::thread& t : runners) {
        t.join(); // ждём, пока добегут все
    }
    return result;
}

// Гонка с барьером: каждый пишет символ в СВОЮ ячейку и ждёт остальных
// когда дошли все, onStepDone переносит шаг на дорожку; обгонов нет
RaceResult raceWithBarrier(int threads, int length, bool show) {
    RaceResult result;
    result.charsOf.resize(threads);
    std::vector<char> currentStep(threads); // ячейка на каждый поток

    // вызывается одним потоком, пока остальные стоят у барьера, поэтому без замка
    auto onStepDone = [&]() noexcept {
        for (int id = 0; id < threads; ++id) {
            result.track += currentStep[id];
            if (show) {
                std::cout << id << ':' << currentStep[id] << ' ';
            }
        }
        if (show) {
            std::cout << "| " << std::flush;
        }
    };
// Barrier - точка сбора: arrive_and_wait ждёт всех N, затем выполняется функция шага и все идут дальше
    std::barrier sync(threads, onStepDone);
// Mutex - замок с одним владельцем: занято -> поток засыпает, открыть может только тот, кто закрыл
    std::mutex finishMutex;
    std::vector<std::thread> runners;
    for (int id = 0; id < threads; ++id) {
        runners.emplace_back([&, id]() {
            std::mt19937 gen(std::random_device{}() + id);
            for (int step = 0; step < length; ++step) {
                if (show) {
                    randomPause(gen);
                }
                char c = randomChar(gen);
                currentStep[id] = c;
                result.charsOf[id] += c;
                sync.arrive_and_wait(); // "я дошёл, жду остальных"
            }
            std::lock_guard<std::mutex> guard(finishMutex);
            result.finishOrder.push_back(id);
        });
    }
    for (std::thread& t : runners) {
        t.join();
    }
    return result;
}

// Таблица итогов: место, поток, его символы
void printResult(const RaceResult& r) {
    std::cout << "\n\n  Место  Поток  Символы\n";
    for (std::size_t place = 0; place < r.finishOrder.size(); ++place) {
        int id = r.finishOrder[place];
        std::cout << "  " << std::setw(5) << place + 1 << "  " << std::setw(5) << id
                  << "  " << r.charsOf[id] << '\n';
    }
    std::cout << "  Всего символов на дорожке: " << r.track.size() << "\n\n";
}

// Зачем нужна синхронизация: счётчик без защиты теряет прибавления
// counter++ = прочитать, прибавить, записать; два потока читают одно старое значение
// (формально гонка данных - UB; volatile, чтобы компилятор не схлопнул цикл)
void demoWithoutSync(int threads) {
    const int perThread = 200000;
    volatile int unsafeCounter = 0;
    int safeCounter = 0;
    std::mutex m;

    std::vector<std::thread> pool;
    for (int i = 0; i < threads; ++i) {
        pool.emplace_back([&]() {
            for (int k = 0; k < perThread; ++k) {
                unsafeCounter = unsafeCounter + 1; // без защиты
                std::lock_guard<std::mutex> guard(m);
                ++safeCounter;                     // под мьютексом
            }
        });
    }
    for (std::thread& t : pool) {
        t.join();
    }
    std::cout << "Ожидали:            " << threads * perThread << '\n'
              << "Без синхронизации:  " << unsafeCounter << "  (часть прибавлений потеряна)\n"
              << "С мьютексом:        " << safeCounter << "\n\n";
}

// Секундомер (как Stopwatch в C#): среднее время repeats запусков, мс
// steady_clock, а не system_clock: его нельзя перевести назад
template <typename RaceFunction>
double averageMs(RaceFunction race, int repeats) {
    double total = 0;
    for (int i = 0; i < repeats; ++i) {
        auto start = std::chrono::steady_clock::now();
        race();
        auto finish = std::chrono::steady_clock::now();
        total += std::chrono::duration<double, std::milli>(finish - start).count();
    }
    return total / repeats;
}

// Точка входа: демо без синхронизации -> 6 гонок на экране -> таблица скорости
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    int threads = (argc > 1) ? std::stoi(argv[1]) : 5;
    int length = (argc > 2) ? std::stoi(argv[2]) : 15;
    if (threads < 1 || length < 1) {
        std::cout << "Число потоков и длина должны быть больше нуля\n";
        return 1;
    }

    // 0. без синхронизации
    std::cout << "=== 0. Что будет без синхронизации ===\n";
    demoWithoutSync(threads);

    // 1. гонки на экране
    std::cout << "=== 1. Гонки (потоков: " << threads << ", символов у каждого: " << length
              << "). Формат вывода: поток:символ ===\n";

    MutexLock mutexLock;
// Semaphore - счётчик мест: acquire забирает место (0 -> спит), release возвращает; владельца нет
    SemaphoreLock semaphoreLock;
// SpinLock - атомарный флаг: test_and_set, пока занято -> крутится в цикле, не засыпая
    SpinLock spinLock;
// SpinWait - спинлок, который после 50 попыток делает yield (отдаёт процессор другим)
    SpinWaitLock spinWaitLock;
// Monitor - мьютекс + condition_variable: wait отпускает замок и спит до notify, потом перепроверяет условие
    Monitor monitor;

    std::cout << "\n--- Mutex ---\n";
    printResult(raceWithLock(mutexLock, threads, length, true));
    std::cout << "--- Semaphore ---\n";
    printResult(raceWithLock(semaphoreLock, threads, length, true));
    std::cout << "--- SpinLock ---\n";
    printResult(raceWithLock(spinLock, threads, length, true));
    std::cout << "--- SpinWait ---\n";
    printResult(raceWithLock(spinWaitLock, threads, length, true));
    std::cout << "--- Monitor (все стартуют по сигналу) ---\n";
    printResult(raceWithLock(monitor, threads, length, true));
    std::cout << "--- Barrier (| = все дошли до барьера) ---\n";
    printResult(raceWithBarrier(threads, length, true));

    // 2. замер скорости: без печати и пауз, среднее из 5 запусков
    const int benchLength = 100000;
    const int repeats = 5;
    std::cout << "=== 2. Скорость (потоков: " << threads << ", символов у каждого: " << benchLength
              << ", без печати, среднее из " << repeats << " запусков) ===\n";
    std::cout << "(ядер у процессора: " << std::thread::hardware_concurrency() << ")\n\n";

    struct Row {
        std::string name;
        double ms;
    };
    std::vector<Row> rows = {
        {"Mutex", averageMs([&] { raceWithLock(mutexLock, threads, benchLength, false); }, repeats)},
        {"Semaphore", averageMs([&] { raceWithLock(semaphoreLock, threads, benchLength, false); }, repeats)},
        {"SpinLock", averageMs([&] { raceWithLock(spinLock, threads, benchLength, false); }, repeats)},
        {"SpinWait", averageMs([&] { raceWithLock(spinWaitLock, threads, benchLength, false); }, repeats)},
        {"Monitor", averageMs([&] { raceWithLock(monitor, threads, benchLength, false); }, repeats)},
        {"Barrier", averageMs([&] { raceWithBarrier(threads, benchLength, false); }, repeats)},
    };

    // русские буквы в UTF-8 по 2 байта, setw их считает неверно - заголовок выровнен вручную
    std::cout << "Примитив       Время, мс    нс на символ\n";
    for (const Row& row : rows) {
        double nsPerChar = row.ms * 1e6 / (static_cast<double>(threads) * benchLength);
        std::cout << std::left << std::setw(12) << row.name << std::right << std::fixed
                  << std::setprecision(2) << std::setw(12) << row.ms << std::setw(16)
                  << nsPerChar << '\n';
    }
    return 0;
}
