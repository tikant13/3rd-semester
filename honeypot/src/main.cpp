#include <iostream>
#include <SSHserver.h>
#include <DataBase.h>

int main(){

    try {
        DataBase database;
        SSHserver server(database);
        server.run();
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}