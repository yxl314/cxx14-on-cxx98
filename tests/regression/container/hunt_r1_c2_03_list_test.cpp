// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/container/hunt_r1_c2_03_list_test.cpp
//
// HUNT-R1-C2-03 跨模块跟进（container-seq 侧）：`list::operator=(tag)` 在
// POC-MA=true 的有状态分配器下走 O(1) 窃取分支，但未传播分配器实例。
//
// 背景：r1fix-assoc 的 C2-03 修复让 `allocator_traits` 按分配器嵌套类型探测
// `propagate_on_container_move_assignment`（POC-MA）。此前该判据恒 false，list
// 的 tag 移动赋值总走「运行期 allocator 相等性」分派，缺陷被掩盖。POC-MA 探测
// 生效后，POC-MA=true 的有状态分配器会进入 `_M_move_assign(list&, true_type)`
// 真分支——该分支只 `_M_clear()+_M_steal_nodes()`，没有 GCC 6.4 等价处的
// `std::__alloc_on_move`：目标接管源节点却仍持有**目标旧分配器实例**，节点最终
// 由错误实例释放（有状态分配器下 UB / 分账不平），且 `get_allocator()` 不是源
// 分配器，违反 [container.requirements.general]/11。
//
// 修复：list 本地 traits 增加 POC-MA 探测与 `_S_on_move` 钩子（与 assoc 的
// `__alloc_traits::_S_on_move` 同名同义），`_M_move_assign(true_type)` 在
// `_M_clear()`（仍用目标旧分配器释放旧节点）之后、`_M_steal_nodes` 之后调用
// `_S_on_move(target_alloc, source_alloc)`。
//
// 回归判据：
//   * 目标 `get_allocator()` 实例 == 源实例（传播生效）；
//   * 元素内容正确、源清空；
//   * POC-MA=true + 分配器不等的 O(1) 窃取：赋值期间**零新分配**；
//   * 各 allocator id 的分配/释放分账配平（若未传播，被窃取节点会记在目标旧
//     id 的释放账上 → 不平；若传播发生在 `_M_clear()` 之前，目标旧节点会被错误
//     id 释放 → 同样不平）。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{

// 按 allocator 实例 id 分账的全局账本：节点分配/释放的次数分别记账。
// 跨 allocator 实例释放会让某个 id 的账不平，直接断言失败。
struct Ledger
{
  enum
  {
    max_ids = 16
  };

  static long* allocated()
  {
    static long values[max_ids] = {0};
    return values;
  }

  static long* freed()
  {
    static long values[max_ids] = {0};
    return values;
  }

  static long total_allocated()
  {
    long total = 0;
    for (int i = 0; i < max_ids; ++i)
      total += allocated()[i];
    return total;
  }

  static long total_freed()
  {
    long total = 0;
    for (int i = 0; i < max_ids; ++i)
      total += freed()[i];
    return total;
  }

  static void reset()
  {
    for (int i = 0; i < max_ids; ++i)
      {
        allocated()[i] = 0;
        freed()[i] = 0;
      }
  }

  static bool balanced()
  {
    for (int i = 0; i < max_ids; ++i)
      if (allocated()[i] != freed()[i])
        return false;
    return true;
  }
};

// 有状态分配器：id 判等、POC-MA=true、is_always_equal 为假（实例互不相等）。
// 这是「移动赋值必须传播分配器实例」的触发条件。
template <typename T>
class PropAlloc
{
 public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef PropAlloc<U> other;
  };

  // 本用例核心：移动赋值时传播分配器实例。
  typedef cxx14::true_type propagate_on_container_move_assignment;

  PropAlloc() : _M_id(0) {}
  explicit PropAlloc(int id) : _M_id(id) {}
  template <typename U>
  PropAlloc(const PropAlloc<U>& other) : _M_id(other.id())
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    allocated_count(_M_id) += 1;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type)
  {
    freed_count(_M_id) += 1;
    ::operator delete(static_cast<void*>(p));
  }

  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }

  void construct(pointer p, const T& value)
  {
    ::new (static_cast<void*>(p)) T(value);
  }

  void destroy(pointer p) { p->~T(); }

  int id() const { return _M_id; }

 private:
  static long& allocated_count(int id) { return Ledger::allocated()[id]; }
  static long& freed_count(int id) { return Ledger::freed()[id]; }

  int _M_id;
};

template <typename T, typename U>
bool operator==(const PropAlloc<T>& lhs, const PropAlloc<U>& rhs)
{
  return lhs.id() == rhs.id();
}

template <typename T, typename U>
bool operator!=(const PropAlloc<T>& lhs, const PropAlloc<U>& rhs)
{
  return !(lhs == rhs);
}

typedef cxx14::list<int, PropAlloc<int> > PropList;

// 把元素读入固定数组，返回实际个数；越界返回 capacity+1 作为失败哨兵。
std::size_t copy_elements(const PropList& values, int* out, std::size_t capacity)
{
  std::size_t n = 0;
  for (PropList::const_iterator it = values.begin(); it != values.end(); ++it)
  {
    if (n >= capacity)
      return capacity + 1;
    out[n++] = *it;
  }
  return n;
}

