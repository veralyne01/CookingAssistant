#include "test_support.h"
#include "file_utils.h"

#include <iterator>

TEST_F(TemporaryDataDirectory, DataPathUsesConfiguredBaseDirectory) {
    EXPECT_EQ(FileUtils::data_path("profile.json"), directory / "profile.json");
}

TEST(FileUtilsTests, FindsCurrentDirectoryWhenItContainsMealRules) {
    const auto root = std::filesystem::temp_directory_path() / "CookingAssistantFindCurrent";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    std::ofstream(root / "meal_rules.json") << "{}";
    EXPECT_EQ(FileUtils::find_base_dir(root, {}), root);
    std::filesystem::remove_all(root);
}

TEST(FileUtilsTests, FindsExecutableDirectoryParentContainingMealRules) {
    const auto root = std::filesystem::temp_directory_path() / "CookingAssistantFindExe";
    const auto exe = root / "bin" / "Debug";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(exe);
    std::ofstream(root / "meal_rules.json") << "{}";
    EXPECT_EQ(FileUtils::find_base_dir(root / "missing", exe), root);
    std::filesystem::remove_all(root);
}

TEST_F(TemporaryDataDirectory, WritesNewFileAtomically) {
    const auto path = directory / "data.txt";
    ASSERT_TRUE(FileUtils::write_file_atomic(path, "first value"));
    std::ifstream file(path, std::ios::binary);
    const std::string content((std::istreambuf_iterator<char>(file)), {});
    EXPECT_EQ(content, "first value");
}

TEST_F(TemporaryDataDirectory, ReplacesExistingFileAtomically) {
    const auto path = directory / "data.txt";
    ASSERT_TRUE(FileUtils::write_file_atomic(path, "old"));
    ASSERT_TRUE(FileUtils::write_file_atomic(path, "new"));
    std::ifstream file(path, std::ios::binary);
    const std::string content((std::istreambuf_iterator<char>(file)), {});
    EXPECT_EQ(content, "new");
}

TEST_F(TemporaryDataDirectory, WritesEmptyContent) {
    const auto path = directory / "empty.txt";
    ASSERT_TRUE(FileUtils::write_file_atomic(path, ""));
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_EQ(std::filesystem::file_size(path), 0u);
}

TEST_F(TemporaryDataDirectory, ReturnsFalseWhenParentDirectoryDoesNotExist) {
    const auto path = directory / "missing" / "data.txt";
    EXPECT_FALSE(FileUtils::write_file_atomic(path, "content"));
}
