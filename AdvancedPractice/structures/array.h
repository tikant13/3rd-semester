#pragma once
#include <iostream>
#include <string>


struct Array {
private:
    std::string *data = nullptr;
    int isUsed = 0;
    int highlighted = 10; 
    void clear();
    void increaseArrasy();
public:
    ~Array();
    Array();
    void Create();
    void Print();
    void PushBack(const std::string& value);
    void Insert(const int& indx, const std::string& value); 
    void DelIndx(const int& indx);
    void Set(int indx, std::string value); 
    int Size() const;
    std::string At(const int& indx) const; 
    std::string Tostring();
};
