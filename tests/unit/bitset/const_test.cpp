// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 单元测试：1.1.1 属性轮 —— const / volatile / mutable 矩阵。
//
// 覆盖（docs/验证/1.1.1/bitset.md）：
//   * const bitset 对象全观察者 API（size/count/all/any/none/test/operator[]/
//     to_ulong/to_ullong/to_string 全重载族/流输出/hash/拷贝/位运算）；
//   * const 重载对：operator[] 非 const -> reference 代理，const -> bool；
//   * const reference 代理：读/取反/转 bool/拷贝构造/从 const 代理赋值（值拷贝）；
//   * const 对象的异常形态（test 越界、数值转换溢出、字符串构造）；
//   * N=0 空集的 const 全 API 与 SGI 扩展 _Find_first/_Find_next。
//
// 否定形态（const 对象写、const 代理写、volatile bitset 调用）无法在 gtest 内表达，
// 由桌面 tmp 探针 neg/*.cpp 与 C++14 std 对照锁定（见验证报告 §6）。
//
// 只经公开聚合头；无平台/编译器分支；64 位值一律经 bstest::u64_t 载体（契约 #3/#29）。
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:8
// CONTRACT: bitset:9
// CONTRACT: bitset:10
// CONTRACT: bitset:11
// CONTRACT: bitset:12
TEST(BitsetConst, ConstObjectObservers)
{
  const cxx14::bitset<0> empty;
  EXPECT_EQ(0u, empty.size());
  EXPECT_EQ(0u, empty.count());
  EXPECT_TRUE(empty.all());      // N=0 vacuous true
  EXPECT_FALSE(empty.any());
  EXPECT_TRUE(empty.none());

  const cxx14::bitset<8> byte(bstest::u64_t(0xA5UL));
  EXPECT_EQ(8u, byte.size());
  EXPECT_EQ(4u, byte.count());
  EXPECT_FALSE(byte.all());
  EXPECT_TRUE(byte.any());
  EXPECT_FALSE(byte.none());

  const cxx14::bitset<65> wide;
  EXPECT_EQ(65u, wide.size());
  EXPECT_EQ(0u, wide.count());
  EXPECT_TRUE(wide.none());
  EXPECT_FALSE(wide.any());
  EXPECT_FALSE(wide.all());

  const cxx14::bitset<128> full = ~cxx14::bitset<128>();
  EXPECT_EQ(128u, full.size());
  EXPECT_EQ(128u, full.count());
  EXPECT_TRUE(full.all());
}

// CONTRACT: bitset:14
// CONTRACT: bitset:15
TEST(BitsetConst, ConstSubscriptReturnsBool)
{
  cxx14::bitset<100> bits;
  bits[0] = true;
  bits[31] = true;
  bits[32] = true;
  bits[63] = true;
  bits[64] = true;
  bits[99] = true;

  /* const 对象/const 引用视角：operator[] 返回 bool，与 test() 一致 */
  const cxx14::bitset<100>& view = bits;
  EXPECT_TRUE(view[0]);
  EXPECT_TRUE(view[31]);
  EXPECT_TRUE(view[32]);
  EXPECT_TRUE(view[63]);
  EXPECT_TRUE(view[64]);
  EXPECT_TRUE(view[99]);
  EXPECT_FALSE(view[1]);
  EXPECT_TRUE(bits.test(0) == view[0]);
  EXPECT_TRUE(bits.test(64) == view[64]);
  EXPECT_TRUE(bits.test(99) == view[99]);
}

// CONTRACT: bitset:28
// CONTRACT: bitset:29
// CONTRACT: bitset:30
// CONTRACT: bitset:36
// CONTRACT: bitset:37
TEST(BitsetConst, ConstObjectConversions)
{
  const cxx14::bitset<8> byte(bstest::u64_t(0xA5UL));
  EXPECT_EQ(0xA5UL, byte.to_ulong());
  EXPECT_EQ(bstest::u64_t(0xA5UL), byte.to_ullong());
  EXPECT_EQ(std::string("10100101"), byte.to_string());
  EXPECT_EQ(std::string("10100101"), byte.to_string('0', '1'));
  EXPECT_EQ(std::string("yxyxxyxy"), byte.to_string('x', 'y'));
  EXPECT_EQ(std::wstring(L"10100101"),
            (byte.to_string<wchar_t, std::char_traits<wchar_t> >()));
  EXPECT_EQ(std::wstring(L"10100101"),
            (byte.to_string<wchar_t, std::char_traits<wchar_t>,
                            std::allocator<wchar_t> >()));
  EXPECT_EQ(std::wstring(L"10100101"),
            (byte.to_string<wchar_t, std::char_traits<wchar_t> >('0', '1')));

  const cxx14::bitset<0> empty;
  EXPECT_EQ(0UL, empty.to_ulong());
  EXPECT_EQ(bstest::u64_t(0), empty.to_ullong());
  EXPECT_TRUE(empty.to_string().empty());
}

