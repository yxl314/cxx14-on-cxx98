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

const cxx14::size_t kSizeAnchor = 64;
const cxx14::ptrdiff_t kDiffAnchor = -12;

const cxx14::max_align_t kAlignEmpty = {};
const cxx14::max_align_t kAlignFull = {1.0L, 2LL, nullptr, nullptr};
const cxx14::max_align_t kAlignCopy = kAlignFull;

const cxx14::size_t count_set_bits(cxx14::size_t value)
{
	cxx14::size_t count = 0;
	while (value != 0)
	{
		count += static_cast<cxx14::size_t>(value & static_cast<cxx14::size_t>(1));
		value >>= 1;
	}
	return count;
}

const cxx14::ptrdiff_t clamp_diff(cxx14::ptrdiff_t value, cxx14::ptrdiff_t low,
                                      cxx14::ptrdiff_t high)
{
	return value < low ? low : (value > high ? high : value);
}

const cxx14::size_t diff_to_size(cxx14::ptrdiff_t value)
{
	return value < 0 ? static_cast<cxx14::size_t>(0)
	                 : static_cast<cxx14::size_t>(value);
}

const cxx14::max_align_t make_align(long double ld, long long ll, void *ptr,
                                        void (*fn)())
{
	cxx14::max_align_t result = {ld, ll, ptr, fn};
	return result;
}

auto size_sum(cxx14::size_t a, cxx14::size_t b)
{
	return a + b;
}

auto size_mul_trailing(cxx14::size_t a, cxx14::size_t b) -> cxx14::size_t
{
	return a * b;
}

auto diff_abs(cxx14::ptrdiff_t value)
{
	return value < 0 ? -value : value;
}

auto diff_to_size_trailing(cxx14::ptrdiff_t value) -> cxx14::size_t
{
	return value < 0 ? static_cast<cxx14::size_t>(0)
	                 : static_cast<cxx14::size_t>(value);
}

constexpr auto anchor_copy()
{
	return kSizeAnchor;
}

auto anchor_cref() -> const cxx14::size_t &
{
	return kSizeAnchor;
}

auto make_align_value()
{
	return cxx14::max_align_t();
}

auto make_align_full() -> cxx14::max_align_t
{
	return cxx14::max_align_t {1.0L, 2LL, nullptr, nullptr};
}

decltype(auto) size_cref(const cxx14::size_t &value)
{
	return (value);
}

decltype(auto) size_lref(cxx14::size_t &value)
{
	return (value);
}

decltype(auto) size_value(cxx14::size_t value)
{
	return value;
}

decltype(auto) diff_value(cxx14::ptrdiff_t value)
{
	return value;
}

decltype(auto) align_cref(const cxx14::max_align_t &value)
{
	return (value);
}

decltype(auto) align_lref(cxx14::max_align_t &value)
{
	return (value);
}

decltype(auto) align_value(cxx14::max_align_t value)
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

}

