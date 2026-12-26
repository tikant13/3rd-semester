#pragma once
#include <string>
#include <ostream>
#include "structures/array.h"
#include <istream>

bool ReadSequence(const std::string& path, int& value);
bool WriteSequence(const std::string& path, int value);
bool LockTable(const std::string& path);
bool UnlockTable(const std::string& path);
bool WriteCsvRow(std::ostream& file, const Array& row);
enum class ReadResult { Row, End, Error };
ReadResult ReadCsvRow(std::istream& file, Array& row);
bool FindLastFile(const std::string& tablePath, int& number);
bool CountRows(const std::string& path, int& count);
