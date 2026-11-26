#include <iostream>
#include "DataBase.h"
#include <sqlite3.h>
#include <stdexcept>

DataBase::DataBase(){
    if (sqlite3_open("honeypot.db", &db) != SQLITE_OK){ // создаём/открываем базу данных
        std::cerr <<"Ошибка открытия базы данных: "<< sqlite3_errmsg(db) << std::endl; // текст последней ошибки
        sqlite3_close(db);
        throw std::runtime_error("Не удалось открыть базу данных");
    }
    const char* CreateTable =
    " CREATE TABLE IF NOT EXISTS attempts ("
    " id INTEGER PRIMARY KEY AUTOINCREMENT ,"
    " time TEXT NOT NULL, "
    " username TEXT, "
    " password TEXT, "
    " client TEXT, "
    " ip TEXT "
    " ); ";

    char* err = nullptr;
    if (sqlite3_exec(db, CreateTable, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "ошибка при создании таблицы: " << err;
        sqlite3_free(err);
        sqlite3_close(db);
        throw std::runtime_error("Не удалось создать таблицу");
    }
}

DataBase::~DataBase(){
    if (db != nullptr){
        sqlite3_close(db);
    }
}

bool DataBase::saveAttempt(const char* username, const char* password, const char* client, const char* ip){
    const char* sql = "INSERT INTO attempts (time, username, password, client, ip) " "VALUES (datetime('now'), ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Ошибка подготовки SQL: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }

    if (sqlite3_bind_text(stmt, 1, username, -1, SQLITE_TRANSIENT) != SQLITE_OK){ // вставляем вместо первого ? username
        std::cerr << "Ошибка при добавлении пользователя " << std::endl; 
        sqlite3_finalize(stmt);
        return false;
    }

    if (sqlite3_bind_text(stmt, 2, password, -1, SQLITE_TRANSIENT) != SQLITE_OK){ 
        std::cerr << "Ошибка при добавлении пароля " << std::endl; 
        sqlite3_finalize(stmt);
        return false;
    }

    if (sqlite3_bind_text(stmt, 3, client, -1, SQLITE_TRANSIENT) != SQLITE_OK){
        std::cerr << "Ошибка при добавлении клиента " << std::endl; 
        sqlite3_finalize(stmt);
        return false;
    }

    if (sqlite3_bind_text(stmt, 4, ip, -1, SQLITE_TRANSIENT) != SQLITE_OK){
        std::cerr << "Ошибка при ip клиента " << std::endl; 
        sqlite3_finalize(stmt);
        return false;
    }

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        std::cerr << "Ошибка выполнения SQL: " << sqlite3_errmsg(db) << std::endl;
        sqlite3_finalize(stmt);
        return false;
    }
    sqlite3_finalize(stmt);
    return true;
}