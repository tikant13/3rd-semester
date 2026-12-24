#include <iostream>
#include <thread>
#include <functional>
#include <chrono>
#include <vector>
#include "card.h"

using namespace std;

// Считаем от left до right, сам right не входит
void getSum(const Card arr[], int left, int right, int type, int d1, int d2, long long& sum){
    sum = 0;
    for (int i = left; i < right; ++i){
        if (arr[i].type == type && arr[i].date >= d1 && arr[i].date <= d2){
            sum += arr[i].money;
        }
    }
}

long long parallelSum(const Card arr[], int n, int k, int type, int d1, int d2){
    thread threads[128];
    long long sums[128];
    for (int i = 0; i < k; ++i){
        int left = n * i / k;
        int right = n * (i + 1) / k;
        // каждый поток пишет в свою ячейку, поэтому мьютекс не нужен
        threads[i] = thread(getSum, arr, left, right, type, d1, d2, ref(sums[i]));
    }

    long long res = 0;
    for (int i = 0; i < k; ++i){
        threads[i].join(); // ждём поток, потом берём его сумму
        res += sums[i];
    }
    return res;
}

int main(){
    int n, k;
    cout << "Введите количество записей и потоков: ";
    if (!(cin >> n >> k) || n < 0 || n > 1000000 || k < 1 || k > 128){
        cout << "Ошибка: нужно от 0 до 1000000 записей и от 1 до 128 потоков" << endl;
        return 1;
    }
    if (k > n){
        k = n; // нет смысла создавать потоки для пустых участков
    }

    cout << "1 - пополнение, 2 - снятие, 3 - перевод, 4 - оплата" << endl;
    vector<Card> arr(n);
    if (n > 0){
        int mode;
        cout << "1 - ввести вручную, 2 - сгенерировать за 2025 год: ";
        if (!(cin >> mode) || (mode != 1 && mode != 2)){
            cout << "Ошибка: неверный способ ввода" << endl;
            return 1;
        }
        if (mode == 1){
            for (int i = 0; i < n; ++i){
                cout << "Запись " << i + 1 << endl;
                if (!arr[i].Read()){
                    cout << "Ошибка в записи " << i + 1 << endl;
                    return 1;
                }
            }
        } else {
            generate(arr.data(), n);
        }
    }

    int type;
    cout << "Какую операцию посчитать? ";
    if (!(cin >> type) || type < 1 || type > 4){
        cout << "Ошибка: нет такой операции" << endl;
        return 1;
    }
    cout << "Введите две даты через пробел (дд.мм.гггг): ";
    int d1 = readDate();
    int d2 = readDate();
    if (d1 == -1 || d2 == -1 || d1 > d2){
        cout << "Ошибка: неверный период" << endl;
        return 1;
    }

    // Сначала проходим по всему массиву сами
    long long sum1;
    auto start = chrono::steady_clock::now();
    getSum(arr.data(), 0, n, type, d1, d2, sum1);
    auto finish = chrono::steady_clock::now();
    double time1 = chrono::duration<double, milli>(finish - start).count();

    // Теперь делим тот же массив между потоками
    start = chrono::steady_clock::now();
    long long sum2 = parallelSum(arr.data(), n, k, type, d1, d2);
    finish = chrono::steady_clock::now();
    double time2 = chrono::duration<double, milli>(finish - start).count();

    cout << "Без многопоточности: ";
    printMoney(sum1);
    cout << "Время: " << time1 << " мс" << endl;
    cout << "С многопоточностью (" << k << "): ";
    printMoney(sum2);
    cout << "Время: " << time2 << " мс" << endl;
    if (sum1 != sum2){
        cout << "Ошибка: суммы не совпали" << endl;
        return 1;
    }
    return 0;
}
