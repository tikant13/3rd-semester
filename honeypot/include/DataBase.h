#pragma once
#include <sqlite3.h>

class DataBase {
private:
    sqlite3* db = nullptr;
public:
    DataBase();
    ~DataBase();

    // запрещаем копирование
    DataBase(const DataBase&) = delete;
    DataBase& operator=(const DataBase&) = delete;

    bool saveAttempt(const char* username, const char* password, const char* client, const char* ip);
};