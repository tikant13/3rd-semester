#include <iostream>
#include <sstream>
#include <cstdlib>
#include "card.h"
using namespace std;

int daysInMonth(int month, int year){
    int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0)){
        days[1] = 29; // високосный год
    }
    return days[month - 1];
}

int readDate(){
    string s;
    cin >> s;
    stringstream input(s);
    int day, month, year;
    char a, b, extra;
    if (!(input >> day >> a >> month >> b >> year) || a != '.' || b != '.' || input >> extra){
        return -1;
    }
    if (year < 1 || year > 9999 || month < 1 || month > 12){
        return -1;
    }
    if (day < 1 || day > daysInMonth(month, year)){
        return -1;
    }
    // Например, 05.03.2025 станет 20250305. Так даты можно сравнивать как числа
    return year * 10000 + month * 100 + day;
}

long long toKopecks(string s){
    size_t pos = s.find_first_of(".,");
    if (pos == string::npos){
        s += "00"; // ввели только рубли
    } else {
        int len = (int)s.size() - (int)pos - 1;
        if (pos == 0 || len < 1 || len > 2){
            return -1;
        }
        s.erase(pos, 1); // убираем запятую
        if (len == 1){
            s += "0"; // 12,5 руб. это 1250 коп.
        }
    }
    // Даже при миллионе записей сумма должна поместиться в long long
    if (s.size() > 12 || s.find_first_not_of("0123456789") != string::npos){
        return -1;
    }
    return stoll(s);
}

bool Card::Read(){
    cout << "ФИО: ";
    getline(cin >> ws, fio);
    cout << "Номер карты: ";
    getline(cin, number);
    if (number.find_first_not_of("0123456789 ") != string::npos ||
        number.find_first_of("0123456789") == string::npos){
        return false;
    }
    cout << "Дата (дд.мм.гггг): ";
    date = readDate();
    cout << "Номер операции и сумма в рублях: ";
    string s;
    if (!(cin >> type >> s)){
        return false;
    }
    money = toKopecks(s);
    return date != -1 && type >= 1 && type <= 4 && money >= 0;
}

void generate(Card arr[], int n){
    srand(10); // при повторном запуске получим тот же массив
    for (int i = 0; i < n; ++i){
        arr[i].fio = "Клиент " + to_string(i + 1);
        arr[i].number = to_string(1000000000000000LL + i);
        int month = rand() % 12 + 1;
        int day = rand() % daysInMonth(month, 2025) + 1;
        arr[i].date = 20250000 + month * 100 + day;
        arr[i].type = rand() % 4 + 1;
        arr[i].money = rand() % 100000 + 1;
    }
}

void printMoney(long long sum){
    cout << sum / 100 << ",";
    if (sum % 100 < 10){
        cout << "0";
    }
    cout << sum % 100 << " руб." << endl;
}
