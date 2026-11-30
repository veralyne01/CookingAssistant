#pragma once

#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

// Минимальный набор для тестов без внешних библиотек.
namespace Test {

struct Case {
  const char* name;
  std::function<void()> run;
};

inline std::vector<Case>& registry() {
  static std::vector<Case> cases;
  return cases;
}

inline int& failures() {
  static int count = 0;
  return count;
}

struct Register {
  Register(const char* name, std::function<void()> run) {
    registry().push_back({name, std::move(run)});
  }
};

inline void fail(const char* file, int line, const std::string& text) {
  ++failures();
  std::cerr << file << ':' << line << ": " << text << '\n';
}

}  // namespace Test

#define TEST(name)                                           \
  static void name();                                        \
  static const Test::Register register_##name(#name, name);  \
  static void name()

#define CHECK(condition)                             \
  do {                                               \
    if (!(condition)) {                              \
      Test::fail(__FILE__, __LINE__, #condition);    \
    }                                                \
  } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                          \
  do {                                                                   \
    const double a = (actual);                                           \
    const double e = (expected);                                         \
    if (std::abs(a - e) > (tolerance)) {                                 \
      Test::fail(__FILE__, __LINE__,                                     \
                 std::string(#actual) + " = " + std::to_string(a) +      \
                     ", expected " + std::to_string(e));                 \
    }                                                                    \
  } while (false)
