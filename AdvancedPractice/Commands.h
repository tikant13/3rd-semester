#pragma once
#include "Schema.h"
#include "Query.h"

bool InsertRow(Schema& schema, const std::string& tableName, const Array& values);
bool Execute(Schema& schema, Query& query);
