#include <iostream>
#include "SSHserver.h"
#include <stdexcept>
#include "DataBase.h"
#include <sys/socket.h>
#include <netdb.h>
#include <chrono>

SSHserver::SSHserver(DataBase& db) : database(db){
    if(ssh_init() != SSH_OK){
        throw std::runtime_error("Не удалось инициализировать libssh");
    }

    bind = ssh_bind_new(); // дверь сервера порт, ключ хоста, баннер

    if (bind == nullptr) {
        ssh_finalize();
        throw std::runtime_error("Ошибка с bind");
    }

    // Задаём порт
    if (ssh_bind_options_set(bind, SSH_BIND_OPTIONS_BINDPORT_STR, "2222") != SSH_OK) {
        ssh_bind_free(bind); 
        ssh_finalize();
        throw std::runtime_error("Ошибка порта");
    }

    // Путь к секретному ключу сервера
    if (ssh_bind_options_set(bind, SSH_BIND_OPTIONS_HOSTKEY, "Key/ssh_host_ed25519_key") !=SSH_OK){
        ssh_bind_free(bind);
        ssh_finalize();
        throw std::runtime_error("Ошибка ключа");
    }

    // Баннер того как сервер представится клиенту 
    if (ssh_bind_options_set(bind, SSH_BIND_OPTIONS_BANNER, "OpenSSH_8.9p1 Ubuntu-3ubuntu0.10") !=SSH_OK){
        ssh_bind_free(bind);
        ssh_finalize();
        throw std::runtime_error("Ошибка банера");
    }

}

SSHserver::~SSHserver(){
    if (bind != nullptr){
        ssh_bind_free(bind);
    }
    ssh_finalize();
}

void SSHserver::run(){
    //Начинаем слушать порт
    if (ssh_bind_listen(bind) != SSH_OK){
        throw std::runtime_error("Ошибка запуска сервера");
    } 

    std::cout << "Сервер слушает порт 2222" << std::endl;

    while (true){
        ssh_session session = ssh_new(); // создаём новую сессию для клиента

        if (session == nullptr){
            throw std::runtime_error("не удалось создать session");
        }

        if (ssh_bind_accept(bind, session) != SSH_OK){ // ждём подключения
            std::cerr << "Проблемы с подключением: " << ssh_get_error(bind) << std::endl;
            ssh_free(session);
            continue;
        }

        // если клиент не пытается войти в течении 15 секунд, то отключаем
        long timeout = 15;
        if (ssh_options_set(session, SSH_OPTIONS_TIMEOUT, &timeout) != SSH_OK) {
            std::cerr << "Ошибка установки тайм-аута: " << ssh_get_error(session) << std::endl;
            ssh_free(session);
            continue;
        }

        SSHserver::handleClient(session);

        ssh_disconnect(session);
        ssh_free(session);
    }
}

// обслуживание одного клиента
void SSHserver::handleClient(ssh_session session){ 
    auto start = std::chrono::steady_clock::now();

    int fd = ssh_get_fd(session);

    if (fd < 0) {
        std::cerr << "Не удалось получить сокет клиента" << std::endl;
        return;
    }

    sockaddr_storage address{}; // сетевой адресс
    socklen_t addressLength = sizeof(address); 

    // узнаём сетевой адресс
    int result = getpeername(fd, reinterpret_cast<sockaddr*>(&address), &addressLength); 
    if (result != 0){
        std::cerr << "Не удалось получить сетевой адрес"<<std::endl;
        return;
    }

    char ip[NI_MAXHOST]{};

    int resultIP = getnameinfo(reinterpret_cast<sockaddr*>(&address),addressLength,ip,sizeof(ip),nullptr,0,NI_NUMERICHOST);
    if (resultIP != 0) {
        std::cerr << "Ошибка c IP" << std::endl;
        return;
    }

    if(ssh_handle_key_exchange(session) != SSH_OK){ // обмен версиями и ключами
        std::cerr << "Проблемы с клиентом: " << ssh_get_error(session) << std::endl;
        return;
    }

    const char* clientBanner = ssh_get_clientbanner(session);
    if (clientBanner != nullptr){
        std::cout << "Клиент: " << clientBanner << std::endl;
    } else {
        std::cout << "Нет версии клиента " << std::endl;
    }
    
    ssh_set_auth_methods(session, SSH_AUTH_METHOD_PASSWORD | SSH_AUTH_METHOD_PUBLICKEY);
    int attempts = 6; 


    //обработка сообщений одного клиента
    while (true){
        if (std::chrono::steady_clock::now() - start >= std::chrono::seconds(60)) {
            std::cout << "Время сессии истекло" << std::endl;
            break;
        }

        ssh_message msg = ssh_message_get(session); // ждём и записываем сообщение
        if (msg == nullptr){
            std::cout << "Клиент отключён или время ожидания истекло" << std::endl;
            break;
        }

        int type = ssh_message_type(msg);
        int subtype = ssh_message_subtype(msg);
        std::cout << "использует тип: " << type << "    использует подтип: " << subtype << std::endl;

        if (type == SSH_REQUEST_AUTH && subtype == SSH_AUTH_METHOD_PASSWORD){
            const char* user = ssh_message_auth_user(msg); // уже устаревщие, но рабочее в будующем лучше заменить
            const char* password = ssh_message_auth_password(msg);
            if (user == nullptr || password == nullptr){
                std::cout << "Ошибка в логине или пароле" << std::endl;
            } else {
                if (database.saveAttempt (user, password, clientBanner, ip) == true){
                    std::cout << "Попытка входа сохранена " << std::endl;
                } else {
                    std::cout <<  "Ошибка при Сохранении БД " << std::endl;
                }
            }
            --attempts;
            if (attempts == 0){
                ssh_message_reply_default(msg); // отвечаем по умолчанию (отказом)
                ssh_message_free(msg); 
                break;
            }
        }

        ssh_message_reply_default(msg);
        ssh_message_free(msg);

    }
}