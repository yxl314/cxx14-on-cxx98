// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include <cxx14/memory/memory.hpp>

namespace
{

struct UsesAlloc
{
  typedef cxx14::allocator<int> allocator_type;
};

struct NoAlloc
{
};

struct UsesStdAlloc
{
  typedef ::std::allocator<int> allocator_type;
};

struct TrackedPtr
{
  typedef int element_type;
  typedef long difference_type;
  int* p;

  static TrackedPtr pointer_to(int& r)
  {
    TrackedPtr t = { &r };
    return t;
  }
};

struct FinalAlloc final
{
  typedef int value_type;
  typedef value_type* pointer;
  typedef const value_type* const_pointer;
  typedef value_type& reference;
  typedef const value_type& const_reference;
  typedef ::std::size_t size_type;
  typedef ::std::ptrdiff_t difference_type;

  template<typename U>
  struct rebind
  {
    typedef FinalAlloc other;
  };

  FinalAlloc() { }

  pointer allocate(size_type n)
  {
    return static_cast<pointer>(::operator new(n * sizeof(value_type)));
  }

  void deallocate(pointer p, size_type)
  {
    ::operator delete(p);
  }
};

template<typename T>
struct MinimalAlloc
{
  typedef T value_type;

  T* allocate(::std::size_t n)
  {
    return static_cast<T*>(::operator new(n * sizeof(T)));
  }

