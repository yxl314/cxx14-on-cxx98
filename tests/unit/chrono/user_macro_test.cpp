#define CHRONO_USER_MACRO_VALUE 41
#define CHRONO_USER_MACRO_FUNCTION(x) ((x) + 1)
#define CHRONO_USER_STRINGIZE_RAW(x) #x
#define CHRONO_USER_STRINGIZE(x) CHRONO_USER_STRINGIZE_RAW(x)

namespace
{

const char *const user_value_before =
  CHRONO_USER_STRINGIZE(CHRONO_USER_MACRO_VALUE);
const char *const user_function_before =
  CHRONO_USER_STRINGIZE(CHRONO_USER_MACRO_FUNCTION(41));

}

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

const char *const user_value_after =
  CHRONO_USER_STRINGIZE(CHRONO_USER_MACRO_VALUE);
const char *const user_function_after =
  CHRONO_USER_STRINGIZE(CHRONO_USER_MACRO_FUNCTION(41));

}

TEST(ChronoUserMacros, UserMacrosPreservedAcrossInclude)
{
  EXPECT_STREQ(user_value_before, user_value_after);
  EXPECT_STREQ(user_function_before, user_function_after);

  EXPECT_STRNE("CHRONO_USER_MACRO_VALUE", user_value_after);
  EXPECT_STRNE("CHRONO_USER_MACRO_FUNCTION(41)", user_function_after);

  EXPECT_EQ(41, CHRONO_USER_MACRO_VALUE);
  EXPECT_EQ(42, CHRONO_USER_MACRO_FUNCTION(41));

  const cxx14::chrono::milliseconds duration(1500);
  EXPECT_EQ(cxx14::int64_t(1500), duration.count());
  EXPECT_EQ(cxx14::int64_t(1),
            cxx14::chrono::duration_cast<cxx14::chrono::seconds>(duration)
              .count());
}
