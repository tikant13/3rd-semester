// ЛР4, задание 2, вариант 18: многопоточная обработка данных
// Продукт (вес, ккал на 100 г, белки, жиры, углеводы); найти те, у которых
// ккал с учётом веса <= K и углеводов < У
// Сборка: g++ -std=c++20 -O2 -pthread main.cpp -o task2
// Запуск: ./task2 (данные спросит с клавиатуры)

#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

// Продукт; белки, жиры, углеводы - как на упаковке, граммы на 100 г
struct Product {
    std::string name;
    double weight;     // г
    double kcalPer100; // ккал на 100 г
    double protein;
    double fat;
    double carbs;
};

// Калорийность всего продукта: ккал_на_100г * вес / 100
double totalKcal(const Product& p) {
    return p.kcalPer100 * p.weight / 100.0;
}

// Условие варианта 18
bool fits(const Product& p, double maxKcal, double maxCarbs) {
    return totalKcal(p) <= maxKcal && p.carbs < maxCarbs;
}

// Диапазоны для случайной генерации
struct Ranges {
    double weightMin, weightMax;
    double kcalMin, kcalMax;
};

// Заполняет массив случайными продуктами; Б + Ж + У не больше 100 г
std::vector<Product> generateProducts(int count, const Ranges& r) {
    const std::vector<std::string> names = {"Гречка", "Творог", "Яблоко", "Хлеб", "Сыр",
                                            "Курица", "Банан", "Овсянка", "Йогурт", "Орехи"};
    std::mt19937 gen(42); // фиксированное зерно: при каждом запуске одни и те же данные
    std::uniform_int_distribution<int> nameDist(0, static_cast<int>(names.size()) - 1);
    std::uniform_real_distribution<double> weightDist(r.weightMin, r.weightMax);
    std::uniform_real_distribution<double> kcalDist(r.kcalMin, r.kcalMax);
    std::uniform_real_distribution<double> part(0.0, 1.0);

    std::vector<Product> products;
    products.reserve(count);
    for (int i = 0; i < count; ++i) {
        Product p;
        p.name = names[nameDist(gen)] + " #" + std::to_string(i + 1);
        p.weight = weightDist(gen);
        p.kcalPer100 = kcalDist(gen);
        p.protein = part(gen) * 40;
        p.fat = part(gen) * (60 - p.protein);
        p.carbs = part(gen) * (100 - p.protein - p.fat);
        products.push_back(p);
    }
    return products;
}

// Ввод продуктов с клавиатуры (для маленьких проверок)
std::vector<Product> readProducts(int count) {
    std::vector<Product> products(count);
    for (int i = 0; i < count; ++i) {
        Product& p = products[i];
        std::cout << "Продукт " << i + 1
                  << " (название вес ккал_на_100г белки жиры углеводы): ";
        std::cin >> p.name >> p.weight >> p.kcalPer100 >> p.protein >> p.fat >> p.carbs;
    }
    return products;
}

// Один поток: обычный цикл по массиву; возвращает индексы подходящих
std::vector<int> filterSingle(const std::vector<Product>& products, double maxKcal,
                              double maxCarbs) {
    std::vector<int> found;
    for (int i = 0; i < static_cast<int>(products.size()); ++i) {
        if (fits(products[i], maxKcal, maxCarbs)) {
            found.push_back(i);
        }
    }
    return found;
}

// Много потоков: массив на куски -> каждый поток ищет в своём -> склейка по порядку
// у каждого потока СВОЙ вектор partial[t], общих изменяемых данных нет - мьютекс не нужен
std::vector<int> filterMulti(const std::vector<Product>& products, double maxKcal,
                             double maxCarbs, int threadCount) {
    const int n = static_cast<int>(products.size());
    std::vector<std::vector<int>> partial(threadCount);
    std::vector<std::thread> workers;

    // 1. запуск потоков
    for (int t = 0; t < threadCount; ++t) {
        // границы куска [begin, end): n = 10, 3 потока -> 0..3, 3..6, 6..10
        int begin = static_cast<int>(static_cast<long long>(n) * t / threadCount);
        int end = static_cast<int>(static_cast<long long>(n) * (t + 1) / threadCount);

        workers.emplace_back([&products, &partial, t, begin, end, maxKcal, maxCarbs]() {
            for (int i = begin; i < end; ++i) {
                if (fits(products[i], maxKcal, maxCarbs)) {
                    partial[t].push_back(i);
                }
            }
        });
    }

    // 2. ждём всех; после join результаты потоков видны главному
    for (std::thread& w : workers) {
        w.join();
    }

    // 3. склейка по порядку кусков - порядок как в однопоточной версии
    std::vector<int> found;
    for (const std::vector<int>& part : partial) {
        found.insert(found.end(), part.begin(), part.end());
    }
    return found;
}

