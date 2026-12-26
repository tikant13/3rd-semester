#pragma once
#include <string>
#include "Table.h"

class Schema {
private:
    struct Node {
        Table table;
        Node* next = nullptr;
    };
    Node* head = nullptr;
    Node* tail = nullptr;
    void clear();
public:
    std::string name;
    int tuplesLimit = 0;
    ~Schema();
    Table* FindTable(const std::string& tableName);
    Table* AddTable(const std::string& tableName);
    bool CreateFiles();
};

bool ReadSchema(const std::string& path, Schema& schema);