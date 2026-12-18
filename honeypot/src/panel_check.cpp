#include <pqxx/pqxx>
#include <sodium.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <stdexcept>

// Проверка логина и пароля
bool checkLogin(pqxx::work& tx,
                const std::string& login,
                const std::string& password)
{
    auto rows = tx.exec_params(
        "SELECT password_hash "
        "FROM public.usersHoneypot "
        "WHERE login = $1",
        login
    );

    // Если пользователь не найден
    if (rows.empty()) {
        char dummy[crypto_pwhash_STRBYTES];

        int rc = crypto_pwhash_str(
            dummy,
            password.data(),
            password.size(),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE
        );

        sodium_memzero(dummy, sizeof(dummy));

        if (rc != 0) {
            throw std::runtime_error("hash");
        }

        return false;
    }

    // Проверяем пароль
    return crypto_pwhash_str_verify(
        rows[0][0].c_str(),
        password.data(),
        password.size()
    ) == 0;
}

int main()
{
    if (sodium_init() < 0 || isatty(STDIN_FILENO)) {
        std::cerr << "Ошибка инициализации или запуска. "
                     "Используй скрипт проверки.\n";
        return 2;
    }

    std::string login;
    std::string password;

    if (!std::getline(std::cin, login) ||
        !std::getline(std::cin, password) ||
        login.empty() || password.empty()) {

        sodium_memzero(password.data(), password.size());

        std::cout << "Неверный логин или пароль\n";
        return 1;
    }

    try {
        pqxx::connection db(
            "host=127.0.0.1 "
            "port=5432 "
            "dbname=honeypot "
            "user=hp_panel "
            "connect_timeout=5"
        );

        pqxx::work tx(db);

        bool valid = checkLogin(tx, login, password);

        sodium_memzero(password.data(), password.size());

        if (!valid) {
            std::cout << "Неверный логин или пароль\n";
            return 1;
        }

        // Выполняется только после успешного входа
        auto result = tx.exec(
            "SELECT COUNT(id) "
            "FROM public.attemptsHoneypot"
        );

        tx.commit();

        std::cout << "Вход выполнен. Записей в журнале: " << result[0][0].as<long long>() << '\n';

        return 0;

    } catch (const std::exception&) {

        sodium_memzero(password.data(), password.size());

        std::cerr << "Ошибка проверки. Проверь подключение и права роли hp_panel.\n";

        return 2;
    }
}