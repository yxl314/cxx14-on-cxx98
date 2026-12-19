// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic 模块 C++14 标准模式类类型 trait 对拍（铁面测试规范：std 对拍只在
// C++14 目录进行；C++98 单元测试保留 C++98 可观察的运行期/值断言）。
//
// 覆盖：
//   1. 类类型 nothrow trait（默认构造/值构造/析构/赋值/拷贝/移动）与 std::atomic
//      逐值对拍，并锁定公开契约（atomic 家族与 CXX14_ATOMIC_BASE 的 throw() 声明）；
//   2. 拷贝/移动封印、cv 构造/赋值边界、转换边界与 std::atomic 逐值对拍；
//   3. 文档化 B 类边界：atomic_flag 不提供 bool/int 构造（std 宿主扩展形态不锁定）；
//   4. 公开兼容基类 CXX14_ATOMIC_BASE<int>/<int*> 的直接契约断言（非 std 设施，
//      不做 std 同型对拍，只锁本库文档化公开面与 1.1.3 封印）。
//
// 只经公开聚合头；无条件编译分支。

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <type_traits>

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::atomic<int> cxx_int;
typedef cxx14::atomic<bool> cxx_bool;
typedef cxx14::atomic<int *> cxx_ptr;
typedef cxx14::atomic_flag cxx_flag;
typedef std::atomic<int> std_int;
typedef std::atomic<bool> std_bool;
typedef std::atomic<int *> std_ptr;
typedef std::atomic_flag std_flag;
typedef cxx14::CXX14_ATOMIC_BASE<int> cxx_base_int;
typedef cxx14::CXX14_ATOMIC_BASE<int *> cxx_base_ptr;

// std::is_nothrow_* 与 cxx14::is_nothrow_* 对同一表达式逐值对拍，并锁定契约值
// （显式 static_assert；不依赖测试宏）。

} // namespace

// 1. 类类型 nothrow trait：与 std::atomic 逐值对拍。
TEST(AtomicCxx14Traits, NothrowTraitsMatchStd)
{
  static_assert(std::is_nothrow_default_constructible<std_int>::value ==
                std::is_nothrow_default_constructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_default_constructible<std_bool>::value ==
                std::is_nothrow_default_constructible<cxx_bool>::value, "std");
  static_assert(std::is_nothrow_default_constructible<std_ptr>::value ==
                std::is_nothrow_default_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_nothrow_default_constructible<std_flag>::value ==
                std::is_nothrow_default_constructible<cxx_flag>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int>::value ==
                std::is_nothrow_constructible<cxx_int>::value, "std");
  EXPECT_TRUE((std::is_nothrow_default_constructible<cxx_int>::value));
}

