#include "Cells.h"

// ---------- Cells ----------

Cells::Cells(bool mine, int around) : mine(mine), around(around){
}

bool Cells::isMine() const {
    return mine;
}

int Cells::getAround() const {
    return around;
}

// по умолчанию клетка закрыта, без флага и на нажатия не реагирует
bool Cells::isOpened() const {
    return false;
}

bool Cells::isFlagged() const {
    return false;
}

Cells* Cells::open() const {
    return nullptr;
}

Cells* Cells::toggleFlag() const {
    return nullptr;
}

// ---------- ClosedCell ----------

ClosedCell::ClosedCell(bool mine, int around) : Cells(mine, around){
}

int ClosedCell::getTile() const {
    return TILE_CLOSED;
}

// открываем клетку: что под ней лежит, такой клеткой она и станет
Cells* ClosedCell::open() const {
    if (mine){
        return new MineCell(true);
    }
    if (around == 0){
        return new EmptyCell();
    }
    return new NumberCell(around);
}

Cells* ClosedCell::toggleFlag() const {
    return new FlagCell(mine, around);
}

// ---------- FlagCell ----------

FlagCell::FlagCell(bool mine, int around) : Cells(mine, around){
}

int FlagCell::getTile() const {
    return TILE_FLAG;
}

bool FlagCell::isFlagged() const {
    return true;
}

// клетку с флагом открыть нельзя, можно только снять флаг
Cells* FlagCell::toggleFlag() const {
    return new ClosedCell(mine, around);
}

// ---------- EmptyCell ----------

EmptyCell::EmptyCell() : Cells(false, 0){
}

int EmptyCell::getTile() const {
    return TILE_EMPTY;
}

bool EmptyCell::isOpened() const {
    return true;
}

// ---------- NumberCell ----------

NumberCell::NumberCell(int around) : Cells(false, around){
}

int NumberCell::getTile() const {
    return around; // картинки с цифрами 1..8 лежат под теми же номерами
}

bool NumberCell::isOpened() const {
    return true;
}

// ---------- MineCell ----------

MineCell::MineCell(bool exploded) : Cells(true, 0), exploded(exploded){
}

int MineCell::getTile() const {
    if (exploded){
        return TILE_BOOM;
    }
    return TILE_MINE;
}

bool MineCell::isOpened() const {
    return true;
}
