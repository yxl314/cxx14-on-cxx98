// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <limits>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

constexpr cxx14::size_t kSizeAnchor = 64;
constexpr cxx14::ptrdiff_t kDiffAnchor = -12;

constexpr cxx14::max_align_t kAlignEmpty = {};
constexpr cxx14::max_align_t kAlignFull = {1.0L, 2LL, nullptr, nullptr};
constexpr cxx14::max_align_t kAlignCopy = kAlignFull;

constexpr cxx14::size_t count_set_bits(cxx14::size_t value)
{
	cxx14::size_t count = 0;
	while (value != 0)
	{
		count += static_cast<cxx14::size_t>(value & static_cast<cxx14::size_t>(1));
		value >>= 1;
	}
	return count;
}

constexpr cxx14::ptrdiff_t clamp_diff(cxx14::ptrdiff_t value, cxx14::ptrdiff_t low,
                                      cxx14::ptrdiff_t high)
{
	return value < low ? low : (value > high ? high : value);
}

constexpr cxx14::size_t diff_to_size(cxx14::ptrdiff_t value)
{
	return value < 0 ? static_cast<cxx14::size_t>(0)
	                 : static_cast<cxx14::size_t>(value);
}

constexpr cxx14::max_align_t make_align(long double ld, long long ll, void *ptr,
                                        void (*fn)())
{
	cxx14::max_align_t result = {ld, ll, ptr, fn};
	return result;
}

constexpr auto size_sum(cxx14::size_t a, cxx14::size_t b)
{
	return a + b;
}

constexpr auto size_mul_trailing(cxx14::size_t a, cxx14::size_t b) -> cxx14::size_t
{
	return a * b;
}

constexpr auto diff_abs(cxx14::ptrdiff_t value)
{
	return value < 0 ? -value : value;
}

constexpr auto diff_to_size_trailing(cxx14::ptrdiff_t value) -> cxx14::size_t
{
	return value < 0 ? static_cast<cxx14::size_t>(0)
	                 : static_cast<cxx14::size_t>(value);
}

constexpr auto anchor_copy()
{
	return kSizeAnchor;
}

constexpr auto anchor_cref() -> const cxx14::size_t &
{
	return kSizeAnchor;
}

constexpr auto make_align_value()
{
	return cxx14::max_align_t();
}

constexpr auto make_align_full() -> cxx14::max_align_t
{
	return cxx14::max_align_t {1.0L, 2LL, nullptr, nullptr};
}

constexpr decltype(auto) size_cref(const cxx14::size_t &value)
{
	return (value);
}

constexpr decltype(auto) size_lref(cxx14::size_t &value)
{
	return (value);
}

constexpr decltype(auto) size_value(cxx14::size_t value)
{
	return value;
}

constexpr decltype(auto) diff_value(cxx14::ptrdiff_t value)
{
	return value;
}

constexpr decltype(auto) align_cref(const cxx14::max_align_t &value)
{
	return (value);
}

constexpr decltype(auto) align_lref(cxx14::max_align_t &value)
{
	return (value);
}

constexpr decltype(auto) align_value(cxx14::max_align_t value)
{
	return value;
}

template <class T>
constexpr T decay_copy(T value)
{
	return value;
}

template <class T>
constexpr T &as_lvalue(T &value)
{
	return value;
}

template <class T>
constexpr const T &as_cref(const T &value)
{
	return value;
}

struct offset_probe
{
	char lead;
	cxx14::max_align_t aligned;
	char tail;
};

static_assert(std::is_same<cxx14::size_t, ::std::size_t>::value,
              "size_t 必须与 std::size_t 同型（using 转发）");
static_assert(std::is_same<cxx14::ptrdiff_t, ::std::ptrdiff_t>::value,
              "ptrdiff_t 必须与 std::ptrdiff_t 同型（using 转发）");
static_assert(std::is_same<const cxx14::size_t, const ::std::size_t>::value,
              "size_t 的 cv 形态必须与宿主一致");
static_assert(std::is_same<volatile cxx14::ptrdiff_t, volatile ::std::ptrdiff_t>::value,
              "ptrdiff_t 的 cv 形态必须与宿主一致");
