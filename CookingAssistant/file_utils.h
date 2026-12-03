#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace FileUtils {

void set_base_dir(const std::filesystem::path& dir);

std::filesystem::path find_base_dir(const std::filesystem::path& current_dir,
                                    const std::filesystem::path& exe_dir);

std::filesystem::path data_path(const std::string& relative);

bool write_file_atomic(const std::filesystem::path& path,
                       std::string_view content);

}
