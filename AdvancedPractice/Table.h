#pragma once
#include "structures/array.h"

struct Table {
    std::string name;
    Array columns;
    int FindColums(const std::string& column) const;
};
