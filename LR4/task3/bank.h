#pragma once

struct Bank {
    int n, m; // количество процессов и видов ресурсов
    int freeRes[20]; // свободные ресурсы
    int given[100][20]; // сколько уже выдали
    int maximum[100][20]; // сколько всего может понадобиться

    bool Read();
    void Print();
    bool safe(int order[]); // можно ли завершить все процессы
    void request(int id, int ask[]);
};

void banker();
