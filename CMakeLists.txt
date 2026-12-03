# Сборка приложения, тестов и survey_tool (только Windows: нужен WinHTTP).
cmake_minimum_required(VERSION 3.21)
project(CookingAssistant CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8 /W3)
endif()

find_package(nlohmann_json CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

set(APP CookingAssistant)
add_library(core STATIC
  ${APP}/Auxiliary.cpp ${APP}/Menu.cpp ${APP}/Picker.cpp ${APP}/Reasoner.cpp
  ${APP}/User.cpp ${APP}/allergens.cpp ${APP}/dish_suggestion_ui.cpp
  ${APP}/file_utils.cpp ${APP}/food_data_central.cpp ${APP}/http_client.cpp
  ${APP}/meal_db_search.cpp ${APP}/measure_converter.cpp
  ${APP}/nutrition_calculator.cpp ${APP}/nutrition_check.cpp
  ${APP}/profile_manager.cpp ${APP}/profile_ui.cpp ${APP}/recipe_storage.cpp
  ${APP}/sql_calorage_search.cpp)
target_include_directories(core PUBLIC ${APP})
target_link_libraries(core PUBLIC
  nlohmann_json::nlohmann_json unofficial::sqlite3::sqlite3 winhttp)

add_executable(cooking_assistant ${APP}/cooking_assistant.cpp)
target_link_libraries(cooking_assistant PRIVATE core)

add_executable(survey_tool tools/survey.cpp tools/survey_tool.cpp)
target_link_libraries(survey_tool PRIVATE nlohmann_json::nlohmann_json)

enable_testing()
add_executable(unit_tests
  tests/test_main.cpp tests/profile_tests.cpp tests/measure_converter_tests.cpp
  tests/allergen_tests.cpp tests/picker_tests.cpp tests/storage_tests.cpp
  tests/scoring_tests.cpp tests/survey_tests.cpp tools/survey.cpp)
target_include_directories(unit_tests PRIVATE tests tools)
target_compile_definitions(unit_tests PRIVATE
  SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(unit_tests PRIVATE core)
add_test(NAME unit_tests COMMAND unit_tests)
