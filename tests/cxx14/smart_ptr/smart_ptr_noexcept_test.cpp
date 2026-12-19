// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr · C++14 标准模式测试（1.1.5 异常规范轮）：noexcept 真值对拍与 P0 回归。
//
// 对拍口径：同一表达式下 `noexcept(cxx14::X)` 必须等于 GCC 6.4 参考实现
// （third_party/gcc-6.4/reference/bits/）的异常规范真值，并与宿主 std 对拍：
//   P0-1 unique_ptr/default_delete/unique_ptr 比较与 hash      参考 `bits/unique_ptr.h`
//   P0-2 shared_ptr/weak_ptr/enable_shared_from_this/hash 等    参考 `bits/shared_ptr.h`
//   P0-3 控制块/__shared_ptr/__weak_ptr 内部构造与辅助         参考 `bits/shared_ptr_base.h`
//   P0-4 shared_ptr 原子自由函数                               参考 `bits/shared_ptr_atomic.h`
//        （C++14 [util.smartptr.shared.atomic] 无 noexcept，cxx14 保持不标）
//   参考逐条清单见 `docs/验证/1.1.5/smart_ptr.md` §2。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经公开
// 聚合头。C++98 单一口径无法观察函数 throw() 规范（`noexcept(expr)` 在 C++98
// 不可用），故本文件是唯一观测点；行为语义仍由 tests/unit/smart_ptr 覆盖。
//
// 边界（1.1.5 报告 §4 登记 B）：C++98 无右值引用，`cxx14::unique_ptr` 的移动由
// `tag<T>` 载体表达（`cxx14::move(x)` 产生 `const tag<T>&`），因此
// `is_move_constructible<unique_ptr>` / `is_nothrow_move_constructible<unique_ptr>`
// 在 trait 层面为 false（std 为 true）——这是载体边界，不是漏标 throw()；
// 对应的 tag 形态 `is_nothrow_constructible<unique_ptr, const tag<unique_ptr>&>`
// 为 true（见 TypeTraits 用例）。

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace
{

struct Base
{
  virtual ~Base() { }
};

struct Derived : Base
{
};

struct DeleteInt
{
  void operator()(int* p) const { delete p; }
};

typedef cxx14::unique_ptr<int, DeleteInt> CUniqueDel;
typedef std::unique_ptr<int, DeleteInt> SUniqueDel;

struct Esft : cxx14::enable_shared_from_this<Esft>
{
};

struct StdEsft : std::enable_shared_from_this<StdEsft>
{
};

#define U(T) std::declval<T>()
#define CU(T) std::declval<T>()

} // namespace

TEST(SmartPtrNoexcept, DefaultDelete)
{
  EXPECT_TRUE(noexcept(cxx14::default_delete<int>()));
  EXPECT_TRUE(noexcept(std::default_delete<int>()));
  EXPECT_TRUE(noexcept(cxx14::default_delete<int[]>()));
  EXPECT_TRUE(noexcept(std::default_delete<int[]>()));
  EXPECT_TRUE(noexcept(cxx14::default_delete<const int>(CU(cxx14::default_delete<int>&))));
  EXPECT_TRUE(noexcept(std::default_delete<const int>(U(std::default_delete<int>&))));
  EXPECT_TRUE(noexcept(cxx14::default_delete<const int[]>(CU(cxx14::default_delete<int[]>&))));
  EXPECT_TRUE(noexcept(std::default_delete<const int[]>(U(std::default_delete<int[]>&))));
  // GCC 6.4 `default_delete::operator()` 无 noexcept：不得伪标。
  EXPECT_FALSE(noexcept(CU(cxx14::default_delete<int>&)((int*)0)));
  // 宿主 std::default_delete::operator() 的 noexcept 存在实现漂移（libc++ 标
  // noexcept；GCC 6.4 未标），本库按 GCC 6.4 参照保持非 noexcept（第 83 行），仅断言本库侧。
  // 行为：delete 一次。
  int* p = new int(3);
  cxx14::default_delete<int>()(p);
}

