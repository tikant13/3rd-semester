#pragma once

// номера картинок в tiles.png (картинки идут слева направо по 32 пикселя)
const int TILE_EMPTY = 0;  // открытая пустая клетка, 1..8 - клетки с цифрами
const int TILE_CLOSED = 9; // закрытая клетка
const int TILE_FLAG = 10;  // флаг
const int TILE_MINE = 11;  // мина
const int TILE_BOOM = 12;  // мина, на которую нажал игрок

// Базовый класс клетки поля
// Что лежит под клеткой (мина и число мин вокруг) хранится здесь,
// а вид клетки (закрыта, с флагом, открыта) определяет производный класс
class Cells {
protected:
    bool mine;  // есть ли под клеткой мина
    int around; // сколько мин в соседних клетках
public:
    Cells(bool mine, int around);
    virtual ~Cells() = default;

    bool isMine() const;
    int getAround() const;

    virtual int getTile() const = 0; // какую картинку рисовать
    virtual bool isOpened() const;
    virtual bool isFlagged() const;

    // Во что превращается клетка после нажатия кнопки мыши
    // nullptr - клетка не меняется
    virtual Cells* open() const;       // левая кнопка
    virtual Cells* toggleFlag() const; // правая кнопка
};

// Нераскрытая клетка
class ClosedCell : public Cells {
public:
    ClosedCell(bool mine, int around);
    int getTile() const override;
    Cells* open() const override;
    Cells* toggleFlag() const override;
};

// Нераскрытая клетка с флагом
class FlagCell : public Cells {
public:
    FlagCell(bool mine, int around);
    int getTile() const override;
    bool isFlagged() const override;
    Cells* toggleFlag() const override;
};

// Раскрытая клетка без мин рядом
class EmptyCell : public Cells {
public:
    EmptyCell();
    int getTile() const override;
    bool isOpened() const override;
};

// Раскрытая клетка с цифрой
class NumberCell : public Cells {
public:
    explicit NumberCell(int around);
    int getTile() const override;
    bool isOpened() const override;
};

// Раскрытая мина
class MineCell : public Cells {
private:
    bool exploded; // true - именно на эту мину нажал игрок
public:
    explicit MineCell(bool exploded);
    int getTile() const override;
    bool isOpened() const override;
};
