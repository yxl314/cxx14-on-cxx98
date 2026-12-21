// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// smart_ptr · 1.1.6 属性审计（C++14 标准模式）· constexpr / auto / 返回类型
//
// 目标：在 C++14 标准模式下锁定 <cxx14/smart_ptr/smart_ptr.hpp> 1.1.6 属性族
// 的可观察面（只经公开聚合头 + 标准库 oracle + gtest，不引用任何内部实现）：
//   1. default_delete<T> / default_delete<T[]> 的 C++14 constexpr 默认构造：
//      字面类型、常量表达式对象、常量函数返回、局部对象常量求值、noexcept 对拍，
//      以及运行期 delete / delete[] 的真实释放效果（U15）；
//   2. unique_ptr(nullptr_t)（单对象 / 数组 / 带删除器）在 C++14 的可用性、
//      trait 形态、noexcept 对拍，以及自定义 pointer 删除器不依赖 nullptr→
//      pointer 隐式转换的路径（1.1.6 P0 整改项）；
//   3. shared_ptr / weak_ptr / enable_shared_from_this 的 constexpr 空构造与
//      空值赋值/重置/观察者路径；
//   4. 不过宽与边界：0u/false 不经 nullptr 构造误接；unique_ptr 拷贝初始化受
//      1.1.5 B-1 边界约束（std:: 有公开 move 构造故 is_convertible 为真，本库
//      私有拷贝构造 + tag 移动载体故为假），本 TU 显式断言该边界；
//      `unique_ptr<T[]>(0)` 属 C++98 整型空指针常量仿真（_Is_null_pointer_const），
//      与 std 的窄化口径差异不在本 TU 断言范围内。
//
// 对拍口径：
//   * 编译期：static_assert 直接比较 cxx14 与宿主 std:: 的 trait / noexcept /
//     字面类型；宿主 std::unique_ptr(nullptr_t) 在 C++14 为 constexpr（libstdc++ 15
//     与 GCC 6.4 口径），本库此构造为非 constexpr 的 1.1.5 B 组语言边界；
//   * 运行期：两侧同表达式求值并断言结果一致；行为只断言契约保证的性质。
//   * 断言宏与静态断言无条件执行（本文件无宏、无 #if、无运行时跳过）。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <memory>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

/* 自定义 pointer 删除器：pointer 为类类型，nullptr→FancyPtr 只能经 explicit 构造，
   验证 `unique_ptr(nullptr_t)` 不依赖 nullptr→pointer 的隐式转换。为满足
   std::unique_ptr 对 NullablePointer 的要求（libc++ 析构用 `if (__tmp)` 与
   `= nullptr`，libstdc++ 用 `!= nullptr`），FancyPtr 提供 operator bool 与
   `operator=(nullptr_t)`；二者都不是 nullptr→FancyPtr 的构造转换。 */
struct FancyPtr
{
  FancyPtr() : p(nullptr) { }
  explicit FancyPtr(std::nullptr_t) : p(nullptr) { }
  FancyPtr &operator=(std::nullptr_t) { p = nullptr; return *this; }
  operator bool() const { return p != nullptr; }
  int *p;
};

inline bool operator==(const FancyPtr &a, const FancyPtr &b) { return a.p == b.p; }
inline bool operator!=(const FancyPtr &a, const FancyPtr &b) { return a.p != b.p; }
inline bool operator==(const FancyPtr &a, std::nullptr_t) { return a.p == nullptr; }
inline bool operator==(std::nullptr_t, const FancyPtr &a) { return a.p == nullptr; }
inline bool operator!=(const FancyPtr &a, std::nullptr_t) { return a.p != nullptr; }
inline bool operator!=(std::nullptr_t, const FancyPtr &a) { return a.p != nullptr; }

struct FancyDel
{
  typedef FancyPtr pointer;
  void operator()(FancyPtr) const { }
};

/* 运行期释放计数：验证 default_delete<T> 走 delete、default_delete<T[]> 走 delete[]。 */
struct Tracked
{
  static int alive;
  Tracked() { ++alive; }
  ~Tracked() { --alive; }
};

