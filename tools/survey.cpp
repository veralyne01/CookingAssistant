#include "survey.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <regex>
#include <set>
#include <sstream>
#include <utility>

namespace Survey {
namespace {

using json = nlohmann::json;

std::string trim(const std::string& value) {
  const auto first = value.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return {};
  const auto last = value.find_last_not_of(" \t\r\n");
  return value.substr(first, last - first + 1);
}

// Нижний регистр для ASCII и кириллицы в UTF-8.
std::string lower(const std::string& value) {
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    const unsigned char c = value[i];
    if (c == 0xD0 && i + 1 < value.size()) {
      const unsigned char next = value[i + 1];
      if (next >= 0x90 && next <= 0x9F) {  // А-П
        result += '\xD0';
        result += static_cast<char>(next + 0x20);
        ++i;
        continue;
      }
      if (next >= 0xA0 && next <= 0xAF) {  // Р-Я
        result += '\xD1';
        result += static_cast<char>(next - 0x20);
        ++i;
        continue;
      }
    }
    result += static_cast<char>(std::tolower(c));
  }
  return result;
}

bool is_personal_header(const std::string& header) {
  const std::string text = trim(lower(header));
  for (const char* part :
       {"timestamp", "e-mail", "email", "your name", "full name",
        "отметка времени", "метка времени", "электронн", "почт",
        "ваше имя", "фамилия", "фио"}) {
    if (text.find(part) != std::string::npos) return true;
  }
  return text == "name" || text == "имя";
}

// Варианты Google Forms разделены ", " (запятые в скобках не считаются).
std::vector<std::string> split_options(const std::string& value) {
  std::vector<std::string> options;
  std::string current;
  int depth = 0;
  for (std::size_t i = 0; i < value.size(); ++i) {
    const char c = value[i];
    if (c == '(') ++depth;
    if (c == ')' && depth > 0) --depth;
    if (depth == 0 && (c == ';' || (c == ',' && i + 1 < value.size() &&
                                    value[i + 1] == ' '))) {
      if (!trim(current).empty()) options.push_back(trim(current));
      current.clear();
    } else {
      current += c;
    }
  }
  if (!trim(current).empty()) options.push_back(trim(current));
  return options;
}

// Ответ без букв и цифр: "-", "...", "???".
bool is_junk_value(const std::string& value) {
  return std::none_of(value.begin(), value.end(), [](unsigned char c) {
    return c >= 128 || std::isalnum(c);
  });
}

std::string percent(double value) {
  char buffer[16];
  std::snprintf(buffer, sizeof(buffer), "%.1f%%", value);
  return buffer;
}

std::string escape_cell(std::string value) {
  std::replace(value.begin(), value.end(), '|', '/');
  return value;
}

void options_table(std::ostringstream& out, const json& questions,
                   const char* id, const char* title) {
  if (!questions.contains(id)) return;
  const json& question = questions.at(id);
  std::vector<std::pair<std::string, json>> rows;
  for (const auto& item : question.at("options").items()) {
    rows.emplace_back(item.key(), item.value());
  }
  std::stable_sort(rows.begin(), rows.end(),
                   [](const auto& a, const auto& b) {
                     return a.second.value("count", 0) >
                            b.second.value("count", 0);
                   });
  out << "\n## " << title << "\n\nОтветили: "
      << question.value("answers_total", 0)
      << "\n\n| Вариант | Ответов | Доля |\n|---|---:|---:|\n";
  for (const auto& [name, data] : rows) {
    out << "| " << escape_cell(name) << " | " << data.value("count", 0)
        << " | " << percent(data.value("percent", 0.0)) << " |\n";
  }
}

void counts_table(std::ostringstream& out, const json& counts,
                  const char* title) {
  std::vector<std::pair<std::string, int>> rows;
  for (const auto& item : counts.items()) {
    rows.emplace_back(item.key(), item.value().template get<int>());
  }
  std::stable_sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) {
    return a.second > b.second;
  });
  out << "\n## " << title << "\n\n| Вариант | Упоминаний |\n|---|---:|\n";
  for (const auto& [name, count] : rows) {
    out << "| " << escape_cell(name) << " | " << count << " |\n";
  }
}

}  // namespace

Table parse_csv(const std::string& text) {
  Table table;
  Row row;
  std::string cell;
  bool quoted = false;
  std::size_t i = text.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
  for (; i < text.size(); ++i) {
    const char c = text[i];
    if (quoted) {
      if (c == '"' && i + 1 < text.size() && text[i + 1] == '"') {
        cell += '"';
        ++i;
      } else if (c == '"') {
        quoted = false;
      } else {
        cell += c;
      }
    } else if (c == '"') {
      quoted = true;
    } else if (c == ',') {
      row.push_back(std::move(cell));
      cell.clear();
    } else if (c == '\n') {
      row.push_back(std::move(cell));
      cell.clear();
      table.push_back(std::move(row));
      row.clear();
    } else if (c != '\r') {
      cell += c;
    }
  }
  if (!cell.empty() || !row.empty()) {
    row.push_back(std::move(cell));
    table.push_back(std::move(row));
  }
  return table;
}