static_assert(std::is_same<cxx14::size_t, decltype(sizeof(int))>::value,
              "size_t 必须是 sizeof 的结果类型");
static_assert(std::is_same<cxx14::ptrdiff_t, decltype(static_cast<int *>(nullptr) - static_cast<int *>(nullptr))>::value,
              "ptrdiff_t 必须是同型指针相减的结果类型");

static_assert(std::is_literal_type<cxx14::size_t>::value,
              "size_t 必须是字面类型");
static_assert(std::is_literal_type<cxx14::ptrdiff_t>::value,
              "ptrdiff_t 必须是字面类型");
static_assert(std::is_integral<cxx14::size_t>::value,
              "size_t 必须是整型");
static_assert(std::is_integral<cxx14::ptrdiff_t>::value,
              "ptrdiff_t 必须是整型");
static_assert(std::is_unsigned<cxx14::size_t>::value,
              "size_t 必须是无符号整型");
static_assert(std::is_signed<cxx14::ptrdiff_t>::value,
              "ptrdiff_t 必须是有符号整型");

static_assert(std::is_literal_type<cxx14::max_align_t>::value,
              "max_align_t 必须是字面类型（C++14 聚合）");
static_assert(std::is_pod<cxx14::max_align_t>::value,
              "max_align_t 必须是 POD（C++14 [cstddef.syn]）");
static_assert(std::is_standard_layout<cxx14::max_align_t>::value,
              "max_align_t 必须是标准布局（offsetof 定义良好）");
static_assert(std::is_trivially_copyable<cxx14::max_align_t>::value,
              "max_align_t 必须平凡可拷贝");
static_assert(std::is_trivially_default_constructible<cxx14::max_align_t>::value,
              "max_align_t 默认构造必须平凡（字面类型隐含）");
static_assert(std::is_trivially_destructible<cxx14::max_align_t>::value,
              "max_align_t 析构必须平凡（字面类型隐含）");
static_assert(!std::is_empty<cxx14::max_align_t>::value,
              "max_align_t 不得是空类型（必须携带标量成员）");

static_assert(alignof(cxx14::max_align_t) >= alignof(long double),
              "max_align_t 对齐必须覆盖 long double");
static_assert(alignof(cxx14::max_align_t) >= alignof(long long),
              "max_align_t 对齐必须覆盖 long long");
static_assert(alignof(cxx14::max_align_t) >= alignof(void *),
              "max_align_t 对齐必须覆盖数据指针");
static_assert(alignof(cxx14::max_align_t) >= alignof(void (*)()),
              "max_align_t 对齐必须覆盖函数指针");
static_assert(alignof(cxx14::max_align_t) >= alignof(std::max_align_t),
              "max_align_t 对齐不得小于宿主 std::max_align_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(cxx14::size_t),
              "max_align_t 对齐必须覆盖 size_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(cxx14::ptrdiff_t),
              "max_align_t 对齐必须覆盖 ptrdiff_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(std::size_t),
              "max_align_t 对齐必须覆盖宿主 std::size_t");
static_assert(sizeof(cxx14::max_align_t) % alignof(cxx14::max_align_t) == 0,
              "max_align_t 的 sizeof 必须是对齐的整数倍");
static_assert(sizeof(cxx14::max_align_t) >= sizeof(long double),
              "max_align_t 必须足以承载最宽标量成员");

static_assert(sizeof(kAlignEmpty) == sizeof(cxx14::max_align_t),
              "空聚合 constexpr 对象尺寸必须一致");
static_assert(sizeof(kAlignFull) == sizeof(cxx14::max_align_t),
              "满参聚合 constexpr 对象尺寸必须一致");
static_assert(sizeof(kAlignCopy) == sizeof(cxx14::max_align_t),
              "拷贝 constexpr 聚合对象尺寸必须一致");
static_assert(sizeof(make_align(1.0L, 2LL, nullptr, nullptr)) == sizeof(cxx14::max_align_t),
              "常量函数返回的聚合尺寸必须一致");

static_assert(count_set_bits(static_cast<cxx14::size_t>(0)) == static_cast<cxx14::size_t>(0),
              "空位集必须计 0");
