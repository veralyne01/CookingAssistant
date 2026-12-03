#pragma once

#include <cstdlib>

namespace UI {

inline void clear_screen() {
#ifdef _WIN32
  std::system("cls");
#endif
}

}  // namespace UI
