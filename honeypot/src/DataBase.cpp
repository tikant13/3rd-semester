#include "DataBase.h"

#include <iostream>
#include <stdexcept>
#include <string>

// Подключение к локальной базе данных
DataBase::DataBase() : db(
          "host=127.0.0.1 "
          "port=5432 "
          "dbname=honeypot "
          "user=honeypot_user "
          "connect_timeout=5"
          ){
    const char* createUsersTable =
        "CREATE TABLE IF NOT EXISTS public.usersHoneypot ("
        "id INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY, "
        "login TEXT NOT NULL UNIQUE, "
        "password_hash TEXT NOT NULL "
        ");";

    pqxx::work workDb(db);

    workDb.exec(createUsersTable);

    // Ограничиваем количество администраторов
    workDb.exec("CREATE UNIQUE INDEX IF NOT EXISTS users_one_admin ON public.usersHoneypot ((1));");

    workDb.commit();
}

// Проверка наличия администратора
bool DataBase::prepareAdminLogin()
{
    pqxx::work workDb(db);

    pqxx::result result = workDb.exec("SELECT EXISTS (SELECT 1 FROM public.usersHoneypot);");

    workDb.commit();

    return result[0][0].as<bool>();
}

// Регистрация администратора
bool DataBase::addUser(const std::string& login, const std::string& hash)
{
    pqxx::work workDb(db);

    pqxx::result result = workDb.exec_params(
        "INSERT INTO public.usersHoneypot (login, password_hash) "
        "VALUES ($1, $2) "
        "ON CONFLICT DO NOTHING "
        "RETURNING id;",
        login, hash
        );

    workDb.commit();

    return !result.empty();
}

// Получение хеша пароля администратора
std::optional<std::string> DataBase::getUserHash(const std::string& login)
{
    pqxx::work workDb(db);

    pqxx::result result = workDb.exec_params(
        "SELECT password_hash FROM public.usersHoneypot WHERE login = $1;",
        login
        );

    workDb.commit();

    if (result.empty()) {
        return std::nullopt;
    }

    return result[0][0].as<std::string>();
}

// Подключение к серверной базе данных
EventJournal::EventJournal() : db(
          "host=/var/run/postgresql "
          "port=5432 "
          "dbname=honeypot "
          "user=hp_agent "
          "connect_timeout=5"
          ){
    pqxx::work workDb(db);

    workDb.exec("SET statement_timeout = '5s';");
    workDb.exec("SET lock_timeout = '2s';");

    // Проверяем наличие необходимых прав
    pqxx::result result = workDb.exec(
        "SELECT current_user = 'hp_agent' "
        "AND current_database() = 'honeypot' "
        "AND has_schema_privilege('hp', 'USAGE') "
        "AND has_column_privilege('hp.attempts', 'username', 'INSERT') "
        "AND has_column_privilege('hp.attempts', 'client', 'INSERT') "
        "AND has_column_privilege('hp.attempts', 'ip', 'INSERT') "
        "AND NOT has_column_privilege('hp.attempts', 'id', 'INSERT') "
        "AND NOT has_column_privilege('hp.attempts', 'time', 'INSERT') "
        "AND NOT has_any_column_privilege('hp.attempts', 'SELECT') "
        "AND NOT has_any_column_privilege('hp.attempts', 'UPDATE') "
        "AND NOT has_table_privilege('hp.attempts', 'DELETE, TRUNCATE');"
        );

    if (result.empty() || !result[0][0].as<bool>()) {
        throw std::runtime_error("Недостаточные или избыточные права пользователя БД");
    }

    workDb.commit();

    std::cout << "Серверная база данных подключена" << std::endl;
}

// Сохранение метаданных события
void EventJournal::record(const std::string& username, const std::string& client, const std::string& ip)
{
    pqxx::work workDb(db);

    workDb.exec_params(
        "INSERT INTO hp.attempts (username, client, ip) "
        "VALUES (NULLIF($1::text, ''), NULLIF($2::text, ''), $3::inet);",
        username, client, ip
        );

    workDb.commit();
}
