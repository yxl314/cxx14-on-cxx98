// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] 1.1.7 virtual / override / final 专项测试：memory 模块公开面无
// 虚函数（非多态、无虚析构，不存在 override 覆盖点；也不把公开类型标 final），
// allocator_traits / pointer_traits / uses_allocator 只做类型组合，不继承用户
// 分配器或指针类；final 分配器、final 指针类与 final 目标类型仍能经 traits 与
// allocate_shared 安全工作（EBO 直接继承 final 类会硬错，故只允许组合）。
// 仅在现代 C++14 标准模式下构建运行（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）。
//
// 覆盖维度（对齐 docs/验证/1.1.7/memory.md）：
//   * 公开类型非多态性：is_polymorphic / has_virtual_destructor / is_final，以及
//     用户可自由派生 allocator（公开面不标 final）；
//   * final 分配器经 allocator_traits（allocate/construct/destroy/deallocate/
//     select_on_container_copy_construction/rebind_traits 类型身份）的运行期与
//     编译期路径；
//   * final 指针类经 pointer_traits 主模板（element_type/difference_type/
//     rebind/pointer_to）与内建指针 pointer_traits<T*>::rebind 的组合；
//   * uses_allocator 对 final 分配器的转换矩阵；
//   * allocate_shared 在 final 分配器 + final 目标类型下的分配、引用计数、
//     weak_ptr 过期与释放路径（与 smart_ptr 的跨模块边界）。
//
// 契约行：memory #1（allocator）、#11（allocator_traits）、#17（rebind_traits）、
// #26/#27（pointer_traits）、#38（uses_allocator）、#39（allocator_arg_t）。
// 仅使用公开聚合头 <cxx14/memory/memory.hpp> 与 C++14 标准库；不依赖宿主
// std::pointer_safety（memory B-2：不新增该可选设施）。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>
#include <type_traits>

namespace
{

struct AllocStats
{
  int alloc_calls;
  int dealloc_calls;
  AllocStats() : alloc_calls(0), dealloc_calls(0) { }
};

AllocStats g_stats;

// 1.1.7 P0 复现用 final 分配器：空类 + final。若 traits/控制块直接继承它，
// 宿主编译器会以 "cannot derive from final base" 硬错；正确做法是只做类型组合。
template<typename _Tp>
class FinalAlloc final
{
public:
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template<typename _Up>
  struct rebind
  {
    typedef FinalAlloc<_Up> other;
  };

  FinalAlloc() { }

  template<typename _Up>
  FinalAlloc(const FinalAlloc<_Up>&) { }

  pointer allocate(size_type __n, const void* = 0)
  {
    ++g_stats.alloc_calls;
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void deallocate(pointer __p, size_type)
  {
    ++g_stats.dealloc_calls;
    ::operator delete(__p);
  }

  bool operator==(const FinalAlloc&) const { return true; }
  bool operator!=(const FinalAlloc&) const { return false; }
};

// 1.1.7 用 final 指针类：提供 element_type/difference_type/rebind/pointer_to，
// 但不可被继承；pointer_traits 只组合、不派生它。
template<typename _Tp>
class FinalPtr final
{
public:
  typedef _Tp element_type;
  typedef std::ptrdiff_t difference_type;

  template<typename _Up>
  struct rebind
  {
    typedef FinalPtr<_Up> other;
  };

  explicit FinalPtr(_Tp* __p = 0) : ptr(__p) { }

  static FinalPtr pointer_to(_Tp& __r) { return FinalPtr(&__r); }

