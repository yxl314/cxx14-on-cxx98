// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// memory 模块 1.1.4「explicit / safe-bool / 隐式转换 / move-only」回归测试。
//
// 覆盖：
//   1. allocator_arg_t：explicit 默认构造（无 int 隐式/直构转换）、拷贝/空类/
//      标准布局/不抛默认构造；allocator_arg 对象 const 地址可用；
//   2. allocator / allocator<void> / new_allocator 转换边界：异型 allocator
//      非 explicit 转换（allocator<long> = allocator<int>、allocator<int> =
//      allocator<void>），allocator<void> 无来自 allocator<T> 的转换；值→
//      allocator 拒绝；allocator 派生自 new_allocator（GCC 6.4 模型）；
//      address/max_size/allocate/construct/destroy 成员可用；
//   3. uses_allocator trait 矩阵（15 组：异型/void 分配器、const&/&、cv 限定 T、
//      无/私有 allocator_type、new_allocator）；
//   4. allocator_traits：类型族/传播 trait/is_always_equal 对拍；allocator<void>
//      的 construct/destroy/soccc 与 allocate 拒绝；MinAlloc 回退 max_size =
//      SIZE_MAX/sizeof(value_type)；FancyAlloc 花式指针派生；tag-move-only
//      分配器可用；construct 不做 uses-allocator 注入（与 std 一致：UA(int)）；
//      1.1.4 P0 回归：`allocator_traits<allocator<void>>::max_size` 在 C++14 应
//      ill-formed，修前因 GNU sizeof(void) 扩展在默认档静默编译，修后硬错
//      （负向证据见 docs/验证/1.1.4/memory.md §3 与桌面探针；正测试只固化非 void
//      回退值）；
//   5. pointer_traits / align / addressof：pointer_to 的返回与隐式转换、
//      rebind::other、cv void；align 对齐/空间扣减/0 返回；函数指针类型；
//   6. pointer_safety 载体边界（B）：枚举值 0/1/2、比较/switch/static_cast<int>、
//      get_pointer_safety、4 个钩子；B 断言（向 int/bool 隐式泄漏、int→包装
//      不可隐式/直构、默认构造 relaxed）；`static_cast<pointer_safety>(int)`
//      在 C++98 载体下不可用（explicit int 构造与 direct-init 不可区分，见报告）；
//      safe-bool：memory 模块无 safe-bool 类型（allocator/allocator_arg_t 向
//      bool 不可转；integral_constant 系 trait 的 bool 转换与 std 一致）。
//
// 参考：C++14 [allocator.requirements]/[allocator.traits]/[pointer.traits]/
// [util.dynamic.safety]/[ptr.align]；vendored GCC 6.4 与 GCC 15 std 双 oracle。
//
// 契约行：memory #1/#9/#12/#17/#26/#45 等；只包含公开聚合头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cstddef>
#include <limits>
#include <new>

#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

/* uses_allocator 探测用类型。 */
struct UsesHolder
{
  typedef cxx14::allocator<int> allocator_type;
};

struct UsesHolderLong
{
  typedef cxx14::allocator<long> allocator_type;
};

struct NoAllocatorType
{
};

/* allocator_traits::construct 的 uses-allocator 探测类型（std 同：construct
   不注入 allocator，只按传入实参选构造器）。 */
struct UaProbe
{
  typedef cxx14::allocator<int> allocator_type;
  int which;
  explicit UaProbe(int) : which(1) { }
  UaProbe(cxx14::allocator_arg_t, allocator_type, int) : which(2) { }
  UaProbe(int, allocator_type) : which(3) { }
};

/* 空构造/析构计数类型（验证 allocator_traits<allocator<void>> 的 construct/destroy）。 */
struct DtorProbe
{
  static int destroyed;
  DtorProbe() { }
  ~DtorProbe() { ++destroyed; }
};
int DtorProbe::destroyed = 0;

/* 最小分配器：仅 value_type + allocate/deallocate，max_size 走 traits 回退。 */
struct MinAlloc
{
  typedef int value_type;
  int *allocate(std::size_t __n)
  {
    return static_cast<int *>(::operator new(__n * sizeof(int)));
  }
  void deallocate(int *__p, std::size_t)
  {
    ::operator delete(__p);
  }
};

