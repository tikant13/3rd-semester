#include <pqxx/pqxx>
#include <optional>
#include <string>

// Учётная запись администратора на пк
class DataBase {
public:
    DataBase();
    DataBase(const DataBase&) = delete;
    DataBase& operator=(const DataBase&) = delete;

    bool addUser(const std::string& login, const std::string& hash);
    bool prepareAdminLogin();
    std::optional<std::string> getUserHash(const std::string& login);
private:
    pqxx::connection db;
};

// Журнал событий на VPS
class EventJournal {
public:
    EventJournal();
    EventJournal(const EventJournal&) = delete;
    EventJournal& operator=(const EventJournal&) = delete;

    void record(const std::string& username, const std::string& client, const std::string& ip);
private:
    pqxx::connection db;
};