std::string to_csv(const Table& table) {
  std::string text;
  for (const Row& row : table) {
    for (std::size_t i = 0; i < row.size(); ++i) {
      if (i > 0) text += ',';
      if (row[i].find_first_of(",\"\r\n") == std::string::npos) {
        text += row[i];
        continue;
      }
      text += '"';
      for (const char c : row[i]) {
        if (c == '"') text += '"';
        text += c;
      }
      text += '"';
    }
    text += '\n';
  }
  return text;
}

Table anonymize(const Table& table) {
  if (table.empty()) return {};
  static const std::regex email(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+)");
  std::vector<std::size_t> keep;
  for (std::size_t c = 0; c < table[0].size(); ++c) {
    if (!is_personal_header(table[0][c])) keep.push_back(c);
  }
  Table result;
  for (const Row& row : table) {
    Row clean;
    for (const std::size_t c : keep) {
      clean.push_back(std::regex_replace(
          c < row.size() ? row[c] : std::string{}, email, "[removed]"));
    }
    result.push_back(std::move(clean));
  }
  return result;
}

int remove_junk(Table& table) {
  if (table.size() < 2) return 0;
  Table result = {table[0]};
  std::set<Row> seen;
  for (std::size_t r = 1; r < table.size(); ++r) {
    Row normalized;
    for (const std::string& cell : table[r]) {
      normalized.push_back(trim(lower(cell)));
    }
    const bool junk = std::all_of(normalized.begin(), normalized.end(),
                                  is_junk_value);
    if (!junk && seen.insert(normalized).second) {
      result.push_back(table[r]);
    }
  }
  const int removed = static_cast<int>(table.size() - result.size());
  table = std::move(result);
  return removed;
}

Table split_multi_choice(const Table& table) {
  if (table.empty()) return {};
  Table result(table.size());
  for (std::size_t c = 0; c < table[0].size(); ++c) {
    // Вопрос считается множественным, если хотя бы один ответ состоит из
    // нескольких вариантов, и каждый вариант встречается не только в нём
    // (так свободный текст с запятыми остаётся одним столбцом).
    std::vector<std::vector<std::string>> answers(table.size());
    std::vector<std::string> options;
    std::vector<int> counts;
    bool multiple = false;
    for (std::size_t r = 1; r < table.size(); ++r) {
      if (c >= table[r].size()) continue;
      answers[r] = split_options(table[r][c]);
      multiple = multiple || answers[r].size() > 1;
      for (const std::string& option : answers[r]) {
        const auto found = std::find(options.begin(), options.end(), option);
        if (found == options.end()) {
          options.push_back(option);
          counts.push_back(1);
        } else {
          ++counts[found - options.begin()];
        }
      }
    }
    const auto repeated =
        std::count_if(counts.begin(), counts.end(),
                      [](int count) { return count > 1; });
    if (!multiple || repeated * 2 < static_cast<long long>(options.size())) {
      for (std::size_t r = 0; r < table.size(); ++r) {
        result[r].push_back(c < table[r].size() ? table[r][c] : std::string{});
      }
      continue;
    }
    for (const std::string& option : options) {
      result[0].push_back(table[0][c] + " [" + option + "]");
      for (std::size_t r = 1; r < table.size(); ++r) {
        const bool chosen = std::find(answers[r].begin(), answers[r].end(),
                                      option) != answers[r].end();
        result[r].push_back(chosen ? "1" : "0");
      }
    }
  }
  return result;
}

std::string summary_markdown(const json& survey) {
  const json& q = survey.at("questions");
  std::ostringstream out;
  out << "# Сводные таблицы опроса\n\nВсего участников: "
      << survey.at("meta").value("total_respondents", 0)
      << ". Источник: survey_results.json. Файл создан программой "
         "survey_tool.\n";
  options_table(out, q, "q6_meals_per_day", "Приёмов пищи в день");
  options_table(out, q, "q7_meal_types", "Какие приёмы пищи");
  options_table(out, q, "q9_breakfast", "Что едят на завтрак");
  options_table(out, q, "q10_lunch", "Что едят на обед");
  options_table(out, q, "q11_dinner", "Что едят на ужин");
  options_table(out, q, "q12_snack", "Что едят на перекус");
  options_table(out, q, "q4_favorite_foods", "Популярные продукты и категории");
  options_table(out, q, "q5_cuisine", "Предпочитаемые кухни");
  options_table(out, q, "q2_diet_type", "Ограничения: тип питания");
  options_table(out, q, "q8_diet", "Ограничения: диеты");
  if (q.contains("q1_food_allergy")) {
    counts_table(out, q.at("q1_food_allergy").at("allergens"),
                 "Ограничения: аллергии");
  }
  if (q.contains("q3_never_eat")) {
    counts_table(out, q.at("q3_never_eat").at("mentions"),
                 "Ограничения: продукты, которые не едят");
  }
  return out.str();
}

}  // namespace Survey
