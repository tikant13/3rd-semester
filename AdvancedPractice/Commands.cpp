#include "Commands.h"
#include "Storage.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <iostream>

using namespace std;

// добавляем запись в файл таблицы
bool AddRow(Schema& schema, Table& table, const Array& values){
    string tablePath = schema.name + "/" + table.name;
    int number;
    if(!FindLastFile(tablePath, number)){
        return false;
    }

    string path = tablePath + "/" + to_string(number) + ".csv";

    int count;
    if(!CountRows(path, count)){
        return false;
    }

    if(count >= schema.tuplesLimit){
        ++number;
        path = tablePath + "/" + to_string(number) + ".csv";

        ofstream file(path);
        if(!file.is_open()){
            return false;
        }

        if(!WriteCsvRow(file, table.columns)){
            return false;
        }

        file.close();
        if(!file){
            return false;
        }
    }

    string sequencePath = tablePath + "/" + table.name + "_pk_sequence";

    int key;
    if(!ReadSequence(sequencePath, key)){
        return false;
    }

    ++key;

    Array row;
    row.PushBack(to_string(key));

    for(int i = 0; i < values.Size(); ++i){
        row.PushBack(values.At(i));
    }

    ofstream file(path, ios::app);
    if(!file.is_open()){
        return false;
    }

    if(!WriteSequence(sequencePath, key)){
        return false;
    }

    if(!WriteCsvRow(file, row)){
        return false;
    }

    file.close();

    return bool(file);
}

bool InsertRow(Schema& schema, const string& tableName, const Array& values){
    Table* table = schema.FindTable(tableName);
    if(table == nullptr){
        return false;
    }

    if(values.Size() != table->columns.Size() - 1){
        return false;
    }

    string lockPath = schema.name + "/" + tableName + "/" + tableName + "_lock";

    if(!LockTable(lockPath)){
        return false;
    }

    bool result = AddRow(schema, *table, values);

    if(!UnlockTable(lockPath)){
        return false;
    }

    return result;
}

struct Source {
    Table* table = nullptr;
    string path;
    int files = 0;
    Array row;

    ReadResult NextRow(ifstream& file){
        ReadResult result = ReadCsvRow(file, row);
        if(result == ReadResult::Row && row.Size() != table->columns.Size()){
            return ReadResult::Error;
        }
        return result;
    }
};

bool FindColumn(const string& name, const Source* sources, int sourceCount, Column& pos){
    stringstream input(name);
    string tableName, columnName;
    getline(input, tableName, '.');
    getline(input, columnName);
    for(int i = 0; i < sourceCount; ++i){
        if(sources[i].table->name == tableName){
            pos.table = i;
            pos.index = sources[i].table->FindColums(columnName);
            return pos.index != -1;
        }
    }
    return false;
}

bool Matches(const Query& q, const Source* sources){
    bool group = true;
    for(const Condition* node = q.conditions; node != nullptr; node = node->next){
        const Condition& c = *node;
        if(c.operation == Logic::Or){
            if(group){
                return true;
            }
            group = true;
        }
        if(!group){
            continue;
        }
        string right = c.right;
        if(c.rightIsColumn){
            right = sources[c.rightPos.table].row.At(c.rightPos.index);
        }
        group = group && (sources[c.leftPos.table].row.At(c.leftPos.index) == right);
    }
    return group;
}

bool ReadHeader(ifstream& file, Source& source){
    if(source.NextRow(file) != ReadResult::Row){
        return false;
    }
    const Array& columns = source.table->columns;
    for(int i = 0; i < columns.Size(); ++i){
        if(source.row.At(i) != columns.At(i)){
            return false;
        }
    }
    return true;
}

bool SelectRows(const Query& q, Source* sources, const Column* columns, int level){
    if(level == q.tables.Size()){
        if(Matches(q, sources)){
            for(int i = 0; i < q.columns.Size(); ++i){
                if(i > 0){
                    cout << " | ";
                }
                cout << sources[columns[i].table].row.At(columns[i].index);
            }
            cout << endl;
        }
        return true;
    }

    Source& source = sources[level];
    for(int n = 1; n <= source.files; ++n){
        ifstream file(source.path + "/" + to_string(n) + ".csv");
        if(!file || !ReadHeader(file, source)){
            return false;
        }
        ReadResult result;
        while((result = source.NextRow(file)) == ReadResult::Row){
            if(!SelectRows(q, sources, columns, level + 1)){
                return false;
            }
        }
        if(result == ReadResult::Error){
            return false;
        }
    }
    return true;
}

