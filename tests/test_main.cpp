#include <exception>
#include <filesystem>

#include "file_utils.h"
#include "test_framework.h"

namespace fs = std::filesystem;

int main() {
  // Тесты работают с копией данных, чтобы не трогать файлы пользователя.
  const fs::path source = SOURCE_DIR;
  const fs::path work = fs::temp_directory_path() / "cooking_assistant_tests";
  for (const Test::Case& test : Test::registry()) {
    fs::remove_all(work);
    fs::create_directories(work / "data");
    for (const char* name : {"meal_rules.json", "survey_results.json",
                             "data/cookingassistant_foods.sqlite"}) {
      fs::copy_file(source / name, work / name);
    }
    FileUtils::set_base_dir(work);
    const int before = Test::failures();
    try {
      test.run();
    } catch (const std::exception& error) {
      Test::fail(__FILE__, __LINE__, std::string("exception: ") + error.what());
    }
    std::cout << (Test::failures() == before ? "[ OK ] " : "[FAIL] ")
              << test.name << '\n';
  }
  fs::remove_all(work);
  std::cout << Test::registry().size() << " tests, " << Test::failures()
            << " failed checks\n";
  return Test::failures() == 0 ? 0 : 1;
}
