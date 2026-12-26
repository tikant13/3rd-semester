#include <iostream>
#include <string>
#include "Commands.h"
using namespace std;

bool runCommand(Schema& schema, const string& sql) { 
    if (sql.empty()) {
        return true;
    }
    Query query;
    if (!ParseQuery(sql, query)) {
        cerr << "Ошибка" << std::endl;
        return false;
    }
    if (!Execute(schema, query)) {
        cerr << "не удалось выполнить запрос" << std::endl;
        return false;
    }
    if (query.command == Command::Insert) {
        cout << "строка добавлена" << std::endl;
    }
    if (query.command == Command::Delete) {
        cout << "удалено" << std::endl;
    }
    return true;
}
int main() {
    Schema schema;
    if (!ReadSchema("schema.json", schema)) {
        return 0;
    }
    if (!schema.CreateFiles()) {
        return 0;
    }

    string sql;
    string line;
    bool inQuotes = false;
    bool ok = true;
    while (getline(cin, line)) {
        if (sql.empty() && (line == "exit" || line == "exit;")) {
            break;
        }
        for (int i = 0; i < (int)line.size(); ++i) {
            char c = line[i];
            if (sql.empty() && (c == ' ' || c == '\t')) {
                continue;
            }
            if (c == '\'') {
                inQuotes = !inQuotes;
            }
            if (c == ';' && !inQuotes) {
                if (!runCommand(schema, sql)) {
                    ok = false;
                }
                sql.clear();
            } else {
                sql += c;
            }
        }
        if (!sql.empty()) {
            sql += '\n';
        }
    }
    if (!runCommand(schema, sql)) {
        ok =false;
    }
    if (!ok) {
        return 1;
    }
    return 0;
}