// 以下逐项写成显式 static_assert（不依赖宏展开的模板逗号解析）。
TEST(AtomicCxx14Traits, NothrowConstructibleAssignableAndDestructibleMatchStd)
{
  static_assert(std::is_nothrow_constructible<std_int, int>::value ==
                std::is_nothrow_constructible<cxx_int, int>::value, "std");
  static_assert(std::is_nothrow_constructible<std_bool, bool>::value ==
                std::is_nothrow_constructible<cxx_bool, bool>::value, "std");
  static_assert(std::is_nothrow_constructible<std_ptr, int *>::value ==
                std::is_nothrow_constructible<cxx_ptr, int *>::value, "std");

  static_assert(std::is_nothrow_constructible<std_int, const std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, const cxx_int &>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int, volatile std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, volatile cxx_int &>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int, const volatile std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, const volatile cxx_int &>::value, "std");
  static_assert(std::is_nothrow_constructible<std_int, std_int &>::value ==
                std::is_nothrow_constructible<cxx_int, cxx_int &>::value, "std");

  static_assert(std::is_nothrow_destructible<std_int>::value ==
                std::is_nothrow_destructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_destructible<std_bool>::value ==
                std::is_nothrow_destructible<cxx_bool>::value, "std");
  static_assert(std::is_nothrow_destructible<std_ptr>::value ==
                std::is_nothrow_destructible<cxx_ptr>::value, "std");
  static_assert(std::is_nothrow_destructible<std_flag>::value ==
                std::is_nothrow_destructible<cxx_flag>::value, "std");

  static_assert(std::is_nothrow_assignable<std_int &, int>::value ==
                std::is_nothrow_assignable<cxx_int &, int>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, int>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, int>::value, "std");
  static_assert(std::is_nothrow_assignable<std_bool &, bool>::value ==
                std::is_nothrow_assignable<cxx_bool &, bool>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_bool &, bool>::value ==
                std::is_nothrow_assignable<volatile cxx_bool &, bool>::value, "std");
  static_assert(std::is_nothrow_assignable<std_ptr &, int *>::value ==
                std::is_nothrow_assignable<cxx_ptr &, int *>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_ptr &, int *>::value ==
                std::is_nothrow_assignable<volatile cxx_ptr &, int *>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, volatile std_int &>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, volatile cxx_int &>::value, "std");

  /* 负向（不抛族不成立）：拷贝/volatile 拷贝赋值与删除构造均不 nothrow（std 同）。 */
  static_assert(std::is_nothrow_assignable<std_int &, const std_int &>::value ==
                std::is_nothrow_assignable<cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, const std_int &>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_int &, std_int &>::value ==
                std::is_nothrow_assignable<volatile cxx_int &, cxx_int &>::value, "std");
  static_assert(std::is_nothrow_assignable<std_flag &, std_flag>::value ==
                std::is_nothrow_assignable<cxx_flag &, cxx_flag>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_flag &, std_flag>::value ==
                std::is_nothrow_assignable<volatile cxx_flag &, cxx_flag>::value, "std");
  static_assert(std::is_nothrow_assignable<volatile std_flag &, int>::value ==
                std::is_nothrow_assignable<volatile cxx_flag &, int>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_int>::value ==
                std::is_nothrow_copy_constructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_move_constructible<std_int>::value ==
                std::is_nothrow_move_constructible<cxx_int>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_bool>::value ==
                std::is_nothrow_copy_constructible<cxx_bool>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_ptr>::value ==
                std::is_nothrow_copy_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_nothrow_copy_constructible<std_flag>::value ==
                std::is_nothrow_copy_constructible<cxx_flag>::value, "std");
  static_assert(std::is_nothrow_move_constructible<std_flag>::value ==
                std::is_nothrow_move_constructible<cxx_flag>::value, "std");
  static_assert(std::is_nothrow_constructible<std_flag, volatile std_flag &>::value ==
                std::is_nothrow_constructible<cxx_flag, volatile cxx_flag &>::value, "std");
  EXPECT_TRUE((std::is_nothrow_constructible<cxx_int, int>::value));
}

