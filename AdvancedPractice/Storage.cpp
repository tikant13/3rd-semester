#include "Storage.h"
#include <fstream>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <filesystem>
#include <iostream>

bool ReadSequence(const std::string& path, int& value){
    std::ifstream file(path);
    if(!file.is_open()){
        return false;
    }

    if(!(file >> value)){
        return false;
    }

    file >> std::ws;
    return file.eof() && !file.bad() && value >= 0;
}

// cохраняем последний выданный первичный ключ
bool WriteSequence(const std::string& path, int value){
    if(value < 0){
        return false;
    }
    std::string temp = path + ".tmp";
    std::ofstream file(temp);
    if(!file.is_open()){
        return false;
    }
    file << value << "\n";
    file.close();

    if(file && std::rename(temp.c_str(), path.c_str()) == 0) return true;
    std::remove(temp.c_str());
    return false;
}

bool LockTable(const std::string& path){
    int fd = open(path.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
    if(fd == -1){
        return false;
    }

    close(fd);
    return true;
}

bool UnlockTable(const std::string& path){
    return std::remove(path.c_str()) == 0;
}

// записываем одну запись в csv
bool WriteCsvRow(std::ostream& file, const Array& row){
    for(int i = 0; i < row.Size(); ++i){
        if(i > 0){
            file << ",";
        }
        std::string value = row.At(i);
        file << '"';
        for(int j = 0; j < (int)value.size(); ++j){
            if(value[j] == '"'){
                file << '"';
            }

            file << value[j];
        }
        file << '"';
    }

    file << "\n";

    return bool(file);
}

// читаем одну запись csv
ReadResult ReadCsvRow(std::istream& file, Array& row){
    row.Create();

    std::string value;
    bool inQuotes = false;
    bool afterQuote = false;
    bool hasData = false;

    char c;
    while(file.get(c)){
        hasData = true;

        if(inQuotes){
            if(c == '"'){
                if(file.peek() == '"'){
                    file.get();
                    value += '"';
                } else {
                    inQuotes = false;
                    afterQuote = true;
                }
            } else {
                value += c;
            }

            continue;
        }

        if(c == ','){
            row.PushBack(value);
            value.clear();
            afterQuote = false;
        } else if(c == '\n' || c == '\r'){
            if(c == '\r' && file.peek() == '\n'){
                file.get();
            }

            row.PushBack(value);
            return ReadResult::Row;
        } else if(afterQuote){
            return ReadResult::Error;
        } else if(c == '"'){
            if(!value.empty()){
                return ReadResult::Error;
            }
            inQuotes = true;
        } else {
            value += c;
        }
    }
    if(file.bad() || (file.fail() && !file.eof())){
        return ReadResult::Error;
    }
    if(inQuotes){
        return ReadResult::Error;
    }
    if(!hasData){
        return ReadResult::End;
    }
    row.PushBack(value);
    return ReadResult::Row;
}

// находим номер последнего csv таблицы
bool FindLastFile(const std::string& tablePath, int& number){
    number = 0;
    std::error_code error;

    while(true){
        std::string path = tablePath + "/" + std::to_string(number + 1) + ".csv";

        bool exists = std::filesystem::exists(path, error);
        if(error){
            return false;
        }

        if(!exists){
            break;
        }

        ++number;
    }
    return number > 0;
}

// считаем записи в csv без заголовка
bool CountRows(const std::string& path, int& count){
    count = 0;

    std::ifstream file(path);
    if(!file.is_open()){
        return false;
    }
    Array row;
    if(ReadCsvRow(file, row) != ReadResult::Row) return false;
    ReadResult result;
    while((result = ReadCsvRow(file, row)) == ReadResult::Row){
        ++count;
    }
    return result == ReadResult::End;
}