bool FilterFile(const Query& q, Source* sources, const string& path){
    Source& source = sources[0];
    ifstream in(path);
    if(!in || !ReadHeader(in, source)){
        return false;
    }
    ofstream out(path + ".tmp");
    if(!out || !WriteCsvRow(out, source.row)){
        return false;
    }
    ReadResult result;
    while((result = source.NextRow(in)) == ReadResult::Row){
        if(!Matches(q, sources) && !WriteCsvRow(out, source.row)){
            return false;
        }
    }
    out.close();
    return result == ReadResult::End && out;
}

bool DeleteRows(const Query& q, Source* sources){
    Source& source = sources[0];
    int n = 1;
    for(; n <= source.files; ++n){
        string path = source.path + "/" + to_string(n) + ".csv";
        if(!FilterFile(q, sources, path)){
            break;
        }
    }
    bool ok = n > source.files;
    for(int i = 1; i <= source.files && i <= n; ++i){
        string path = source.path + "/" + to_string(i) + ".csv";
        string temp = path + ".tmp";
        if(ok && std::rename(temp.c_str(), path.c_str()) != 0){
            ok = false;
        }
        if(!ok){
            std::remove(temp.c_str());
        }
    }
    return ok;
}

bool PrepareTables(Schema& schema, const Query& q, Source* sources){
    for(int i = 0; i < q.tables.Size(); ++i){
        string name = q.tables.At(i);
        for(int j = 0; j < i; ++j){
            if(q.tables.At(j) == name){
                return false;
            }
        }
        sources[i].table = schema.FindTable(name);
        if(sources[i].table == nullptr){
            return false;
        }
        sources[i].path = schema.name + "/" + name;
    }
    return true;
}

bool PrepareColumns(Query& q, const Source* sources, int sourceCount, Column* columns){
    for(Condition* node = q.conditions; node != nullptr; node = node->next){
        Condition& c = *node;
        if(!FindColumn(c.left, sources, sourceCount, c.leftPos)){
            return false;
        }
        if(c.rightIsColumn && !FindColumn(c.right, sources, sourceCount, c.rightPos)){
            return false;
        }
    }
    for(int i = 0; i < q.columns.Size(); ++i){
        if(!FindColumn(q.columns.At(i), sources, sourceCount, columns[i])){
            return false;
        }
    }
    return true;
}

bool Execute(Schema& schema, Query& q){
    if(q.command == Command::Insert){
        return InsertRow(schema, q.tables.At(0), q.values);
    }

    Source* sources = new Source[q.tables.Size()];
    Column* columns = new Column[q.columns.Size()];

    if(!PrepareTables(schema, q, sources) ||
       !PrepareColumns(q, sources, q.tables.Size(), columns)){
        delete[] columns;
        delete[] sources;
        return false;
    }

    Array locks;
    bool ok = true;
    for(int i = 0; i < q.tables.Size(); ++i){
        Source& source = sources[i];
        string path = source.path + "/" + source.table->name + "_lock";
        if(!LockTable(path)){
            ok = false;
            break;
        }
        locks.PushBack(path);
        if(!FindLastFile(source.path, source.files)){
            ok = false;
            break;
        }
    }
    if(ok && q.command == Command::Delete){
        ok = DeleteRows(q, sources);
    } else if(ok){
        for(int i = 0; i < q.columns.Size(); ++i){
            if(i > 0){
                cout << " | ";
            }
            cout << q.columns.At(i);
        }
        cout << endl;
        ok = SelectRows(q, sources, columns, 0);
    }

    for(int i = 0; i < locks.Size(); ++i){
        if(!UnlockTable(locks.At(i))){
            ok = false;
        }
    }
    delete[] columns;
    delete[] sources;
    return ok;
}