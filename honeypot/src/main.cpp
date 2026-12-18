#include "SSHserver.h"
#include "DataBase.h"

#include <iostream>
#include <exception>
#include <string>
#include <csignal>

int main(int argc, char* argv[])
{
    bool checkOnly = argc == 2 && std::string(argv[1]) == "--check-db";

    if (argc != 1 && !checkOnly) {
        std::cerr << "Использование: honeypot [--check-db]" << std::endl;
        return 2;
    }

    std::signal(SIGPIPE, SIG_IGN);

    try {
        EventJournal journal;

        // Проверка подключения к базе без запуска SSH-сервера
        if (checkOnly) {
            std::cout << "Права доступа к журналу успешно проверены" << std::endl;
            return 0;
        }

        SSHserver server(journal);

        server.run();

    } catch (const pqxx::broken_connection&) {
        std::cerr << "Не удалось подключиться к PostgreSQL" << std::endl;

    } catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка PostgreSQL. SQLSTATE: " << e.sqlstate() << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
    }

    return 1;
}
