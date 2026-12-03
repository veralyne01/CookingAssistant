# Сборка, тесты и опрос

## Сборка и тесты (Windows)

Нужны nlohmann/json и SQLite3 (манифест `vcpkg.json`).

    cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

То же выполняет GitHub Actions (`.github/workflows/build.yml`, #73).
Приложение по-прежнему можно собирать через `CookingAssistant.slnx`.

## Файлы данных (#65)

Программа ищет `meal_rules.json` в таком порядке: переменная
`COOKING_ASSISTANT_HOME`, текущая папка, папка exe и три уровня выше. Релиз
должен содержать exe, нужные DLL, `meal_rules.json`, `survey_results.json` и
`data/cookingassistant_foods.sqlite`. Профиль и сохранения пишутся туда же,
поэтому папка должна быть доступна на запись.

## Опрос (#19–#21)

    survey_tool prepare export.csv survey_raw
    survey_tool summary survey_results.json docs/survey_summary.md

`prepare` сохраняет неизменённую копию (`original_PRIVATE.csv`, не коммитить),
`anonymized.csv` без почты, имён и меток времени и `clean.csv` без мусора и
дублей, с отдельными столбцами для вариантов. Одинаковые после удаления личных
данных ответы считаются дублями: проверьте число удалённых строк. Свободный
текст проверьте на имена вручную.
