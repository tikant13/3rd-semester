#include <cstdlib>
#include "Field.h"

Field::Field(int width, int height, int minesCount)
    : width(width), height(height), minesCount(minesCount){
    reset();
}

Field::~Field(){
    clear();
}

void Field::clear(){
    for (auto& line : cells){
        for (Cells* cell : line){
            delete cell;
        }
    }
    cells.clear();
}

// новая игра: все клетки закрыты, мин пока нет
void Field::reset(){
    clear();
    generated = false;
    gameOver = false;
    win = false;

    cells.resize(height);
    for (int row = 0; row < height; ++row){
        cells[row].resize(width);
        for (int col = 0; col < width; ++col){
            cells[row][col] = new ClosedCell(false, 0);
        }
    }
}

bool Field::inside(int row, int col) const {
    return row >= 0 && row < height && col >= 0 && col < width;
}

void Field::replace(int row, int col, Cells* cell){
    delete cells[row][col];
    cells[row][col] = cell;
}

// Расставляем мины после первого хода, чтобы игрок не проиграл сразу
void Field::generate(int safeRow, int safeCol){
    std::vector<std::vector<bool>> mines(height, std::vector<bool>(width, false));

    int placed = 0;
    while (placed < minesCount){
        int row = rand() % height;
        int col = rand() % width;
        if (mines[row][col] || (row == safeRow && col == safeCol)){
            continue; // тут уже мина или это клетка первого хода
        }
        mines[row][col] = true;
        ++placed;
    }

    for (int row = 0; row < height; ++row){
        for (int col = 0; col < width; ++col){
            // считаем мины в восьми соседних клетках
            int around = 0;
            for (int dr = -1; dr <= 1; ++dr){
                for (int dc = -1; dc <= 1; ++dc){
                    int r = row + dr;
                    int c = col + dc;
                    if (inside(r, c) && mines[r][c]){
                        ++around;
                    }
                }
            }
            if (mines[row][col]){
                --around; // саму клетку не считаем
            }

            // флаги, поставленные до первого хода, сохраняем
            if (cells[row][col]->isFlagged()){
                replace(row, col, new FlagCell(mines[row][col], around));
            } else {
                replace(row, col, new ClosedCell(mines[row][col], around));
            }
        }
    }
    generated = true;
}

void Field::openCell(int row, int col){
    if (gameOver || !inside(row, col)){
        return;
    }
    if (!generated){
        if (cells[row][col]->isFlagged()){
            return; // нажали на флаг, это ещё не первый ход
        }
        generate(row, col);
    }

    Cells* next = cells[row][col]->open();
    if (next == nullptr){
        return; // клетка уже открыта или на ней флаг
    }
    replace(row, col, next);

    if (next->isMine()){
        gameOver = true;
        showAllMines();
        return;
    }

    // рядом нет мин - открываем всех соседей
    if (next->getAround() == 0){
        for (int dr = -1; dr <= 1; ++dr){
            for (int dc = -1; dc <= 1; ++dc){
                openCell(row + dr, col + dc);
            }
        }
    }
    checkWin();
}

void Field::toggleFlag(int row, int col){
    if (gameOver || !inside(row, col)){
        return;
    }
    Cells* next = cells[row][col]->toggleFlag();
    if (next == nullptr){
        return; // открытую клетку пометить нельзя
    }
    replace(row, col, next);
    checkWin();
}

void Field::showAllMines(){
    for (int row = 0; row < height; ++row){
        for (int col = 0; col < width; ++col){
            Cells* cell = cells[row][col];
            if (cell->isMine() && !cell->isOpened() && !cell->isFlagged()){
                replace(row, col, new MineCell(false));
            }
        }
    }
}

void Field::flagAllMines(){
    for (int row = 0; row < height; ++row){
        for (int col = 0; col < width; ++col){
            Cells* cell = cells[row][col];
            if (cell->isMine() && !cell->isFlagged()){
                replace(row, col, new FlagCell(true, cell->getAround()));
            }
        }
    }
}

// Победа: открыты все клетки без мин или флаги стоят ровно на всех минах
void Field::checkWin(){
    if (!generated || gameOver){
        return;
    }
    int opened = 0;
    for (int row = 0; row < height; ++row){
        for (int col = 0; col < width; ++col){
            if (cells[row][col]->isOpened()){
                ++opened;
            }
        }
    }

    bool allOpened = (opened == width * height - minesCount);
    bool allFlagged = (getFoundMines() == minesCount && getFlagsCount() == minesCount);
    if (allOpened || allFlagged){
        gameOver = true;
        win = true;
        flagAllMines();
    }
}

int Field::getTile(int row, int col) const {
    return cells[row][col]->getTile();
}

int Field::getWidth() const {
    return width;
}

int Field::getHeight() const {
    return height;
}

int Field::getMinesCount() const {
    return minesCount;
}

int Field::getFlagsCount() const {
    int count = 0;
    for (int row = 0; row < height; ++row){
        for (int col = 0; col < width; ++col){
            if (cells[row][col]->isFlagged()){
                ++count;
            }
        }
    }
    return count;
}

int Field::getFoundMines() const {
    int count = 0;
    for (int row = 0; row < height; ++row){
        for (int col = 0; col < width; ++col){
            if (cells[row][col]->isFlagged() && cells[row][col]->isMine()){
                ++count;
            }
        }
    }
    return count;
}

bool Field::isGameOver() const {
    return gameOver;
}

bool Field::isWin() const {
    return win;
}