/* 花式指针分配器：pointer 族全为 FancyPtr，验证 traits 成员优先与派生。 */
struct FancyPtr
{
  typedef int element_type;
  typedef long difference_type;
  int *p;
  template <typename U>
  struct rebind
  {
    typedef FancyPtr other;
  };
  static FancyPtr pointer_to(int &__r)
  {
    FancyPtr __f;
    __f.p = &__r;
    return __f;
  }
};

struct FancyAlloc
{
  typedef int value_type;
  typedef FancyPtr pointer;
  typedef FancyPtr const_pointer;
  typedef FancyPtr void_pointer;
  typedef FancyPtr const_void_pointer;
  typedef long difference_type;
  typedef unsigned long size_type;
  pointer allocate(size_type);
  void deallocate(pointer, size_type);
};

/* 无成员 max_size / 无数据（is_empty）的分配器；copy 私有、仅 tag 移动：
   C++14 的 move-only 分配器在 cxx14 下用 tag 载体表达（不要求 traits 复制它）。 */
struct MoveOnlyAlloc
{
  typedef int value_type;
  MoveOnlyAlloc() { }
  MoveOnlyAlloc(const cxx14::tag<MoveOnlyAlloc> &) { }
  int *allocate(std::size_t __n)
  {
    static int storage[4];
    (void)__n;
    return storage;
  }
  void deallocate(int *, std::size_t) { }

private:
  MoveOnlyAlloc(const MoveOnlyAlloc &);
};

/* 重载 operator& 的类型（addressof 需绕过）。 */
struct OverloadedAddr
{
  int value;
  int *operator&() { return 0; }
  const int *operator&() const { return 0; }
};

/* 供 align 使用的缓冲区（对齐到 long double，覆盖常见最大对齐）。 */
union AlignBuf
{
  long double ld;
  char bytes[64];
};

} // namespace

// ---- allocator_arg_t / allocator_arg ----
TEST(MemoryExplicit, AllocatorArgTagConversions)
{
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_default_constructible<
                         cxx14::allocator_arg_t>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_nothrow_default_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::allocator_arg_t, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<bool, cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t &,
                                           cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t,
                                           cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_empty<cxx14::allocator_arg_t>::value));
  CXX14_EXPECT_TRAIT_TRUE((bool)(cxx14::is_standard_layout<
                         cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t, bool>::value));

  /* 公开对象与 explicit 默认构造：只可直构/拷贝构造，不可从整数隐式/直构。 */
  cxx14::allocator_arg_t a;
  cxx14::allocator_arg_t b = cxx14::allocator_arg;
  cxx14::allocator_arg_t c(cxx14::allocator_arg);
  cxx14::allocator_arg_t d(a);
  (void)b;
  (void)c;
  (void)d;
  const cxx14::allocator_arg_t *p = &cxx14::allocator_arg;
  EXPECT_TRUE(p == &cxx14::allocator_arg);
}

