#pragma once

#include <algorithm>
#include <string>
#include <vector>

struct AttemptPages {
    static constexpr int pageSize = 500;
    int current = 1;
    long long total = 0;
    int maxId = 0;
    std::string ip;
    
    // Вычисляем общее количество страниц
    int pageCount() const {
        return static_cast<int>((total + pageSize - 1) / pageSize);
    }

    // Вычисляем количество записей, которые нужно пропустить
    long long offset() const {
        return (current - 1LL) * pageSize;
    }
    // Формируем номера кнопок для отображения
    std::vector<int> pageNumbers() const {
        const int last = pageCount();
        if (last == 0) {
            return {};
        }

        int left = std::min(current - 1, last - 2);
        int right = std::max(current + 1, 3);
        if (left <= 3) {
            left = 1;
        }

        if (right >= last - 2) {
            right = last;
        }

        std::vector<int> numbers;

        if (left > 1) {
            numbers.push_back(1);
            numbers.push_back(0);
        }

        for (int page = left; page <= right; ++page) {
            numbers.push_back(page);
        }

        if (right < last) {
            numbers.push_back(0);
            numbers.push_back(last);
        }

        return numbers;
    }
};