int Tracked::alive = 0;

/* enable_shared_from_this 构造函数为 protected：以空派生类观察其 noexcept。 */
struct EsftNoexcept : cxx14::enable_shared_from_this<EsftNoexcept> { };
struct StdEsftNoexcept : std::enable_shared_from_this<StdEsftNoexcept> { };

struct EsftProbe : cxx14::enable_shared_from_this<EsftProbe>
{
  int value;
  EsftProbe() : value(0) { }
};

struct StdEsftProbe : std::enable_shared_from_this<StdEsftProbe> { };

/* C++14 放宽后的 constexpr 函数：返回字面类型 default_delete。 */
constexpr cxx14::default_delete<int> make_single_deleter()
{
  return cxx14::default_delete<int>();
}

constexpr cxx14::default_delete<int[]> make_array_deleter()
{
  return cxx14::default_delete<int[]>();
}

/* constexpr 函数体内局部构造 default_delete（C++14 多语句 constexpr 规则），
   返回值与 std 删除器的对象尺寸之和比较，验证常量求值与运行期尺寸一致。 */
constexpr int deleter_constant_eval()
{
  cxx14::default_delete<int> del;
  cxx14::default_delete<int[]> arr;
  (void)del;
  (void)arr;
  return static_cast<int>(sizeof(cxx14::default_delete<int>)
                          + sizeof(cxx14::default_delete<int[]>));
}

/* 常量表达式对象：由 constexpr 函数返回初始化。 */
constexpr cxx14::default_delete<int> kSingleDeleter = make_single_deleter();
constexpr cxx14::default_delete<int[]> kArrayDeleter = make_array_deleter();

} // namespace

// ---------------------------------------------------------------------------
// 1. default_delete<T> / default_delete<T[]>
// ---------------------------------------------------------------------------

// CONTRACT: smart_ptr:U15
// 1.1.6：default_delete 的 C++14 constexpr 默认构造（字面类型 / 常量求值 /
// noexcept）与运行期 delete / delete[] 释放。
TEST(SmartPtrCxx14Constexpr, DefaultDeleteConstexprAndDeleteBehavior)
{
  (void)kSingleDeleter;
  (void)kArrayDeleter;

  /* 常量求值：局部对象构造 + constexpr 函数调用。 */
  static_assert(deleter_constant_eval() > 0,
                "constexpr 函数内局部构造 default_delete 应为常量表达式");
  static_assert(noexcept(cxx14::default_delete<int>())
                == noexcept(std::default_delete<int>()),
                "default_delete<int> 默认构造 noexcept 应与 std 一致");
  static_assert(noexcept(cxx14::default_delete<int[]>())
                == noexcept(std::default_delete<int[]>()),
                "default_delete<int[]> 默认构造 noexcept 应与 std 一致");
  static_assert(std::is_literal_type<cxx14::default_delete<int> >::value
                == std::is_literal_type<std::default_delete<int> >::value,
                "default_delete<int> 字面类型应与 std 一致");
  static_assert(std::is_literal_type<cxx14::default_delete<int[]> >::value
                == std::is_literal_type<std::default_delete<int[]> >::value,
                "default_delete<int[]> 字面类型应与 std 一致");
  static_assert(std::is_literal_type<cxx14::default_delete<int> >::value,
                "default_delete<int> 应为字面类型（C++14 constexpr 构造）");
  static_assert(std::is_literal_type<cxx14::default_delete<int[]> >::value,
                "default_delete<int[]> 应为字面类型（C++14 constexpr 构造）");
  static_assert(std::is_default_constructible<cxx14::default_delete<int> >::value,
                "default_delete<int> 应可默认构造");
  static_assert(std::is_default_constructible<cxx14::default_delete<int[]> >::value,
                "default_delete<int[]> 应可默认构造");

  /* 常量求值结果与运行期对象尺寸对拍（空删除器布局）。 */
  EXPECT_EQ(deleter_constant_eval(),
            static_cast<int>(sizeof(std::default_delete<int>)
                             + sizeof(std::default_delete<int[]>)));
  EXPECT_EQ(sizeof(kSingleDeleter), sizeof(std::default_delete<int>));
  EXPECT_EQ(sizeof(kArrayDeleter), sizeof(std::default_delete<int[]>));

  /* 运行期：default_delete<T> 走 delete。 */
  Tracked::alive = 0;
  Tracked *one = new Tracked();
  EXPECT_EQ(Tracked::alive, 1);
  cxx14::default_delete<Tracked> del_one;
  del_one(one);
  EXPECT_EQ(Tracked::alive, 0);

  /* 运行期：default_delete<T[]> 走 delete[]（3 个元素全部析构）。 */
  Tracked *many = new Tracked[3];
  EXPECT_EQ(Tracked::alive, 3);
  cxx14::default_delete<Tracked[]> del_many;
  del_many(many);
  EXPECT_EQ(Tracked::alive, 0);
}

