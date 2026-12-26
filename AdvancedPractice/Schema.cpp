#include "Storage.h"
#include "Schema.h"
#include <fstream>
#include <iostream>
#include <climits>
#include <nlohmann/json.hpp>
#include <filesystem>
#include "Storage.h"
#include "Schema.h"
#include <fstream>
#include <iostream>
#include <climits>

Schema::~Schema(){
    clear();
}

void Schema::clear(){
    while(head != nullptr){
        Node* temp = head;
        head = head->next;
        delete temp;
    }
    tail = nullptr;
}

Table* Schema::FindTable(const std::string& tableName){
    Node* temp = head;
    while(temp != nullptr){
        if(temp->table.name == tableName){
            return &temp->table;
        }
        temp = temp->next;
    }
    return nullptr;
}

Table* Schema::AddTable(const std::string& tableName){
    if(tableName.empty() || FindTable(tableName) != nullptr){
        return nullptr;
    }
    Node* newNode = new Node;
    newNode->table.name = tableName;
    if(head == nullptr){
        head = newNode;
        tail = newNode;
    } else {
        tail->next = newNode;
        tail = newNode;
    }

    return &newNode->table;
}

bool FolderName(const std::string& name){
    if(name.empty() || name == "." || name == ".."){
        return false;
    }
    for(char c : name){
        if(c == '/' || c == '\0'){
            return false;
        }
    }
    return true;
}


bool ReadSchema(const std::string& path, Schema& schema){
    std::ifstream file(path);
    if(!file.is_open()){
        return false;
    }

    const auto data = nlohmann::json::parse(file, nullptr, false);
    if(!data.is_object() || !data.contains("name") || !data.contains("tuples_limit") || !data.contains("structure")){
        return false;
    }

    if(!data["name"].is_string() || !data["structure"].is_object()){
        return false;
    }
    schema.name = data["name"].get<std::string>();
    if(!FolderName(schema.name)){
        return false;
    }

    const auto& limit = data["tuples_limit"];
    if(!limit.is_number_integer() || limit < 1 || limit > INT_MAX){
        return false;
    }
    schema.tuplesLimit = limit.get<int>();

    for(const auto& item : data["structure"].items()){
        if(!FolderName(item.key()) || !item.value().is_array()){
            return false;
        }
        Table* table = schema.AddTable(item.key());
        if(table == nullptr){
            return false;
        }
        table->columns.PushBack(table->name + "_pk");
        for(const auto& column : item.value()){
            if(!column.is_string()){
                return false;
            }
            std::string name = column.get<std::string>();
            if(name.empty() || table->FindColums(name) != -1){
                return false;
            }
            table->columns.PushBack(name);
        }
    }
    return true;
}

bool InitTable(const std::string& csv, const std::string& sequence, Table& table){
    std::error_code error;
    bool hasCsv = std::filesystem::exists(csv, error);
    if(error){
        return false;
    }
    bool hasSequence = std::filesystem::exists(sequence, error);
    if(error){
        return false;
    }
    if(hasCsv || hasSequence){
        return hasCsv && hasSequence;
    }

    std::ofstream file(csv);
    if(!WriteCsvRow(file, table.columns)){
        return false;
    }
    file.close();
    return file && WriteSequence(sequence, 0);
}

bool Schema::CreateFiles(){
    std::error_code error;

    std::filesystem::create_directories(name, error);
    if(error){
        return false;
    }

    Node* temp = head;
    while(temp != nullptr){
        Table& table = temp->table;
        std::string tablePath = name + "/" + table.name;
        std::filesystem::create_directories(tablePath, error);
        if(error){
            return false;
        }
        std::string csv = tablePath + "/1.csv";
        std::string sequence = tablePath + "/" + table.name + "_pk_sequence";
        bool hasCsv = std::filesystem::exists(csv, error);
        if(error){
            return false;
        }
        bool hasSequence = std::filesystem::exists(sequence, error);
        if(error){
            return false;
        }
        if(!hasCsv || !hasSequence){
            std::string lock = tablePath + "/" + table.name + "_lock";
            if(!LockTable(lock)){
                return false;
            }
            // Пока мы получали блокировку, другой клиент мог создать таблицу.
            bool ok = InitTable(csv, sequence, table);
            if(!UnlockTable(lock) || !ok){
                return false;
            }
        }
        temp = temp->next;
    }

    return true;
}
