#include "survey.h"
#include "test_framework.h"

using Survey::Table;

TEST(csv_round_trip) {
  const Table table = {{"a", "b"}, {"x, \"y\"", "line\nbreak"}};
  CHECK(Survey::parse_csv(Survey::to_csv(table)) == table);
}

TEST(survey_removes_personal_data) {
  const Table result = Survey::anonymize(
      {{"Отметка времени", "Адрес электронной почты", "Ваше имя", "Food"},
       {"01.01", "a@b.com", "Anna", "write me: c@d.org"}});
  CHECK(result[0].size() == 1);
  CHECK(result[1][0] == "write me: [removed]");
}

TEST(survey_removes_junk_and_duplicates) {
  Table table = {{"q"}, {"Soup"}, {" soup "}, {"---"}, {""}, {"Суп"}};
  CHECK(Survey::remove_junk(table) == 3);
  CHECK(table.size() == 3);
}

TEST(survey_splits_multi_choice) {
  const Table result = Survey::split_multi_choice(
      {{"Eat", "Comment"},
       {"Meat, Fish", "no, thanks"},
       {"Fish", "ok"},
       {"Meat", "fine"}});
  CHECK(result[0].size() == 3);
  CHECK(result[0][0] == "Eat [Meat]");
  CHECK(result[1][0] == "1" && result[1][1] == "1");
  CHECK(result[2][0] == "0" && result[2][1] == "1");
  CHECK(result[1][2] == "no, thanks");
}