TEST(SmartPtrNoexcept, UniquePtrConstructionMoveDestroy)
{
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<int>()));
  EXPECT_TRUE(noexcept(std::unique_ptr<int>()));
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<int>((int*)0)));
  EXPECT_TRUE(noexcept(std::unique_ptr<int>((int*)0)));
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<int>((int*)0, cxx14::default_delete<int>())));
  EXPECT_TRUE(noexcept(std::unique_ptr<int>((int*)0, std::default_delete<int>())));
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<int>(
      CU(const cxx14::tag<cxx14::unique_ptr<int> >&))));
  EXPECT_TRUE(noexcept(std::unique_ptr<int>(U(std::unique_ptr<int>&&))));
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<Base>(
      CU(const cxx14::tag<cxx14::unique_ptr<Derived> >&))));
  EXPECT_TRUE(noexcept(std::unique_ptr<Base>(U(std::unique_ptr<Derived>&&))));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<Base>&)
      = CU(const cxx14::tag<cxx14::unique_ptr<Derived> >&)));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<Base>&) = U(std::unique_ptr<Derived>&&)));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&)
      = CU(const cxx14::tag<cxx14::unique_ptr<int> >&)));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&) = U(std::unique_ptr<int>&&)));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&) = 0));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&) = nullptr));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).~unique_ptr()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).~unique_ptr()));
  // C++14 无条件 noexcept：自定义删除器同样标 throw()。
  EXPECT_TRUE(noexcept(CUniqueDel()));
  EXPECT_TRUE(noexcept(SUniqueDel()));
  EXPECT_TRUE(noexcept(CUniqueDel(CU(const cxx14::tag<CUniqueDel>&))));
  EXPECT_TRUE(noexcept(SUniqueDel(U(SUniqueDel&&))));
  EXPECT_TRUE(noexcept(CU(CUniqueDel&).~CUniqueDel()));
  EXPECT_TRUE(noexcept(U(SUniqueDel&).~SUniqueDel()));
}

TEST(SmartPtrNoexcept, UniquePtrObserversModifiers)
{
  // GCC 6.4 unique_ptr.h:285 未标 noexcept（宿主 libstdc++ 13 已加）；对自定义
  // pointer 的 operator* 可能抛，故 cxx14 按参考实现不标 throw()。
  EXPECT_FALSE(noexcept(*CU(cxx14::unique_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).operator->()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).operator->()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).get()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).get()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).get_deleter()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).get_deleter()));
  EXPECT_TRUE(noexcept(CU(const cxx14::unique_ptr<int>&).get_deleter()));
  EXPECT_TRUE(noexcept(U(const std::unique_ptr<int>&).get_deleter()));
  EXPECT_TRUE(noexcept(static_cast<bool>(CU(cxx14::unique_ptr<int>&))));
  EXPECT_TRUE(noexcept(static_cast<bool>(U(std::unique_ptr<int>&))));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).release()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).release()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).reset()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).reset()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).reset((int*)0)));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).reset((int*)0)));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int>&).swap(CU(cxx14::unique_ptr<int>&))));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int>&).swap(U(std::unique_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::swap(CU(cxx14::unique_ptr<int>&), CU(cxx14::unique_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::swap(U(std::unique_ptr<int>&), U(std::unique_ptr<int>&))));
}

TEST(SmartPtrNoexcept, UniquePtrComparisonsHashFactory)
{
  EXPECT_TRUE(noexcept(CU(const cxx14::unique_ptr<int>&) == 0));
  EXPECT_TRUE(noexcept(U(const std::unique_ptr<int>&) == nullptr));
  EXPECT_TRUE(noexcept(CU(const cxx14::unique_ptr<int>&) != 0));
  EXPECT_TRUE(noexcept(U(const std::unique_ptr<int>&) != nullptr));
  // GCC 6.4 顺序比较（< <= > >=）无 noexcept，保持不标。
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int>&) < 0));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int>&) < nullptr));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int>&) <= 0));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int>&) <= nullptr));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int>&) > 0));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int>&) > nullptr));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int>&) >= 0));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int>&) >= nullptr));
  // GCC 6.4 的 unique_ptr 间比较（==/!=/</<=/>/>=，含跨类型）均无 noexcept：
  // 仅 unique_ptr 与 nullptr 的 ==/!= 标 noexcept（unique_ptr.h:645-750）。
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int>&) == CU(const cxx14::unique_ptr<int>&)));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int>&) == U(const std::unique_ptr<int>&)));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int>&) != CU(const cxx14::unique_ptr<int>&)));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int>&) != U(const std::unique_ptr<int>&)));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int>&) < CU(const cxx14::unique_ptr<int>&)));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int>&) < U(const std::unique_ptr<int>&)));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<Derived>&) == CU(const cxx14::unique_ptr<Base>&)));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<Derived>&) == U(const std::unique_ptr<Base>&)));
  // 宿主 std::hash<unique_ptr<T>> 的 noexcept 存在实现漂移（libc++ 未标），
  // 本库按 GCC 6.4 参照标 throw()（第 175 行），仅断言本库侧。
  // make_unique 无 noexcept（GCC 6.4 / std 同）。
  EXPECT_FALSE(noexcept(cxx14::make_unique<int>()));
  EXPECT_FALSE(noexcept(std::make_unique<int>()));
  EXPECT_FALSE(noexcept(cxx14::make_unique<int[]>(3)));
  EXPECT_FALSE(noexcept(std::make_unique<int[]>(3)));
  // 行为：真实 move / make_unique 可用。
  cxx14::unique_ptr<int> a(cxx14::make_unique<int>(11));
  cxx14::unique_ptr<int> b(cxx14::move(a));
  ASSERT_EQ(0, a.get());
  ASSERT_NE(static_cast<int*>(0), b.get());
  EXPECT_EQ(11, *b);
  // C++14 纯右值临时量操作数比较（C++98 测试因私有拷贝构造无法等价绑定 const&）。
  EXPECT_TRUE(cxx14::unique_ptr<int>(new int(7)) != 0);
  EXPECT_FALSE(cxx14::unique_ptr<int>(new int(8)) == 0);
  EXPECT_TRUE(cxx14::shared_ptr<int>(new int(9)) != 0);
  EXPECT_FALSE(cxx14::shared_ptr<int>(new int(10)) == 0);
}

