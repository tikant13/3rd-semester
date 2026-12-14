#pragma once
#include <pqxx/pqxx>
#include <string>
#include "AttemptPages.h"

class DataBase {
private:
    pqxx::connection db;
public:
    DataBase();
    ~DataBase() = default;
    pqxx::result getAttempts();

    // запрещаем копирование
    DataBase(const DataBase&) = delete;
    DataBase& operator=(const DataBase&) = delete;

    bool saveAttempt(const char* username, const char* password, const char* client, const char* ip);
    pqxx::result getAttemptsIp(const std::string& ip);
    pqxx::result getIpStat();
    // Получение информации о страницах
    AttemptPages getAttemptPages(const std::string& ip);
    // Получение записей определённой страницы
    pqxx::result getAttempts(const AttemptPages& pages);
};
