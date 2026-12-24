#include <iostream>
#include "bank.h"
using namespace std;

bool readRow(int arr[], int m){
    for (int i = 0; i < m; ++i){
        if (!(cin >> arr[i]) || arr[i] < 0 || arr[i] > 1000000){
            return false;
        }
    }
    return true;
}

bool Bank::Read(){
    cout << "Введите количество процессов и видов ресурсов: ";
    if (!(cin >> n >> m) || n < 1 || n > 100 || m < 1 || m > 20){
        return false;
    }
    cout << "Свободные ресурсы (по одному числу на каждый вид): ";
    if (!readRow(freeRes, m)){
        return false;
    }
    for (int i = 0; i < n; ++i){
        cout << "Сколько выдали P" << i << ": ";
        if (!readRow(given[i], m)){
            return false;
        }
        cout << "Максимум для P" << i << ": ";
        if (!readRow(maximum[i], m)){
            return false;
        }
        for (int j = 0; j < m; ++j){
            if (given[i][j] > maximum[i][j]){
                return false;
            }
        }
    }
    return true;
}

void Bank::Print(){
    cout << "Свободно: ";
    for (int j = 0; j < m; ++j){
        cout << freeRes[j] << " ";
    }
    cout << endl << "Процесс / Выдано / Максимум / Осталось" << endl;
    for (int i = 0; i < n; ++i){
        cout << "P" << i << "  / ";
        for (int j = 0; j < m; ++j){
            cout << given[i][j] << " ";
        }
        cout << "/ ";
        for (int j = 0; j < m; ++j){
            cout << maximum[i][j] << " ";
        }
        cout << "/ ";
        for (int j = 0; j < m; ++j){
            cout << maximum[i][j] - given[i][j] << " ";
        }
        cout << endl;
    }
}

bool Bank::safe(int order[]){
    int work[20];
    bool done[100] = {};
    for (int j = 0; j < m; ++j){
        work[j] = freeRes[j]; // проверяем на копии
    }

    int count = 0;
    while (count < n){
        bool found = false;
        for (int i = 0; i < n; ++i){
            if (done[i]){
                continue;
            }
            // Хватит ли процессу всех видов ресурсов?
            bool canFinish = true;
            for (int j = 0; j < m; ++j){
                int need = maximum[i][j] - given[i][j];
                if (need > work[j]){
                    canFinish = false;
                    break;
                }
            }
            if (canFinish){
                for (int j = 0; j < m; ++j){
                    work[j] += given[i][j]; // процесс закончил и вернул ресурсы
                }
                order[count] = i;
                ++count;
                done[i] = true;
                found = true;
            }
        }
        if (!found){
            return false; // за весь проход никто не смог закончить
        }
    }
    return true;
}

void Bank::request(int id, int ask[]){
    Bank temp = *this; // сначала пробуем выдать ресурсы на копии
    for (int j = 0; j < m; ++j){
        if (ask[j] > maximum[id][j] - given[id][j]){
            cout << "Отказ: превышен максимум" << endl;
            return;
        }
        if (ask[j] > freeRes[j]){
            cout << "Нужно подождать, не хватает ресурсов" << endl;
            return;
        }
        temp.freeRes[j] -= ask[j];
        temp.given[id][j] += ask[j];
    }
    int order[100];
    if (temp.safe(order)){
        *this = temp;
        cout << "Ресурсы выданы" << endl;
    } else {
        cout << "Отказ: состояние станет небезопасным" << endl;
    }
}

void banker(){
    // Пример на 5 процессов и 3 вида ресурсов
    Bank bank = {5, 3, {3, 3, 2},
        {{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}},
        {{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}}};

    int mode;
    cout << "1 - готовый пример, 2 - ввести свои данные: ";
    if (!(cin >> mode) || (mode != 1 && mode != 2)){
        cout << "Ошибка: нет такого режима" << endl;
        return;
    }
    if (mode == 2 && !bank.Read()){
        cout << "Ошибка в данных" << endl;
        return;
    }

    while (true){
        bank.Print();
        int order[100];
        if (!bank.safe(order)){
            cout << "Состояние небезопасно" << endl;
            return;
        }
        cout << "Безопасная последовательность: ";
        for (int i = 0; i < bank.n; ++i){
            cout << "P" << order[i] << " ";
        }
        cout << endl;

        int id, ask[20];
        cout << "Номер процесса для запроса (-1 для выхода): ";
        if (!(cin >> id) || id == -1){
            return;
        }
        cout << "Введите запрос: ";
        if (id < 0 || id >= bank.n || !readRow(ask, bank.m)){
            cout << "Ошибка в запросе" << endl;
            return;
        }
        bank.request(id, ask);
    }
}
