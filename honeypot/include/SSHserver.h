#pragma once

#include <libssh/libssh.h>
#include <libssh/server.h>
#include <string>

class DataBase;

class SSHserver {
private:
    ssh_bind bind = nullptr;
    DataBase& database;
    void handleClient(ssh_session session);
    //запрещаем копирование
    SSHserver(const SSHserver&) = delete;
    SSHserver& operator=(const SSHserver&) = delete;
public:
    explicit SSHserver (DataBase& db);
    ~SSHserver();
    void run();
};