// ---- allocator / allocator<void> / new_allocator 转换 ----
TEST(MemoryExplicit, AllocatorAndNewAllocatorConversions)
{
  /* 异型 allocator 非 explicit 转换（std 同）。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator<int>,
                                           cxx14::allocator<long> >::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::allocator<long>,
                                             cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator<void>,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<cxx14::allocator<int>,
                                             cxx14::allocator<void> >::value));
  /* allocator<void> 无来自 allocator<T> 的转换（std 同）。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator<int>,
                                            cxx14::allocator<void> >::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::allocator<void>,
                                              cxx14::allocator<int> >::value));
  /* 值→allocator 无隐式/直构（copy ctor 语义使 `= 1` 拒绝；无 int 构造）。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::allocator<int>, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::allocator<void> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int,
                                            cxx14::new_allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::new_allocator<int>,
                                              int>::value));

  /* new_allocator 异型转换（GCC 6.4 __gnu_cxx::new_allocator 模型）。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::new_allocator<int>,
                                           cxx14::new_allocator<long> >::value));
  /* allocator 公开派生自 new_allocator（GCC 6.4 模型；GCC 15 改为内部
     __new_allocator，oracle 差异见报告）：派生→基类隐式转换可用，反向不可。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator<int>,
                                           cxx14::new_allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::new_allocator<int>,
                                            cxx14::allocator<int> >::value));

  /* 拷贝/移动可用（memory 模块无 move-only 公开类型；std 同为可拷贝）。 */
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_move_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::allocator<void> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::new_allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<cxx14::allocator<int> >::value));

  /* 运行期转换与相等语义。 */
  cxx14::allocator<long> al = cxx14::allocator<int>();
  EXPECT_TRUE(al == cxx14::allocator<long>());
  cxx14::allocator<int> ai = cxx14::allocator<void>();
  EXPECT_TRUE(ai == cxx14::allocator<int>());
  cxx14::new_allocator<long> nl = cxx14::new_allocator<int>();
  EXPECT_TRUE(nl == cxx14::new_allocator<long>());
  cxx14::allocator<int> a;
  cxx14::new_allocator<int> na = a; /* 派生→基类转换 */
  EXPECT_TRUE(na == cxx14::new_allocator<int>());
  EXPECT_TRUE(a == na);
  cxx14::allocator<int> b;
  cxx14::allocator<long> c;
  EXPECT_TRUE(b == c);
  EXPECT_FALSE(b != c);

  /* allocator 成员函数（C++14 保留 address/max_size/construct/destroy）。 */
  int x = 0;
  int *px = a.address(x);
  const int cx = 0;
  const int *pcx = a.address(cx);
  EXPECT_TRUE(px == &x);
  EXPECT_TRUE(pcx == &cx);
  EXPECT_TRUE(a.max_size() > 0u);
  int *p = a.allocate(1);
  a.construct(p, 7);
  EXPECT_EQ(7, *p);
  a.destroy(p);
  a.deallocate(p, 1);
  cxx14::new_allocator<int> n;
  EXPECT_TRUE(n.max_size() > 0u);
  int *np = n.allocate(1);
  n.construct(np, 9);
  EXPECT_EQ(9, *np);
  n.destroy(np);
  n.deallocate(np, 1);
}

// ---- uses_allocator trait 矩阵 ----
TEST(MemoryExplicit, UsesAllocatorTraitMatrix)
{
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolder,
                                           cxx14::allocator<long> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolderLong,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<UsesHolder,
                                           cxx14::allocator<void> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<
                         UsesHolder, const cxx14::allocator<int> &>::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<
                         UsesHolder, cxx14::allocator<int> &>::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<const UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<volatile UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::uses_allocator<const volatile UsesHolder,
                                           cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<UsesHolder, int>::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<int,
                                            cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<cxx14::allocator<int>,
                                            cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<NoAllocatorType,
                                            cxx14::allocator<int> >::value));
  EXPECT_FALSE((bool)(cxx14::uses_allocator<UsesHolder,
                                            cxx14::new_allocator<int> >::value));
}

// 辅助：为 UaProbe 分配一个对象（避免在 TEST 内写长类型）。
namespace
{
UaProbe *at_ua_alloc(cxx14::allocator<UaProbe> &__a)
{
  return cxx14::allocator_traits<cxx14::allocator<UaProbe> >::allocate(__a, 1);
}
} // namespace

