#include "Query.h"
#include <cctype>
using namespace std;

bool IsSymvol(char c){
    return c == ',' || c == '.' || c == '(' || c == ')' || c == '=' || c == ';' || c == '\'';
}

struct SqlReader {
    const string& text;
    size_t pos = 0;
    void SkipSpaces(){
        while(pos < text.size() && isspace((unsigned char)text[pos])){
            ++pos;
        }
    }
    char Peek(){
        SkipSpaces();
        if(pos == text.size()){
            return '\0';
        }
        return text[pos];
    }
    bool End(){
        SkipSpaces();
        return pos == text.size();
    }
    bool Take(char symvol){
        if(Peek() != symvol){
            return false;
        }
        ++pos;
        return true;
    }
    string Word(){
        SkipSpaces();
        string word;
        while(pos < text.size()){
            char c = text[pos];
            if(isspace((unsigned char)c) || IsSymvol(c)){
                break;
            }
            word += c;
            ++pos;
        }
        return word;
    }

    string Keyword(){
        string word = Word();
        for(char& c : word){
            c = toupper((unsigned char)c);
        }
        return word;
    }

    bool ColumnName(string& name){
        string table = Word();
        if(table.empty() || !Take('.')){
            return false;
        }
        string column = Word();
        if(column.empty()){
            return false;
        }
        name = table + "." + column;
        return true;
    }

    bool Value(string& value){
        if(!Take('\'')){
            return false;
        }
        value.clear();
        while(pos < text.size()){
            char c = text[pos++];
            if(c == '\''){
                if(pos == text.size() || text[pos] != '\''){
                    return true;
                }
                ++pos;
            }
            value += c;
        }
        return false;
    }
};

Query::~Query(){
    while(conditions != nullptr){
        Condition* next = conditions->next;
        delete conditions;
        conditions = next;
    }
}

bool ReadWhere(SqlReader& sql, Query& query){
    if(sql.End() || sql.Peek() == ';'){
        return true;
    }
    if(sql.Keyword() != "WHERE"){
        return false;
    }

    Condition* last = nullptr;
    Logic operation = Logic::And;
    while(true){
        Condition condition;
        condition.operation = operation;
        if(!sql.ColumnName(condition.left) || !sql.Take('=')){
            return false;
        }

        if(sql.Peek() == '\''){
            if(!sql.Value(condition.right)){
                return false;
            }
        } else {
            condition.rightIsColumn = true;
            if(!sql.ColumnName(condition.right)){
                return false;
            }
        }
        Condition* node = new Condition(condition); // записываем условие в узел
        if(last == nullptr){
            query.conditions = node;
        } else {
            last->next = node;
        }
        last = node;

        if(sql.End() || sql.Peek() == ';'){
            return true;
        }
        string word = sql.Keyword();
        if(word == "AND"){
            operation = Logic::And;
        } else if(word == "OR"){
            operation = Logic::Or;
        } else {
            return false;
        }
    }
}

bool ReadSelect(SqlReader& sql, Query& query){
    while(true){
        string column;
        if(!sql.ColumnName(column)){
            return false;
        }

        query.columns.PushBack(column);

        if(!sql.Take(',')){
            break;
        }
    }
    if(sql.Keyword() != "FROM"){
        return false;
    }
    while(true){
        string table = sql.Word();

        if(table.empty()){
            return false;
        }

        query.tables.PushBack(table);

        if(!sql.Take(',')){
            break;
        }
    }
    return ReadWhere(sql, query);
}

bool ReadInsert(SqlReader& sql, Query& query){
    if(sql.Keyword() != "INTO"){
        return false;
    }
    string table = sql.Word();
    if(table.empty() || sql.Keyword() != "VALUES" || !sql.Take('(')){
        return false;
    }
    query.tables.PushBack(table);
    while (true){
        string value;
        if(!sql.Value(value)){
            return false;
        }
        query.values.PushBack(value);
        if (!sql.Take(',')){
            break;
        }
    }
    return sql.Take(')');
}

bool ReadDelete(SqlReader& sql, Query& query){
    if(sql.Keyword() != "FROM"){
        return false;
    }
    string table = sql.Word();
    if(table.empty()){
        return false;
    }
    query.tables.PushBack(table);
    return ReadWhere(sql, query);
}

bool ParseQuery(const string& text, Query& query){
    SqlReader sql{text};
    string command = sql.Keyword();
    bool ok;
    if(command == "SELECT"){
        query.command = Command::Select;
        ok = ReadSelect(sql, query);
    } else if(command == "INSERT"){
        query.command = Command::Insert;
        ok = ReadInsert(sql, query);
    } else if(command == "DELETE"){
        query.command = Command::Delete;
        ok = ReadDelete(sql, query);
    } else {
        return false;
    }

    sql.Take(';');
    return ok && sql.End();
}