static_assert(count_set_bits(static_cast<cxx14::size_t>(0xF0u)) == static_cast<cxx14::size_t>(4),
              "0xF0 必须计 4 位");
static_assert(count_set_bits(static_cast<cxx14::size_t>(-1)) ==
                  static_cast<cxx14::size_t>(std::numeric_limits<cxx14::size_t>::digits),
              "全 1 位模式必须计到 size_t 的位数");
static_assert(clamp_diff(static_cast<cxx14::ptrdiff_t>(-100),
                         static_cast<cxx14::ptrdiff_t>(-50),
                         static_cast<cxx14::ptrdiff_t>(50)) == static_cast<cxx14::ptrdiff_t>(-50),
              "clamp 必须夹到下限");
static_assert(clamp_diff(static_cast<cxx14::ptrdiff_t>(100),
                         static_cast<cxx14::ptrdiff_t>(-50),
                         static_cast<cxx14::ptrdiff_t>(50)) == static_cast<cxx14::ptrdiff_t>(50),
              "clamp 必须夹到上限");
static_assert(clamp_diff(static_cast<cxx14::ptrdiff_t>(7),
                         static_cast<cxx14::ptrdiff_t>(-50),
                         static_cast<cxx14::ptrdiff_t>(50)) == static_cast<cxx14::ptrdiff_t>(7),
              "clamp 区间内必须原样返回");
static_assert(diff_to_size(static_cast<cxx14::ptrdiff_t>(-1)) == static_cast<cxx14::size_t>(0),
              "负差必须归一为 0");
static_assert(diff_to_size(static_cast<cxx14::ptrdiff_t>(9)) == static_cast<cxx14::size_t>(9),
              "正差必须原样转为 size_t");

static_assert(std::is_same<decltype(size_sum(1, 2)), cxx14::size_t>::value,
              "auto 返回 size_t 域表达式必须推导为 size_t");
static_assert(std::is_same<decltype(size_mul_trailing(1, 2)), cxx14::size_t>::value,
              "尾置返回类型必须为 size_t");
static_assert(std::is_same<decltype(diff_abs(static_cast<cxx14::ptrdiff_t>(-3))), cxx14::ptrdiff_t>::value,
              "auto 返回 ptrdiff_t 域表达式必须推导为 ptrdiff_t");
static_assert(std::is_same<decltype(diff_to_size_trailing(static_cast<cxx14::ptrdiff_t>(-3))), cxx14::size_t>::value,
              "负差归一化的尾置返回类型必须为 size_t");
static_assert(std::is_same<decltype(anchor_copy()), cxx14::size_t>::value,
              "auto 从 constexpr 常量返回值必须去顶层 const");
static_assert(std::is_same<decltype(anchor_cref()), const cxx14::size_t &>::value,
              "尾置返回引用必须保留 const 引用形态");
static_assert(std::is_same<decltype(make_align_value()), cxx14::max_align_t>::value,
              "auto 返回 max_align_t 值必须推导为 max_align_t");
static_assert(std::is_same<decltype(make_align_full()), cxx14::max_align_t>::value,
              "尾置返回值返回必须为 max_align_t");

static_assert(std::is_same<decltype(size_cref(kSizeAnchor)), const cxx14::size_t &>::value,
              "decltype(auto) 括号常量左值必须推导为 const 引用");
static_assert(std::is_same<decltype(size_value(kSizeAnchor)), cxx14::size_t>::value,
              "decltype(auto) 按值形参非括号 id 必须推导为值类型");
static_assert(std::is_same<decltype(diff_value(kDiffAnchor)), cxx14::ptrdiff_t>::value,
              "decltype(auto) 从 ptrdiff_t 形参必须推导为 ptrdiff_t");
static_assert(std::is_same<decltype(align_cref(kAlignFull)), const cxx14::max_align_t &>::value,
              "decltype(auto) 括号 max_align_t 常量左值必须推导为 const 引用");
static_assert(std::is_same<decltype(align_value(kAlignFull)), cxx14::max_align_t>::value,
              "decltype(auto) 按值 max_align_t 形参必须推导为值类型");