  _Tp* ptr;
};

// final 目标类型：尝试经 allocate_shared 构造（EBO 辅助只能组合，不能派生）。
class FinalTarget final
{
public:
  explicit FinalTarget(int __v) : value(__v) { }
  int value;
};

struct HasFinalAlloc
{
  typedef FinalAlloc<int> allocator_type;
};

struct HasStdAlloc
{
  typedef cxx14::allocator<int> allocator_type;
};

struct NoAlloc
{
};

} // namespace

// CONTRACT: memory:1
// CONTRACT: memory:39
// CONTRACT: memory:45
TEST(MemoryCxx14VirtualFinal, PublicTypesNonPolymorphicAndNotFinal)
{
  // allocator / new_allocator：C++14 标准无虚函数，公开面不标 final。
  static_assert(!std::is_polymorphic<cxx14::allocator<int> >::value,
		"memory: allocator must not be polymorphic");
  static_assert(!std::has_virtual_destructor<cxx14::allocator<int> >::value,
		"memory: allocator must not have a virtual destructor");
  static_assert(!std::is_final<cxx14::allocator<int> >::value,
		"memory: allocator must stay derivable (not final)");
  static_assert(!std::is_polymorphic<cxx14::new_allocator<int> >::value,
		"memory: new_allocator must not be polymorphic");
  static_assert(!std::has_virtual_destructor<cxx14::new_allocator<int> >::value,
		"memory: new_allocator must not have a virtual destructor");
  static_assert(!std::is_final<cxx14::new_allocator<int> >::value,
		"memory: new_allocator must stay derivable");

  // allocator_traits：纯类型组合，非多态、无虚析构、非 final。
  static_assert(!std::is_polymorphic<cxx14::allocator_traits<cxx14::allocator<int> > >::value,
		"memory: allocator_traits must not be polymorphic");
  static_assert(!std::has_virtual_destructor<cxx14::allocator_traits<cxx14::allocator<int> > >::value,
		"memory: allocator_traits must not have a virtual destructor");
  static_assert(!std::is_final<cxx14::allocator_traits<cxx14::allocator<int> > >::value,
		"memory: allocator_traits must not be final");

  // pointer_traits、allocator_arg_t、pointer_safety 载体同样无虚函数。
  static_assert(!std::is_polymorphic<cxx14::pointer_traits<int*> >::value,
		"memory: pointer_traits must not be polymorphic");
  static_assert(!std::has_virtual_destructor<cxx14::pointer_traits<int*> >::value,
		"memory: pointer_traits must not have a virtual destructor");
  static_assert(!std::is_polymorphic<cxx14::allocator_arg_t>::value,
		"memory: allocator_arg_t must not be polymorphic");
  static_assert(!std::has_virtual_destructor<cxx14::allocator_arg_t>::value,
		"memory: allocator_arg_t must not have a virtual destructor");
  static_assert(!std::is_polymorphic<cxx14::pointer_safety>::value,
		"memory: pointer_safety carrier must not be polymorphic");
  static_assert(!std::has_virtual_destructor<cxx14::pointer_safety>::value,
		"memory: pointer_safety carrier must not have a virtual destructor");
  static_assert(!std::is_final<cxx14::pointer_safety>::value,
		"memory: pointer_safety carrier must stay derivable");

  // 公开面不标 final：用户可派生与标准 allocator 行为一致的派生分配器。
  struct DerivedAllocator : cxx14::allocator<int>
  {
    DerivedAllocator() : cxx14::allocator<int>() { }
  };
  DerivedAllocator __derived;
  cxx14::allocator<int>& __base = __derived;
  EXPECT_FALSE(std::is_polymorphic<DerivedAllocator>::value);
  EXPECT_FALSE(std::is_final<DerivedAllocator>::value);
  EXPECT_TRUE(__base.max_size() > 0);
}

// CONTRACT: memory:11
// CONTRACT: memory:17
TEST(MemoryCxx14VirtualFinal, FinalAllocatorThroughAllocatorTraits)
{
  typedef cxx14::allocator_traits<FinalAlloc<int> > Tr;
  static_assert(std::is_final<FinalAlloc<int> >::value,
		"fixture: FinalAlloc must be final");
  static_assert(!std::is_final<Tr>::value,
		"memory: allocator_traits must not be final (composition, not inheritance)");
  static_assert(!std::is_polymorphic<Tr>::value,
		"memory: allocator_traits must not be polymorphic");
  static_assert(!std::has_virtual_destructor<Tr>::value,
		"memory: allocator_traits must not have a virtual destructor");
  static_assert(cxx14::is_same<Tr::allocator_type, FinalAlloc<int> >::value,
		"memory: allocator_traits::allocator_type");
  static_assert(cxx14::is_same<Tr::value_type, int>::value,
		"memory: allocator_traits::value_type");
  static_assert(cxx14::is_same<Tr::pointer, int*>::value,
		"memory: allocator_traits::pointer");
  static_assert(cxx14::is_same<Tr::const_pointer, const int*>::value,
		"memory: allocator_traits::const_pointer");
  static_assert(cxx14::is_same<Tr::size_type, std::size_t>::value,
		"memory: allocator_traits::size_type");
  static_assert(cxx14::is_same<Tr::difference_type, std::ptrdiff_t>::value,
		"memory: allocator_traits::difference_type");
  static_assert(Tr::is_always_equal::value,
		"memory: empty final allocator falls back to is_always_equal=true");
  static_assert(cxx14::is_same<Tr::rebind_traits<long>::allocator_type,
			       FinalAlloc<long> >::value,
		"memory: rebind_traits must rebind final allocator via nested rebind");
  static_assert(cxx14::is_same<Tr::rebind_traits<long>::value_type, long>::value,
		"memory: rebind_traits::value_type");
  static_assert(cxx14::is_same<Tr::rebind_traits<long>::pointer, long*>::value,
		"memory: rebind_traits::pointer");

  g_stats.alloc_calls = 0;
  g_stats.dealloc_calls = 0;
  FinalAlloc<int> __a;
  int* __p = Tr::allocate(__a, 2);
  ASSERT_TRUE(__p != 0);
  Tr::construct(__a, __p, 7);
  Tr::construct(__a, __p + 1, 11);
  EXPECT_EQ(__p[0], 7);
  EXPECT_EQ(__p[1], 11);
  Tr::destroy(__a, __p + 1);
  Tr::destroy(__a, __p);
  Tr::deallocate(__a, __p, 2);
  EXPECT_EQ(g_stats.alloc_calls, 1);
  EXPECT_EQ(g_stats.dealloc_calls, 1);
  EXPECT_TRUE(Tr::max_size(__a) >= 2);
  FinalAlloc<int> __copy = Tr::select_on_container_copy_construction(__a);
  EXPECT_TRUE(__copy == __a);
}

// CONTRACT: memory:26
// CONTRACT: memory:27
TEST(MemoryCxx14VirtualFinal, FinalPointerThroughPointerTraits)
{
  typedef cxx14::pointer_traits<FinalPtr<int> > PT;
  static_assert(std::is_final<FinalPtr<int> >::value,
		"fixture: FinalPtr must be final");
  static_assert(!std::is_final<PT>::value,
		"memory: pointer_traits must not be final (composition, not inheritance)");
  static_assert(!std::is_polymorphic<PT>::value,
		"memory: pointer_traits must not be polymorphic");
  static_assert(cxx14::is_same<PT::pointer, FinalPtr<int> >::value,
		"memory: pointer_traits::pointer");
  static_assert(cxx14::is_same<PT::element_type, int>::value,
		"memory: pointer_traits::element_type");
  static_assert(cxx14::is_same<PT::difference_type, std::ptrdiff_t>::value,
		"memory: pointer_traits::difference_type");
  static_assert(cxx14::is_same<PT::rebind<long>::other, FinalPtr<long> >::value,
		"memory: pointer_traits::rebind via nested rebind");

  int __value = 41;
  PT::pointer __fp = PT::pointer_to(__value);
  EXPECT_TRUE(__fp.ptr == &__value);
  EXPECT_EQ(*__fp.ptr, 41);

  // 内建指针路径：pointer_traits<T*> 与 rebind 仍与 final 指针类组合无关地可用。
  static_assert(!std::is_polymorphic<cxx14::pointer_traits<int*> >::value,
		"memory: pointer_traits<T*> must not be polymorphic");
  static_assert(cxx14::is_same<cxx14::pointer_traits<int*>::element_type, int>::value,
		"memory: pointer_traits<int*>::element_type");
  static_assert(cxx14::is_same<cxx14::pointer_traits<int*>::rebind<long>::other,
			       long*>::value,
		"memory: pointer_traits<int*>::rebind");
  int* __ip = cxx14::pointer_traits<int*>::pointer_to(__value);
  EXPECT_EQ(*__ip, 41);
  EXPECT_TRUE(__ip == &__value);
}

// CONTRACT: memory:38
TEST(MemoryCxx14VirtualFinal, UsesAllocatorWithFinalAllocator)
{
  // final 分配器可作 allocator_type 目标；转换矩阵按标准 [allocator.uses.trait]。
  static_assert(cxx14::uses_allocator<HasFinalAlloc, FinalAlloc<int> >::value,
		"memory: exact final allocator matches allocator_type");
  static_assert(cxx14::uses_allocator<HasFinalAlloc, FinalAlloc<long> >::value,
		"memory: convertible final allocator matches allocator_type");
  static_assert(!cxx14::uses_allocator<HasFinalAlloc, cxx14::allocator<int> >::value,
		"memory: unrelated allocator must not match final allocator_type");
  static_assert(!cxx14::uses_allocator<NoAlloc, FinalAlloc<int> >::value,
		"memory: type without allocator_type is never allocator-aware");
  static_assert(!cxx14::uses_allocator<FinalAlloc<int>, FinalAlloc<int> >::value,
		"memory: allocator itself has no allocator_type member");
  static_assert(cxx14::uses_allocator<HasStdAlloc, cxx14::allocator<int> >::value,
		"memory: std-style allocator matches");
  static_assert(cxx14::uses_allocator<HasStdAlloc, cxx14::allocator<short> >::value,
		"memory: converting std-style allocator matches");
  static_assert(!cxx14::uses_allocator<HasStdAlloc, FinalAlloc<int> >::value,
		"memory: final allocator is not convertible to cxx14::allocator<int>");

  EXPECT_TRUE((cxx14::uses_allocator<HasFinalAlloc, FinalAlloc<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<NoAlloc, FinalAlloc<int> >::value));
}

TEST(MemoryCxx14VirtualFinal, AllocateSharedWithFinalAllocatorAndFinalTarget)
{
  g_stats.alloc_calls = 0;
  g_stats.dealloc_calls = 0;
  {
    cxx14::shared_ptr<FinalTarget> __sp =
      cxx14::allocate_shared<FinalTarget>(FinalAlloc<FinalTarget>(), 9);
    ASSERT_TRUE(__sp.get() != 0);
    EXPECT_EQ(__sp->value, 9);
    EXPECT_EQ(__sp.use_count(), 1);
    EXPECT_EQ(g_stats.alloc_calls, 1);
    {
      cxx14::weak_ptr<FinalTarget> __wp(__sp);
      // weak_ptr 只是观察者：不增加 use_count；控制块在 weak 计数归零前不释放。
      EXPECT_EQ(__sp.use_count(), 1);
      EXPECT_FALSE(__wp.expired());
      __sp.reset();
      EXPECT_TRUE(__wp.expired());
      EXPECT_EQ(__wp.use_count(), 0);
      EXPECT_EQ(g_stats.dealloc_calls, 0);
    }
    // weak_ptr 析构后 weak 计数归零，_M_destroy 经 __allocated_ptr 归还控制块。
    EXPECT_EQ(g_stats.dealloc_calls, 1);
  }
  EXPECT_EQ(g_stats.alloc_calls, g_stats.dealloc_calls);

  // make_shared 走默认分配器；final 目标类型同样只组合、不派生。
  cxx14::shared_ptr<FinalTarget> __ms = cxx14::make_shared<FinalTarget>(3);
  EXPECT_EQ(__ms->value, 3);
}
