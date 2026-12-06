#ifndef TASKFORGE_TEST_SUPPORT_HPP
#define TASKFORGE_TEST_SUPPORT_HPP

#include <iostream>

namespace testsupport {

inline int& failures() {
  static int value = 0;
  return value;
}

inline int finish(const char* name) {
  if (failures() != 0) {
    std::cerr << name << ": " << failures() << " failure(s)" << std::endl;
    return 1;
  }
  std::cout << name << ": PASS" << std::endl;
  return 0;
}

}  // namespace testsupport

#define TEST_CHECK(expr)                                                     \
  do {                                                                       \
    if (!(expr)) {                                                           \
      std::cerr << "TEST_CHECK failed: " #expr << " at " << __FILE__ << ":"   \
                << __LINE__ << std::endl;                                    \
      ++testsupport::failures();                                             \
    }                                                                        \
  } while (0)

#endif  // TASKFORGE_TEST_SUPPORT_HPP