// Время работы функции, мс
template <typename Function>
double measureMs(Function f) {
    auto start = std::chrono::steady_clock::now();
    f();
    auto finish = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

void printProduct(const Product& p) {
    std::cout << "  " << p.name << ": " << std::fixed << std::setprecision(1) << p.weight
              << " г, " << p.kcalPer100 << " ккал/100г (всего " << totalKcal(p)
              << " ккал), Б " << p.protein << ", Ж " << p.fat << ", У " << p.carbs << '\n';
}

// Точка входа: ввод -> данные -> 1 поток и N потоков -> результаты -> таблица по потокам
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    int size, threadCount, mode;
    double maxKcal, maxCarbs;

    // 1. параметры
    std::cout << "Размер массива: ";
    std::cin >> size;
    std::cout << "Количество потоков (у процессора ядер: "
              << std::thread::hardware_concurrency() << "): ";
    std::cin >> threadCount;
    std::cout << "K, максимальная калорийность с учётом веса, ккал: ";
    std::cin >> maxKcal;
    std::cout << "У, углеводов меньше чем, г на 100 г: ";
    std::cin >> maxCarbs;
    std::cout << "Данные: 1 - случайные, 2 - ввести вручную: ";
    std::cin >> mode;
    if (!std::cin || size < 1 || threadCount < 1) {
        std::cout << "Неверный ввод\n";
        return 1;
    }

    // 2. данные: вручную или случайные в заданных диапазонах
    std::vector<Product> products;
    if (mode == 2) {
        products = readProducts(size);
    } else {
        Ranges r;
        std::cout << "Вес продукта от и до, г: ";
        std::cin >> r.weightMin >> r.weightMax;
        std::cout << "Ккал на 100 г от и до: ";
        std::cin >> r.kcalMin >> r.kcalMax;
        if (!std::cin || r.weightMin > r.weightMax || r.kcalMin > r.kcalMax) {
            std::cout << "Неверный диапазон\n";
            return 1;
        }
        products = generateProducts(size, r);
    }

    // 3. замер: один поток против threadCount потоков
    std::vector<int> single, multi;
    double singleMs = measureMs([&] { single = filterSingle(products, maxKcal, maxCarbs); });
    double multiMs =
        measureMs([&] { multi = filterMulti(products, maxKcal, maxCarbs, threadCount); });

    std::cout << "\nБез многопоточности:  " << std::fixed << std::setprecision(4) << singleMs
              << " мс\n";
    std::cout << "Потоков " << threadCount << ":           " << multiMs << " мс\n";
    std::cout << "Ускорение:            " << std::setprecision(2) << singleMs / multiMs
              << " раза\n";
    if (multiMs > singleMs) {
        std::cout << "  Многопоточная версия медленнее: данных мало, и запуск потоков\n"
                     "  стоит дороже самой проверки.\n";
    }
    std::cout << "Результаты совпадают: " << (single == multi ? "да" : "НЕТ") << '\n';

    // 4. результаты: первые 15 найденных
    std::cout << "\nНайдено продуктов: " << multi.size() << " из " << products.size() << '\n';
    const std::size_t shown = 15;
    for (std::size_t k = 0; k < multi.size() && k < shown; ++k) {
        printProduct(products[multi[k]]);
    }
    if (multi.size() > shown) {
        std::cout << "  ... и ещё " << multi.size() - shown << '\n';
    }

    // 5. время от числа потоков - закон Амдала вживую (лучшее из 3 запусков)
    if (size >= 100000) {
        std::cout << "\nЗависимость времени от числа потоков:\n";
        std::cout << "Потоков   Время, мс   Ускорение\n";
        for (int t : {1, 2, 4, 8, 16}) {
            double best = 1e18;
            for (int rep = 0; rep < 3; ++rep) {
                double ms = measureMs([&] { filterMulti(products, maxKcal, maxCarbs, t); });
                if (ms < best) best = ms;
            }
            std::cout << std::setw(7) << t << std::setw(12) << std::setprecision(3) << best
                      << std::setw(12) << std::setprecision(2) << singleMs / best << '\n';
        }
    }
    return 0;
}
