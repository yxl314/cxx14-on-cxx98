// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstddef 单元测试 · 类型属性 / const 限定 / max_align_t（1.1.1 属性轮）
//
// 契约行：cxx14:19（size_t / ptrdiff_t / max_align_t / offsetof 公开面）。
//
// 覆盖维度（接口属性审查范围 §2.1 / §2.11）：
//   1. size_t / ptrdiff_t 与宿主类型同一（含 const/volatile 限定形态）；
//   2. const 对象可用性：const size_t/ptrdiff_t/max_align_t 可定义、可拷贝、
//      可传参、可参与比较，cv 变换不改变底层类型；
//   3. max_align_t 的 C++14 属性：POD（trivial + standard-layout）、非空、
//      sizeof 为对齐的整数倍、对齐不小于任何受支持标量/指针/成员指针；
//   4. 运行期地址对齐：max_align_t 对象地址满足其 ABI 对齐（可作对齐存储载体）；
//   5. offsetof 宏经宿主 <cstddef> 转发，可作用于含 max_align_t 的结构。
//
// 本测试同时包含 <cxx14/cstddef.hpp> 与 <cxx14/type_traits/type_traits.hpp>
// （后者仅供属性断言；cstddef 单头自足性由同目录 cstddef_test.cpp 承担）。
// 纯 C++98：无标准版本分支；对齐一律用 char 前缀 + offsetof 的 ABI 探针
// （C++98 无 alignof）。

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

// ABI 对齐探针：char 前缀后目标成员的偏移 == 该成员类型的对齐。
struct align_probe_max_align
{
  char prefix;
  cxx14::max_align_t value;
};

struct align_probe_long_double
{
  char prefix;
  long double value;
};

struct align_probe_double
{
  char prefix;
  double value;
};

struct align_probe_data_pointer
{
  char prefix;
  void *value;
};

struct align_probe_function_pointer
{
  char prefix;
  void (*value)();
};

struct align_probe_member_object_pointer
{
  char prefix;
  int align_probe_max_align::*value;
};

struct align_probe_member_function_pointer
{
  char prefix;
  int (align_probe_max_align::*value)();
};

struct offset_probe_with_max_align
{
  char first;
  cxx14::max_align_t aligned;
  double last;
};

} // namespace

// CONTRACT: cxx14:19
TEST(CstddefConst, SizeAndPtrdiffAreHostTypesWithCvIdentity)
{
  // 与宿主同名 typedef 同一（不是平行类型；容器 size_type 可互换）。
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::std::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::std::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));

  // cv 限定不引入新类型：const/volatile 形态仍与宿主同一。
  EXPECT_TRUE((bool)(same_type<const cxx14::size_t, const ::std::size_t>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::size_t, volatile ::std::size_t>::value));
  EXPECT_TRUE((bool)(same_type<const volatile cxx14::size_t,
                               const volatile ::std::size_t>::value));
  EXPECT_TRUE((bool)(same_type<const cxx14::ptrdiff_t,
                               const ::std::ptrdiff_t>::value));

  // 属性判定与 cv 变换（经 type_traits 公开面）。
  EXPECT_TRUE((bool)(cxx14::is_const<const cxx14::size_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<const cxx14::size_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_volatile<volatile cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                     cxx14::remove_cv<const volatile cxx14::size_t>::type,
                     cxx14::size_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                     cxx14::add_const<cxx14::ptrdiff_t>::type,
                     const cxx14::ptrdiff_t>::value));
}

// CONTRACT: cxx14:19
TEST(CstddefConst, ConstSizeAndPtrdiffUsable)
{
  const cxx14::size_t size = sizeof(double);
  const cxx14::ptrdiff_t difference = -1;
  const cxx14::size_t copied_size = size;
  const cxx14::ptrdiff_t copied_difference = difference;

  EXPECT_EQ(sizeof(double), copied_size);
  EXPECT_EQ(-1, copied_difference);
  EXPECT_TRUE(size > 0);
  EXPECT_TRUE(difference < 0);
  EXPECT_EQ(static_cast<cxx14::size_t>(-1),
            static_cast<cxx14::size_t>(static_cast<cxx14::ptrdiff_t>(-1)));

  // const 引用/按值传参可用（无任何非 const 成员函数拒绝）。
  const cxx14::size_t &size_ref = size;
  EXPECT_EQ(size, size_ref);

  // volatile 对象定义可用（只读观察用；不要求 volatile 成员函数——标准同样没有）。
  volatile cxx14::size_t volatile_size = 0;
  (void)volatile_size;
}

