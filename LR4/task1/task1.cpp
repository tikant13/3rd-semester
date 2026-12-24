#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <iomanip>
#include "test.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

using namespace std;

struct Racer {
    char symbol;
    int delay[50]; // сколько миллисекунд ждать перед каждым шагом
    int pos = 0;
    int place = 0;
};

Racer racers[16];
int n, lengthTrack, finished = 0;
mutex screen;
bool animate;

// Если вывод идёт в файл, достаточно напечатать итог гонки
bool isConsole(){
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    return GetConsoleMode(out, &mode) && SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
    return isatty(STDOUT_FILENO);
#endif
}

// У каждого потока своя дорожка
void printRace(){
    for (int i = 0; i < n; ++i){
        int pos = racers[i].pos;
        cout << i + 1 << "\t|" << string(pos, '.') << racers[i].symbol;
        cout << string(lengthTrack - pos, ' ') << "|";
        if (racers[i].place != 0){
            cout << " Место " << racers[i].place;
        }
        cout << '\n';
    }
    cout.flush();
}

void run(int id){
    for (int i = 0; i < lengthTrack; ++i){
        this_thread::sleep_for(chrono::milliseconds(racers[id].delay[i]));
        // Пока один поток меняет позицию и рисует гонку, остальные ждут
        lock_guard<mutex> lock(screen);
        ++racers[id].pos;
        if (racers[id].pos == lengthTrack){
            ++finished;
            racers[id].place = finished;
        }
        if (animate){
            cout << "\033[" << n << "A"; // поднимаем курсор к первой дорожке
            printRace();
        }
    }
}

void race(){
    finished = 0;
    animate = isConsole();
    srand(time(nullptr));
    string symbols;
    for (int i = 33; i <= 126; ++i){
        symbols += (char)i;
    }
    for (int i = 0; i < n; ++i){
        int k = rand() % symbols.size();
        racers[i].pos = 0;
        racers[i].place = 0;
        racers[i].symbol = symbols[k];
        symbols.erase(k, 1); // у потоков разные символы
        for (int j = 0; j < lengthTrack; ++j){
            racers[i].delay[j] = 15 + rand() % 51;
        }
    }
    if (animate){
        printRace();
    }
    thread threads[16];
    for (int i = 0; i < n; ++i){
        threads[i] = thread(run, i);
    }
    for (int i = 0; i < n; ++i){
        threads[i].join();
    }
    if (!animate){
        printRace();
    }
    for (int i = 0; i < n; ++i){
        if (racers[i].place == 1){
            cout << "Победил поток " << i + 1 << " (" << racers[i].symbol << ")" << endl;
        }
    }
}

// Время вывода и задержки из гонки в замеры не входят
void compare(int steps){
    string names[6] = {"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"};
    cout << "Время в мс" << endl;
    cout << "Метод       Первый запуск    Среднее       Медиана" << endl;
    for (int i = 0; i < 6; ++i){
        double times[5];
        double sum = 0;
        for (int j = 0; j < 5; ++j){
            Test test(i + 1, n, steps);
            auto start = chrono::steady_clock::now();
            int count = test.Run();
            auto finish = chrono::steady_clock::now();
            if (count != n * steps){
                cout << "Ошибка при записи символов" << endl;
                return;
            }
            times[j] = chrono::duration<double, milli>(finish - start).count();
            sum += times[j];
        }
        cout << left << setw(12) << names[i] << setw(17) << times[0];
        sort(times, times + 5);
        cout << setw(14) << sum / 5 << times[2] << endl;
    }
}

int main(){
    int mode;
    cout << "1 - гонка, 2 - сравнение, 3 - оба задания: ";
    if (!(cin >> mode) || mode < 1 || mode > 3){
        cout << "Ошибка: нет такого режима" << endl;
        return 1;
    }
    cout << "Число потоков: ";
    if (!(cin >> n) || n < 1 || n > 16){
        cout << "Ошибка: нужно от 1 до 16 потоков" << endl;
        return 1;
    }
    if (mode == 1 || mode == 3){
        cout << "Длина дорожки: ";
        if (!(cin >> lengthTrack) || lengthTrack < 1 || lengthTrack > 50){
            cout << "Ошибка: длина от 1 до 50" << endl;
            return 1;
        }
        race();
    }
    if (mode == 2 || mode == 3){
        int steps;
        cout << "Сколько символов записывает каждый поток? ";
        if (!(cin >> steps) || steps < 1 || steps > 100000){
            cout << "Ошибка: нужно от 1 до 100000 символов" << endl;
            return 1;
        }
        compare(steps);
    }
    return 0;
}
