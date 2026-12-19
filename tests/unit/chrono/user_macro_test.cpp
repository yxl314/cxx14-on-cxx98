// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono 用户宏契约单元测试：docs/test-contract/chrono.md 的 A 行 #41。
//
// 契约 #41：include <cxx14/chrono/chrono.hpp> 前后，用户自定义宏的状态与语义不变
// （公共头临时覆盖关键字形态后恢复，不得无条件 #undef 用户宏）。
//
// 铁面口径：本 TU 只锁普通用户宏快照/语义（宏值、函数式宏展开、字符串化稳定、
// 语义仍可用）。关键字宏重定义（`#define noexcept throw()` 等）依赖标准库头
// 文件的包含顺序，不在测试断言范围（见 docs/验证/1.1.5/chrono.md）。
//
// 本 TU 刻意在 include 聚合头之前定义用户宏（模拟用户 TU），包含后断言快照一致。

// 契约 #41 的可移植用户宏（普通名字；不宏化关键字，不使用任何库约定前缀）。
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

} // namespace

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

const char *const user_value_after =
  CHRONO_USER_STRINGIZE(CHRONO_USER_MACRO_VALUE);
const char *const user_function_after =
  CHRONO_USER_STRINGIZE(CHRONO_USER_MACRO_FUNCTION(41));

} // namespace

// CONTRACT: chrono:41 —— 用户宏在 include 后按用户定义继续生效（可移植子集）
TEST(ChronoUserMacros, UserMacrosPreservedAcrossInclude)
{
  EXPECT_STREQ(user_value_before, user_value_after);
  EXPECT_STREQ(user_function_before, user_function_after);

  // 防真空：快照必须是宏展开结果，而不是宏名拼写本身。
  EXPECT_STRNE("CHRONO_USER_MACRO_VALUE", user_value_after);
  EXPECT_STRNE("CHRONO_USER_MACRO_FUNCTION(41)", user_function_after);

  // 若宏被库头无条件 #undef（或残留成库自己的空宏），下面两行都无法体现用户语义。
  EXPECT_EQ(41, CHRONO_USER_MACRO_VALUE);
  EXPECT_EQ(42, CHRONO_USER_MACRO_FUNCTION(41));

  // 同时验证库类型在用户宏生效的环境下仍正常可用。
  const cxx14::chrono::milliseconds duration(1500);
  EXPECT_EQ(cxx14::int64_t(1500), duration.count());
  EXPECT_EQ(cxx14::int64_t(1),
            cxx14::chrono::duration_cast<cxx14::chrono::seconds>(duration)
              .count());
}
