// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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
