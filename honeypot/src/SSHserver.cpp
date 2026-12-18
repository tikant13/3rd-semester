#include "SSHserver.h"
#include "DataBase.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <memory>
#include <chrono>
#include <thread>
#include <cstring>
#include <cstdlib>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>

namespace {

// Получение адреса прослушивания
std::string listenAddress(){
    const char* configured = std::getenv("HP_BIND_ADDRESS");

    if (configured == nullptr || *configured == '\0') {
        return "127.0.0.1";
    }

    in_addr address4{};
    in6_addr address6{};

    if (inet_pton(AF_INET, configured, &address4) != 1 &&
        inet_pton(AF_INET6, configured, &address6) != 1) {
        throw std::runtime_error("Некорректный адрес прослушивания");
    }

    return configured;
}

// Ограничение длины и удаление управляющих символов
std::string metadata(const char* input, std::size_t limit){
    std::string result;

    if (input == nullptr) {
        return result;
    }

    for (std::size_t i = 0; i < limit && input[i] != '\0'; ++i) {
        unsigned char c = static_cast<unsigned char>(input[i]);

        if (c >= 32 && c <= 126) {
            result += static_cast<char>(c);
        } else {
            result += '?';
        }
    }

    return result;
}

// Получение IP-адреса клиента
std::string peerAddress(ssh_session session){
    int fd = ssh_get_fd(session);

    if (fd < 0) {
        return {};
    }

    sockaddr_storage address{};
    socklen_t addressLength = sizeof(address);

    int result = getpeername(fd, reinterpret_cast<sockaddr*>(&address), &addressLength);

    if (result != 0) {
        return {};
    }

    char ip[NI_MAXHOST]{};

    int resultIP = getnameinfo(
        reinterpret_cast<sockaddr*>(&address),
        addressLength, ip, sizeof(ip), nullptr, 0, NI_NUMERICHOST
        );

    if (resultIP != 0) {
        return {};
    }

    return ip;
}

// Освобождение ресурсов клиентского соединения
void closeSession(ssh_session session){
    if (ssh_is_connected(session)) {
        ssh_disconnect(session);
    }

    ssh_free(session);
}

}

// Конструктор сервера
SSHserver::SSHserver(EventJournal& log) : journal(log), address(listenAddress()){
    if (ssh_init() != SSH_OK) {
        throw std::runtime_error("Не удалось инициализировать libssh");
    }

    listener = ssh_bind_new();

    if (listener == nullptr) {
        ssh_finalize();
        throw std::runtime_error("Ошибка создания SSH-сервера");
    }

    const int readConfig = 0;

    // Настройка параметров сервера
    if (ssh_bind_options_set(listener, SSH_BIND_OPTIONS_PROCESS_CONFIG, &readConfig) != SSH_OK ||
        ssh_bind_options_set(listener, SSH_BIND_OPTIONS_BINDADDR, address.c_str()) != SSH_OK ||
        ssh_bind_options_set(listener, SSH_BIND_OPTIONS_BINDPORT_STR, "22") != SSH_OK ||
        ssh_bind_options_set(listener, SSH_BIND_OPTIONS_HOSTKEY, "Key/ssh_host_ed25519_key") != SSH_OK)
    {
        ssh_bind_free(listener);
        ssh_finalize();

        throw std::runtime_error("Ошибка настройки SSH-сервера");
    }
}

// Деструктор сервера
SSHserver::~SSHserver(){
    if (listener != nullptr) {
        ssh_bind_free(listener);
    }

    ssh_finalize();
}

// Запуск сервера
void SSHserver::run(){
    if (ssh_bind_listen(listener) != SSH_OK) {
        throw std::runtime_error("Ошибка запуска SSH-сервера");
    }

    std::cout << "Сервер слушает " << address << ":22" << std::endl;

    while (true) {
        std::unique_ptr<ssh_session_struct, decltype(&closeSession)> session(ssh_new(), &closeSession);

        if (!session) {
            throw std::runtime_error("Ошибка создания SSH-сессии");
        }

        if (ssh_bind_accept(listener, session.get()) != SSH_OK) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        handleClient(session.get());
    }
}

// Обработка клиентского подключения
void SSHserver::handleClient(ssh_session session){
    std::string ip = peerAddress(session);

    if (ip.empty()) {
        return;
    }

    // Ограничиваем продолжительность обработки клиента
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);

    ssh_set_blocking(session, 0);

    int status;

    // Обмен ключами
    do {
        status = ssh_handle_key_exchange(session);

        if (status == SSH_AGAIN) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

    } while (status == SSH_AGAIN && std::chrono::steady_clock::now() < deadline);

    if (status != SSH_OK) {
        return;
    }

    // Получаем идентификационную строку клиента
    std::string client = metadata(ssh_get_clientbanner(session), 255);

    ssh_set_auth_methods(session, SSH_AUTH_METHOD_PUBLICKEY);

    bool serviceAccepted = false;

    while (std::chrono::steady_clock::now() < deadline && ssh_is_connected(session)) {

        std::unique_ptr<ssh_message_struct, decltype(&ssh_message_free)> msg(
            ssh_message_get(session), &ssh_message_free
            );

        if (!msg) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        int type = ssh_message_type(msg.get());

        // Обработка служебного запроса SSH
        if (type == SSH_REQUEST_SERVICE && !serviceAccepted) {
            const char* service = ssh_message_service_service(msg.get());

            if (service != nullptr && std::strcmp(service, "ssh-userauth") == 0) {

                if (ssh_message_service_reply_success(msg.get()) != SSH_OK) {
                    return;
                }

                serviceAccepted = true;
                continue;
            }
        }

        // Регистрация события аутентификации
        if (type == SSH_REQUEST_AUTH) {
            std::string username = metadata(ssh_message_auth_user(msg.get()), 128);

            ssh_message_reply_default(msg.get());

            journal.record(username, client, ip);

            return;
        }

        ssh_message_reply_default(msg.get());

        return;
    }
}