TEST(SmartPtrNoexcept, UniquePtrArray)
{
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<int[]>()));
  EXPECT_TRUE(noexcept(std::unique_ptr<int[]>()));
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<int[]>((int*)0)));
  EXPECT_TRUE(noexcept(std::unique_ptr<int[]>((int*)0)));
  EXPECT_TRUE(noexcept(cxx14::unique_ptr<int[]>(
      CU(const cxx14::tag<cxx14::unique_ptr<int[]> >&))));
  EXPECT_TRUE(noexcept(std::unique_ptr<int[]>(U(std::unique_ptr<int[]>&&))));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&)
      = CU(const cxx14::tag<cxx14::unique_ptr<int[]> >&)));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&) = U(std::unique_ptr<int[]>&&)));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&) = 0));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&) = nullptr));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&).~unique_ptr()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&).~unique_ptr()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&).release()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&).release()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&).reset()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&).reset()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&).reset((int*)0)));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&).reset((int*)0)));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&).get_deleter()));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&).get_deleter()));
  EXPECT_TRUE(noexcept(CU(cxx14::unique_ptr<int[]>&).swap(CU(cxx14::unique_ptr<int[]>&))));
  EXPECT_TRUE(noexcept(U(std::unique_ptr<int[]>&).swap(U(std::unique_ptr<int[]>&))));
  EXPECT_TRUE(noexcept(cxx14::swap(CU(cxx14::unique_ptr<int[]>&), CU(cxx14::unique_ptr<int[]>&))));
  EXPECT_TRUE(noexcept(std::swap(U(std::unique_ptr<int[]>&), U(std::unique_ptr<int[]>&))));
  EXPECT_TRUE(noexcept(CU(const cxx14::unique_ptr<int[]>&) == 0));
  EXPECT_TRUE(noexcept(U(const std::unique_ptr<int[]>&) == nullptr));
  EXPECT_TRUE(noexcept(CU(const cxx14::unique_ptr<int[]>&) != 0));
  EXPECT_TRUE(noexcept(U(const std::unique_ptr<int[]>&) != nullptr));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int[]>&) < 0));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int[]>&) < nullptr));
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int[]>&) == CU(const cxx14::unique_ptr<int[]>&)));
  EXPECT_FALSE(noexcept(U(const std::unique_ptr<int[]>&) == U(const std::unique_ptr<int[]>&)));
  EXPECT_TRUE(noexcept(cxx14::hash<cxx14::unique_ptr<int[]> >()(
      CU(const cxx14::unique_ptr<int[]>&))));
  // 同上：std::hash<unique_ptr<T[]>> 的 noexcept 属宿主漂移，仅断言本库侧（上一行 cxx14 断言）。
  // GCC 6.4 `operator[]` 无 noexcept；宿主 MSVC STL 标 noexcept（libstdc++/libc++ 未标）→
  // 按参照保持非 noexcept，仅断言本库侧。
  EXPECT_FALSE(noexcept(CU(const cxx14::unique_ptr<int[]>&)[0]));
  // 行为：数组版本真实可用。
  cxx14::unique_ptr<int[]> arr(cxx14::make_unique<int[]>(3));
  arr[0] = 7;
  EXPECT_EQ(7, arr[0]);
}