// ---- allocator_traits：类型/传播/回退/构造 ----
TEST(MemoryExplicit, AllocatorTraitsTypesAndConversions)
{
  typedef cxx14::allocator_traits<cxx14::allocator<int> > at_int;
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::value_type, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::allocator_type,
                                    cxx14::allocator<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::pointer, int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::const_pointer, const int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::void_pointer, void *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::const_void_pointer,
                                    const void *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::difference_type,
                                    std::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_int::size_type,
                                    std::size_t>::value));
  EXPECT_FALSE((bool)(at_int::propagate_on_container_copy_assignment::value));
  EXPECT_TRUE((bool)(at_int::propagate_on_container_move_assignment::value));
  EXPECT_FALSE((bool)(at_int::propagate_on_container_swap::value));
  EXPECT_TRUE((bool)(at_int::is_always_equal::value));
  EXPECT_TRUE(at_int::is_always_equal()); /* integral_constant::operator()（C++14 同） */
  EXPECT_TRUE((bool)(cxx14::is_convertible<at_int::is_always_equal,
                                           bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::uses_allocator<UsesHolder,
                                               cxx14::allocator<int> >,
                         bool>::value));

  /* rebind_traits<U> 成员等价（C++98 载体：嵌套类继承，契约 #17 B）。 */
  EXPECT_TRUE((bool)(cxx14::is_same<
                         at_int::rebind_traits<long>::pointer, long *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         at_int::rebind_traits<long>::value_type, long>::value));
  cxx14::allocator<int> a;
  EXPECT_EQ(a.max_size(), at_int::max_size(a));

  /* allocator<void>：construct/destroy/soccc 可用；allocate 不可用（std 同）。 */
  typedef cxx14::allocator_traits<cxx14::allocator<void> > at_void;
  EXPECT_TRUE((bool)(cxx14::is_same<at_void::value_type, void>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_void::pointer, void *>::value));
  cxx14::allocator<void> av;
  cxx14::allocator<void> av2 = at_void::select_on_container_copy_construction(av);
  (void)av2;
  char raw[sizeof(DtorProbe)];
  DtorProbe *dp = reinterpret_cast<DtorProbe *>(raw);
  int before = DtorProbe::destroyed;
  at_void::construct(av, dp);
  at_void::destroy(av, dp);
  EXPECT_EQ(before + 1, DtorProbe::destroyed);

  /* 最小分配器回退：max_size = numeric_limits<size_type>::max()/sizeof(value_type)；
     pointer/difference/pocca/iae 派生与 std 一致。 */
  typedef cxx14::allocator_traits<MinAlloc> at_min;
  EXPECT_TRUE((bool)(cxx14::is_same<at_min::pointer, int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_min::difference_type,
                                    std::ptrdiff_t>::value));
  EXPECT_FALSE((bool)(at_min::propagate_on_container_copy_assignment::value));
  EXPECT_TRUE((bool)(at_min::is_always_equal::value)); /* 空类 */
  MinAlloc m;
  const std::size_t expected_max =
      (std::numeric_limits<std::size_t>::max)() / sizeof(int);
  EXPECT_EQ(expected_max, at_min::max_size(m));
  int *mp = at_min::allocate(m, 1);
  at_min::construct(m, mp, 5);
  EXPECT_EQ(5, *mp);
  at_min::destroy(m, mp);
  at_min::deallocate(m, mp, 1);

  /* 花式指针分配器：成员优先，const/void 族经 pointer_traits 派生为 FancyPtr。 */
  typedef cxx14::allocator_traits<FancyAlloc> at_fancy;
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::pointer, FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::const_pointer, FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::void_pointer, FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::const_void_pointer,
                                    FancyPtr>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::difference_type, long>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_fancy::size_type,
                                    unsigned long>::value));

  /* construct 不做 uses-allocator 注入：单实参选 UA(int)（which=1）；显式传
     allocator 选 UA(int, alloc)（which=3）；与 std 行为一致。 */
  cxx14::allocator<UaProbe> ua_alloc;
  UaProbe *up = at_ua_alloc(ua_alloc);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::construct(
      ua_alloc, up, 42);
  EXPECT_EQ(1, up->which);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::destroy(ua_alloc, up);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::construct(
      ua_alloc, up, 42, ua_alloc);
  EXPECT_EQ(3, up->which);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::destroy(ua_alloc, up);
  cxx14::allocator_traits<cxx14::allocator<UaProbe> >::deallocate(
      ua_alloc, up, 1);

  /* tag-move-only 分配器（copy 私有）经 traits 使用：空类 is_always_equal=true、
     allocate/construct/destroy 回退可用。 */
  typedef cxx14::allocator_traits<MoveOnlyAlloc> at_mo;
  EXPECT_TRUE((bool)(at_mo::is_always_equal::value));
  EXPECT_TRUE((bool)(cxx14::is_same<at_mo::pointer, int *>::value));
  MoveOnlyAlloc mo;
  int *mop = at_mo::allocate(mo, 1);
  at_mo::construct(mo, mop, 8);
  EXPECT_EQ(8, *mop);
  at_mo::destroy(mo, mop);
  at_mo::deallocate(mo, mop, 1);

  /* P0 回归（负向，见报告 §3）：`allocator_traits<allocator<void>>::max_size(a)`
     在 C++14 应 ill-formed；1.1.3 因 GNU sizeof(void) 扩展默认档可编译，1.1.4
     改为对 void 硬错（本正测试不调用它；负向探针 vmaxv.cpp 验证编译失败）。 */
}

