#pragma once
#include "structures/array.h"
#include <string>

enum class Command { Select, Insert, Delete };
enum class Logic { And, Or };

struct Column {
    int table = -1;
    int index = -1;
};

struct Condition { 
    std::string left;
    std::string right;
    bool rightIsColumn = false;
    Logic operation = Logic::And;
    Column leftPos, rightPos;
    Condition* next = nullptr;
};

struct Query {
    Command command = Command::Select;

    Array tables;
    Array columns;
    Array values;
    Condition* conditions = nullptr;

    Query() = default;
    ~Query();
    Query(const Query&) = delete;
    Query& operator=(const Query&) = delete;
};

bool ParseQuery(const std::string& text, Query& query);