// 2. 拷贝/移动封印、cv 构造/赋值、转换边界与 std 逐值对拍。
TEST(AtomicCxx14Traits, CopyMoveCvAndConversionTraitsMatchStd)
{
  /* 拷贝/移动封印：atomic 家族四个代表型均不可拷贝、不可移动、不可赋值。 */
  static_assert(std::is_copy_constructible<std_int>::value ==
                std::is_copy_constructible<cxx_int>::value, "std");
  static_assert(std::is_copy_assignable<std_int>::value ==
                std::is_copy_assignable<cxx_int>::value, "std");
  static_assert(std::is_move_constructible<std_int>::value ==
                std::is_move_constructible<cxx_int>::value, "std");
  static_assert(std::is_move_assignable<std_int>::value ==
                std::is_move_assignable<cxx_int>::value, "std");
  static_assert(std::is_copy_constructible<std_bool>::value ==
                std::is_copy_constructible<cxx_bool>::value, "std");
  static_assert(std::is_copy_assignable<std_bool>::value ==
                std::is_copy_assignable<cxx_bool>::value, "std");
  static_assert(std::is_move_constructible<std_bool>::value ==
                std::is_move_constructible<cxx_bool>::value, "std");
  static_assert(std::is_move_assignable<std_bool>::value ==
                std::is_move_assignable<cxx_bool>::value, "std");
  static_assert(std::is_copy_constructible<std_ptr>::value ==
                std::is_copy_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_copy_assignable<std_ptr>::value ==
                std::is_copy_assignable<cxx_ptr>::value, "std");
  static_assert(std::is_move_constructible<std_ptr>::value ==
                std::is_move_constructible<cxx_ptr>::value, "std");
  static_assert(std::is_move_assignable<std_ptr>::value ==
                std::is_move_assignable<cxx_ptr>::value, "std");
  static_assert(std::is_copy_constructible<std_flag>::value ==
                std::is_copy_constructible<cxx_flag>::value, "std");
  static_assert(std::is_copy_assignable<std_flag>::value ==
                std::is_copy_assignable<cxx_flag>::value, "std");
  static_assert(std::is_move_constructible<std_flag>::value ==
                std::is_move_constructible<cxx_flag>::value, "std");
  static_assert(std::is_move_assignable<std_flag>::value ==
                std::is_move_assignable<cxx_flag>::value, "std");

  /* 构造边界：const 源不可构造；volatile / const volatile 源可经值转换构造；
     atomic_flag 无值转换 ⇒ volatile 源也不可构造（与 std 同）。 */
  static_assert(std::is_constructible<std_int, const std_int &>::value ==
                std::is_constructible<cxx_int, const cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_int, volatile std_int &>::value ==
                std::is_constructible<cxx_int, volatile cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_int, const volatile std_int &>::value ==
                std::is_constructible<cxx_int, const volatile cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_int, std_int &>::value ==
                std::is_constructible<cxx_int, cxx_int &>::value, "std");
  static_assert(std::is_constructible<std_flag, const std_flag &>::value ==
                std::is_constructible<cxx_flag, const cxx_flag &>::value, "std");
  static_assert(std::is_constructible<std_flag, volatile std_flag &>::value ==
                std::is_constructible<cxx_flag, volatile cxx_flag &>::value, "std");
  static_assert(std::is_constructible<std_int, int>::value ==
                std::is_constructible<cxx_int, int>::value, "std");
  static_assert(std::is_constructible<std_int, double>::value ==
                std::is_constructible<cxx_int, double>::value, "std");
  static_assert(std::is_constructible<std_bool, int>::value ==
                std::is_constructible<cxx_bool, int>::value, "std");
  static_assert(std::is_constructible<std_ptr, int>::value ==
                std::is_constructible<cxx_ptr, int>::value, "std");
  static_assert(std::is_constructible<std_ptr, int *>::value ==
                std::is_constructible<cxx_ptr, int *>::value, "std");
  static_assert(std::is_constructible<std_int, void *>::value ==
                std::is_constructible<cxx_int, void *>::value, "std");

  /* 赋值边界：const 对象不可值赋；volatile 对象拒绝 const/非 const 左值源，
     接受 volatile 源（经值转换）与纯值；volatile 源不可赋给 const 对象。 */
  static_assert(std::is_assignable<std_int &, const std_int &>::value ==
                std::is_assignable<cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, const std_int &>::value ==
                std::is_assignable<volatile cxx_int &, const cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, std_int &>::value ==
                std::is_assignable<volatile cxx_int &, cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, std_int>::value ==
                std::is_assignable<volatile cxx_int &, cxx_int>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, volatile std_int &>::value ==
                std::is_assignable<volatile cxx_int &, volatile cxx_int &>::value, "std");
  static_assert(std::is_assignable<volatile std_int &, int>::value ==
                std::is_assignable<volatile cxx_int &, int>::value, "std");
  static_assert(std::is_assignable<const std_int &, int>::value ==
                std::is_assignable<const cxx_int &, int>::value, "std");
  static_assert(std::is_assignable<const volatile std_int &, std_int &>::value ==
                std::is_assignable<const volatile cxx_int &, cxx_int &>::value, "std");
  static_assert(std::is_assignable<std_int &, int>::value ==
                std::is_assignable<cxx_int &, int>::value, "std");
  static_assert(std::is_assignable<std_int &, std_int>::value ==
                std::is_assignable<cxx_int &, cxx_int>::value, "std");

  /* 转换边界：值转换可到值类型/const 引用/bool；不可到非 const 引用、void* 等。 */
  static_assert(std::is_convertible<int, std_int>::value ==
                std::is_convertible<int, cxx_int>::value, "std");
  static_assert(std::is_convertible<std_int, int &>::value ==
                std::is_convertible<cxx_int, int &>::value, "std");
  static_assert(std::is_convertible<std_int, const int &>::value ==
                std::is_convertible<cxx_int, const int &>::value, "std");
  static_assert(std::is_convertible<std_int, bool>::value ==
                std::is_convertible<cxx_int, bool>::value, "std");
  static_assert(std::is_convertible<std_bool, bool>::value ==
                std::is_convertible<cxx_bool, bool>::value, "std");
  static_assert(std::is_convertible<std_ptr, bool>::value ==
                std::is_convertible<cxx_ptr, bool>::value, "std");
  static_assert(std::is_convertible<std_int, void *>::value ==
                std::is_convertible<cxx_int, void *>::value, "std");
  static_assert(std::is_convertible<std_ptr, long>::value ==
                std::is_convertible<cxx_ptr, long>::value, "std");
  static_assert(std::is_convertible<std_flag, bool>::value ==
                std::is_convertible<cxx_flag, bool>::value, "std");
  static_assert(std::is_convertible<bool, std_flag>::value ==
                std::is_convertible<bool, cxx_flag>::value, "std");
  static_assert(std::is_convertible<int, std_flag>::value ==
                std::is_convertible<int, cxx_flag>::value, "std");
  static_assert(std::is_convertible<std_int &, std_int>::value ==
                std::is_convertible<cxx_int &, cxx_int>::value, "std");
  static_assert(std::is_convertible<const std_int &, std_int>::value ==
                std::is_convertible<const cxx_int &, cxx_int>::value, "std");

  /* 默认构造/析构可用性（flag 默认构造可用且不抛，std 同）。 */
  static_assert(std::is_default_constructible<std_int>::value ==
                std::is_default_constructible<cxx_int>::value, "std");
  static_assert(std::is_destructible<std_int>::value ==
                std::is_destructible<cxx_int>::value, "std");
  static_assert(std::is_default_constructible<std_flag>::value ==
                std::is_default_constructible<cxx_flag>::value, "std");
  static_assert(std::is_destructible<std_flag>::value ==
                std::is_destructible<cxx_flag>::value, "std");

  /* 契约锁定（直接期望值）：nothrow 族为真，拷贝封印为假。 */
  static_assert(std::is_nothrow_default_constructible<cxx_int>::value, "cxx_int");
  static_assert(std::is_nothrow_default_constructible<cxx_bool>::value, "cxx_bool");
  static_assert(std::is_nothrow_default_constructible<cxx_ptr>::value, "cxx_ptr");
  static_assert(std::is_nothrow_default_constructible<cxx_flag>::value, "cxx_flag");
  static_assert(std::is_nothrow_constructible<cxx_int, int>::value, "cxx_int");
  static_assert(std::is_nothrow_constructible<cxx_bool, bool>::value, "cxx_bool");
  static_assert(std::is_nothrow_constructible<cxx_ptr, int *>::value, "cxx_ptr");
  static_assert(std::is_nothrow_assignable<cxx_int &, int>::value, "cxx_int");
  static_assert(std::is_nothrow_assignable<volatile cxx_int &, int>::value, "cxx_int");
  static_assert(!std::is_copy_constructible<cxx_int>::value, "cxx_int");
  static_assert(!std::is_copy_constructible<cxx_bool>::value, "cxx_bool");
  static_assert(!std::is_copy_constructible<cxx_ptr>::value, "cxx_ptr");
  static_assert(!std::is_copy_constructible<cxx_flag>::value, "cxx_flag");
  EXPECT_FALSE((std::is_copy_constructible<cxx_int>::value));
}

