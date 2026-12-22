// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：make_index_sequence / index_sequence 的大 N 可编译性。
//
// 来源：docs/test-contract/utility.md §1 的 B 契约行 #39（BUG-UTILITY-005 回归：
// 旧实现 O(N) 实例化深度，默认 -ftemplate-depth 下大 N 硬错；现惰性区间 O(1)）。
// 只使用公开接口：<cxx14/utility/utility.hpp> + <cxx14/type_traits/type_traits.hpp>。
// N=16384 与 std 同规模；不在测试里调编译器模板深度（跨编译器语义一致）。
// 不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

const cxx14::size_t large_size = 16384u;

} // namespace

// CONTRACT: utility:39
TEST(UtilityIndexSequenceLarge, DefaultDepth16384)
{
  // #39 默认模板深度下 make_index_sequence<16384> 可编译，长度正确。
  typedef cxx14::make_index_sequence<16384>::type large_sequence;
  EXPECT_EQ(large_size, (cxx14::tuple_size<large_sequence>::value));

  // 首元素为 0。
  EXPECT_EQ(0, (cxx14::seq_at<large_sequence, 0>::value));
  // 末元素为 N-1（若惰性区间算术/长度错误，这里会失败或编译失败）。
  EXPECT_EQ(16383, (cxx14::seq_at<large_sequence, 16383>::value));
}

// CONTRACT: utility:39
TEST(UtilityIndexSequenceLarge, WrappedSequence16384)
{
  // #39 index_sequence / integer_sequence 包装大序列时 size 成员正确。
  typedef cxx14::make_index_sequence<16384>::type large_encoding;
  typedef cxx14::index_sequence<large_encoding> large_index_sequence;

  EXPECT_EQ(large_size, large_index_sequence::size);
  EXPECT_TRUE((cxx14::is_same<large_index_sequence::value_type,
                              cxx14::size_t>::value));

  typedef cxx14::integer_sequence< cxx14::size_t, large_encoding>
    large_integer_sequence;
  EXPECT_EQ(large_size, large_integer_sequence::size);

  // 静态成员可 ODR 使用（定义存在）。
  const cxx14::size_t* size_address = &large_integer_sequence::size;
  EXPECT_EQ(large_size, *size_address);
}

// CONTRACT: utility:39
TEST(UtilityIndexSequenceLarge, SeqAtMiddle)
{
  // #39 大序列中间元素由算术 O(1) 得到，值正确。
  typedef cxx14::make_index_sequence<16384>::type large_sequence;

  EXPECT_EQ(8192, (cxx14::seq_at<large_sequence, 8192>::value));
  EXPECT_EQ(16382, (cxx14::seq_at<large_sequence, 16382>::value));

  typedef cxx14::integer_sequence<int,
    cxx14::make_integer_sequence<int, 16384>::type>
    large_int_sequence;
  EXPECT_EQ(large_size, large_int_sequence::size);
  EXPECT_EQ(16383, (cxx14::seq_at<large_int_sequence::__type, 16383>::value));
}
