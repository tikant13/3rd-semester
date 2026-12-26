#include "Table.h"

int Table::FindColums(const std::string& column) const{
    for (int i = 0; i < columns.Size(); ++i){
        if (columns.At(i) == column){
            return i;
        }
    }

    return -1;
}