// ---- pointer_traits / align / addressof ----
TEST(MemoryExplicit, PointerTraitsAlignAndAddressof)
{
  /* pointer_traits<T*>：pointer_to 返回 T*，可隐式转 const T* 与 void*。 */
  int x = 0;
  int *p = cxx14::pointer_traits<int *>::pointer_to(x);
  const int *cp = cxx14::pointer_traits<int *>::pointer_to(x);
  void *vp = cxx14::pointer_traits<int *>::pointer_to(x);
  EXPECT_TRUE(p == &x);
  EXPECT_TRUE(cp == &x);
  EXPECT_TRUE(vp == &x);
  const int cx = 0;
  const int *ccp = cxx14::pointer_traits<const int *>::pointer_to(cx);
  EXPECT_TRUE(ccp == &cx);
  volatile int vx = 0;
  volatile int *vvp = cxx14::pointer_traits<volatile int *>::pointer_to(vx);
  EXPECT_TRUE(vvp == &vx);
  const volatile int cvx = 0;
  const volatile int *cvvp =
      cxx14::pointer_traits<const volatile int *>::pointer_to(cvx);
  EXPECT_TRUE(cvvp == &cvx);

  /* rebind::other / 成员类型（C++98 载体，契约 #26 B）。 */
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<int *>::rebind<const int>::other,
                         const int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<void *>::rebind<int>::other,
                         int *>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<int *>::element_type, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<const void *>::element_type,
                         const void>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<int *>::difference_type,
                         std::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<FancyPtr>::element_type,
                         int>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                         cxx14::pointer_traits<FancyPtr>::difference_type,
                         long>::value));
  FancyPtr fp = cxx14::pointer_traits<FancyPtr>::pointer_to(x);
  EXPECT_TRUE(fp.p == &x);

  /* align：对齐、空间扣减、非法对齐/空间不足返回 0。 */
  AlignBuf buf;
  void *base = &buf;
  std::size_t space = sizeof(buf);
  void *aligned = cxx14::align(8, 4, base, space);
  EXPECT_TRUE(aligned != 0);
  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(aligned) % 8u);
  EXPECT_TRUE(base == aligned);
  EXPECT_TRUE(space <= sizeof(buf));
  void *bad = cxx14::align(3, 4, base, space); /* 非 2 的幂 → 0（UB 边界） */
  EXPECT_TRUE(bad == 0);
  std::size_t small = 1;
  void *smallp = &buf;
  EXPECT_TRUE(cxx14::align(8, 4, smallp, small) == 0);
  std::size_t zero = 0;
  void *zerop = &buf;
  EXPECT_TRUE(cxx14::align(1, 0, zerop, zero) == &buf);

  /* 函数指针类型（与 std 签名一致；noexcept 非 C++14 函数类型一部分）。 */
  void *(*fp_align)(std::size_t, std::size_t, void *&, std::size_t &) =
      &cxx14::align;
  int *(*fp_addr)(int &) = &cxx14::addressof<int>;
  cxx14::pointer_safety (*fp_ps)() = &cxx14::get_pointer_safety;
  void (*fp_decl)(void *) = &cxx14::declare_reachable;
  int *(*fp_undecl)(int *) = &cxx14::undeclare_reachable<int>;
  void (*fp_noptr)(char *, std::size_t) = &cxx14::declare_no_pointers;
  EXPECT_TRUE(fp_align == &cxx14::align);
  EXPECT_TRUE(fp_addr ==
      static_cast<int *(*)(int &)>(&cxx14::addressof<int>));
  EXPECT_TRUE(fp_ps == &cxx14::get_pointer_safety);
  EXPECT_TRUE(fp_decl == &cxx14::declare_reachable);
  EXPECT_TRUE(fp_undecl ==
      static_cast<int *(*)(int *)>(&cxx14::undeclare_reachable<int>));
  EXPECT_TRUE(fp_noptr == &cxx14::declare_no_pointers);

  /* addressof：绕过重载 operator&，保持 cv 归属。 */
  OverloadedAddr oa;
  oa.value = 5;
  EXPECT_TRUE((&oa) == 0); /* 重载 operator& 返回 0 */
  OverloadedAddr *ap = cxx14::addressof(oa);
  EXPECT_TRUE(ap != 0);
  EXPECT_EQ(5, ap->value);
  const OverloadedAddr coa = oa;
  EXPECT_TRUE((&coa) == 0);
  const OverloadedAddr *cap = cxx14::addressof(coa);
  EXPECT_TRUE(cap != 0);
  EXPECT_EQ(5, cap->value);
  volatile int vi = 0;
  volatile int *vip = cxx14::addressof(vi);
  EXPECT_TRUE(vip == &vi);
  const volatile int cvi = 0;
  const volatile int *cvip = cxx14::addressof(cvi);
  EXPECT_TRUE(cvip == &cvi);
}

