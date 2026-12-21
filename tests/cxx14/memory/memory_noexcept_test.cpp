// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory · C++14 标准模式测试（1.1.5 异常规范轮）：noexcept 真值对拍与 P0 回归。
//
// 对拍口径：同一表达式下 `noexcept(cxx14::X)` 与 C++14 标准及 `std::` 同名表达式
// 对拍；标准强制项严格对拍，标准未强制项以直接断言锁定并登记为契约选择：
//   P0-1 `align(...)`                         标准未强制 noexcept（契约选择 throw()，
//                                             直接断言；不依赖标准库标注，B 类）
//   P0-2 `pointer_traits<T*>::pointer_to`     C++14 [pointer.traits.functions] 无条件 noexcept
//   P0-3 `get_pointer_safety()`               C++14 [util.dynamic.safety] 无条件 noexcept
//   P0-4 `allocator_traits<A>::max_size`      C++14 [allocator.traits.members] 无条件 noexcept
//        （用户分配器 max_size 自身可抛时按标准契约 terminate，非伪 noexcept）
//   P2   `pointer_safety` 载体转枚举值操作     C++14 scoped enum 转换不抛；如实 throw()
// 负向对照（不得伪标 throw()）：pointer_traits 主模板 pointer_to、allocator_traits
// 的 allocate/deallocate/construct/destroy/select_on_container_copy_construction、
// allocator/new_allocator 的 allocate、uninitialized_copy/fill。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；只经公开
// 聚合头。C++98 单一口径无法观察函数 throw() 规范，故本文件是唯一观测点。

#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <type_traits>