// 3. 文档化 B 类边界：atomic_flag 不提供 bool/int 构造（std 宿主扩展形态不作为
//    本库契约；负向编译用例锁定其不可用）。
TEST(AtomicCxx14Traits, DocumentedBranchBoundaries)
{
  static_assert(!std::is_constructible<cxx_flag, bool>::value, "B2: no atomic_flag(bool)");
  static_assert(!std::is_constructible<cxx_flag, int>::value, "B2: no atomic_flag(int)");
  static_assert(!std::is_convertible<bool, cxx_flag>::value, "B2");
  static_assert(!std::is_convertible<int, cxx_flag>::value, "B2");
  static_assert(!std::is_assignable<cxx_flag &, cxx_flag>::value, "flag copy assign sealed");
  static_assert(!std::is_assignable<cxx_flag &, bool>::value, "no flag value assign");
  EXPECT_FALSE((std::is_constructible<cxx_flag, bool>::value));
}

// 4. 公开兼容基类 CXX14_ATOMIC_BASE：本库文档化公开面（对应 GCC 6.4
//    __atomic_base 形态，非 C++14 std 设施），直接契约断言。
TEST(AtomicCxx14Traits, CompatBaseContract)
{
  static_assert(std::is_nothrow_default_constructible<cxx_base_int>::value, "base int");
  static_assert(std::is_nothrow_constructible<cxx_base_int, int>::value, "base int");
  static_assert(std::is_nothrow_destructible<cxx_base_int>::value, "base int");
  static_assert(std::is_nothrow_assignable<cxx_base_int &, int>::value, "base int");
  static_assert(std::is_nothrow_assignable<volatile cxx_base_int &, int>::value, "base int");
  static_assert(std::is_nothrow_default_constructible<cxx_base_ptr>::value, "base ptr");
  static_assert(std::is_nothrow_constructible<cxx_base_ptr, int *>::value, "base ptr");
  static_assert(std::is_nothrow_destructible<cxx_base_ptr>::value, "base ptr");
  static_assert(std::is_nothrow_assignable<cxx_base_ptr &, int *>::value, "base ptr");
  static_assert(std::is_nothrow_assignable<volatile cxx_base_ptr &, int *>::value, "base ptr");
  EXPECT_TRUE((std::is_nothrow_default_constructible<cxx_base_int>::value));

  /* 1.1.3 封印：基类不可拷贝/移动（构造、赋值、转换全部封死）。 */
  static_assert(!std::is_copy_constructible<cxx_base_int>::value, "base int");
  static_assert(!std::is_copy_assignable<cxx_base_int>::value, "base int");
  static_assert(!std::is_constructible<cxx_base_int, cxx_base_int &>::value, "base int");
  static_assert(!std::is_constructible<cxx_base_int, const cxx_base_int &>::value, "base int");
  static_assert(!std::is_assignable<cxx_base_int &, const cxx_base_int &>::value, "base int");
  static_assert(!std::is_assignable<cxx_base_int &, cxx_base_int &>::value, "base int");
  static_assert(!std::is_convertible<cxx_base_int &, cxx_base_int>::value, "base int");
  static_assert(!std::is_copy_constructible<cxx_base_ptr>::value, "base ptr");
  static_assert(!std::is_copy_assignable<cxx_base_ptr>::value, "base ptr");
  static_assert(!std::is_constructible<cxx_base_ptr, const cxx_base_ptr &>::value, "base ptr");

  /* 三连封印：volatile 拷贝赋值拒绝 const/非 const 左值源，仅 volatile 源经值赋值。 */
  static_assert(!std::is_assignable<volatile cxx_base_int &, const cxx_base_int &>::value, "base int");
  static_assert(!std::is_assignable<volatile cxx_base_int &, cxx_base_int &>::value, "base int");
  static_assert(std::is_assignable<volatile cxx_base_int &, volatile cxx_base_int &>::value, "base int");
  static_assert(std::is_assignable<volatile cxx_base_int &, int>::value, "base int");
  static_assert(std::is_assignable<cxx_base_int &, int>::value, "base int");
  static_assert(!std::is_assignable<const cxx_base_int &, int>::value, "base int");
  static_assert(!std::is_assignable<volatile cxx_base_ptr &, const cxx_base_ptr &>::value, "base ptr");
  static_assert(!std::is_assignable<volatile cxx_base_ptr &, cxx_base_ptr &>::value, "base ptr");
  static_assert(std::is_assignable<volatile cxx_base_ptr &, volatile cxx_base_ptr &>::value, "base ptr");
}
