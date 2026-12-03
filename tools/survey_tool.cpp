// Использование:
//   survey_tool prepare <выгрузка.csv> <папка_результата>
//   survey_tool summary <survey_results.json> <отчёт.md>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "survey.h"

namespace fs = std::filesystem;

namespace {

std::string read_file(const fs::path& path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) throw std::runtime_error("cannot open " + path.string());
  return {std::istreambuf_iterator<char>(file), {}};
}

void write_file(const fs::path& path, const std::string& text) {
  std::ofstream file(path, std::ios::binary);
  file << text;
  file.close();
  if (!file) throw std::runtime_error("cannot write " + path.string());
}

}  // namespace

int main(int argc, char* argv[]) {
  try {
    const std::string command = argc > 1 ? argv[1] : "";
    if (argc != 4 || (command != "prepare" && command != "summary")) {
      std::cerr << "Usage: survey_tool prepare <export.csv> <out_dir>\n"
                   "       survey_tool summary <survey.json> <report.md>\n";
      return 2;
    }
    if (command == "summary") {
      const auto survey = nlohmann::json::parse(read_file(argv[2]));
      write_file(argv[3], Survey::summary_markdown(survey));
      return 0;
    }
    const fs::path source = argv[2];
    const fs::path out = argv[3];
    fs::create_directories(out);
    // Неизменённая копия содержит личные данные: не добавляйте её в git.
    const fs::path original = out / "original_PRIVATE.csv";
    if (fs::exists(original)) {
      throw std::runtime_error("the original copy already exists: " +
                               original.string());
    }
    fs::copy_file(source, original);

    Survey::Table table =
        Survey::anonymize(Survey::parse_csv(read_file(source)));
    write_file(out / "anonymized.csv", Survey::to_csv(table));
    const int removed = Survey::remove_junk(table);
    write_file(out / "clean.csv",
               Survey::to_csv(Survey::split_multi_choice(table)));
    std::cout << "Removed rows (empty, junk, duplicates): " << removed
              << "\nCheck free-text answers for personal data manually.\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "Error: " << error.what() << '\n';
    return 1;
  }
}
