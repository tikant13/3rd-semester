#pragma once

#include <libssh/libssh.h>
#include <libssh/server.h>
#include <string>

class EventJournal;

class SSHserver {
private:
    ssh_bind listener = nullptr;
    EventJournal& journal;
    std::string address;

    void handleClient(ssh_session session);

    SSHserver(const SSHserver&) = delete;
    SSHserver& operator=(const SSHserver&) = delete;

public:
    explicit SSHserver(EventJournal& log);
    ~SSHserver();

    void run();
};
