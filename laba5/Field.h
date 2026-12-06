#pragma once
#include <vector>
#include "Cells.h"

// Игровое поле: хранит клетки и правила игры
class Field {
private:
    int width;      // клеток по горизонтали
    int height;     // клеток по вертикали
    int minesCount; // сколько мин на поле
    bool generated = false; // мины расставляются только после первого хода
    bool gameOver = false;
    bool win = false;
    std::vector<std::vector<Cells*>> cells; // cells[строка][столбец]

    void clear();
    bool inside(int row, int col) const;
    void replace(int row, int col, Cells* cell); // заменить клетку новой
    void generate(int safeRow, int safeCol);     // расставить мины, кроме клетки safe
    void showAllMines(); // при проигрыше показываем все мины
    void flagAllMines(); // при победе ставим флаги на все мины
    void checkWin();

    // запрещаем копирование
    Field(const Field&) = delete;
    Field& operator=(const Field&) = delete;
public:
    Field(int width, int height, int minesCount);
    ~Field();

    void reset(); // новая игра
    void openCell(int row, int col);
    void toggleFlag(int row, int col);

    int getTile(int row, int col) const;
    int getWidth() const;
    int getHeight() const;
    int getMinesCount() const;
    int getFlagsCount() const;
    int getFoundMines() const; // сколько флагов стоит именно на минах
    bool isGameOver() const;
    bool isWin() const;
};