namespace
{

struct FancyPtr
{
  typedef int element_type;
  typedef std::ptrdiff_t difference_type;
  template<typename _Up>
  struct rebind
  {
    typedef FancyPtr other;
  };
  static FancyPtr pointer_to(element_type&) { return FancyPtr(); }
};

template<typename _Tp>
struct MinAlloc
{
  typedef _Tp value_type;
  _Tp* allocate(std::size_t n)
  {
    return static_cast<_Tp*>(::operator new(n * sizeof(_Tp)));
  }
  void deallocate(_Tp* p, std::size_t) { ::operator delete(p); }
};

template<typename _Tp>
bool operator==(const MinAlloc<_Tp>&, const MinAlloc<_Tp>&) { return true; }
template<typename _Tp>
bool operator!=(const MinAlloc<_Tp>&, const MinAlloc<_Tp>&) { return false; }

struct MaxAlloc : MinAlloc<int>
{
  std::size_t max_size() const { return 1000; }
};

struct ThrowMaxAlloc : MinAlloc<int>
{
  std::size_t max_size() const { return 1000; }
};

struct NotThrowAlloc : MinAlloc<int>
{
  std::size_t max_size() const throw() { return 1000; }
};

typedef MinAlloc<int> MinA;
typedef cxx14::allocator_traits<MinA> MinTraits;

TEST(MemoryNoexcept, Align)
{
  int storage = 0;
  void* p = &storage;
  std::size_t space = sizeof(storage);
  EXPECT_TRUE(noexcept(cxx14::align(alignof(int), sizeof(int), p, space)));
  // C++14 [ptr.align] 未强制 noexcept；标准库实现标注不一致，故此处只对 cxx14
  // 侧直接断言（契约选择：不抛，标 throw()）。
  // 行为不变：对齐成功返回 p 且 space 足够
  void* before = p;
  void* aligned = cxx14::align(alignof(int), sizeof(int), p, space);
  EXPECT_EQ(before, aligned);
  EXPECT_EQ(aligned, p);
  EXPECT_GE(space, sizeof(int));
}

TEST(MemoryNoexcept, PointerTraitsPointerTo)
{
  int value = 0;
  EXPECT_TRUE(noexcept(cxx14::pointer_traits<int*>::pointer_to(value)));
  EXPECT_TRUE(noexcept(std::pointer_traits<int*>::pointer_to(value)));
  EXPECT_EQ(&value, cxx14::pointer_traits<int*>::pointer_to(value));
  // 主模板 pointer_to 非无条件 noexcept，cxx14 不得伪标
  EXPECT_FALSE(noexcept(cxx14::pointer_traits<FancyPtr>::pointer_to(value)));
  EXPECT_FALSE(noexcept(std::pointer_traits<FancyPtr>::pointer_to(value)));
}

TEST(MemoryNoexcept, GetPointerSafety)
{
  EXPECT_TRUE(noexcept(cxx14::get_pointer_safety()));
  // 标准强制该设施为 noexcept；标准库实现提供情况不一（部分实现未提供），
  // 故只对 cxx14 侧直接断言。
  EXPECT_EQ(static_cast<int>(cxx14::pointer_safety::relaxed),
            static_cast<int>(cxx14::get_pointer_safety()));
}

TEST(MemoryNoexcept, AllocatorTraitsMaxSize)
{
  MinA ma;
  MaxAlloc xa;
  ThrowMaxAlloc ta;
  NotThrowAlloc na;
  EXPECT_TRUE(noexcept(MinTraits::max_size(ma)));
  EXPECT_TRUE(noexcept(cxx14::allocator_traits<MaxAlloc>::max_size(xa)));
  EXPECT_TRUE(noexcept(cxx14::allocator_traits<ThrowMaxAlloc>::max_size(ta)));
  EXPECT_TRUE(noexcept(cxx14::allocator_traits<NotThrowAlloc>::max_size(na)));
  EXPECT_TRUE(noexcept(std::allocator_traits<MinA>::max_size(ma)));
  EXPECT_TRUE(noexcept(std::allocator_traits<ThrowMaxAlloc>::max_size(ta)));
  // 功能回退仍在：有 max_size 成员用成员值（LWG2466），无成员用 max()/sizeof
  EXPECT_EQ(1000u, cxx14::allocator_traits<MaxAlloc>::max_size(xa));
  EXPECT_EQ(1000u, cxx14::allocator_traits<ThrowMaxAlloc>::max_size(ta));
  EXPECT_EQ((std::numeric_limits<std::size_t>::max)() / sizeof(int),
            MinTraits::max_size(ma));
  // 负向对照：非无条件 noexcept 的成员不得伪标
  EXPECT_FALSE(noexcept(MinTraits::allocate(ma, 1)));
  EXPECT_FALSE(noexcept(std::allocator_traits<MinA>::allocate(ma, 1)));
  int* ptr = 0;
  EXPECT_FALSE(noexcept(MinTraits::deallocate(ma, ptr, 1)));
  EXPECT_FALSE(noexcept(MinTraits::construct(ma, ptr, 42)));
  EXPECT_FALSE(noexcept(MinTraits::destroy(ma, ptr)));
  EXPECT_FALSE(noexcept(MinTraits::select_on_container_copy_construction(ma)));
}

TEST(MemoryNoexcept, AllocatorAndNewAllocatorMembers)
{
  cxx14::allocator<int> a;
  cxx14::new_allocator<int> na;
  int value = 0;
  const cxx14::allocator<int> ca;
  const cxx14::new_allocator<int> cna = na;
  std::allocator<int> sa;
  const std::allocator<int> csa;
  EXPECT_TRUE(noexcept(cxx14::allocator<int>()));
  EXPECT_TRUE(noexcept(cxx14::allocator<int>(a)));
  EXPECT_TRUE(noexcept(a == ca));
  EXPECT_TRUE(noexcept(a != ca));
  EXPECT_TRUE(noexcept(a.max_size()));
  EXPECT_FALSE(noexcept(a.allocate(1)));
  // C++14 [default.allocator] 无条件 noexcept：默认/拷贝构造、==、!=、address、
  // max_size；allocate 不标。逐项与 std::allocator 对拍。
  EXPECT_EQ(noexcept(cxx14::allocator<int>()), noexcept(std::allocator<int>()));
  EXPECT_EQ(noexcept(cxx14::allocator<int>(a)), noexcept(std::allocator<int>(sa)));
  EXPECT_EQ(noexcept(a == ca), noexcept(sa == csa));
  EXPECT_EQ(noexcept(a != ca), noexcept(sa != csa));
  EXPECT_EQ(noexcept(a.max_size()), noexcept(sa.max_size()));
  EXPECT_EQ(noexcept(a.address(value)), noexcept(sa.address(value)));
  EXPECT_EQ(noexcept(a.allocate(1)), noexcept(sa.allocate(1)));
  EXPECT_TRUE(noexcept(na.address(value)));
  EXPECT_TRUE(noexcept(cna.address(value)));
  EXPECT_TRUE(noexcept(na.max_size()));
  EXPECT_TRUE(noexcept(static_cast<const cxx14::new_allocator<int>&>(na).max_size()));
  EXPECT_FALSE(noexcept(na.allocate(1)));
  // 契约：address/max_size 为无条件 noexcept（见 memory.md §2）；`new_allocator`
  // 是兼容扩展设施，无标准 std 同名类型可直接对照（登记为直接断言）。
}

TEST(MemoryNoexcept, UsesAllocatorAndArg)
{
  typedef cxx14::uses_allocator<int, cxx14::allocator<int> > UA;
  typedef std::uses_allocator<int, std::allocator<int> > StdUA;
  EXPECT_EQ(StdUA::value, UA::value);
  EXPECT_FALSE(UA::value);
  EXPECT_TRUE(noexcept(cxx14::allocator_arg_t()));
  EXPECT_TRUE(noexcept(std::allocator_arg_t()));
}

TEST(MemoryNoexcept, PointerSafetyCarrier)
{
  cxx14::pointer_safety ps = cxx14::pointer_safety::relaxed;
  EXPECT_TRUE(noexcept(cxx14::pointer_safety(ps)));
  EXPECT_TRUE(noexcept(static_cast<int>(ps)));
  EXPECT_TRUE(noexcept(ps == cxx14::pointer_safety::relaxed));
  EXPECT_TRUE(ps == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::preferred == cxx14::pointer_safety::preferred);
  EXPECT_FALSE(cxx14::pointer_safety::preferred == cxx14::pointer_safety::relaxed);
}

TEST(MemoryNoexcept, AddressofAndUninitialized)
{
  int value = 0;
  int src[2] = {1, 2};
  int dst[2] = {0, 0};
  EXPECT_TRUE(noexcept(cxx14::addressof(value)));
  EXPECT_TRUE(noexcept(std::addressof(value)));
  EXPECT_EQ(&value, cxx14::addressof(value));
  // uninitialized_copy/fill 非无条件 noexcept，cxx14 保持不标
  EXPECT_FALSE(noexcept(cxx14::uninitialized_copy(src, src + 2, dst)));
  EXPECT_FALSE(noexcept(std::uninitialized_copy(src, src + 2, dst)));
  EXPECT_FALSE(noexcept(cxx14::uninitialized_fill(dst, dst + 2, 7)));
  EXPECT_FALSE(noexcept(std::uninitialized_fill(dst, dst + 2, 7)));
  // 行为不变：noexcept 查询不执行，另行真实调用核对语义
  cxx14::uninitialized_copy(src, src + 2, dst);
  EXPECT_EQ(2, dst[1]);
  cxx14::uninitialized_fill(dst, dst + 2, 7);
  EXPECT_EQ(7, dst[0]);
  EXPECT_EQ(7, dst[1]);
}

} // namespace