static_assert(std::is_same<decltype(as_lvalue(kSizeAnchor)), const cxx14::size_t &>::value,
              "as_lvalue 常量实参必须保留 const 引用");
static_assert(std::is_same<decltype(as_cref(kSizeAnchor)), const cxx14::size_t &>::value,
              "as_cref 必须返回 const 引用");
static_assert(std::is_same<decltype(decay_copy(kSizeAnchor)), cxx14::size_t>::value,
              "decay_copy 必须按值去引用");
static_assert(std::is_same<decltype(as_lvalue(kAlignFull)), const cxx14::max_align_t &>::value,
              "as_lvalue 对 max_align_t 常量必须保留 const 引用");
static_assert(std::is_same<decltype(decay_copy(kAlignFull)), cxx14::max_align_t>::value,
              "decay_copy 对 max_align_t 必须按值返回");

static_assert(std::is_standard_layout<offset_probe>::value,
              "offset_probe 必须是标准布局（offsetof 前提）");
static_assert(alignof(offset_probe) >= alignof(cxx14::max_align_t),
              "offset_probe 的对齐必须覆盖 max_align_t 成员");
static_assert(sizeof(offset_probe) >=
                  sizeof(char) + sizeof(cxx14::max_align_t) + sizeof(char),
              "offset_probe 必须容纳首尾 char 与 max_align_t 成员");
static_assert(std::is_same<decltype(offsetof(offset_probe, aligned)), cxx14::size_t>::value,
              "offsetof 表达式类型必须是 size_t（C 标准转导）");
static_assert(std::is_same<decltype(offsetof(offset_probe, tail)), cxx14::size_t>::value,
              "offsetof 尾成员表达式类型必须是 size_t");

}

TEST(CstddefConstexprAuto, AliasesAreHostTypesAndConstexprUsable)
{
  static_assert(std::is_same<cxx14::size_t, ::std::size_t>::value,
                "size_t 必须与宿主同型");
  static_assert(std::is_same<cxx14::ptrdiff_t, ::std::ptrdiff_t>::value,
                "ptrdiff_t 必须与宿主同型");

  constexpr cxx14::size_t zero = static_cast<cxx14::size_t>(0);
  constexpr cxx14::size_t anchor = kSizeAnchor;
  constexpr cxx14::size_t from_sizeof = sizeof(cxx14::max_align_t);
  constexpr cxx14::size_t size_max = static_cast<cxx14::size_t>(-1);
  constexpr cxx14::ptrdiff_t negative = kDiffAnchor;

  EXPECT_EQ(zero, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(anchor, static_cast<cxx14::size_t>(64));
  EXPECT_EQ(from_sizeof, sizeof(cxx14::max_align_t));
  EXPECT_EQ(negative, static_cast<cxx14::ptrdiff_t>(-12));
  EXPECT_EQ(size_max, std::numeric_limits<cxx14::size_t>::max());
  EXPECT_GT(size_max, static_cast<cxx14::size_t>(1));
  EXPECT_TRUE((std::is_unsigned<cxx14::size_t>::value));
  EXPECT_TRUE((std::is_signed<cxx14::ptrdiff_t>::value));

  constexpr cxx14::size_t summed = size_sum(anchor, static_cast<cxx14::size_t>(8));
  constexpr cxx14::ptrdiff_t clamped = clamp_diff(negative,
                                                  static_cast<cxx14::ptrdiff_t>(-20),
                                                  static_cast<cxx14::ptrdiff_t>(20));
  EXPECT_EQ(summed, static_cast<cxx14::size_t>(72));
  EXPECT_EQ(clamped, static_cast<cxx14::ptrdiff_t>(-12));
  EXPECT_EQ(size_sum(anchor, static_cast<cxx14::size_t>(0)), anchor);

  ::std::size_t host_size = anchor;
  cxx14::size_t lib_size = host_size;
  ::std::ptrdiff_t host_diff = negative;
  cxx14::ptrdiff_t lib_diff = host_diff;
  EXPECT_EQ(lib_size, static_cast<cxx14::size_t>(64));
  EXPECT_EQ(lib_diff, static_cast<cxx14::ptrdiff_t>(-12));
}

TEST(CstddefConstexprAuto, MaxAlignTypeIsLiteralAndConstexprConstructible)
{
  static_assert(std::is_literal_type<cxx14::max_align_t>::value,
                "max_align_t 必须是字面类型");
  static_assert(std::is_pod<cxx14::max_align_t>::value,
                "max_align_t 必须是 POD");

  constexpr cxx14::max_align_t empty = {};
  constexpr cxx14::max_align_t full = {1.0L, 2LL, nullptr, nullptr};
  constexpr cxx14::max_align_t copy = full;
  constexpr cxx14::max_align_t made = make_align(3.5L, 7LL, nullptr, nullptr);

  EXPECT_EQ(sizeof(empty), sizeof(cxx14::max_align_t));
  EXPECT_EQ(sizeof(full), sizeof(cxx14::max_align_t));
  EXPECT_EQ(sizeof(copy), sizeof(cxx14::max_align_t));
  EXPECT_EQ(sizeof(made), sizeof(cxx14::max_align_t));

  const cxx14::max_align_t runtime_full = {1.0L, 2LL, nullptr, nullptr};
  const cxx14::max_align_t runtime_value = cxx14::max_align_t();
  EXPECT_EQ(sizeof(runtime_full), sizeof(full));
  EXPECT_EQ(sizeof(runtime_value), sizeof(empty));
  EXPECT_EQ(alignof(cxx14::max_align_t), alignof(decltype(runtime_full)));

  EXPECT_GE(alignof(cxx14::max_align_t), alignof(long double));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(long long));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(void *));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(void (*)()));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(std::max_align_t));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(cxx14::size_t));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(cxx14::ptrdiff_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(0),
            sizeof(cxx14::max_align_t) % alignof(cxx14::max_align_t));

  cxx14::max_align_t mutable_obj = full;
  const cxx14::max_align_t const_obj = mutable_obj;
  mutable_obj = const_obj;
  EXPECT_EQ(sizeof(mutable_obj), sizeof(cxx14::max_align_t));
  EXPECT_EQ(sizeof(const_obj), sizeof(cxx14::max_align_t));
}

