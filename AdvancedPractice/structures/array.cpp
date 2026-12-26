#include <iostream>
#include <string>
#include "array.h"

Array::~Array(){
    clear();
}

Array::Array(){
    Create();
}

void Array::Create(){
    clear();
    highlighted = 10;
    data = new std::string[highlighted];
    isUsed = 0;
}

void Array::increaseArrasy(){
    highlighted *= 2;
    std::string* newData = new std::string [highlighted];
    for(int i = 0; i<isUsed; ++i){
        newData[i] = data[i];
    }
    delete[] data;
    data = newData;
}

void Array::PushBack(const std::string& value){
    if (isUsed == highlighted){
        increaseArrasy();
    }
    data[isUsed] = value;
    ++isUsed;
}

void Array::Print(){
    for(int i = 0; i<isUsed; ++i){
        std::cout << data[i]<<" ";
    }
    std::cout << std::endl;
}

void Array::Insert(const int& indx, const std::string& value){
    if (isUsed == highlighted){
        increaseArrasy();
    }
    if (isUsed < indx || indx < 0){
        return;
    }
    for (int i = isUsed; indx < i; --i){
        data[i] = data[i-1];
    }
    data[indx] = value;
    ++isUsed;
}

void Array::clear(){
    delete[] data;
    data = nullptr;
    isUsed = 0;
}

void Array::DelIndx(const int& indx){
     if (indx < 0 || indx >= isUsed) {
        return;
    }
    for (int i = indx; i < isUsed - 1; ++i) {
        data[i] = data[i + 1];
    }
    --isUsed;
}

void Array::Set(int indx, std::string val){
    if (indx < 0 || indx >= isUsed){
        return;
    }
    data[indx] = val;
}

int Array::Size() const{
    return isUsed;
}
 
std::string Array::At(const int& indx) const{
    if (indx < 0 || indx >= isUsed){
        return "";
    }
    return data[indx];
}
 
std::string Array::Tostring(){
    std::string res;
    for (int i = 0; i < isUsed; ++i){
        if (i > 0) res += " ";
        res += data[i];
    }
    return res;
}
