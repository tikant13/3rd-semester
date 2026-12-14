#include <iostream>
#include "DataBase.h"
#include <string>

DataBase::DataBase() : db(
    "host=127.0.0.1 "
    "port=5432 "
    "dbname=honeypot "
    "user=honeypot_user "
    "connect_timeout = 5 "
){
    const char* CreateTable =
        "CREATE TABLE IF NOT EXISTS attemptsHoneypot ("
        "id INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY, "
        "time TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP, "
        "username TEXT, "
        "password TEXT, "
        "client TEXT, "
        "ip INET "
        ");";

    pqxx::work workDb(db); // начинаем работу с базой через подключение к ней
    workDb.exec(CreateTable);
    workDb.commit(); // сохраняем изменения
    std::cout << "База данных успешно подключена" << std::endl;
}

bool DataBase::saveAttempt(const char* username, const char* password, const char* client, const char* ip) {
    const char* sql = "INSERT INTO attemptsHoneypot (username, password, client, ip)"
        "VALUES ($1, $2, $3, $4);";
    
    std::string clientText = "";
    if (client != nullptr) {
        clientText = client;
    }

    try {
        pqxx::work workDb(db);
        workDb.exec_params(sql, username, password, clientText, ip);
        workDb.commit();
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка сохранения попытки входа: " << e.what() << std::endl;
        return false;
    }
}

// возращаем все записи из таблицы
pqxx::result DataBase::getAttempts() {
    pqxx::work workDb(db);

    pqxx::result result = workDb.exec(
        "SELECT id, time, username, password, ip, client "
        "FROM attemptsHoneypot "
        "ORDER BY id; "
    );
    workDb.commit();
    return result;
}

// находим записи с определённым ip адрессом
pqxx::result DataBase::getAttemptsIp(const std::string& ip) {
    pqxx::work workDb(db);
    pqxx::result result = workDb.exec_params(
        "SELECT id, time, username, password, ip, client "
        "FROM attemptsHoneypot "
        "WHERE ip = $1 "
        "ORDER BY id;",
        ip
    );
    workDb.commit();
    return result;
}

// роиск попыток входа по ip
pqxx::result DataBase::getIpStat() {
    pqxx::work workDb(db);
    pqxx::result result = workDb.exec(
        "SELECT ip, COUNT(*) AS attempts_count "
        "FROM attemptsHoneypot "
        "GROUP BY ip "
        "ORDER BY attempts_count DESC;"
    );
    workDb.commit();
    return result;
}

// Получение информации о страницах
AttemptPages DataBase::getAttemptPages(const std::string& ip) {
    AttemptPages pages;
    pqxx::work workDb(db);
    pqxx::result result;

    if (ip.empty()) {
        result = workDb.exec(
            "SELECT COUNT(*), COALESCE(MAX(id), 0) "
            "FROM attemptsHoneypot;"
            );
    } else {
        result = workDb.exec_params(
            "SELECT COUNT(*), COALESCE(MAX(id), 0) "
            "FROM attemptsHoneypot "
            "WHERE ip = $1;",
            ip
            );
    }

    pages.total = result[0][0].as<int>();
    pages.maxId = result[0][1].as<int>();
    pages.ip = ip;
    workDb.commit();

    return pages;
}

// Получение записей определённой страницы
pqxx::result DataBase::getAttempts(const AttemptPages& pages) {
    pqxx::work workDb(db);
    pqxx::result result;

    if (pages.ip.empty()) {
        result = workDb.exec_params(
            "SELECT id, "
            "to_char(time, 'DD.MM.YYYY HH24:MI:SS') AS formatted_time, "
            "username, password, ip, client "
            "FROM attemptsHoneypot "
            "WHERE id <= $1 "
            "ORDER BY time DESC, id DESC "
            "LIMIT $2 OFFSET $3;",
            pages.maxId,
            pages.pageSize,
            pages.offset()
            );
    } else {
        result = workDb.exec_params(
            "SELECT id, "
            "to_char(time, 'DD.MM.YYYY HH24:MI:SS') AS formatted_time, "
            "username, password, ip, client "
            "FROM attemptsHoneypot "
            "WHERE id <= $1 AND ip = $2 "
            "ORDER BY time DESC, id DESC "
            "LIMIT $3 OFFSET $4;",
            pages.maxId,
            pages.ip,
            pages.pageSize,
            pages.offset()
            );
    }

    workDb.commit();
    return result;
}