// ---- pointer_safety 载体边界 + safe-bool / move-only 收口 ----
TEST(MemoryExplicit, PointerSafetyCarrierAndSafeBoolBoundaries)
{
  /* 枚举值 0/1/2、比较、switch、static_cast<int>、get_pointer_safety。 */
  cxx14::pointer_safety relaxed = cxx14::pointer_safety::relaxed;
  cxx14::pointer_safety preferred = cxx14::pointer_safety::preferred;
  cxx14::pointer_safety strict = cxx14::pointer_safety::strict;
  EXPECT_EQ(0, static_cast<int>(relaxed));
  EXPECT_EQ(1, static_cast<int>(preferred));
  EXPECT_EQ(2, static_cast<int>(strict));
  EXPECT_TRUE(relaxed == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::relaxed == relaxed);
  EXPECT_TRUE(relaxed != strict);
  EXPECT_TRUE(relaxed < strict);
  int seen = 0;
  switch (preferred)
    {
    case cxx14::pointer_safety::preferred:
      seen = 1;
      break;
    default:
      break;
    }
  EXPECT_EQ(1, seen);
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);
  cxx14::pointer_safety copy = strict;
  EXPECT_TRUE(copy == strict);

  /* 默认构造 = relaxed（契约 #45 已登记载体差异）。 */
  cxx14::pointer_safety def;
  EXPECT_TRUE(def == cxx14::pointer_safety::relaxed);

  /* 钩子：declare_reachable/declare_no_pointers 空操作；undeclare_reachable
     返回原指针。 */
  int obj = 0;
  char region[4] = { 0, 0, 0, 0 };
  cxx14::declare_reachable(&obj);
  EXPECT_TRUE(cxx14::undeclare_reachable(&obj) == &obj);
  const int cobj = 0;
  EXPECT_TRUE(cxx14::undeclare_reachable(&cobj) == &cobj);
  cxx14::declare_no_pointers(region, sizeof(region));
  cxx14::undeclare_no_pointers(region, sizeof(region));

  /* B 载体断言（std scoped enum 为 0；契约 #45 登记）：向 int/bool 隐式泄漏；
     int→包装不可隐式转换也不可直构；`static_cast<pointer_safety>(int)` 在
     C++98 载体下不可用（explicit int 构造会同时放行 std 禁止的 direct-init
     `pointer_safety p(1)`，C++98 无法区分 → 保留 gap 并登记 B）。 */
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::pointer_safety, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::pointer_safety, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::pointer_safety>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::pointer_safety, int>::value));

  /* safe-bool：memory 模块无 safe-bool 类型；allocator/allocator_arg_t 向 bool
     不可转（std 同）；integral_constant 系 trait 的 bool 转换与 std 一致。 */
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator<int>, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator<void>, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal,
                         bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::uses_allocator<UsesHolder,
                                               cxx14::allocator<int> >,
                         bool>::value));
  /* memory 模块公开类型均可拷贝（无 move-only 反转）：allocator 族、tag、
     pointer_safety 的 copy trait 全 1（std 同）。 */
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::pointer_safety>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::new_allocator<int> >::value));
}
