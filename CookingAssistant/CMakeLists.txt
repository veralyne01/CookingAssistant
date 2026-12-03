cmake_minimum_required(VERSION 3.20)
project(CookingAssistantTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
find_package(GTest CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
include(GoogleTest)

add_library(cooking_core STATIC
    Auxiliary.cpp
    User.cpp
    allergens.cpp
    file_utils.cpp
    measure_converter.cpp
    nutrition_calculator.cpp
    nutrition_check.cpp
    profile_manager.cpp
    recipe_storage.cpp
    Reasoner.cpp
)

target_include_directories(cooking_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cooking_core PUBLIC nlohmann_json::nlohmann_json)

if(MSVC)
    target_compile_options(cooking_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(cooking_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(cooking_assistant_tests
    tests/auxiliary_tests.cpp
    tests/allergens_tests.cpp
    tests/file_utils_tests.cpp
    tests/measure_converter_tests.cpp
    tests/nutrition_calculator_tests.cpp
    tests/nutrition_check_tests.cpp
    tests/profile_manager_tests.cpp
    tests/recipe_storage_tests.cpp
    tests/reasoner_tests.cpp
    tests/user_tests.cpp
)

target_link_libraries(cooking_assistant_tests PRIVATE
    cooking_core
    GTest::gtest_main
)

target_include_directories(cooking_assistant_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/tests
)

gtest_discover_tests(cooking_assistant_tests)
