#include <iostream>
#include <string>
#include <pqxx/pqxx>

using namespace std;

// Выполнение SQL-запроса
void executeQuery(pqxx::connection& conn, const string& query) {
    pqxx::work txn(conn);

    pqxx::result result = txn.exec(query);

    txn.commit();

    if (result.empty()) {
        cout << "Ничего не найдено." << endl;
        return;
    }

    // Вывод названий столбцов
    for (size_t i = 0; i < result.columns(); i++) {
        cout << result.column_name(i) << " | ";
    }

    cout << endl;

    // Вывод строк таблицы
    for (const auto& row : result) {
        for (const auto& field : row) {
            cout << field.c_str() << " | ";
        }
        cout << endl;
    }
}

// Вывод меню
void showMenu() {
    cout << "\n===== БАЗА ДАННЫХ КРАФТА =====\n";
    cout << "1. Все предметы\n";
    cout << "2. Все категории\n";
    cout << "3. Все станции крафта\n";
    cout << "4. Поиск предмета по названию\n";
    cout << "5. Предметы и их категории\n";
    cout << "6. Рецепты с результатом больше 1\n";
    cout << "7. Количество предметов\n";
    cout << "8. Количество предметов по категориям\n";
    cout << "9. Предметы без рецептов\n";
    cout << "10. Ингредиенты для крафта предмета\n";
    cout << "0. Выход\n";
    cout << "Выберите действие: ";
}

int main() {
    try {
        pqxx::connection conn(
            "host=localhost "
            "port=5432 "
            "dbname=crafting_db "
            "user=crafting_user "
            "password=crafting123"
        );

        cout << "Подключение успешно!" << endl;

        int choice;
        string name;

        while (true) {
            showMenu();

            if (!(cin >> choice)) {
                cout << "Введите число!" << endl;
                cin.clear();
                cin.ignore(10000, '\n');
                continue;
            }

            cin.ignore(10000, '\n');

            try {
                switch (choice) {
                    case 1:
                        executeQuery(conn,
                            "SELECT * FROM items;");
                        break;

                    case 2:
                        executeQuery(conn,
                            "SELECT * FROM categories;");
                        break;

                    case 3:
                        executeQuery(conn,
                            "SELECT * FROM crafting_stations;");
                        break;

                    case 4: {
                        cout << "Введите название предмета: ";
                        getline(cin, name);

                        executeQuery(conn,
                            "SELECT * FROM items "
                            "WHERE name = " + conn.quote(name) + ";");
                        break;
                    }

                    case 5:
                        executeQuery(conn,
                            "SELECT i.name, c.name "
                            "FROM items i "
                            "JOIN categories c "
                            "ON i.category_id = c.category_id;");
                        break;

                    case 6:
                        executeQuery(conn,
                            "SELECT * FROM recipes "
                            "WHERE result_quantity > 1;");
                        break;

                    case 7:
                        executeQuery(conn,
                            "SELECT COUNT(*) FROM items;");
                        break;

                    case 8:
                        executeQuery(conn,
                            "SELECT c.name, COUNT(i.item_id) "
                            "FROM categories c "
                            "LEFT JOIN items i "
                            "ON c.category_id = i.category_id "
                            "GROUP BY c.name;");
                        break;

                    case 9:
                        executeQuery(conn,
                            "SELECT i.name "
                            "FROM items i "
                            "LEFT JOIN recipes r "
                            "ON i.item_id = r.result_item_id "
                            "WHERE r.recipe_id IS NULL;");
                        break;

                    case 10: {
                        cout << "Введите название предмета: ";
                        getline(cin, name);

                        executeQuery(conn,
                            "SELECT ingredient.name, ri.quantity "
                            "FROM recipes r "
                            "JOIN items result "
                            "ON r.result_item_id = result.item_id "
                            "JOIN recipe_ingredients ri "
                            "ON r.recipe_id = ri.recipe_id "
                            "JOIN items ingredient "
                            "ON ri.item_id = ingredient.item_id "
                            "WHERE result.name = " + conn.quote(name) + ";");
                        break;
                    }

                    case 0:
                        cout << "Завершение программы." << endl;
                        return 0;

                    default:
                        cout << "Неверный пункт меню!" << endl;
                }
            }
            catch (const exception& e) {
                cerr << "Ошибка запроса: " << e.what() << endl;
            }
        }
    }
    catch (const exception& e) {
        cerr << "Ошибка подключения: " << e.what() << endl;
        return 1;
    }

    return 0;
}