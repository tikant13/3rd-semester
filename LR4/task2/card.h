#pragma once
#include <string>
using namespace std;

struct Card {
    string fio;
    string number; // у номера могут быть нули в начале
    int date; // год, месяц и день одним числом
    int type; // 1 - пополнение, 2 - снятие, 3 - перевод, 4 - оплата
    long long money; // в копейках

    bool Read();
};

int readDate();
void generate(Card arr[], int n);
void printMoney(long long sum);
