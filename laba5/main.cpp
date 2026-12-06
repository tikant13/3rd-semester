#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include "Field.h"

using namespace std;

const int TILE = 32; // размер клетки в пикселях

// Читаем число из консоли, пока не введут правильное
int readNumber(const string& text, int minValue, int maxValue){
    int value;
    while (true){
        cout << text << " (" << minValue << "-" << maxValue << "): ";
        if (cin >> value && value >= minValue && value <= maxValue){
            return value;
        }
        cout << "Ошибка ввода, попробуйте ещё раз" << endl;
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

// Выбор уровня сложности: размер поля и количество мин
void chooseLevel(int& width, int& height, int& mines){
    cout << "Уровни сложности:" << endl;
    cout << "1 - Новичок (9x9, 10 мин)" << endl;
    cout << "2 - Любитель (16x16, 40 мин)" << endl;
    cout << "3 - Профессионал (30x16, 99 мин)" << endl;
    cout << "4 - Свой" << endl;
    int level = readNumber("Выберите уровень", 1, 4);

    if (level == 1){
        width = 9;
        height = 9;
        mines = 10;
    } else if (level == 2){
        width = 16;
        height = 16;
        mines = 40;
    } else if (level == 3){
        width = 30;
        height = 16;
        mines = 99;
    } else {
        width = readNumber("Ширина поля", 5, 40);
        height = readNumber("Высота поля", 5, 20);
        mines = readNumber("Количество мин, 0 - случайное", 0, width * height - 1);
        if (mines == 0){
            // случайно: от 10% до 25% клеток
            int minMines = width * height / 10;
            int maxMines = width * height / 4;
            mines = minMines + rand() % (maxMines - minMines + 1);
        }
    }
}

// сколько мин и флагов или результат игры
void updateTitle(sf::RenderWindow& window, const Field& field){
    string title = "Сапёр | Мин: " + to_string(field.getMinesCount()) +
                   " | Флагов: " + to_string(field.getFlagsCount());
    if (field.isGameOver()){
        if (field.isWin()){
            title = "Сапёр | Победа! R - новая игра";
        } else {
            title = "Сапёр | Проигрыш. R - новая игра";
        }
    }
    // русские буквы в SFML нужно передавать через fromUtf8
    window.setTitle(sf::String::fromUtf8(title.begin(), title.end()));
}

void printResult(const Field& field){
    if (field.isWin()){
        cout << "Вы победили!" << endl;
    } else {
        cout << "Вы проиграли!" << endl;
    }
    cout << "Найдено мин: " << field.getFoundMines() << endl;
    cout << "Всего было мин: " << field.getMinesCount() << endl;
    cout << "R - новая игра, или закройте окно" << endl;
}

int main(){
    srand(time(nullptr));

    int width, height, mines;
    chooseLevel(width, height, mines);

    sf::Texture texture;
    if (!texture.loadFromFile("tiles.png")){
        cout << "Не удалось загрузить tiles.png" << endl;
        return 1;
    }
    sf::Sprite sprite(texture);

    Field field(width, height, mines);

    sf::RenderWindow window(sf::VideoMode({static_cast<unsigned int>(width * TILE),
                                          static_cast<unsigned int>(height * TILE)}), "", sf::Style::Close);
    window.setFramerateLimit(60);
    updateTitle(window, field);

    cout << "Левая кнопка мыши - открыть клетку, правая - поставить или снять флаг" << endl;

    while (window.isOpen()){
        while (const auto event = window.pollEvent()){
            if (event->is<sf::Event::Closed>()){
                window.close();
                break;
            }

            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()){
                int col = mouse->position.x / TILE;
                int row = mouse->position.y / TILE;
                bool wasOver = field.isGameOver();

                if (mouse->button == sf::Mouse::Button::Left){
                    field.openCell(row, col);
                } else if (mouse->button == sf::Mouse::Button::Right){
                    field.toggleFlag(row, col);
                }

                // игра закончилась именно этим нажатием - выводим итог
                if (!wasOver && field.isGameOver()){
                    printResult(field);
                }
                updateTitle(window, field);
            }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()){
                if (key->code == sf::Keyboard::Key::R){
                    field.reset();
                    updateTitle(window, field);
                    cout << "Новая игра" << endl;
                }
            }
        }

        if (!window.isOpen()){
            break;
        }

        // рисуем поле: для каждой клетки вырезаем нужную картинку из текстуры
        window.clear();
        for (int row = 0; row < field.getHeight(); ++row){
            for (int col = 0; col < field.getWidth(); ++col){
                int tile = field.getTile(row, col);
                sprite.setTextureRect(sf::IntRect({tile * TILE, 0}, {TILE, TILE}));
                sprite.setPosition({static_cast<float>(col * TILE),
                                    static_cast<float>(row * TILE)});
                window.draw(sprite);
            }
        }
        window.display();
    }

    return 0;
}