void expect_sequence(const PropList& values, const int* expected,
                     std::size_t count)
{
  int out[8];
  std::size_t n = copy_elements(values, out, 8);
  ASSERT_EQ(count, n);
  ASSERT_EQ(count, values.size());
  for (std::size_t i = 0; i < count; ++i)
    EXPECT_EQ(expected[i], out[i]);
}

}  // namespace

// 空目标 + 分配器不等：POC-MA=true ⇒ 传播实例 + O(1) 窃取（零新分配）。
// 修复前：走运行期相等分派 → 目标保留旧 id、逐元素重建（有分配）、源不清空。
// REGRESSION: HUNT-R1-C2-03
TEST(ContainerRegression, HuntR1C203ListTagMoveAssignPropagatesAllocator)
{
  Ledger::reset();
  {
    PropList source(PropAlloc<int>(1));
    source.push_back(10);
    source.push_back(20);
    source.push_back(30);

    PropList target(PropAlloc<int>(2));
    ASSERT_TRUE(target.empty());

    long allocations_before = Ledger::total_allocated();

    target = cxx14::move(source);

    // 分配器实例已从源传播到目标；源自身实例不变。
    EXPECT_EQ(1, target.get_allocator().id());
    EXPECT_EQ(1, source.get_allocator().id());

    // 元素整体转移、源清空。
    const int expected[3] = {10, 20, 30};
    expect_sequence(target, expected, 3);
    EXPECT_TRUE(source.empty());

    // O(1) 窃取：赋值期间不发生新分配。
    EXPECT_EQ(allocations_before, Ledger::total_allocated());
  }
  // 目标析构必须用传播后的 id=1 释放被窃取节点，否则分账不平。
  EXPECT_TRUE(Ledger::balanced());
  EXPECT_EQ(0L, Ledger::total_allocated() - Ledger::total_freed());
}

// 非空目标 + 分配器不等：旧节点仍由目标原分配器释放（传播必须发生在
// clear 之后），新节点由传播后的源分配器释放。
// REGRESSION: HUNT-R1-C2-03
TEST(ContainerRegression, HuntR1C203ListTagMoveAssignFreesOldNodesWithOldAllocator)
{
  Ledger::reset();
  {
    PropList source(PropAlloc<int>(3));
    source.push_back(1);
    source.push_back(2);

    PropList target(PropAlloc<int>(4));
    target.push_back(7);
    target.push_back(8);

    long allocations_before = Ledger::total_allocated();

    target = cxx14::move(source);

    EXPECT_EQ(3, target.get_allocator().id());
    const int expected[2] = {1, 2};
    expect_sequence(target, expected, 2);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(allocations_before, Ledger::total_allocated());

    // 目标旧节点（id=4 分配）已在 clear 阶段由旧分配器释放，新节点（id=3）
    // 尚未释放——传播发生在 clear 之后才能得到这样的分账。
    EXPECT_EQ(2L, Ledger::allocated()[4]);
    EXPECT_EQ(2L, Ledger::freed()[4]);
    EXPECT_EQ(2L, Ledger::allocated()[3]);
    EXPECT_EQ(0L, Ledger::freed()[3]);
  }
  // 析构后每个 id 的账各自平：id=4 分配/释放各 2（旧节点），id=3 各 2（新节点）。
  EXPECT_EQ(2L, Ledger::freed()[4]);
  EXPECT_EQ(2L, Ledger::freed()[3]);
  EXPECT_TRUE(Ledger::balanced());
}

// 分配器相等（同 id）：O(1) 窃取语义保持不变，元素/源状态正确。
// REGRESSION: HUNT-R1-C2-03
TEST(ContainerRegression, HuntR1C203ListTagMoveAssignEqualAllocatorsStillSteals)
{
  Ledger::reset();
  {
    PropList source(PropAlloc<int>(5));
    source.push_back(100);

    PropList target(PropAlloc<int>(5));
    target.push_back(200);

    long allocations_before = Ledger::total_allocated();

    target = cxx14::move(source);

    EXPECT_EQ(5, target.get_allocator().id());
    const int expected[1] = {100};
    expect_sequence(target, expected, 1);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(allocations_before, Ledger::total_allocated());
  }
  EXPECT_TRUE(Ledger::balanced());
}

// 自 tag 移动赋值是 no-op（自移动守卫），内容与分账不受影响。
// REGRESSION: HUNT-R1-C2-03
TEST(ContainerRegression, HuntR1C203ListTagSelfMoveAssignIsNoOp)
{
  Ledger::reset();
  {
    PropList values(PropAlloc<int>(6));
    values.push_back(1);
    values.push_back(2);
    values.push_back(3);

    long allocations_before = Ledger::total_allocated();

    values = cxx14::move(values);

    EXPECT_EQ(6, values.get_allocator().id());
    const int expected[3] = {1, 2, 3};
    expect_sequence(values, expected, 3);
    EXPECT_EQ(allocations_before, Ledger::total_allocated());
  }
  EXPECT_TRUE(Ledger::balanced());
}