// CONTRACT: bitset:13
// CONTRACT: bitset:28
// CONTRACT: bitset:29
TEST(BitsetConst, ConstObjectExceptions)
{
  const cxx14::bitset<8> byte(bstest::u64_t(0x5AUL));
  EXPECT_THROW(byte.test(8), std::out_of_range);
  EXPECT_THROW(byte.test(100), std::out_of_range);

  /* const 对象数值转换溢出：N=128 置高位 */
  cxx14::bitset<128> wide;
  wide.set(127);
  const cxx14::bitset<128>& view = wide;
  EXPECT_THROW(view.to_ulong(), std::overflow_error);
  EXPECT_THROW(view.to_ullong(), std::overflow_error);

  /* const 字符串源构造（const 输入）+ const 对象的构造期异常 */
  const std::string text("10101010");
  const cxx14::bitset<8> from_string(text);
  EXPECT_EQ(0xAAUL, from_string.to_ulong());

  const std::string bad_text("10101012");
  EXPECT_THROW(static_cast<void>(cxx14::bitset<8>(bad_text)),
               std::invalid_argument);
  const std::string short_text("101");
  EXPECT_THROW(static_cast<void>(cxx14::bitset<8>(short_text, 4)),
               std::out_of_range);

  const char* literal = "1100";
  const cxx14::bitset<8> from_chars(literal);
  EXPECT_EQ(0x0CUL, from_chars.to_ulong());
}

// CONTRACT: bitset:27
// CONTRACT: bitset:43
// CONTRACT: bitset:44
// CONTRACT: bitset:45
// CONTRACT: bitset:46
// CONTRACT: bitset:47
// CONTRACT: bitset:48
// CONTRACT: bitset:49
TEST(BitsetConst, ConstObjectBitwiseOperators)
{
  const cxx14::bitset<8> a(bstest::u64_t(0x0FUL));
  const cxx14::bitset<8> b(bstest::u64_t(0xF0UL));

  EXPECT_EQ(bstest::u64_t(0xF0UL), (~a).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x1EUL), (a << 1).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x07UL), (a >> 1).to_ullong());
  EXPECT_EQ(bstest::u64_t(0x00UL), (a & b).to_ullong());
  EXPECT_EQ(bstest::u64_t(0xFFUL), (a | b).to_ullong());
  EXPECT_EQ(bstest::u64_t(0xFFUL), (a ^ b).to_ullong());
  const cxx14::bitset<8> same_a(bstest::u64_t(0x0FUL));
  EXPECT_TRUE(a == same_a);            // 相等对象（独立构造，非恒真表达式）
  EXPECT_TRUE(a != b);
  EXPECT_FALSE(a == b);

  /* const 对象上的复合赋值与变异成员不可用由负向探针锁定（不在此表达）。 */
}

// CONTRACT: bitset:52
TEST(BitsetConst, ConstObjectCopyAndHash)
{
  const cxx14::bitset<8> source(bstest::u64_t(0xA5UL));
  cxx14::bitset<8> copied(source);      // 从 const 源拷贝构造
  cxx14::bitset<8> assigned;
  assigned = source;                    // 从 const 源拷贝赋值
  EXPECT_EQ(source, copied);
  EXPECT_EQ(source, assigned);

  cxx14::hash< cxx14::bitset<8> > hasher;
  const cxx14::hash< cxx14::bitset<8> > const_hasher = cxx14::hash< cxx14::bitset<8> >();
  EXPECT_EQ(hasher(source), hasher(copied));
  EXPECT_EQ(const_hasher(source), const_hasher(copied));
  EXPECT_EQ(hasher(source), const_hasher(source));

  const cxx14::bitset<0> empty;
  cxx14::hash< cxx14::bitset<0> > empty_hasher;
  const cxx14::hash< cxx14::bitset<0> > const_empty_hasher = cxx14::hash< cxx14::bitset<0> >();
  EXPECT_EQ(0u, empty_hasher(empty));
  EXPECT_EQ(0u, const_empty_hasher(empty));
}

// CONTRACT: bitset:51
TEST(BitsetConst, ConstObjectStreamOutput)
{
  const cxx14::bitset<8> byte(bstest::u64_t(0xA5UL));
  std::ostringstream out;
  out << byte;
  EXPECT_EQ(byte.to_string(), out.str());

  const cxx14::bitset<0> empty;
  std::ostringstream empty_out;
  empty_out << empty;
  EXPECT_TRUE(empty_out.str().empty());
}