  void deallocate(T* p, ::std::size_t)
  {
    ::operator delete(p);
  }
};

static_assert(std::is_trivial<cxx14::allocator_arg_t>::value,
              "C++11+ 应显式 default 默认构造，allocator_arg_t 为 trivial");
static_assert(std::is_trivial<cxx14::allocator_arg_t>::value
                == std::is_trivial<std::allocator_arg_t>::value,
              "allocator_arg_t 的 trivial 判定须与 std 一致");
static_assert(std::is_trivially_default_constructible<cxx14::allocator_arg_t>::value,
              "allocator_arg_t 默认构造应平凡（= default）");
static_assert(std::is_trivially_default_constructible<cxx14::allocator_arg_t>::value
                == std::is_trivially_default_constructible<std::allocator_arg_t>::value,
              "trivially_default_constructible 须与 std 一致");
static_assert(std::is_pod<cxx14::allocator_arg_t>::value,
              "allocator_arg_t 应满足 POD（trivial + standard-layout）");
static_assert(std::is_pod<cxx14::allocator_arg_t>::value
                == std::is_pod<std::allocator_arg_t>::value,
              "POD 判定须与 std 一致");
static_assert(std::is_trivially_copy_constructible<cxx14::allocator_arg_t>::value
                == std::is_trivially_copy_constructible<std::allocator_arg_t>::value,
              "trivially_copy_constructible 须与 std 一致");
static_assert(std::is_trivially_move_constructible<cxx14::allocator_arg_t>::value
                == std::is_trivially_move_constructible<std::allocator_arg_t>::value,
              "trivially_move_constructible 须与 std 一致");
static_assert(std::is_trivially_copy_assignable<cxx14::allocator_arg_t>::value
                == std::is_trivially_copy_assignable<std::allocator_arg_t>::value,
              "trivially_copy_assignable 须与 std 一致");
static_assert(std::is_trivially_move_assignable<cxx14::allocator_arg_t>::value
                == std::is_trivially_move_assignable<std::allocator_arg_t>::value,
              "trivially_move_assignable 须与 std 一致");
static_assert(std::is_trivially_destructible<cxx14::allocator_arg_t>::value
                == std::is_trivially_destructible<std::allocator_arg_t>::value,
              "trivially_destructible 须与 std 一致");
static_assert(std::is_standard_layout<cxx14::allocator_arg_t>::value
                == std::is_standard_layout<std::allocator_arg_t>::value,
              "standard_layout 须与 std 一致");
static_assert(std::is_empty<cxx14::allocator_arg_t>::value
                == std::is_empty<std::allocator_arg_t>::value,
              "empty 须与 std 一致");
static_assert(std::is_literal_type<cxx14::allocator_arg_t>::value
                == std::is_literal_type<std::allocator_arg_t>::value,
              "literal 须与 std 一致（1.1.6 已锁）");
static_assert(std::is_nothrow_default_constructible<cxx14::allocator_arg_t>::value,
              "allocator_arg_t 默认构造不抛");
static_assert(sizeof(cxx14::allocator_arg_t) == sizeof(std::allocator_arg_t),
              "sizeof 须与 std 一致");
static_assert(alignof(cxx14::allocator_arg_t) == alignof(std::allocator_arg_t),
              "alignof 须与 std 一致");

static_assert(std::is_constructible<cxx14::allocator_arg_t>::value,
              "allocator_arg_t 可默认构造");
static_assert(std::is_default_constructible<cxx14::allocator_arg_t>::value,
              "is_default_constructible 为真");
static_assert(!std::is_convertible<int, cxx14::allocator_arg_t>::value,
              "int 不得隐式转换到 allocator_arg_t");
static_assert(!std::is_convertible<bool, cxx14::allocator_arg_t>::value,
              "bool 不得隐式转换到 allocator_arg_t");
static_assert(!std::is_constructible<cxx14::allocator_arg_t, int>::value,
              "int 不得直接构造 allocator_arg_t");
static_assert(!std::is_convertible<cxx14::allocator_arg_t, int>::value,
              "allocator_arg_t 不得隐式转换到 int");
static_assert(!std::is_convertible<cxx14::allocator_arg_t, bool>::value,
              "allocator_arg_t 不得隐式转换到 bool");

static_assert(!std::is_trivial<cxx14::allocator<int> >::value,
              "allocator<int> 用户提供构造/析构，非 trivial（GCC 6.4 同）");
static_assert(!std::is_trivially_default_constructible<cxx14::allocator<int> >::value,
              "allocator<int> 默认构造用户提供，tdc=0（GCC 6.4）");
static_assert(!std::is_trivially_copyable<cxx14::allocator<int> >::value,
              "allocator<int> 拷贝构造/析构用户提供，非 trivially_copyable（GCC 6.4）");
static_assert(!std::is_trivially_destructible<cxx14::allocator<int> >::value,
              "allocator<int> 析构用户提供，td=0（GCC 6.4）");
static_assert(!std::is_pod<cxx14::allocator<int> >::value,
              "allocator<int> 非 POD（GCC 6.4）");
static_assert(std::is_standard_layout<cxx14::allocator<int> >::value,
              "allocator<int> 标准布局");
static_assert(std::is_empty<cxx14::allocator<int> >::value,
              "allocator<int> 无数据成员");
static_assert(!std::is_literal_type<cxx14::allocator<int> >::value,
              "allocator<int> 析构用户提供，非 literal（GCC 6.4）");
static_assert(!std::is_polymorphic<cxx14::allocator<int> >::value
                && !std::is_final<cxx14::allocator<int> >::value,
              "公开 allocator 非多态、非 final（可派生）");
static_assert(std::is_nothrow_default_constructible<cxx14::allocator<int> >::value,
              "allocator<int> 默认构造不抛（GCC 6.4 throw()）");
static_assert(sizeof(cxx14::allocator<int>) == 1,
              "allocator<int> 为空类（sizeof == 1）");

static_assert(std::is_trivial<cxx14::allocator<void> >::value,
              "allocator<void> 无用户特殊成员，C++14 为 trivial");
static_assert(std::is_pod<cxx14::allocator<void> >::value,
              "allocator<void> 为 POD（GCC 6.4）");
static_assert(std::is_empty<cxx14::allocator<void> >::value,
              "allocator<void> 为空类");
static_assert(std::is_standard_layout<cxx14::allocator<void> >::value,
              "allocator<void> 标准布局");
static_assert(std::is_literal_type<cxx14::allocator<void> >::value,
              "allocator<void> 为 literal（GCC 6.4）");

static_assert(!std::is_trivial<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 用户提供构造/析构（GCC 6.4），非 trivial");
static_assert(!std::is_trivially_default_constructible<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 默认构造用户提供，tdc=0");
static_assert(!std::is_trivially_copyable<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 拷贝构造/析构用户提供，非 trivially_copyable（GCC 6.4）");
static_assert(!std::is_trivially_destructible<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 析构用户提供，td=0（GCC 6.4）");
static_assert(!std::is_pod<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 非 POD（GCC 6.4）");
static_assert(!std::is_literal_type<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 非 literal（GCC 6.4）");
static_assert(std::is_standard_layout<cxx14::new_allocator<int> >::value
                && std::is_empty<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 标准布局空类");
static_assert(std::is_nothrow_default_constructible<cxx14::new_allocator<int> >::value,
              "new_allocator<int> 默认构造不抛");
static_assert(!std::is_polymorphic<cxx14::new_allocator<int> >::value
                && !std::is_final<cxx14::new_allocator<int> >::value,
              "new_allocator 非多态、非 final");

static_assert(std::is_empty<cxx14::allocator_traits<cxx14::allocator<int> > >::value,
              "allocator_traits 无数据成员");
static_assert(std::is_trivial<cxx14::allocator_traits<cxx14::allocator<int> > >::value,
              "allocator_traits 属性与 std::allocator_traits 一致（trivial）");
static_assert(std::is_trivial<cxx14::allocator_traits<cxx14::allocator<int> > >::value
                == std::is_trivial<std::allocator_traits<std::allocator<int> > >::value,
              "allocator_traits trivial 与 std 对照");
static_assert(!std::is_polymorphic<cxx14::allocator_traits<cxx14::allocator<int> > >::value
                && !std::is_final<cxx14::allocator_traits<cxx14::allocator<int> > >::value,
              "allocator_traits 非多态、非 final");
static_assert(std::is_trivial<cxx14::pointer_traits<int*> >::value
                == std::is_trivial<std::pointer_traits<std::allocator<int>*> >::value,
              "pointer_traits 空模板类 trivial 与 std 对照");
static_assert(std::is_empty<cxx14::pointer_traits<int*> >::value,
              "pointer_traits 无数据成员");
static_assert(std::is_empty<cxx14::uses_allocator<UsesAlloc, cxx14::allocator<int> > >::value,
              "uses_allocator 空类（继承 true_type）");
static_assert(std::is_trivial<cxx14::uses_allocator<UsesAlloc, cxx14::allocator<int> > >::value,
              "uses_allocator 无用户特殊成员（trivial）");

static_assert(std::is_literal_type<cxx14::pointer_safety>::value,
              "pointer_safety 载体为 literal（1.1.6 结论不回退）");
static_assert(std::is_trivially_copyable<cxx14::pointer_safety>::value,
              "pointer_safety 载体 trivially_copyable");
static_assert(std::is_standard_layout<cxx14::pointer_safety>::value,
              "pointer_safety 载体 standard_layout");
static_assert(!std::is_enum<cxx14::pointer_safety>::value,
              "B 边界：C++98 载体为 struct+内层 enum，不是 scoped enum");
static_assert(!std::is_trivial<cxx14::pointer_safety>::value
                && !std::is_pod<cxx14::pointer_safety>::value
                && !std::is_trivially_default_constructible<cxx14::pointer_safety>::value,
              "B 边界：用户声明默认构造载体，trivial/POD/tdc 为 0（#45）");
static_assert(!std::is_polymorphic<cxx14::pointer_safety>::value
                && !std::is_final<cxx14::pointer_safety>::value,
              "pointer_safety 非多态、非 final");
static_assert(sizeof(cxx14::pointer_safety) == sizeof(int),
              "载体仅含内层枚举（大小与 int 同）");

static_assert(std::is_same<decltype(cxx14::allocator_arg),
                           const cxx14::allocator_arg_t>::value,
              "allocator_arg 类型为 const allocator_arg_t（constexpr 变量隐含 const）");
static_assert(std::is_same<decltype(cxx14::allocator_arg),
                           const cxx14::allocator_arg_t>::value
                == std::is_same<decltype(std::allocator_arg),
                                const std::allocator_arg_t>::value,
              "allocator_arg 对象类型与 std 同形");
static_assert(noexcept(cxx14::allocator_arg_t()),
              "allocator_arg_t 默认构造 noexcept");
static_assert(noexcept(cxx14::allocator_arg_t(cxx14::allocator_arg_t())),
              "allocator_arg_t 拷贝构造 noexcept（平凡）");

static_assert(cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value,
              "allocator_traits<allocator<int>>::is_always_equal 为 true");
static_assert(cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_move_assignment::value,
              "allocator_traits<allocator<int>>::pocma 为 true");
static_assert(cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_copy_assignment::value
                == std::allocator_traits<std::allocator<int> >::propagate_on_container_copy_assignment::value,
              "pocca 与 std 对照一致");
static_assert(cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_swap::value
                == std::allocator_traits<std::allocator<int> >::propagate_on_container_swap::value,
              "pocs 与 std 对照一致");

static_assert(cxx14::allocator_traits<MinimalAlloc<int> >::is_always_equal::value,
              "无 is_always_equal 成员的空分配器回退 is_empty<A>=true");
static_assert(cxx14::allocator_traits<MinimalAlloc<int> >::propagate_on_container_move_assignment::value
                == false,
              "无 pocma 成员回退 false_type");
static_assert(std::is_same<cxx14::allocator_traits<MinimalAlloc<int> >::pointer,
                           int*>::value,
              "无 pointer 成员回退 value_type*（GCC 6.4 allocator_traits）");
static_assert(std::is_same<cxx14::allocator_traits<MinimalAlloc<int> >::size_type,
                           ::std::size_t>::value,
              "无 size_type 成员经 make_unsigned<difference_type> 回退 size_t");
static_assert(std::is_same<cxx14::allocator_traits<MinimalAlloc<int> >::difference_type,
                           ::std::ptrdiff_t>::value,
              "无 difference_type 成员经 pointer_traits 回退 ptrdiff_t");

static_assert(std::is_same<cxx14::pointer_traits<int*>::element_type, int>::value,
              "pointer_traits<T*> 偏特化：element_type=T");
static_assert(std::is_same<cxx14::pointer_traits<int*>::difference_type,
                           ::std::ptrdiff_t>::value,
              "pointer_traits<T*> 偏特化：difference_type=ptrdiff_t");
static_assert(std::is_same<cxx14::pointer_traits<int*>::rebind<long>::other,
                           long*>::value,
              "pointer_traits<T*>::rebind<U>::other = U*（C++98 载体形态）");
static_assert(std::is_same<cxx14::pointer_traits<const int*>::element_type,
                           const int>::value,
              "pointer_traits<const T*> 偏特化保留 cv");

static_assert(std::is_same<cxx14::pointer_traits<TrackedPtr>::element_type,
                           int>::value,
              "pointer_traits 主模板按成员 element_type 组合");
static_assert(std::is_same<cxx14::pointer_traits<TrackedPtr>::difference_type,
                           long>::value,
              "pointer_traits 主模板按成员 difference_type 组合");

static_assert(cxx14::uses_allocator<UsesAlloc, cxx14::allocator<int> >::value,
              "uses_allocator：allocator_type 可转换 → true");
static_assert(cxx14::uses_allocator<UsesAlloc, cxx14::allocator<long> >::value,
              "uses_allocator：跨 value_type allocator 可转换（GCC 6.4 转换构造）→ true");
static_assert(!cxx14::uses_allocator<NoAlloc, cxx14::allocator<int> >::value,
              "uses_allocator：无 allocator_type → false");
static_assert(!cxx14::uses_allocator<UsesAlloc, cxx14::new_allocator<int> >::value,
              "uses_allocator：new_allocator 不可转换到 allocator<int> → false");
static_assert(cxx14::uses_allocator<const UsesAlloc, cxx14::allocator<int> >::value
                == std::uses_allocator<const UsesStdAlloc, std::allocator<int> >::value,
              "uses_allocator 对 cv 限定目标类型与 std 一致");
static_assert(cxx14::uses_allocator<UsesAlloc, cxx14::allocator<int> >::value
                == std::uses_allocator<UsesStdAlloc, std::allocator<int> >::value,
              "uses_allocator 判定与 std 一致");
static_assert(cxx14::uses_allocator<NoAlloc, cxx14::allocator<int> >::value
                == std::uses_allocator<NoAlloc, std::allocator<int> >::value,
              "uses_allocator 无 allocator_type 判定与 std 一致");

static_assert(std::is_final<FinalAlloc>::value,
              "测试夹具 FinalAlloc 为 final 用户类型");
static_assert(!std::is_base_of<FinalAlloc,
                               cxx14::allocator_traits<FinalAlloc> >::value,
              "allocator_traits 只做类型组合，不派生 final 分配器");
static_assert(std::is_same<cxx14::allocator_traits<FinalAlloc>::value_type,
                           int>::value,
              "final 分配器经 allocator_traits::value_type 组合可用");
static_assert(std::is_same<cxx14::allocator_traits<FinalAlloc>::pointer,
                           int*>::value,
              "final 分配器经 allocator_traits::pointer 透传成员");
static_assert(std::is_base_of<cxx14::allocator_traits<FinalAlloc>,
                              cxx14::allocator_traits<FinalAlloc>::rebind_traits<long> >::value,
              "final 分配器嵌套 rebind 忽略 U → rebind_traits<U> 继承同一 traits（C++98 载体嵌套类，契约 #17）");
static_assert(std::is_base_of<cxx14::allocator_traits<cxx14::allocator<long> >,
                              cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<long> >::value,
              "std 分配器 rebind_traits<U> 继承 allocator_traits<allocator<U>>");
static_assert(std::is_base_of<cxx14::allocator_traits<MinimalAlloc<long> >,
                              cxx14::allocator_traits<MinimalAlloc<int> >::rebind_traits<long> >::value,
              "无嵌套 rebind 的分配器经 Note A 兜底：单参模板 rebind 为同模板<U>");

TEST(MemoryCxx14TypeAttrs, T1AllocatorArgTagTraitsMatchCxx14Default)
{
  EXPECT_TRUE(std::is_trivial<cxx14::allocator_arg_t>::value);
  EXPECT_TRUE(std::is_trivially_default_constructible<cxx14::allocator_arg_t>::value);
  EXPECT_TRUE(std::is_pod<cxx14::allocator_arg_t>::value);
  EXPECT_EQ(std::is_trivially_copy_constructible<cxx14::allocator_arg_t>::value,
            std::is_trivially_copy_constructible<std::allocator_arg_t>::value);
  EXPECT_EQ(std::is_trivially_copy_assignable<cxx14::allocator_arg_t>::value,
            std::is_trivially_copy_assignable<std::allocator_arg_t>::value);
  EXPECT_EQ(std::is_trivially_destructible<cxx14::allocator_arg_t>::value,
            std::is_trivially_destructible<std::allocator_arg_t>::value);
  EXPECT_EQ(std::is_standard_layout<cxx14::allocator_arg_t>::value,
            std::is_standard_layout<std::allocator_arg_t>::value);
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(std::allocator_arg_t));
  EXPECT_EQ(alignof(cxx14::allocator_arg_t), alignof(std::allocator_arg_t));

  cxx14::allocator_arg_t a;
  cxx14::allocator_arg_t b(a);
  cxx14::allocator_arg_t c = a;
  cxx14::allocator_arg_t d{};
  (void)b;
  (void)c;
  (void)d;
  EXPECT_FALSE((std::is_convertible<int, cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((std::is_convertible<bool, cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((std::is_convertible<cxx14::allocator_arg_t, int>::value));
  EXPECT_TRUE((std::is_convertible<cxx14::allocator_arg_t, cxx14::allocator_arg_t>::value));
}

TEST(MemoryCxx14TypeAttrs, T2PublicTypeMemberAndDataTraitsMatchStd)
{
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::value_type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::pointer, int*>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::const_pointer, const int*>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::reference, int&>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::const_reference,
                           const int&>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::size_type,
                           ::std::size_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::difference_type,
                           ::std::ptrdiff_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<int>::rebind<long>::other,
                           cxx14::allocator<long> >::value));
  EXPECT_TRUE((std::is_base_of<cxx14::new_allocator<int>,
                               cxx14::allocator<int> >::value));
  EXPECT_TRUE((std::is_convertible<cxx14::allocator<long>,
                                   cxx14::allocator<int> >::value));

  EXPECT_TRUE((std::is_same<cxx14::allocator<void>::value_type, void>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<void>::pointer, void*>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<void>::const_pointer,
                           const void*>::value));
  EXPECT_TRUE((std::is_same<cxx14::allocator<void>::rebind<int>::other,
                           cxx14::allocator<int> >::value));

  EXPECT_FALSE(std::is_trivial<cxx14::allocator<int> >::value);
  EXPECT_FALSE(std::is_trivially_default_constructible<cxx14::allocator<int> >::value);
  EXPECT_FALSE(std::is_trivially_copyable<cxx14::allocator<int> >::value);
  EXPECT_FALSE(std::is_pod<cxx14::allocator<int> >::value);
  EXPECT_TRUE(std::is_empty<cxx14::allocator<int> >::value);
  EXPECT_TRUE(std::is_standard_layout<cxx14::allocator<int> >::value);
  EXPECT_FALSE(std::is_literal_type<cxx14::allocator<int> >::value);
  EXPECT_TRUE(std::is_trivial<cxx14::allocator<void> >::value);
  EXPECT_TRUE(std::is_pod<cxx14::allocator<void> >::value);
  EXPECT_TRUE(std::is_empty<cxx14::allocator<void> >::value);

  EXPECT_FALSE(std::is_trivial<cxx14::new_allocator<int> >::value);
  EXPECT_FALSE(std::is_trivially_default_constructible<cxx14::new_allocator<int> >::value);
  EXPECT_FALSE(std::is_trivially_copyable<cxx14::new_allocator<int> >::value);
  EXPECT_TRUE(std::is_standard_layout<cxx14::new_allocator<int> >::value);
  EXPECT_TRUE(std::is_empty<cxx14::new_allocator<int> >::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<cxx14::new_allocator<int> >::value);

  EXPECT_TRUE(std::is_empty<cxx14::allocator_traits<cxx14::allocator<int> > >::value);
  EXPECT_TRUE(std::is_empty<cxx14::pointer_traits<int*> >::value);
  EXPECT_TRUE((std::is_empty<
               cxx14::uses_allocator<UsesAlloc, cxx14::allocator<int> > >::value));
  EXPECT_FALSE(std::is_polymorphic<cxx14::allocator<int> >::value);
  EXPECT_FALSE(std::is_final<cxx14::allocator<int> >::value);
  EXPECT_FALSE(std::is_final<cxx14::allocator<void> >::value);
  EXPECT_FALSE(std::is_final<cxx14::pointer_safety>::value);

  EXPECT_FALSE(std::is_enum<cxx14::pointer_safety>::value);
  EXPECT_FALSE(std::is_trivial<cxx14::pointer_safety>::value);
  EXPECT_FALSE(std::is_pod<cxx14::pointer_safety>::value);
  EXPECT_FALSE(std::is_trivially_default_constructible<cxx14::pointer_safety>::value);
  EXPECT_TRUE(std::is_literal_type<cxx14::pointer_safety>::value);
  EXPECT_TRUE(std::is_trivially_copyable<cxx14::pointer_safety>::value);
  EXPECT_TRUE(std::is_standard_layout<cxx14::pointer_safety>::value);

  struct DerivedAlloc : cxx14::allocator<int>
  {
  };
  DerivedAlloc da;
  (void)da;
}

static constexpr int tag_to_int(cxx14::allocator_arg_t)
{
  return 7;
}

TEST(MemoryCxx14TypeAttrs, T3DataMemberAndConstexprConstantSurface)
{
  static_assert(tag_to_int(cxx14::allocator_arg) == 7,
                "allocator_arg 作为 constexpr 常量实参可用");
  constexpr cxx14::allocator_arg_t copy = cxx14::allocator_arg;
  (void)copy;
  constexpr const cxx14::allocator_arg_t* addr = &cxx14::allocator_arg;
  EXPECT_EQ(addr, &cxx14::allocator_arg);
  EXPECT_TRUE((std::is_same<decltype(cxx14::allocator_arg),
                            const cxx14::allocator_arg_t>::value));

  EXPECT_TRUE((cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value));
  EXPECT_TRUE((cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_move_assignment::value));
  EXPECT_EQ(cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_copy_assignment::value,
            std::allocator_traits<std::allocator<int> >::propagate_on_container_copy_assignment::value);
  EXPECT_EQ(cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_swap::value,
            std::allocator_traits<std::allocator<int> >::propagate_on_container_swap::value);

  EXPECT_TRUE(noexcept(cxx14::get_pointer_safety()));
  EXPECT_EQ(cxx14::get_pointer_safety(), cxx14::pointer_safety::relaxed);
  EXPECT_FALSE(noexcept(cxx14::declare_reachable(static_cast<void*>(0))));
  EXPECT_FALSE(noexcept(cxx14::undeclare_reachable(static_cast<void*>(0))));
  EXPECT_FALSE((noexcept(cxx14::declare_no_pointers(static_cast<char*>(0), 0))));
  EXPECT_FALSE((noexcept(cxx14::undeclare_no_pointers(static_cast<char*>(0), 0))));
}

TEST(MemoryCxx14TypeAttrs, T4TemplateDefaultsSpecializationsAndFinalBoundary)
{
  int value = 42;

  int* p = cxx14::pointer_traits<int*>::pointer_to(value);
  EXPECT_EQ(p, &value);
  EXPECT_EQ(*p, 42);

  TrackedPtr tp = cxx14::pointer_traits<TrackedPtr>::pointer_to(value);
  EXPECT_EQ(tp.p, &value);
  EXPECT_EQ(*tp.p, 42);

  EXPECT_TRUE((cxx14::uses_allocator<UsesAlloc, cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<UsesAlloc, cxx14::allocator<long> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<NoAlloc, cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<UsesAlloc, cxx14::new_allocator<int> >::value));
  EXPECT_EQ((cxx14::uses_allocator<const UsesAlloc, cxx14::allocator<int> >::value),
            (std::uses_allocator<const UsesStdAlloc, std::allocator<int> >::value));

  FinalAlloc fa;
  int* fp = cxx14::allocator_traits<FinalAlloc>::allocate(fa, 2);
  ASSERT_TRUE(fp != 0);
  fp[0] = 1;
  fp[1] = 2;
  EXPECT_EQ(fp[0] + fp[1], 3);
  cxx14::allocator_traits<FinalAlloc>::deallocate(fa, fp, 2);
  EXPECT_TRUE((std::is_base_of<cxx14::allocator_traits<FinalAlloc>,
                               cxx14::allocator_traits<FinalAlloc>::rebind_traits<long> >::value));
  EXPECT_TRUE((std::is_base_of<cxx14::allocator_traits<cxx14::allocator<long> >,
                               cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<long> >::value));

  cxx14::allocator<int> a1;
  cxx14::allocator<int> a2 =
      cxx14::allocator_traits<cxx14::allocator<int> >::select_on_container_copy_construction(a1);
  EXPECT_TRUE(a2 == a1);
  EXPECT_EQ(a2.max_size(), a1.max_size());

  MinimalAlloc<int> ma;
  int* mp = cxx14::allocator_traits<MinimalAlloc<int> >::allocate(ma, 1);
  ASSERT_TRUE(mp != 0);
  *mp = 9;
  EXPECT_EQ(*mp, 9);
  cxx14::allocator_traits<MinimalAlloc<int> >::deallocate(ma, mp, 1);

  EXPECT_TRUE((std::is_base_of<
               cxx14::allocator_traits<cxx14::allocator<int> >,
               cxx14::allocator_traits<cxx14::allocator<void> >::rebind_traits<int> >::value));
}

}
