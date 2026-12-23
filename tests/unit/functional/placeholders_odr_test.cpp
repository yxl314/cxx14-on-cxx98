// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 T0：placeholders::_1.._29 外部链接与跨 TU 地址一致性（契约 #24；
// 标准 [func.bind.place] / GCC 6.4 functional:687-696）。
// 只使用公开头 <cxx14/functional/functional.hpp>；辅助 TU 由 `_test_*.cpp` 自动链接。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <cstddef>

const void* cxx14_placeholders_tu2_address(int index);

namespace
{
const void*
local_address(int index)
{
  switch (index)
  {
    case 1: return &cxx14::placeholders::_1;
    case 2: return &cxx14::placeholders::_2;
    case 3: return &cxx14::placeholders::_3;
    case 4: return &cxx14::placeholders::_4;
    case 5: return &cxx14::placeholders::_5;
    case 6: return &cxx14::placeholders::_6;
    case 7: return &cxx14::placeholders::_7;
    case 8: return &cxx14::placeholders::_8;
    case 9: return &cxx14::placeholders::_9;
    case 10: return &cxx14::placeholders::_10;
    case 11: return &cxx14::placeholders::_11;
    case 12: return &cxx14::placeholders::_12;
    case 13: return &cxx14::placeholders::_13;
    case 14: return &cxx14::placeholders::_14;
    case 15: return &cxx14::placeholders::_15;
    case 16: return &cxx14::placeholders::_16;
    case 17: return &cxx14::placeholders::_17;
    case 18: return &cxx14::placeholders::_18;
    case 19: return &cxx14::placeholders::_19;
    case 20: return &cxx14::placeholders::_20;
    case 21: return &cxx14::placeholders::_21;
    case 22: return &cxx14::placeholders::_22;
    case 23: return &cxx14::placeholders::_23;
    case 24: return &cxx14::placeholders::_24;
    case 25: return &cxx14::placeholders::_25;
    case 26: return &cxx14::placeholders::_26;
    case 27: return &cxx14::placeholders::_27;
    case 28: return &cxx14::placeholders::_28;
    case 29: return &cxx14::placeholders::_29;
    default: return 0;
  }
}
} // namespace

TEST(PlaceholdersOdr, AllTwentyNineAddressesMatchAcrossTus)
{
  for (int i = 1; i <= 29; ++i)
  {
    const void* a = local_address(i);
    const void* b = cxx14_placeholders_tu2_address(i);
    ASSERT_TRUE(a != 0) << "index " << i;
    ASSERT_TRUE(b != 0) << "index " << i;
    EXPECT_EQ(a, b) << "index " << i;
  }
}

TEST(PlaceholdersOdr, PlaceholderTypesStillRecognized)
{
  EXPECT_EQ(1, (cxx14::is_placeholder<cxx14::_Placeholder<1> >::value));
  EXPECT_EQ(29, (cxx14::is_placeholder<cxx14::_Placeholder<29> >::value));
}
