#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace FileUtils {

// Задаёт каталог с файлами данных явно (используется в тестах).
void set_base_dir(const std::filesystem::path& dir);

// Ищет каталог данных: переменная COOKING_ASSISTANT_HOME, текущая папка,
// папка исполняемого файла и её родители. Признак: файл meal_rules.json.
std::filesystem::path find_base_dir(const std::filesystem::path& current_dir,
                                    const std::filesystem::path& exe_dir);

// Полный путь к файлу данных.
std::filesystem::path data_path(const std::string& relative);

// Записывает файл через временный с последующим переименованием.
// При ошибке прежнее содержимое остаётся нетронутым.
bool write_file_atomic(const std::filesystem::path& path,
                       std::string_view content);

}  // namespace FileUtils
