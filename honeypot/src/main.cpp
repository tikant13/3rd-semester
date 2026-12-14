#include <iostream>
#include <SSHserver.h>
#include <DataBase.h>

int main(){

    try {
        DataBase database;
        SSHserver server(database);
        server.run();
    } catch (const std::exception& gg) {
        std::cerr << "Ошибка: " << gg.what() << std::endl;
        return 1;
    }

    return 0;
}