// CONTRACT: cxx14:19
TEST(CstddefConst, MaxAlignTypeIsPodAndConstUsable)
{
  // P::const 对象完整生命周期：值初始化、拷贝、按值传参、按引用观察。
  const cxx14::max_align_t constant_value = cxx14::max_align_t();
  cxx14::max_align_t copy = constant_value;
  const cxx14::max_align_t &constant_ref = constant_value;
  (void)copy;
  (void)constant_ref;

  // C++14 [cstddef.syn]：max_align_t 是 POD 类型（trivial + standard-layout）。
  EXPECT_TRUE((bool)(cxx14::is_trivial<cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_standard_layout<cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_trivially_copyable<cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_trivially_default_constructible<
                     cxx14::max_align_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_empty<cxx14::max_align_t>::value));

  // cv 限定与变换。
  EXPECT_TRUE((bool)(cxx14::is_const<const cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_volatile<volatile cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                     cxx14::remove_cv<const volatile cxx14::max_align_t>::type,
                     cxx14::max_align_t>::value));

  // 大小至少覆盖最宽标量（long double）。
  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));
}

// CONTRACT: cxx14:19
TEST(CstddefConst, MaxAlignAlignmentAtLeastEveryScalar)
{
  const std::size_t max_align = offsetof(align_probe_max_align, value);

  // 对齐不小于各标量/指针类别（C++14 [cstddef.syn] 的 max_align_t 契约）。
  EXPECT_GE(max_align, offsetof(align_probe_long_double, value));
  EXPECT_GE(max_align, offsetof(align_probe_double, value));
  EXPECT_GE(max_align, offsetof(align_probe_data_pointer, value));
  EXPECT_GE(max_align, offsetof(align_probe_function_pointer, value));
  EXPECT_GE(max_align, offsetof(align_probe_member_object_pointer, value));
  EXPECT_GE(max_align, offsetof(align_probe_member_function_pointer, value));
  EXPECT_GE(max_align, 1u);

  // sizeof 必须是 ABI 对齐的整数倍（数组步进不破坏对齐）。
  EXPECT_EQ(0u, sizeof(cxx14::max_align_t) % max_align);

  // 含 max_align_t 成员的结构：成员偏移即对齐，且末成员布局自洽。
  EXPECT_GE(offsetof(offset_probe_with_max_align, aligned),
            offsetof(align_probe_long_double, value));
  EXPECT_GE(offsetof(offset_probe_with_max_align, last),
            offsetof(offset_probe_with_max_align, aligned));
  // 结构整体按最大对齐补齐：尾部 padding < max_align。
  EXPECT_LE(sizeof(offset_probe_with_max_align),
            offsetof(offset_probe_with_max_align, last) + sizeof(double) + max_align);
}

// CONTRACT: cxx14:19
TEST(CstddefConst, MaxAlignObjectAddressSatisfiesAbiAlignment)
{
  // 运行期地址对齐（对齐存储载体的最低要求）：对象/数组元素地址须是
  // max_align_t 对齐的整数倍，且足以承载 long double。
  // 注：MSVC x86 局部数组仅按 4 字节栈对齐（宿主 ABI 限制，非库缺陷；静态存储与
  // 堆分配仍按对象对齐），故用堆存储验证 max_align_t 存储载体的对齐。
  cxx14::max_align_t* buffer = new cxx14::max_align_t[2];
  const std::size_t max_align = offsetof(align_probe_max_align, value);
  const std::size_t long_double_align = offsetof(align_probe_long_double, value);

  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(&buffer[0]) % max_align);
  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(&buffer[1]) % max_align);
  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(&buffer[0]) % long_double_align);
  EXPECT_EQ(0u, (reinterpret_cast<std::size_t>(&buffer[1])
                 - reinterpret_cast<std::size_t>(&buffer[0])) % max_align);

  // 同一存储可承载 long double 值（placement new 验证对齐足够，不别名覆盖原对象）。
  long double *aligned_storage =
      new (static_cast<void *>(&buffer[0])) long double(1.5L);
  EXPECT_EQ(1.5L, *aligned_storage);
  delete[] buffer;

  // const 对象的地址同样满足对齐。
  static const cxx14::max_align_t const_buffer[2] = {
      cxx14::max_align_t(), cxx14::max_align_t()};
  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(&const_buffer[0]) % max_align);
}

// CONTRACT: cxx14:19
TEST(CstddefConst, OffsetofForwardedWorksOnConstQualifiedStruct)
{
  // offsetof 是宿主 <cstddef> 转发的 C 标准宏：作用于含 cxx14::max_align_t
  // 成员的结构（含 const 对象的只读访问路径）无告警、无扩充要求。
  offset_probe_with_max_align object;
  object.first = 0;
  const offset_probe_with_max_align &const_object = object;

  EXPECT_GE(reinterpret_cast<const char *>(&const_object.aligned)
                - reinterpret_cast<const char *>(&const_object),
            0);
  EXPECT_EQ(static_cast<std::size_t>(offsetof(offset_probe_with_max_align, first)),
            0u);

  // NULL 宏同样经宿主 <cstddef> 转发（与 <cstddef> 一致，全局可用）。
  void *null_pointer = NULL;
  EXPECT_TRUE(null_pointer == 0);
}