TEST(SmartPtrNoexcept, SharedPtrConstructionDestroy)
{
  EXPECT_TRUE(noexcept(cxx14::shared_ptr<int>()));
  EXPECT_TRUE(noexcept(std::shared_ptr<int>()));
  EXPECT_TRUE(noexcept(cxx14::shared_ptr<int>(CU(const cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::shared_ptr<int>(U(const std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::shared_ptr<int>(
      CU(const cxx14::tag<cxx14::shared_ptr<int> >&))));
  EXPECT_TRUE(noexcept(std::shared_ptr<int>(U(std::shared_ptr<int>&&))));
  EXPECT_TRUE(noexcept(cxx14::shared_ptr<Base>(
      CU(const cxx14::tag<cxx14::shared_ptr<Derived> >&))));
  EXPECT_TRUE(noexcept(std::shared_ptr<Base>(U(std::shared_ptr<Derived>&&))));
  EXPECT_TRUE(noexcept(cxx14::shared_ptr<int>(0)));
  EXPECT_TRUE(noexcept(std::shared_ptr<int>(nullptr)));
  EXPECT_TRUE(noexcept(cxx14::shared_ptr<Base>(CU(const cxx14::shared_ptr<Derived>&))));
  EXPECT_TRUE(noexcept(std::shared_ptr<Base>(U(const std::shared_ptr<Derived>&))));
  // 别名构造（aliasing ctor）GCC 6.4 shared_ptr.h:214 标 noexcept。
  EXPECT_TRUE(noexcept(cxx14::shared_ptr<int>(
      CU(const cxx14::shared_ptr<int>&), (int*)0)));
  EXPECT_TRUE(noexcept(std::shared_ptr<int>(
      U(const std::shared_ptr<int>&), (int*)0)));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&).~shared_ptr()));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&).~shared_ptr()));
  // 原始指针构造非 noexcept（GCC 6.4 / std 同）：不得伪标。
  EXPECT_FALSE(noexcept(cxx14::shared_ptr<int>((int*)0)));
  EXPECT_FALSE(noexcept(std::shared_ptr<int>((int*)0)));
  EXPECT_FALSE(noexcept(cxx14::shared_ptr<int>(
      cxx14::move(CU(cxx14::unique_ptr<int>&)))));
  EXPECT_FALSE(noexcept(std::shared_ptr<int>(std::move(U(std::unique_ptr<int>&)))));
  EXPECT_FALSE(noexcept(cxx14::shared_ptr<int>(CU(const cxx14::weak_ptr<int>&))));
  EXPECT_FALSE(noexcept(std::shared_ptr<int>(U(const std::weak_ptr<int>&))));
  EXPECT_FALSE(noexcept(cxx14::shared_ptr<int>(
      CU(const cxx14::tag<cxx14::weak_ptr<int> >&))));
  EXPECT_FALSE(noexcept(std::shared_ptr<int>(U(const std::weak_ptr<int>&))));
  // 行为：shared_ptr 基架+控制块+weak 计数。
  cxx14::shared_ptr<int> p(cxx14::make_shared<int>(13));
  ASSERT_NE(static_cast<int*>(0), p.get());
  EXPECT_EQ(13, *p);
  EXPECT_EQ(1L, p.use_count());
}

