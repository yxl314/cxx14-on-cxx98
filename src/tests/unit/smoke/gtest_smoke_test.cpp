#include <gtest/gtest.h>

TEST(gtest_smoke, framework_works) {
  EXPECT_EQ(2 + 2, 4);
}

TEST(gtest_smoke, cxx98_language_level) {
#if __cplusplus >= 201103L
  FAIL() << "test TU must stay C++98";
#else
  SUCCEED();
#endif
}