TEST(CstddefConstexprAuto, AliasesAreHostTypesAndConstexprUsable)
{
const cxx14::size_t zero = static_cast<cxx14::size_t>(0);
  const cxx14::size_t anchor = kSizeAnchor;
  const cxx14::size_t from_sizeof = sizeof(cxx14::max_align_t);
  const cxx14::size_t size_max = static_cast<cxx14::size_t>(-1);
  const cxx14::ptrdiff_t negative = kDiffAnchor;

  EXPECT_EQ(zero, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(anchor, static_cast<cxx14::size_t>(64));
EXPECT_EQ(negative, static_cast<cxx14::ptrdiff_t>(-12));
  EXPECT_EQ(size_max, std::numeric_limits<cxx14::size_t>::max());
  EXPECT_GT(size_max, static_cast<cxx14::size_t>(1));
const cxx14::size_t summed = size_sum(anchor, static_cast<cxx14::size_t>(8));
  const cxx14::ptrdiff_t clamped = clamp_diff(negative,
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

TEST(CstddefConstexprAuto, MaxAlignAlignmentAndOffsetofForwarding)
{
const cxx14::size_t lead_off = offsetof(offset_probe, lead);
  const cxx14::size_t aligned_off = offsetof(offset_probe, aligned);
  const cxx14::size_t tail_off = offsetof(offset_probe, tail);

  EXPECT_EQ(lead_off, static_cast<cxx14::size_t>(0));
EXPECT_LT(aligned_off, tail_off);

  const offset_probe probe = {0, cxx14::max_align_t(), 0};
  const char *base = reinterpret_cast<const char *>(&probe);
  const char *aligned_addr = reinterpret_cast<const char *>(&probe.aligned);
  const char *tail_addr = reinterpret_cast<const char *>(&probe.tail);
  EXPECT_EQ(aligned_off, static_cast<cxx14::size_t>(aligned_addr - base));
  EXPECT_EQ(tail_off, static_cast<cxx14::size_t>(tail_addr - base));
auto deduced_offset = offsetof(offset_probe, aligned);
EXPECT_EQ(deduced_offset, aligned_off);
}

TEST(CstddefConstexprAuto, ConstexprFunctionsWithLoopsAndBranches)
{
  const cxx14::size_t bits_zero =
      count_set_bits(static_cast<cxx14::size_t>(0));
  const cxx14::size_t bits_alt =
      count_set_bits(static_cast<cxx14::size_t>(0xAAu));
  const cxx14::size_t bits_all =
      count_set_bits(static_cast<cxx14::size_t>(-1));
  const cxx14::ptrdiff_t clamped_low =
      clamp_diff(static_cast<cxx14::ptrdiff_t>(-1000),
                 static_cast<cxx14::ptrdiff_t>(-50),
                 static_cast<cxx14::ptrdiff_t>(50));
  const cxx14::ptrdiff_t clamped_high =
      clamp_diff(static_cast<cxx14::ptrdiff_t>(1000),
                 static_cast<cxx14::ptrdiff_t>(-50),
                 static_cast<cxx14::ptrdiff_t>(50));
  const cxx14::ptrdiff_t clamped_in =
      clamp_diff(kDiffAnchor, static_cast<cxx14::ptrdiff_t>(-50),
                 static_cast<cxx14::ptrdiff_t>(50));
  const cxx14::size_t normalized_neg =
      diff_to_size(static_cast<cxx14::ptrdiff_t>(-1));
  const cxx14::size_t normalized_pos =
      diff_to_size(static_cast<cxx14::ptrdiff_t>(9));
  const cxx14::size_t absolute =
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

  const cxx14::max_align_t made = make_align(1.5L, 3LL, nullptr, nullptr);
cxx14::max_align_t runtime_made = make_align(1.5L, 3LL, nullptr, nullptr);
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

EXPECT_EQ(deduced_sum, static_cast<cxx14::size_t>(72));
  EXPECT_EQ(deduced_mul, static_cast<cxx14::size_t>(128));
  EXPECT_EQ(deduced_abs, static_cast<cxx14::ptrdiff_t>(12));
  EXPECT_EQ(deduced_normalized, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(deduced_copy, static_cast<cxx14::size_t>(64));
auto &sum_ref = deduced_sum;
const auto &sum_cref = deduced_sum;
auto copied_from_cref = anchor_cref();
const auto &cref_from_cref = anchor_cref();
EXPECT_EQ(&cref_from_cref, &kSizeAnchor);

  sum_ref = static_cast<cxx14::size_t>(1);
  EXPECT_EQ(deduced_sum, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(sum_cref, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(copied_from_cref, static_cast<cxx14::size_t>(64));
}

TEST(CstddefConstexprAuto, DecltypeAutoDeductionOnSizeAndAlignTypes)
{
  const cxx14::size_t size_anchor = kSizeAnchor;
  const cxx14::ptrdiff_t diff_anchor = kDiffAnchor;
  cxx14::size_t mutable_size = size_anchor;
  cxx14::max_align_t mutable_align = cxx14::max_align_t();

  auto size_copy = size_anchor;
  const auto size_const_copy = size_anchor;
  auto &size_ref = mutable_size;
size_copy += 1;
  EXPECT_EQ(size_copy, static_cast<cxx14::size_t>(65));
  EXPECT_EQ(size_const_copy, static_cast<cxx14::size_t>(64));
  size_ref += 2;
  EXPECT_EQ(mutable_size, static_cast<cxx14::size_t>(66));

  decltype(auto) size_cref_result = size_cref(size_anchor);
EXPECT_EQ(&size_cref_result, &size_anchor);
  EXPECT_EQ(size_cref_result, static_cast<cxx14::size_t>(64));

  decltype(auto) size_lref_result = size_lref(mutable_size);
size_lref_result = static_cast<cxx14::size_t>(9);
  EXPECT_EQ(mutable_size, static_cast<cxx14::size_t>(9));

  decltype(auto) size_value_result = size_value(size_anchor);
EXPECT_EQ(size_value_result, static_cast<cxx14::size_t>(64));

  decltype(auto) diff_value_result = diff_value(diff_anchor);
EXPECT_EQ(diff_value_result, static_cast<cxx14::ptrdiff_t>(-12));

  decltype(auto) align_cref_result = align_cref(kAlignFull);
EXPECT_EQ(&align_cref_result, &kAlignFull);
decltype(auto) align_lref_result = align_lref(mutable_align);
align_lref_result = kAlignFull;
decltype(auto) align_value_result = align_value(kAlignFull);
auto helper_copy = decay_copy(size_anchor);
EXPECT_EQ(helper_copy, static_cast<cxx14::size_t>(64));

  auto &helper_ref = as_lvalue(mutable_size);
helper_ref += 1;
  EXPECT_EQ(mutable_size, static_cast<cxx14::size_t>(10));

  const auto &helper_cref = as_cref(mutable_size);
EXPECT_EQ(&helper_cref, &mutable_size);

  decltype(auto) helper_decl = decay_copy(size_anchor);
EXPECT_EQ(helper_decl, size_anchor);

  decltype(auto) helper_decl_cref = as_cref(size_anchor);
EXPECT_EQ(&helper_decl_cref, &size_anchor);

  decltype(auto) offset_decl = (offsetof(offset_probe, aligned));
}