TEST(SmartPtrNoexcept, SharedPtrAssignObservers)
{
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&) = CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&) = U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<Base>&) = CU(const cxx14::shared_ptr<Derived>&)));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<Base>&) = U(const std::shared_ptr<Derived>&)));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&)
      = CU(const cxx14::tag<cxx14::shared_ptr<int> >&)));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&) = U(std::shared_ptr<int>&&)));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&) = 0));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&) = nullptr));
  EXPECT_TRUE(noexcept(*CU(cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(*U(std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&).operator->()));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&).operator->()));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&).get()));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&).get()));
  EXPECT_TRUE(noexcept(static_cast<bool>(CU(cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(static_cast<bool>(U(std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&).use_count()));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&).use_count()));
  // 公开面不提供 `unique()`（C++14 std 有，cxx14 无该成员；见 1.0.x 公开面收缩）。
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&).swap(CU(cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&).swap(U(std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::swap(CU(cxx14::shared_ptr<int>&), CU(cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::swap(U(std::shared_ptr<int>&), U(std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(CU(cxx14::shared_ptr<int>&).reset()));
  EXPECT_TRUE(noexcept(U(std::shared_ptr<int>&).reset()));
  // reset(pointer) 在 GCC 6.4 非 noexcept（仅 reset() 无参是 noexcept）。
  EXPECT_FALSE(noexcept(CU(cxx14::shared_ptr<int>&).reset((int*)0)));
  EXPECT_FALSE(noexcept(U(std::shared_ptr<int>&).reset((int*)0)));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&).owner_before(
      CU(const cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&).owner_before(
      U(const std::shared_ptr<int>&))));
  // 行为：reset/get/use_count。
  cxx14::shared_ptr<int> p(cxx14::make_shared<int>(21));
  p.reset();
  EXPECT_EQ(0, p.get());
  EXPECT_EQ(0L, p.use_count());
}

TEST(SmartPtrNoexcept, SharedPtrComparisonsCastsHash)
{
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) == CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) == U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) != CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) != U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) < CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) < U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) <= CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) <= U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) > CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) > U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) >= CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) >= U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) == 0));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) == nullptr));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) != 0));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) != nullptr));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) < 0));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) < nullptr));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) <= 0));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) <= nullptr));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) > 0));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) > nullptr));
  EXPECT_TRUE(noexcept(CU(const cxx14::shared_ptr<int>&) >= 0));
  EXPECT_TRUE(noexcept(U(const std::shared_ptr<int>&) >= nullptr));
  EXPECT_TRUE(noexcept(cxx14::owner_less<cxx14::shared_ptr<int> >()(
      CU(const cxx14::shared_ptr<int>&), CU(const cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::owner_less<std::shared_ptr<int> >()(
      U(const std::shared_ptr<int>&), U(const std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::get_deleter<int>(CU(const cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::get_deleter<int>(U(const std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::static_pointer_cast<Base>(
      CU(const cxx14::shared_ptr<Derived>&))));
  EXPECT_TRUE(noexcept(std::static_pointer_cast<Base>(U(const std::shared_ptr<Derived>&))));
  EXPECT_TRUE(noexcept(cxx14::dynamic_pointer_cast<Derived>(
      CU(const cxx14::shared_ptr<Base>&))));
  EXPECT_TRUE(noexcept(std::dynamic_pointer_cast<Derived>(U(const std::shared_ptr<Base>&))));
  EXPECT_TRUE(noexcept(cxx14::const_pointer_cast<const int>(
      CU(const cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::const_pointer_cast<const int>(U(const std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::hash<cxx14::shared_ptr<int> >()(
      CU(const cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::hash<std::shared_ptr<int> >()(U(const std::shared_ptr<int>&))));
  // 工厂无 noexcept（GCC 6.4 / std 同）。
  EXPECT_FALSE(noexcept(cxx14::make_shared<int>()));
  EXPECT_FALSE(noexcept(std::make_shared<int>()));
  EXPECT_FALSE(noexcept(cxx14::allocate_shared<int>(cxx14::allocator<int>())));
  EXPECT_FALSE(noexcept(std::allocate_shared<int>(std::allocator<int>())));
  // 行为：make_shared / allocate_shared / 别名构造 / 转换。
  cxx14::shared_ptr<int> p(cxx14::make_shared<int>(5));
  cxx14::shared_ptr<int> alias(p, p.get());
  EXPECT_EQ(p.get(), alias.get());
  EXPECT_EQ(2L, p.use_count());
  cxx14::shared_ptr<int> q(cxx14::allocate_shared<int>(cxx14::allocator<int>(), 9));
  EXPECT_EQ(9, *q);
}

TEST(SmartPtrNoexcept, WeakPtr)
{
  EXPECT_TRUE(noexcept(cxx14::weak_ptr<int>()));
  EXPECT_TRUE(noexcept(std::weak_ptr<int>()));
  EXPECT_TRUE(noexcept(cxx14::weak_ptr<int>(CU(const cxx14::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::weak_ptr<int>(U(const std::shared_ptr<int>&))));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<int>&).reset()));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<int>&).reset()));
  EXPECT_TRUE(noexcept(cxx14::weak_ptr<int>(
      CU(const cxx14::tag<cxx14::shared_ptr<int> >&))));
  EXPECT_TRUE(noexcept(std::weak_ptr<int>(U(std::shared_ptr<int>&&))));
  EXPECT_TRUE(noexcept(cxx14::weak_ptr<int>(CU(const cxx14::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::weak_ptr<int>(U(const std::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::weak_ptr<int>(
      CU(const cxx14::tag<cxx14::weak_ptr<int> >&))));
  EXPECT_TRUE(noexcept(std::weak_ptr<int>(U(std::weak_ptr<int>&&))));
  EXPECT_TRUE(noexcept(cxx14::weak_ptr<Base>(CU(const cxx14::weak_ptr<Derived>&))));
  EXPECT_TRUE(noexcept(std::weak_ptr<Base>(U(const std::weak_ptr<Derived>&))));
  EXPECT_TRUE(noexcept(cxx14::weak_ptr<Base>(
      CU(const cxx14::tag<cxx14::weak_ptr<Derived> >&))));
  EXPECT_TRUE(noexcept(std::weak_ptr<Base>(U(std::weak_ptr<Derived>&&))));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<Base>&) = CU(const cxx14::weak_ptr<Derived>&)));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<Base>&) = U(const std::weak_ptr<Derived>&)));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<Base>&)
      = CU(const cxx14::tag<cxx14::weak_ptr<Derived> >&)));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<Base>&) = U(std::weak_ptr<Derived>&&)));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<int>&) = CU(const cxx14::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<int>&) = U(const std::shared_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<int>&)
      = CU(const cxx14::tag<cxx14::shared_ptr<int> >&)));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<int>&) = U(std::shared_ptr<int>&&)));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<int>&) = CU(const cxx14::weak_ptr<int>&)));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<int>&) = U(const std::weak_ptr<int>&)));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<int>&)
      = CU(const cxx14::tag<cxx14::weak_ptr<int> >&)));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<int>&) = U(std::weak_ptr<int>&&)));
  EXPECT_TRUE(noexcept(CU(const cxx14::weak_ptr<int>&).lock()));
  EXPECT_TRUE(noexcept(U(const std::weak_ptr<int>&).lock()));
  EXPECT_TRUE(noexcept(CU(const cxx14::weak_ptr<int>&).expired()));
  EXPECT_TRUE(noexcept(U(const std::weak_ptr<int>&).expired()));
  EXPECT_TRUE(noexcept(CU(const cxx14::weak_ptr<int>&).use_count()));
  EXPECT_TRUE(noexcept(U(const std::weak_ptr<int>&).use_count()));
  EXPECT_TRUE(noexcept(CU(const cxx14::weak_ptr<int>&).owner_before(
      CU(const cxx14::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(U(const std::weak_ptr<int>&).owner_before(
      U(const std::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(CU(cxx14::weak_ptr<int>&).swap(CU(cxx14::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(U(std::weak_ptr<int>&).swap(U(std::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::swap(CU(cxx14::weak_ptr<int>&), CU(cxx14::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::swap(U(std::weak_ptr<int>&), U(std::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(cxx14::owner_less<cxx14::weak_ptr<int> >()(
      CU(const cxx14::weak_ptr<int>&), CU(const cxx14::weak_ptr<int>&))));
  EXPECT_TRUE(noexcept(std::owner_less<std::weak_ptr<int> >()(
      U(const std::weak_ptr<int>&), U(const std::weak_ptr<int>&))));
  // 行为：weak_ptr 观测与 lock。
  cxx14::shared_ptr<int> sp(cxx14::make_shared<int>(4));
  cxx14::weak_ptr<int> wp(sp);
  EXPECT_EQ(1L, wp.use_count());
  EXPECT_FALSE(wp.expired());
  cxx14::shared_ptr<int> locked = wp.lock();
  ASSERT_NE(static_cast<int*>(0), locked.get());
  EXPECT_EQ(4, *locked);
}

TEST(SmartPtrNoexcept, EnableSharedFromThis)
{
  // 基类构/拷/赋标 throw()：经隐式特殊成员的可观测类型对拍（GCC 6.4 noexcept）。
  EXPECT_TRUE(noexcept(Esft()));
  EXPECT_TRUE(noexcept(StdEsft()));
  EXPECT_TRUE(noexcept(Esft(CU(const Esft&))));
  EXPECT_TRUE(noexcept(StdEsft(U(const StdEsft&))));
  EXPECT_TRUE(noexcept(CU(Esft&) = CU(const Esft&)));
  EXPECT_TRUE(noexcept(U(StdEsft&) = U(const StdEsft&)));
  // shared_from_this 无 noexcept（GCC 6.4 / std 同）。
  EXPECT_FALSE(noexcept(CU(Esft&).shared_from_this()));
  EXPECT_FALSE(noexcept(U(StdEsft&).shared_from_this()));
  // 行为：shared_from_this 返回同一控制块。
  cxx14::shared_ptr<Esft> p(new Esft);
  cxx14::shared_ptr<Esft> q = p->shared_from_this();
  EXPECT_EQ(p.get(), q.get());
  EXPECT_EQ(2L, p.use_count());
}

TEST(SmartPtrNoexcept, AtomicFreeFunctions)
{
  // GCC 6.4 `shared_ptr_atomic.h` 全部自由函数无 noexcept：不得伪标。
  EXPECT_FALSE(noexcept(cxx14::atomic_is_lock_free((const cxx14::shared_ptr<int>*)0)));
  EXPECT_FALSE(noexcept(std::atomic_is_lock_free((const std::shared_ptr<int>*)0)));
  EXPECT_FALSE(noexcept(cxx14::atomic_load((const cxx14::shared_ptr<int>*)0)));
  EXPECT_FALSE(noexcept(std::atomic_load((const std::shared_ptr<int>*)0)));
  EXPECT_FALSE(noexcept(cxx14::atomic_store((cxx14::shared_ptr<int>*)0, cxx14::shared_ptr<int>())));
  EXPECT_FALSE(noexcept(std::atomic_store((std::shared_ptr<int>*)0, std::shared_ptr<int>())));
  EXPECT_FALSE(noexcept(cxx14::atomic_exchange((cxx14::shared_ptr<int>*)0, cxx14::shared_ptr<int>())));
  EXPECT_FALSE(noexcept(std::atomic_exchange((std::shared_ptr<int>*)0, std::shared_ptr<int>())));
  EXPECT_FALSE(noexcept(cxx14::atomic_compare_exchange_strong(
      (cxx14::shared_ptr<int>*)0, (cxx14::shared_ptr<int>*)0, cxx14::shared_ptr<int>())));
  EXPECT_FALSE(noexcept(std::atomic_compare_exchange_strong(
      (std::shared_ptr<int>*)0, (std::shared_ptr<int>*)0, std::shared_ptr<int>())));
  EXPECT_FALSE(noexcept(cxx14::atomic_compare_exchange_weak(
      (cxx14::shared_ptr<int>*)0, (cxx14::shared_ptr<int>*)0, cxx14::shared_ptr<int>())));
  EXPECT_FALSE(noexcept(std::atomic_compare_exchange_weak(
      (std::shared_ptr<int>*)0, (std::shared_ptr<int>*)0, std::shared_ptr<int>())));
  // 行为：单线程下 atomic load/store/exchange/compare_exchange 语义正常。
  cxx14::shared_ptr<int> sp(cxx14::make_shared<int>(8));
  cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&sp);
  EXPECT_EQ(8, *loaded);
  cxx14::shared_ptr<int> desired(cxx14::make_shared<int>(9));
  cxx14::atomic_store(&sp, desired);
  EXPECT_EQ(9, *sp);
  cxx14::shared_ptr<int> expected(sp);
  cxx14::shared_ptr<int> desired2(cxx14::make_shared<int>(10));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&sp, &expected, desired2));
  EXPECT_EQ(10, *sp);
  cxx14::shared_ptr<int> ex = cxx14::atomic_exchange(&sp, cxx14::shared_ptr<int>());
  EXPECT_EQ(10, *ex);
  EXPECT_EQ(0, sp.get());
}

TEST(SmartPtrNoexcept, TypeTraits)
{
  // 默认构造/析构/拷贝：修复 throw() 后与 std 同为 true（基线为 false 的 P0）。
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<cxx14::unique_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<std::unique_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<cxx14::unique_ptr<int[]> >::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<std::unique_ptr<int[]> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<cxx14::shared_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<std::shared_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<cxx14::weak_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<std::weak_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<cxx14::unique_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_destructible<std::unique_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<cxx14::shared_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_destructible<std::shared_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<cxx14::weak_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_destructible<std::weak_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<cxx14::shared_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_constructible<std::shared_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<cxx14::weak_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_constructible<std::weak_ptr<int> >::value);
  EXPECT_FALSE(cxx14::is_nothrow_copy_constructible<cxx14::unique_ptr<int> >::value);
  EXPECT_FALSE(std::is_nothrow_copy_constructible<std::unique_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_assignable<cxx14::shared_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_assignable<std::shared_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_assignable<cxx14::weak_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_copy_assignable<std::weak_ptr<int> >::value);
  // shared_ptr/weak_ptr 的 C++14 移动形态与 std 对齐。
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<cxx14::shared_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<std::shared_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<cxx14::weak_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<std::weak_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_assignable<cxx14::shared_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<std::shared_ptr<int> >::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_assignable<cxx14::weak_ptr<int> >::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<std::weak_ptr<int> >::value);
  // unique_ptr 的 tag 移动载体：tag 形态构/赋为 true（C++14 无条件 noexcept）。
  EXPECT_TRUE((cxx14::is_nothrow_constructible<cxx14::unique_ptr<int>,
      const cxx14::tag<cxx14::unique_ptr<int> >&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<cxx14::unique_ptr<int[]>,
      const cxx14::tag<cxx14::unique_ptr<int[]> >&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<cxx14::unique_ptr<Base>,
      const cxx14::tag<cxx14::unique_ptr<Derived> >&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<CUniqueDel,
      const cxx14::tag<CUniqueDel>&>::value));
  EXPECT_TRUE((cxx14::is_nothrow_assignable<cxx14::unique_ptr<int>&,
      const cxx14::tag<cxx14::unique_ptr<int> >&>::value));
  // 原始指针构造非 noexcept（与 std 同）。
  EXPECT_FALSE((cxx14::is_nothrow_constructible<cxx14::shared_ptr<int>, int*>::value));
  EXPECT_FALSE((std::is_nothrow_constructible<std::shared_ptr<int>, int*>::value));
}

#undef U
#undef CU