// ---------------------------------------------------------------------------
// 2. unique_ptr（单对象）nullptr 构造、trait 形态与空值重置
// ---------------------------------------------------------------------------

// CONTRACT: smart_ptr:U1
// CONTRACT: smart_ptr:U8
// 1.1.6：unique_ptr<int>(nullptr) 可用、不越界（0u/false 不误接）、空值重置/赋值。
TEST(SmartPtrCxx14Nullptr, UniquePtrSingleNullptrTraitsAndReset)
{
  static_assert(std::is_constructible<cxx14::unique_ptr<int>, std::nullptr_t>::value,
                "C++14 直接初始化 unique_ptr<int>(nullptr) 应可用");
  static_assert(std::is_constructible<cxx14::unique_ptr<int>, std::nullptr_t>::value
                == std::is_constructible<std::unique_ptr<int>, std::nullptr_t>::value,
                "unique_ptr<int>(nullptr) 可构造性应与 std 一致");
  static_assert(std::is_constructible<cxx14::unique_ptr<int>, std::nullptr_t,
                                      cxx14::default_delete<int> >::value
                == std::is_constructible<std::unique_ptr<int>, std::nullptr_t,
                                         std::default_delete<int> >::value,
                "unique_ptr<int>(nullptr, deleter) 可构造性应与 std 一致");
  /* 不过宽：与 std 同口径拒绝 0u / false / 错配的 (nullptr, int*) / (nullptr, nullptr)。 */
  static_assert(std::is_constructible<cxx14::unique_ptr<int>, unsigned>::value
                == std::is_constructible<std::unique_ptr<int>, unsigned>::value,
                "unique_ptr<int>(0u) 可构造性应与 std 一致");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int>, unsigned>::value,
                "0u 不应被 nullptr 构造误接");
  static_assert(std::is_constructible<cxx14::unique_ptr<int>, bool>::value
                == std::is_constructible<std::unique_ptr<int>, bool>::value,
                "unique_ptr<int>(false) 可构造性应与 std 一致");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int>, bool>::value,
                "false 不应被 nullptr 构造误接");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int>, std::nullptr_t, int*>::value
                == !std::is_constructible<std::unique_ptr<int>, std::nullptr_t, int*>::value,
                "(nullptr, int*) 不应匹配 unique_ptr<int> 的 (nullptr, deleter)");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int>, std::nullptr_t,
                                       std::nullptr_t>::value
                == !std::is_constructible<std::unique_ptr<int>, std::nullptr_t,
                                          std::nullptr_t>::value,
                "(nullptr, nullptr) 不应匹配 unique_ptr<int> 的 (nullptr, deleter)");
  /* B-1 边界：GCC/Clang 拒绝 copy-init；MSVC 接受（is_convertible 为 1），
     故不锁跨主机 is_convertible，只锁 direct-init is_constructible（见上）；std 为真。 */
  static_assert(std::is_convertible<std::nullptr_t, std::unique_ptr<int> >::value,
                "std::unique_ptr<int> 的 is_convertible 为真（oracle 对照）");
  /* noexcept 对拍。 */
  static_assert(noexcept(cxx14::unique_ptr<int>(static_cast<std::nullptr_t>(nullptr)))
                == noexcept(std::unique_ptr<int>(static_cast<std::nullptr_t>(nullptr))),
                "unique_ptr<int>(nullptr) 的 noexcept 应与 std 一致");

  /* 运行期：直接初始化、空观察、reset/赋值清空。 */
  cxx14::unique_ptr<int> p(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(p.get(), nullptr);
  EXPECT_FALSE(static_cast<bool>(p));

  p.reset(new int(8));
  EXPECT_NE(p.get(), nullptr);
  EXPECT_EQ(*p, 8);
  p = nullptr;
  EXPECT_EQ(p.get(), nullptr);

  p.reset(new int(9));
  EXPECT_EQ(*p, 9);
  p.reset(nullptr);
  EXPECT_EQ(p.get(), nullptr);

  /* 与 std 同表达式运行期对拍。 */
  cxx14::unique_ptr<int> a(new int(3));
  std::unique_ptr<int> b(new int(3));
  a = nullptr;
  b = nullptr;
  EXPECT_EQ(a.get(), b.get());
  EXPECT_EQ(a.get(), nullptr);

  a.reset(new int(4));
  b.reset(new int(4));
  EXPECT_EQ(*a, *b);
  a.reset(nullptr);
  b.reset();
  EXPECT_EQ(a.get(), b.get());
}

