-- Лабораторная работа №6
-- База данных рецептов крафта в видеоигре

-- 1. Вывести все предметы
SELECT * FROM items;

-- 2. Вывести все категории
SELECT * FROM categories;

-- 3. Вывести все станции крафта
SELECT * FROM crafting_stations;

-- 4. Найти предмет по названию
SELECT * FROM items
WHERE name = 'Алмаз';

-- 5. Вывести предметы с названиями категорий
SELECT i.name, c.name
FROM items i
JOIN categories c
ON i.category_id = c.category_id;

-- 6. Найти рецепты с количеством получаемых предметов больше одного
SELECT * FROM recipes
WHERE result_quantity > 1;

-- 7. Подсчитать количество предметов
SELECT COUNT(*) FROM items;

-- 8. Подсчитать количество предметов в каждой категории
SELECT c.name, COUNT(i.item_id)
FROM categories c
LEFT JOIN items i
ON c.category_id = i.category_id
GROUP BY c.name;

-- 9. Найти предметы без рецептов
SELECT i.name
FROM items i
LEFT JOIN recipes r
ON i.item_id = r.result_item_id
WHERE r.recipe_id IS NULL;

-- 10. Посмотреть ингредиенты для крафта алмазного меча
SELECT ingredient.name, ri.quantity
FROM recipes r
JOIN items result
ON r.result_item_id = result.item_id
JOIN recipe_ingredients ri
ON r.recipe_id = ri.recipe_id
JOIN items ingredient
ON ri.item_id = ingredient.item_id
WHERE result.name = 'Алмазный меч';
