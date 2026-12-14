#pragma once

#include <libssh/libssh.h>
#include <libssh/server.h>

class DataBase;

class SSHserver {
private:
    ssh_bind bind = nullptr;
    DataBase& database;
    void handleClient(ssh_session session);
    SSHserver(const SSHserver&) = delete;
    SSHserver& operator=(const SSHserver&) = delete;
public:
    explicit SSHserver (DataBase& db);
    ~SSHserver();
    void run();
};