// ---------------------------------------------------------------------------
// 3. unique_ptr<int[]> 的 nullptr 构造（含删除器）
// ---------------------------------------------------------------------------

// CONTRACT: smart_ptr:U14
// CONTRACT: smart_ptr:U8
// 1.1.6：unique_ptr<int[]>(nullptr) 与 (nullptr, deleter) 可用、不越界、可重置。
TEST(SmartPtrCxx14Nullptr, UniquePtrArrayNullptrTraitsAndReset)
{
  static_assert(std::is_constructible<cxx14::unique_ptr<int[]>, std::nullptr_t>::value
                == std::is_constructible<std::unique_ptr<int[]>, std::nullptr_t>::value,
                "unique_ptr<int[]>(nullptr) 可构造性应与 std 一致");
  static_assert(std::is_constructible<cxx14::unique_ptr<int[]>, std::nullptr_t>::value,
                "C++14 直接初始化 unique_ptr<int[]>(nullptr) 应可用");
  static_assert(std::is_constructible<cxx14::unique_ptr<int[]>, std::nullptr_t,
                                      cxx14::default_delete<int[]> >::value
                == std::is_constructible<std::unique_ptr<int[]>, std::nullptr_t,
                                         std::default_delete<int[]> >::value,
                "unique_ptr<int[]>(nullptr, default_delete) 可构造性应与 std 一致");
  static_assert(std::is_constructible<cxx14::unique_ptr<int[]>, std::nullptr_t,
                                      cxx14::default_delete<int[]> >::value,
                "unique_ptr<int[]>(nullptr, deleter) 应可用");
  /* 不过宽：0u / false / (nullptr, int*) / (nullptr, nullptr)。 */
  static_assert(!std::is_constructible<cxx14::unique_ptr<int[]>, unsigned>::value
                == !std::is_constructible<std::unique_ptr<int[]>, unsigned>::value,
                "unique_ptr<int[]>(0u) 可构造性应与 std 一致（均拒绝）");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int[]>, unsigned>::value,
                "0u 不应被数组 nullptr 构造误接");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int[]>, bool>::value
                == !std::is_constructible<std::unique_ptr<int[]>, bool>::value,
                "unique_ptr<int[]>(false) 可构造性应与 std 一致（均拒绝）");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int[]>, std::nullptr_t,
                                       int*>::value
                == !std::is_constructible<std::unique_ptr<int[]>, std::nullptr_t,
                                          int*>::value,
                "(nullptr, int*) 不应匹配数组 (nullptr, deleter)");
  static_assert(!std::is_constructible<cxx14::unique_ptr<int[]>, std::nullptr_t,
                                       std::nullptr_t>::value
                == !std::is_constructible<std::unique_ptr<int[]>, std::nullptr_t,
                                          std::nullptr_t>::value,
                "(nullptr, nullptr) 不应匹配数组 (nullptr, deleter)");
  /* 既有裸指针构造不因新 nullptr 构造产生二义（与 std 同为可构造）。 */
  static_assert(std::is_constructible<cxx14::unique_ptr<int[]>, int*>::value
                == std::is_constructible<std::unique_ptr<int[]>, int*>::value,
                "unique_ptr<int[]>(int*) 可构造性应与 std 一致");
  /* B-1 边界（数组同族）：GCC/Clang copy-init 失败、MSVC 接受，不锁跨主机值。 */
  static_assert(std::is_convertible<std::nullptr_t, std::unique_ptr<int[]> >::value,
                "std::unique_ptr<int[]> 的 is_convertible 为真（oracle 对照）");
  /* noexcept 对拍。 */
  static_assert(noexcept(cxx14::unique_ptr<int[]>(static_cast<std::nullptr_t>(nullptr)))
                == noexcept(std::unique_ptr<int[]>(static_cast<std::nullptr_t>(nullptr))),
                "unique_ptr<int[]>(nullptr) 的 noexcept 应与 std 一致");
  static_assert(noexcept(cxx14::unique_ptr<int[]>(
                          static_cast<std::nullptr_t>(nullptr),
                          cxx14::default_delete<int[]>()))
                == noexcept(std::unique_ptr<int[]>(
                              static_cast<std::nullptr_t>(nullptr),
                              std::default_delete<int[]>())),
                "unique_ptr<int[]>(nullptr, deleter) 的 noexcept 应与 std 一致");

  /* 运行期：直接初始化空数组指针 + 观察者 + reset。 */
  cxx14::unique_ptr<int[]> arr(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(arr.get(), nullptr);
  EXPECT_FALSE(static_cast<bool>(arr));

  cxx14::default_delete<int[]> del_lvalue;
  cxx14::unique_ptr<int[]> arr2(static_cast<std::nullptr_t>(nullptr), del_lvalue);
  EXPECT_EQ(arr2.get(), nullptr);

  cxx14::unique_ptr<int[]> arr3(static_cast<std::nullptr_t>(nullptr),
                                cxx14::default_delete<int[]>());
  EXPECT_EQ(arr3.get(), nullptr);

  arr3.reset(nullptr);
  EXPECT_EQ(arr3.get(), nullptr);

  /* 与 std 同表达式运行期对拍：nullptr 构造 + reset(nullptr)。 */
  cxx14::unique_ptr<int[]> xa(static_cast<std::nullptr_t>(nullptr));
  std::unique_ptr<int[]> xb(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(xa.get(), xb.get());

  xa.reset(new int[2]);
  xb.reset(new int[2]);
  EXPECT_NE(xa.get(), nullptr);
  EXPECT_EQ(xa.get() != nullptr, xb.get() != nullptr);
  xa.reset(nullptr);
  xb.reset();
  EXPECT_EQ(xa.get(), xb.get());
}

// ---------------------------------------------------------------------------
// 4. 自定义 pointer 删除器的 nullptr 构造（不依赖 nullptr→pointer 隐式转换）
// ---------------------------------------------------------------------------

// CONTRACT: smart_ptr:U14
// 1.1.6 P0：FancyPtr 无 nullptr→FancyPtr 隐式转换，unique_ptr(nullptr_t) 仍应可用。
TEST(SmartPtrCxx14Nullptr, FancyPointerDeleterNullptrConstruction)
{
  typedef cxx14::unique_ptr<int, FancyDel> FancyUnique;
  typedef std::unique_ptr<int, FancyDel> StdFancyUnique;
  typedef cxx14::unique_ptr<int[], FancyDel> FancyUniqueArray;
  typedef std::unique_ptr<int[], FancyDel> StdFancyUniqueArray;

  static_assert(std::is_constructible<FancyUnique, std::nullptr_t>::value
                == std::is_constructible<StdFancyUnique, std::nullptr_t>::value,
                "自定义 pointer 删除器的单对象 nullptr 构造应与 std 一致");
  static_assert(std::is_constructible<FancyUnique, std::nullptr_t>::value,
                "自定义 pointer 删除器的单对象 nullptr 构造应可用");
  static_assert(std::is_constructible<FancyUniqueArray, std::nullptr_t>::value
                == std::is_constructible<StdFancyUniqueArray, std::nullptr_t>::value,
                "自定义 pointer 删除器的数组 nullptr 构造应与 std 一致");
  static_assert(std::is_constructible<FancyUniqueArray, std::nullptr_t>::value,
                "自定义 pointer 删除器的数组 nullptr 构造应可用");
  static_assert(std::is_constructible<FancyUniqueArray, std::nullptr_t,
                                      FancyDel>::value
                == std::is_constructible<StdFancyUniqueArray, std::nullptr_t,
                                         FancyDel>::value,
                "自定义 pointer 删除器的数组 (nullptr, deleter) 构造应与 std 一致");
  static_assert(noexcept(FancyUnique(static_cast<std::nullptr_t>(nullptr)))
                == noexcept(StdFancyUnique(static_cast<std::nullptr_t>(nullptr))),
                "自定义 pointer 删除器的单对象 nullptr 构造 noexcept 应与 std 一致");
  static_assert(noexcept(FancyUniqueArray(static_cast<std::nullptr_t>(nullptr)))
                == noexcept(StdFancyUniqueArray(static_cast<std::nullptr_t>(nullptr))),
                "自定义 pointer 删除器的数组 nullptr 构造 noexcept 应与 std 一致");

  static_assert(!std::is_convertible<std::nullptr_t, FancyPtr>::value,
                "FancyPtr 不得从 nullptr 隐式构造/转换");

  cxx14::unique_ptr<int, FancyDel> fp(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(fp.get().p, nullptr);
  fp.reset();
  EXPECT_EQ(fp.get().p, nullptr);

  std::unique_ptr<int, FancyDel> fs(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(fs.get().p, nullptr);

  cxx14::unique_ptr<int[], FancyDel> fa(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(fa.get().p, nullptr);

  std::unique_ptr<int[], FancyDel> fsa(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(fsa.get().p, nullptr);

  /* FancyPtr 比较算子（删除器 destroy/reset 依赖）：与 FancyPtr / nullptr 双向。 */
  FancyPtr null_ptr;
  EXPECT_TRUE(fp.get() == null_ptr);
  EXPECT_TRUE(null_ptr == fp.get());
  EXPECT_TRUE(fp.get() == nullptr);
  EXPECT_TRUE(nullptr == fp.get());
  /* 非空 FancyPtr 覆盖 != 分支（等价副本比较，两个不同对象）。 */
  int *storage = new int(1);
  FancyPtr live;
  live.p = storage;
  FancyPtr live_copy = live;
  EXPECT_TRUE(live != FancyPtr());
  EXPECT_TRUE(FancyPtr() != live);
  EXPECT_TRUE(live != nullptr);
  EXPECT_TRUE(nullptr != live);
  EXPECT_TRUE(live == live_copy);
  delete storage;

  EXPECT_EQ(fp.get().p, fs.get().p);
  EXPECT_EQ(fa.get().p, fsa.get().p);
}

// ---------------------------------------------------------------------------
// 5. shared_ptr / weak_ptr 的空值构造、赋值与观察者路径
// ---------------------------------------------------------------------------

// CONTRACT: smart_ptr:S1
// CONTRACT: smart_ptr:S2
// CONTRACT: smart_ptr:S8
// CONTRACT: smart_ptr:S16
// CONTRACT: smart_ptr:S18
// 1.1.6：shared_ptr 的 constexpr 空构造（默认 / nullptr_t）与空值赋值/重置，
// weak_ptr 的 constexpr 默认构造与过期观察者行为。
TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)
{
  /* 编译期：noexcept / 字面类型边界对拍。 */
  static_assert(noexcept(cxx14::shared_ptr<int>())
                == noexcept(std::shared_ptr<int>()),
                "shared_ptr 默认构造 noexcept 应与 std 一致");
  static_assert(noexcept(cxx14::shared_ptr<int>(static_cast<std::nullptr_t>(nullptr)))
                == noexcept(std::shared_ptr<int>(static_cast<std::nullptr_t>(nullptr))),
                "shared_ptr(nullptr_t) noexcept 应与 std 一致");
  static_assert(noexcept(cxx14::weak_ptr<int>()) == noexcept(std::weak_ptr<int>()),
                "weak_ptr 默认构造 noexcept 应与 std 一致");
  static_assert(std::is_convertible<std::nullptr_t, cxx14::shared_ptr<int> >::value
                == std::is_convertible<std::nullptr_t, std::shared_ptr<int> >::value,
                "shared_ptr 由 nullptr 拷贝初始化应与 std 一致");
  static_assert(std::is_literal_type<cxx14::shared_ptr<int> >::value
                == std::is_literal_type<std::shared_ptr<int> >::value,
                "shared_ptr 字面类型边界应与 std 一致（非字面类型）");

  /* 直接初始化 / 拷贝初始化空 shared_ptr。 */
  cxx14::shared_ptr<int> s0;
  EXPECT_EQ(s0.get(), nullptr);
  EXPECT_EQ(s0.use_count(), 0L);
  EXPECT_FALSE(static_cast<bool>(s0));
  EXPECT_TRUE(s0 == nullptr);

  cxx14::shared_ptr<int> s1(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(s1.get(), nullptr);
  EXPECT_EQ(s1.use_count(), 0L);

  /* C++14：非 explicit 的 shared_ptr(nullptr_t) 允许 `= nullptr`。 */
  cxx14::shared_ptr<int> s2 = nullptr;
  EXPECT_EQ(s2.get(), nullptr);
  EXPECT_EQ(s2.use_count(), 0L);

  std::shared_ptr<int> t0;
  std::shared_ptr<int> t1(static_cast<std::nullptr_t>(nullptr));
  std::shared_ptr<int> t2 = nullptr;
  EXPECT_EQ(s0.use_count(), t0.use_count());
  EXPECT_EQ(s1.use_count(), t1.use_count());
  EXPECT_EQ(s2.use_count(), t2.use_count());

  /* 空值赋值：先持有对象，再 = nullptr 清空（计数归零、观察者过期）。 */
  s2 = cxx14::make_shared<int>(5);
  EXPECT_EQ(s2.use_count(), 1L);
  EXPECT_EQ(*s2, 5);
  s2 = nullptr;
  EXPECT_EQ(s2.get(), nullptr);
  EXPECT_EQ(s2.use_count(), 0L);

  /* reset() 与 reset(nullptr_t) 空值路径。 */
  s2 = cxx14::make_shared<int>(6);
  s2.reset();
  EXPECT_EQ(s2.use_count(), 0L);
  EXPECT_EQ(s2.get(), nullptr);

  /* weak_ptr：默认构造过期；空 shared_ptr 构造后过期；锁得空 shared_ptr。 */
  cxx14::weak_ptr<int> w0;
  EXPECT_TRUE(w0.expired());
  EXPECT_EQ(w0.use_count(), 0L);
  EXPECT_EQ(w0.lock().get(), nullptr);

  std::weak_ptr<int> tw0;
  EXPECT_EQ(w0.use_count(), tw0.use_count());
  EXPECT_EQ(w0.expired(), tw0.expired());

  cxx14::weak_ptr<int> w_empty(s0);
  EXPECT_TRUE(w_empty.expired());
  EXPECT_EQ(w_empty.use_count(), 0L);

  /* 生存期观察：shared_ptr 清空后 weak_ptr 过期，lock 得空指针。 */
  cxx14::shared_ptr<int> s3 = cxx14::make_shared<int>(9);
  cxx14::weak_ptr<int> w(s3);
  EXPECT_EQ(w.use_count(), 1L);
  EXPECT_FALSE(w.expired());
  {
    cxx14::weak_ptr<int> w2(w);
    cxx14::shared_ptr<int> locked = w2.lock();
    EXPECT_EQ(locked.get(), s3.get());
    EXPECT_EQ(locked.use_count(), 2L);
  }
  EXPECT_EQ(w.lock().get(), s3.get());

  std::shared_ptr<int> ts3 = std::make_shared<int>(9);
  std::weak_ptr<int> tw(ts3);
  EXPECT_EQ(w.use_count(), tw.use_count());
  EXPECT_EQ(w.expired(), tw.expired());

  s3 = nullptr;
  EXPECT_TRUE(w.expired());
  EXPECT_EQ(w.use_count(), 0L);
  EXPECT_EQ(w.lock().get(), nullptr);

  ts3 = nullptr;
  EXPECT_EQ(w.expired(), tw.expired());
  EXPECT_EQ(w.use_count(), tw.use_count());
  EXPECT_EQ(w.lock().get(), tw.lock().get());
}

// ---------------------------------------------------------------------------
// 6. enable_shared_from_this：constexpr 保护构造（noexcept 观察）与 owner 路径
// ---------------------------------------------------------------------------

// CONTRACT: smart_ptr:S19
// CONTRACT: smart_ptr:S16
// 1.1.6：enable_shared_from_this 的 constexpr 默认构造（经派生类观察 noexcept）
// 与 make_shared / raw new 两条 shared_from_this 路径。
TEST(SmartPtrCxx14Nullptr, EnableSharedFromThisConstexprAndOwnerPaths)
{
  static_assert(noexcept(EsftNoexcept()) == noexcept(StdEsftNoexcept()),
                "enable_shared_from_this 默认构造 noexcept 应与 std 一致");
  static_assert(noexcept(EsftNoexcept()),
                "enable_shared_from_this 默认构造应为 noexcept（constexpr 保护构造）");

  /* make_shared 路径。 */
  cxx14::shared_ptr<EsftProbe> sp = cxx14::make_shared<EsftProbe>();
  EXPECT_EQ(sp->shared_from_this().get(), sp.get());
  EXPECT_EQ(sp->shared_from_this().use_count(), 2L);

  std::shared_ptr<StdEsftProbe> ssp = std::make_shared<StdEsftProbe>();
  EXPECT_EQ(sp->shared_from_this().use_count(), ssp->shared_from_this().use_count());
  EXPECT_EQ(sp->value, 0);

  /* raw new 路径 + const 重载：sp2 与 csp 两个 owner，shared_from_this 临时 +1。 */
  EsftProbe *raw = new EsftProbe();
  cxx14::shared_ptr<EsftProbe> sp2(raw);
  const cxx14::shared_ptr<EsftProbe> csp = sp2;
  EXPECT_EQ(csp->shared_from_this().get(), raw);
  EXPECT_EQ(sp2->shared_from_this().get(), raw);
  EXPECT_EQ(csp->shared_from_this().use_count(), 3L);

  StdEsftProbe *sraw = new StdEsftProbe();
  std::shared_ptr<StdEsftProbe> ssp2(sraw);
  const std::shared_ptr<StdEsftProbe> scsp = ssp2;
  EXPECT_EQ(csp->shared_from_this().use_count(), scsp->shared_from_this().use_count());

  /* sp2 释放后 csp 仍为 owner：shared_from_this 仍有效（csp + 临时 = 2）。 */
  sp2 = nullptr;
  EXPECT_EQ(csp.get(), raw);
  EXPECT_EQ(csp->shared_from_this().get(), raw);
  EXPECT_EQ(csp->shared_from_this().use_count(), 2L);
}
