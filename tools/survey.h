#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

// Обработка выгрузки Google Forms (CSV) и сводные таблицы опроса.
namespace Survey {

using Row = std::vector<std::string>;
using Table = std::vector<Row>;  // первая строка: заголовки

Table parse_csv(const std::string& text);
std::string to_csv(const Table& table);

// Удаляет столбцы с почтой, именами и метками времени, а также адреса почты
// внутри ответов.
Table anonymize(const Table& table);

// Удаляет пустые, мусорные и повторные ответы. Возвращает число удалённых.
int remove_junk(Table& table);

// Разносит вопросы с несколькими вариантами по столбцам со значениями 0/1.
Table split_multi_choice(const Table& table);

// Сводные таблицы (Markdown) по survey_results.json.
std::string summary_markdown(const nlohmann::json& survey);

}  // namespace Survey
