#include "file_utils.h"

#include <cstdlib>
#include <fstream>
#include <system_error>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace FileUtils {
namespace {

fs::path base_dir;

fs::path executable_dir() {
#ifdef _WIN32
  std::wstring buffer(32768, L'\0');
  const DWORD length = GetModuleFileNameW(
      nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
  if (length == 0 || length >= buffer.size()) {
    return {};
  }
  buffer.resize(length);
  return fs::path(buffer).parent_path();
#else
  std::error_code error;
  const fs::path exe = fs::read_symlink("/proc/self/exe", error);
  return error ? fs::path{} : exe.parent_path();
#endif
}

fs::path environment_dir() {
#ifdef _WIN32
  wchar_t* value = nullptr;
  std::size_t size = 0;
  if (_wdupenv_s(&value, &size, L"COOKING_ASSISTANT_HOME") != 0 ||
      value == nullptr) {
    return {};
  }
  const fs::path dir(value);
  std::free(value);
  return dir;
#else
  const char* value = std::getenv("COOKING_ASSISTANT_HOME");
  return value == nullptr ? fs::path{} : fs::path(value);
#endif
}

bool has_data(const fs::path& dir) {
  std::error_code error;
  return !dir.empty() && fs::exists(dir / "meal_rules.json", error);
}

}  // namespace

void set_base_dir(const fs::path& dir) {
  base_dir = dir;
}

fs::path find_base_dir(const fs::path& current_dir, const fs::path& exe_dir) {
  if (has_data(current_dir)) {
    return current_dir;
  }
  // Релиз: файлы лежат рядом с exe. Сборка VS: на несколько уровней выше.
  fs::path dir = exe_dir;
  for (int level = 0; level < 4 && !dir.empty(); ++level) {
    if (has_data(dir)) {
      return dir;
    }
    if (dir == dir.parent_path()) {
      break;
    }
    dir = dir.parent_path();
  }
  return exe_dir.empty() ? current_dir : exe_dir;
}

fs::path data_path(const std::string& relative) {
  if (base_dir.empty()) {
    base_dir = environment_dir();
  }
  if (base_dir.empty()) {
    std::error_code error;
    base_dir = find_base_dir(fs::current_path(error), executable_dir());
  }
  return base_dir / fs::path(relative);
}

bool write_file_atomic(const fs::path& path, std::string_view content) {
  fs::path temporary = path;
  temporary += ".tmp";
  std::error_code error;
  {
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
      return false;
    }
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
    file.close();
    if (file.fail()) {
      fs::remove(temporary, error);
      return false;
    }
  }
#ifdef _WIN32
  const bool renamed =
      MoveFileExW(temporary.c_str(), path.c_str(),
                  MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
  fs::rename(temporary, path, error);
  const bool renamed = !error;
#endif
  if (!renamed) {
    fs::remove(temporary, error);
  }
  return renamed;
}

}  // namespace FileUtils