// CONTRACT: bitset:18
// CONTRACT: bitset:19
TEST(BitsetConst, ConstReferenceProxyReads)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  const cxx14::bitset<8>::reference proxy = bits[1];
  const cxx14::bitset<8>::reference copied(proxy);   // 拷贝构造 const 代理
  EXPECT_TRUE(static_cast<bool>(proxy));
  EXPECT_TRUE(static_cast<bool>(copied));
  EXPECT_FALSE(~proxy);
  EXPECT_TRUE(~bits[0]);
  EXPECT_TRUE(!(~proxy));
}

// CONTRACT: bitset:17
TEST(BitsetConst, ConstReferenceAssignCopiesValue)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  const cxx14::bitset<8>::reference source = bits[1];
  cxx14::bitset<8>::reference target5 = bits[5];
  target5 = source;                    // 从 const 代理赋值：拷贝位值
  EXPECT_TRUE(bits.test(5));

  cxx14::bitset<8>::reference target0 = bits[0];
  target0 = source;
  EXPECT_TRUE(bits.test(0));

  /* 代理赋值是位值拷贝，不重绑定、不共享；源位移除后目标保持 */
  bits.reset(1);
  EXPECT_TRUE(bits.test(5));
  EXPECT_TRUE(bits.test(0));
  EXPECT_FALSE(bits.test(1));
}

namespace
{

// const 重载选择探针：reference 代理与 bool 两条路径。
struct reference_selection
{
  static int kind(cxx14::bitset<8>::reference) { return 1; }
  static int kind(bool) { return 2; }
};

} // namespace

// CONTRACT: bitset:14
// CONTRACT: bitset:15
TEST(BitsetConst, ConstOverloadSelection)
{

  cxx14::bitset<8> bits;
  const cxx14::bitset<8>& view = bits;
  EXPECT_EQ(1, reference_selection::kind(bits[0]));   // 非 const：reference 代理
  EXPECT_EQ(2, reference_selection::kind(view[0]));   // const：bool

  /* 写经非 const 代理，const 视角可见；const 视角只读 bool。 */
  bits[3] = true;
  EXPECT_TRUE(view[3]);
  bits[3] = false;
  EXPECT_FALSE(view[3]);

  cxx14::bitset<8>::reference writable = bits[4];
  writable = true;
  EXPECT_TRUE(view[4]);
  writable.flip();
  EXPECT_FALSE(view[4]);
}

// CONTRACT: bitset:1
// CONTRACT: bitset:8
// CONTRACT: bitset:53
// CONTRACT: bitset:54
TEST(BitsetConst, ConstZeroWidthAndFindExtensions)
{
  const cxx14::bitset<0> empty;
  EXPECT_EQ(0u, empty.size());
  EXPECT_EQ(0u, empty.to_ulong());
  EXPECT_EQ(bstest::u64_t(0), empty.to_ullong());
  EXPECT_TRUE(empty.to_string().empty());
  EXPECT_TRUE(empty.all());
  EXPECT_FALSE(empty.any());
  EXPECT_TRUE(empty.none());
  EXPECT_EQ(0u, empty._Find_first());
  EXPECT_EQ(0u, empty._Find_next(0));

  cxx14::bitset<100> bits;
  bits.set(3);
  bits.set(64);
  bits.set(99);
  const cxx14::bitset<100>& view = bits;
  EXPECT_EQ(3u, view._Find_first());
  EXPECT_EQ(64u, view._Find_next(3));
  EXPECT_EQ(99u, view._Find_next(64));
  EXPECT_EQ(100u, view._Find_next(99));
}

// CONTRACT: bitset:4
// CONTRACT: bitset:5
// CONTRACT: bitset:6
// CONTRACT: bitset:7
TEST(BitsetConst, ConstStringConstruction)
{
  const std::string text("10101010");
  const std::string wide_text("11110000");
  const cxx14::bitset<8> a(text);
  const cxx14::bitset<8> b(text, 2);
  const cxx14::bitset<8> c(text, 2, 4);
  const cxx14::bitset<8> d(text, 2, 4, '0', '1');
  EXPECT_EQ(0xAAUL, a.to_ulong());
  EXPECT_EQ(0x2AUL, b.to_ulong());
  EXPECT_EQ(0x0AUL, c.to_ulong());
  EXPECT_EQ(0x0AUL, d.to_ulong());

  const char* literal = "11001100";
  const cxx14::bitset<8> from_chars(literal);
  EXPECT_EQ(0xCCUL, from_chars.to_ulong());
  const cxx14::bitset<8> sliced(wide_text.c_str(), 8);
  EXPECT_EQ(0xF0UL, sliced.to_ulong());
}
