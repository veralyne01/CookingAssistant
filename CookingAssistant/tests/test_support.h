#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include <gtest/gtest.h>

#include "file_utils.h"

class TemporaryDataDirectory : public ::testing::Test {
protected:
    std::filesystem::path directory;

    void SetUp() override {
        const auto stamp = std::chrono::steady_clock::now()
            .time_since_epoch().count();
        directory = std::filesystem::temp_directory_path() /
            ("CookingAssistantTests_" + std::to_string(stamp));
        std::filesystem::create_directories(directory);
        FileUtils::set_base_dir(directory);
    }

    void TearDown() override {
        FileUtils::set_base_dir({});
        std::error_code error;
        std::filesystem::remove_all(directory, error);
    }

    void write_text(const std::string& name, const std::string& content) {
        std::ofstream file(directory / name, std::ios::binary);
        file << content;
    }
};