TEST(CstddefConstexprAuto, MaxAlignAlignmentAndOffsetofForwarding)
{
  static_assert(std::is_standard_layout<offset_probe>::value,
                "offset_probe 必须为标准布局");

  const cxx14::size_t lead_off = offsetof(offset_probe, lead);
  const cxx14::size_t aligned_off = offsetof(offset_probe, aligned);
  const cxx14::size_t tail_off = offsetof(offset_probe, tail);

  EXPECT_EQ(lead_off, static_cast<cxx14::size_t>(0));
  EXPECT_GE(aligned_off, alignof(cxx14::max_align_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(0),
            static_cast<cxx14::size_t>(aligned_off % alignof(cxx14::max_align_t)));
  EXPECT_GE(tail_off, aligned_off + sizeof(cxx14::max_align_t));
  EXPECT_GE(sizeof(offset_probe), tail_off + sizeof(char));
  EXPECT_LT(aligned_off, tail_off);

  const offset_probe probe = {0, cxx14::max_align_t(), 0};
  const char *base = reinterpret_cast<const char *>(&probe);
  const char *aligned_addr = reinterpret_cast<const char *>(&probe.aligned);
  const char *tail_addr = reinterpret_cast<const char *>(&probe.tail);
  EXPECT_EQ(aligned_off, static_cast<cxx14::size_t>(aligned_addr - base));
  EXPECT_EQ(tail_off, static_cast<cxx14::size_t>(tail_addr - base));
  EXPECT_EQ(static_cast<cxx14::size_t>(0),
            static_cast<cxx14::size_t>(aligned_addr - base) %
                alignof(cxx14::max_align_t));

  auto deduced_offset = offsetof(offset_probe, aligned);
  static_assert(std::is_same<decltype(deduced_offset), cxx14::size_t>::value,
                "auto 从 offsetof 表达式必须推导为 size_t");
  EXPECT_EQ(deduced_offset, aligned_off);
  EXPECT_EQ(offsetof(offset_probe, tail), tail_off);
}

TEST(CstddefConstexprAuto, ConstexprFunctionsWithLoopsAndBranches)
{
  constexpr cxx14::size_t bits_zero =
      count_set_bits(static_cast<cxx14::size_t>(0));
  constexpr cxx14::size_t bits_alt =
      count_set_bits(static_cast<cxx14::size_t>(0xAAu));
  constexpr cxx14::size_t bits_all =
      count_set_bits(static_cast<cxx14::size_t>(-1));
  constexpr cxx14::ptrdiff_t clamped_low =
      clamp_diff(static_cast<cxx14::ptrdiff_t>(-1000),
                 static_cast<cxx14::ptrdiff_t>(-50),
                 static_cast<cxx14::ptrdiff_t>(50));
  constexpr cxx14::ptrdiff_t clamped_high =
      clamp_diff(static_cast<cxx14::ptrdiff_t>(1000),
                 static_cast<cxx14::ptrdiff_t>(-50),
                 static_cast<cxx14::ptrdiff_t>(50));
  constexpr cxx14::ptrdiff_t clamped_in =
      clamp_diff(kDiffAnchor, static_cast<cxx14::ptrdiff_t>(-50),
                 static_cast<cxx14::ptrdiff_t>(50));
  constexpr cxx14::size_t normalized_neg =
      diff_to_size(static_cast<cxx14::ptrdiff_t>(-1));
  constexpr cxx14::size_t normalized_pos =
      diff_to_size(static_cast<cxx14::ptrdiff_t>(9));
  constexpr cxx14::size_t absolute =
      diff_abs(kDiffAnchor);

  EXPECT_EQ(bits_zero, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(bits_alt, static_cast<cxx14::size_t>(4));
  EXPECT_EQ(bits_all, static_cast<cxx14::size_t>(
                          std::numeric_limits<cxx14::size_t>::digits));
  EXPECT_EQ(clamped_low, static_cast<cxx14::ptrdiff_t>(-50));
  EXPECT_EQ(clamped_high, static_cast<cxx14::ptrdiff_t>(50));
  EXPECT_EQ(clamped_in, static_cast<cxx14::ptrdiff_t>(-12));
  EXPECT_EQ(normalized_neg, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(normalized_pos, static_cast<cxx14::size_t>(9));
  EXPECT_EQ(absolute, static_cast<cxx14::size_t>(12));

  cxx14::size_t runtime_bits = count_set_bits(kSizeAnchor);
  EXPECT_EQ(runtime_bits, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(count_set_bits(static_cast<cxx14::size_t>(0xFFu)),
            static_cast<cxx14::size_t>(8));
  EXPECT_EQ(clamp_diff(static_cast<cxx14::ptrdiff_t>(-50),
                       static_cast<cxx14::ptrdiff_t>(-50),
                       static_cast<cxx14::ptrdiff_t>(50)),
            static_cast<cxx14::ptrdiff_t>(-50));

  constexpr cxx14::max_align_t made = make_align(1.5L, 3LL, nullptr, nullptr);
  EXPECT_EQ(sizeof(made), sizeof(cxx14::max_align_t));
  cxx14::max_align_t runtime_made = make_align(1.5L, 3LL, nullptr, nullptr);
  EXPECT_EQ(sizeof(runtime_made), sizeof(made));
}

TEST(CstddefConstexprAuto, AutoAndTrailingReturnDeductionOnSizeTypes)
{
  auto deduced_sum = size_sum(kSizeAnchor, static_cast<cxx14::size_t>(8));
  auto deduced_mul = size_mul_trailing(kSizeAnchor, static_cast<cxx14::size_t>(2));
  auto deduced_abs = diff_abs(kDiffAnchor);
  auto deduced_normalized = diff_to_size_trailing(kDiffAnchor);
  auto deduced_copy = anchor_copy();
  auto deduced_align = make_align_value();
  auto deduced_full = make_align_full();

  static_assert(std::is_same<decltype(deduced_sum), cxx14::size_t>::value,
                "auto 变量从 auto 返回函数必须推导为 size_t");
  static_assert(std::is_same<decltype(deduced_mul), cxx14::size_t>::value,
                "auto 变量从尾置返回函数必须推导为 size_t");
  static_assert(std::is_same<decltype(deduced_abs), cxx14::ptrdiff_t>::value,
                "auto 变量从 ptrdiff_t 域 auto 返回函数必须推导为 ptrdiff_t");
  static_assert(std::is_same<decltype(deduced_normalized), cxx14::size_t>::value,
                "auto 变量从负值归一化尾置返回函数必须推导为 size_t");
  static_assert(std::is_same<decltype(deduced_copy), cxx14::size_t>::value,
                "auto 变量从常量返回函数必须去顶层 const");
  static_assert(std::is_same<decltype(deduced_align), cxx14::max_align_t>::value,
                "auto 变量从 auto 返回 max_align_t 必须推导为 max_align_t");
  static_assert(std::is_same<decltype(deduced_full), cxx14::max_align_t>::value,
                "auto 变量从尾置返回值返回必须推导为 max_align_t");

  EXPECT_EQ(deduced_sum, static_cast<cxx14::size_t>(72));
  EXPECT_EQ(deduced_mul, static_cast<cxx14::size_t>(128));
  EXPECT_EQ(deduced_abs, static_cast<cxx14::ptrdiff_t>(12));
  EXPECT_EQ(deduced_normalized, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(deduced_copy, static_cast<cxx14::size_t>(64));
  EXPECT_EQ(sizeof(deduced_align), sizeof(cxx14::max_align_t));
  EXPECT_EQ(sizeof(deduced_full), sizeof(cxx14::max_align_t));

  auto &sum_ref = deduced_sum;
  static_assert(std::is_same<decltype(sum_ref), cxx14::size_t &>::value,
                "auto& 从局部 size_t 左值必须推导为非 const 引用");
  const auto &sum_cref = deduced_sum;
  static_assert(std::is_same<decltype(sum_cref), const cxx14::size_t &>::value,
                "const auto& 必须推导为 const 引用");
  auto copied_from_cref = anchor_cref();
  static_assert(std::is_same<decltype(copied_from_cref), cxx14::size_t>::value,
                "auto 从引用返回函数必须按值去引用");
  const auto &cref_from_cref = anchor_cref();
  static_assert(std::is_same<decltype(cref_from_cref), const cxx14::size_t &>::value,
                "const auto& 从引用返回函数必须绑定到常量引用");
  EXPECT_EQ(&cref_from_cref, &kSizeAnchor);

  sum_ref = static_cast<cxx14::size_t>(1);
  EXPECT_EQ(deduced_sum, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(sum_cref, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(copied_from_cref, static_cast<cxx14::size_t>(64));
}

TEST(CstddefConstexprAuto, DecltypeAutoDeductionOnSizeAndAlignTypes)
{
  constexpr cxx14::size_t size_anchor = kSizeAnchor;
  constexpr cxx14::ptrdiff_t diff_anchor = kDiffAnchor;
  cxx14::size_t mutable_size = size_anchor;
  cxx14::max_align_t mutable_align = cxx14::max_align_t();

  auto size_copy = size_anchor;
  const auto size_const_copy = size_anchor;
  auto &size_ref = mutable_size;
  static_assert(std::is_same<decltype(size_copy), cxx14::size_t>::value,
                "auto 必须去掉 constexpr 常量的顶层 const");
  static_assert(std::is_same<decltype(size_const_copy), const cxx14::size_t>::value,
                "const auto 必须保留 const");
  static_assert(std::is_same<decltype(size_ref), cxx14::size_t &>::value,
                "auto& 从非常量左值必须推导为非 const 引用");
  size_copy += 1;
  EXPECT_EQ(size_copy, static_cast<cxx14::size_t>(65));
  EXPECT_EQ(size_const_copy, static_cast<cxx14::size_t>(64));
  size_ref += 2;
  EXPECT_EQ(mutable_size, static_cast<cxx14::size_t>(66));

  decltype(auto) size_cref_result = size_cref(size_anchor);
  static_assert(std::is_same<decltype(size_cref_result), const cxx14::size_t &>::value,
                "decltype(auto) 必须保留 const size_t 引用");
  EXPECT_EQ(&size_cref_result, &size_anchor);
  EXPECT_EQ(size_cref_result, static_cast<cxx14::size_t>(64));

  decltype(auto) size_lref_result = size_lref(mutable_size);
  static_assert(std::is_same<decltype(size_lref_result), cxx14::size_t &>::value,
                "decltype(auto) 必须保留非 const size_t 引用");
  size_lref_result = static_cast<cxx14::size_t>(9);
  EXPECT_EQ(mutable_size, static_cast<cxx14::size_t>(9));

  decltype(auto) size_value_result = size_value(size_anchor);
  static_assert(std::is_same<decltype(size_value_result), cxx14::size_t>::value,
                "decltype(auto) 非括号 id 必须推导为 size_t 值");
  EXPECT_EQ(size_value_result, static_cast<cxx14::size_t>(64));

  decltype(auto) diff_value_result = diff_value(diff_anchor);
  static_assert(std::is_same<decltype(diff_value_result), cxx14::ptrdiff_t>::value,
                "decltype(auto) 从 ptrdiff_t 形参必须推导为 ptrdiff_t 值");
  EXPECT_EQ(diff_value_result, static_cast<cxx14::ptrdiff_t>(-12));

  decltype(auto) align_cref_result = align_cref(kAlignFull);
  static_assert(std::is_same<decltype(align_cref_result), const cxx14::max_align_t &>::value,
                "decltype(auto) 必须保留 const max_align_t 引用");
  EXPECT_EQ(&align_cref_result, &kAlignFull);
  EXPECT_EQ(sizeof(align_cref_result), sizeof(cxx14::max_align_t));

  decltype(auto) align_lref_result = align_lref(mutable_align);
  static_assert(std::is_same<decltype(align_lref_result), cxx14::max_align_t &>::value,
                "decltype(auto) 必须保留非 const max_align_t 引用");
  align_lref_result = kAlignFull;
  EXPECT_EQ(sizeof(align_lref_result), sizeof(cxx14::max_align_t));
  EXPECT_EQ(sizeof(mutable_align), sizeof(kAlignFull));

  decltype(auto) align_value_result = align_value(kAlignFull);
  static_assert(std::is_same<decltype(align_value_result), cxx14::max_align_t>::value,
                "decltype(auto) 从按值 max_align_t 形参必须推导为值");
  EXPECT_EQ(sizeof(align_value_result), sizeof(cxx14::max_align_t));

  auto helper_copy = decay_copy(size_anchor);
  static_assert(std::is_same<decltype(helper_copy), cxx14::size_t>::value,
                "decay_copy 结果必须是 size_t 值");
  EXPECT_EQ(helper_copy, static_cast<cxx14::size_t>(64));

  auto &helper_ref = as_lvalue(mutable_size);
  static_assert(std::is_same<decltype(helper_ref), cxx14::size_t &>::value,
                "as_lvalue 必须绑定非 const 引用");
  helper_ref += 1;
  EXPECT_EQ(mutable_size, static_cast<cxx14::size_t>(10));

  const auto &helper_cref = as_cref(mutable_size);
  static_assert(std::is_same<decltype(helper_cref), const cxx14::size_t &>::value,
                "as_cref 必须绑定 const 引用");
  EXPECT_EQ(&helper_cref, &mutable_size);

  decltype(auto) helper_decl = decay_copy(size_anchor);
  static_assert(std::is_same<decltype(helper_decl), cxx14::size_t>::value,
                "decltype(auto) 从按值返回 helper 必须推导为 size_t 值");
  EXPECT_EQ(helper_decl, size_anchor);

  decltype(auto) helper_decl_cref = as_cref(size_anchor);
  static_assert(std::is_same<decltype(helper_decl_cref), const cxx14::size_t &>::value,
                "decltype(auto) 从返回 const 引用的 helper 必须保留 const 引用");
  EXPECT_EQ(&helper_decl_cref, &size_anchor);

  decltype(auto) offset_decl = (offsetof(offset_probe, aligned));
  static_assert(std::is_same<decltype(offset_decl), cxx14::size_t>::value,
                "decltype(auto) 从 offsetof 纯右值必须推导为 size_t 值");
  EXPECT_EQ(offset_decl, offsetof(offset_probe, aligned));
  EXPECT_GE(offset_decl, alignof(cxx14::max_align_t));
}
