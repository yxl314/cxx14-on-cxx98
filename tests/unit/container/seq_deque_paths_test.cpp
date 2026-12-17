// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：`deque` 覆盖率缺口（多节点 + 异常回滚臂）单元测试。
//
// 契约来源：docs/test-contract/container-sequences.md §1.3（行 53–68，A/B 类）
// 的异常保证与分块边界承诺；测试只经公开聚合头调用公开接口，无平台/编译器分支，
// 纯 C++98 + gtest 1.8.1。
//
// 本 TU 只补 seq_deque_test.cpp 尚未触发的「多节点常规路径」与「元素构造抛出的
// destroy/landing-pad 回滚臂」：抛出型元素的预算、上限分配器、节点分配失败注入
// 全部在文件内定义，不使用平台 API、不修改库。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

#include "unit/container/seq_support_alloc.hpp"
#include "unit/container/seq_support_types.hpp"

namespace
{

// ---------------------------------------------------------------------------
// PathThrower：拷贝构造预算耗尽即抛；alive 计数用于断言异常回滚不泄漏/不重复析构。
// ---------------------------------------------------------------------------
class PathThrower
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& copies()
  {
    static int value = 0;
    return value;
  }
  static void reset(int copy_budget)
  {
    alive() = 0;
    copies() = copy_budget;
  }

  explicit PathThrower(int value_ = 0) : value(value_) { ++alive(); }

  PathThrower(const PathThrower& other) : value(other.value)
  {
    if (copies() <= 0)
      throw std::runtime_error("PathThrower: copy budget exhausted");
    --copies();
    ++alive();
  }

  PathThrower& operator=(const PathThrower& other)
  {
    value = other.value;
    return *this;
  }

  ~PathThrower() { --alive(); }

  int value;
};

// ---------------------------------------------------------------------------
// PathDefaultThrower：默认构造预算耗尽即抛（deque(n)/resize(n) 的默认构造回滚）。
// ---------------------------------------------------------------------------
class PathDefaultThrower
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int default_budget)
  {
    alive() = 0;
    budget() = default_budget;
  }

  PathDefaultThrower()
  {
    if (budget() <= 0)
      throw std::runtime_error("PathDefaultThrower: budget exhausted");
    --budget();
    ++alive();
  }

  PathDefaultThrower(const PathDefaultThrower&) { ++alive(); }

  PathDefaultThrower& operator=(const PathDefaultThrower&) { return *this; }

  ~PathDefaultThrower() { --alive(); }
};

// ---------------------------------------------------------------------------
// PathCtorThrower：定长实参构造预算耗尽即抛（emplace 的节点边界 catch 臂）。
// ---------------------------------------------------------------------------
class PathCtorThrower
{
public:
  static int& alive()
  {
    static int value = 0;
    return value;
  }
  static int& budget()
  {
    static int value = 0;
    return value;
  }
  static void reset(int ctor_budget)
  {
    alive() = 0;
    budget() = ctor_budget;
  }

  explicit PathCtorThrower(int value_ = 0) : value(value_)
  {
    if (budget() <= 0)
      throw std::runtime_error("PathCtorThrower: budget exhausted");
    --budget();
    ++alive();
  }

  PathCtorThrower(const PathCtorThrower& other) : value(other.value)
  {
    ++alive();
  }

  PathCtorThrower& operator=(const PathCtorThrower& other)
  {
    value = other.value;
    return *this;
  }

  ~PathCtorThrower() { --alive(); }

  int value;
};

// 大于 512 字节的元素：deque 的「单元素节点」分块边界（512/sizeof 取 1）。
struct DequeBig
{
  DequeBig() { data[0] = 0; }
  char data[600];
};

// ---------------------------------------------------------------------------
// CapAlloc：把 max_size() 压到固定元素上限（20），用于可移植地触发
// deque::_M_new_elements_at_front/back 的 length_error 分支，不做真实巨分配。
// 分配本身永不失败（上限内的调用都成功）。
// ---------------------------------------------------------------------------
template <typename T>
class CapAlloc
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
    typedef CapAlloc<U> other;
  };

  CapAlloc() { }
  template <typename U>
  CapAlloc(const CapAlloc<U>&)
  {
  }

  pointer allocate(size_type n, const void* = 0)
  {
    if (n > max_size())
      throw std::bad_alloc();
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void deallocate(pointer p, size_type) { ::operator delete(static_cast<void*>(p)); }

  size_type max_size() const { return 20; }

  void construct(pointer p, const T& value) { new (static_cast<void*>(p)) T(value); }

  void destroy(pointer p) { p->~T(); }
};

template <typename T, typename U>
inline bool operator==(const CapAlloc<T>&, const CapAlloc<U>&)
{
  return true;
}

template <typename T, typename U>
inline bool operator!=(const CapAlloc<T>&, const CapAlloc<U>&)
{
  return false;
}

// 60 字节元素：deque 每节点 8 个元素（512/60），使 size 15 只需 2 个节点即可
// 逼近 max_size()==20 的 length_error 判定。
struct CapElement
{
  CapElement() : payload(0) { }
  explicit CapElement(int value_) : payload(value_) { }
  int payload;
  char pad[56];
};

typedef cxx14::deque<int> IntDeque;
typedef cxx14::deque<seq_support::Multi> MultiDeque;
typedef cxx14::deque<seq_support::Tracked> TrackedDeque;
typedef cxx14::deque<PathThrower> ThrowerDeque;
typedef cxx14::deque<PathDefaultThrower> DefaultThrowerDeque;
typedef cxx14::deque<PathCtorThrower> CtorThrowerDeque;
typedef cxx14::deque<int, seq_support::IdAlloc<int> > IdIntDeque;
typedef cxx14::deque<CapElement, CapAlloc<CapElement> > CapDeque;

} // namespace

// ---------------------------------------------------------------------------
// 多节点常规路径：deque(n)/deque(n,v)/区间构造/fill-assign 的逐节点循环与跨节点
// fill 重载（gcov 此前只执行了「尾节点不满一次」的路径）。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, MultiNodeInitializationAndFillAssign)
{
  IntDeque defaulted(300);
  EXPECT_EQ(static_cast<std::size_t>(300), defaulted.size());
  EXPECT_EQ(0, defaulted[0]);
  EXPECT_EQ(0, defaulted[299]);

  IntDeque filled(300, 7);
  EXPECT_EQ(static_cast<std::size_t>(300), filled.size());
  EXPECT_EQ(7, filled[299]);

  int raw[300];
  for (int i = 0; i < 300; ++i)
    raw[i] = i;
  IntDeque ranged(raw, raw + 300);
  EXPECT_EQ(static_cast<std::size_t>(300), ranged.size());
  EXPECT_EQ(0, ranged.front());
  EXPECT_EQ(299, ranged.back());

  // fill-assign 增长：先跨节点填充（cxx14::fill 的 deque 迭代器重载，
  // 覆盖「中间整节点循环 + 首尾节点分支」），再在尾部补齐。
  IntDeque assigned(static_cast<std::size_t>(300), 1);
  assigned.assign(static_cast<std::size_t>(600), 9); // 先跨节点 fill 现有区间，再尾部补齐
  EXPECT_EQ(static_cast<std::size_t>(600), assigned.size());
  EXPECT_EQ(9, assigned[0]);
  EXPECT_EQ(9, assigned[599]);

  // fill-assign 收缩：擦除后再 fill 剩余区间。
  assigned.assign(static_cast<std::size_t>(5), 3);
  EXPECT_EQ(static_cast<std::size_t>(5), assigned.size());
  EXPECT_EQ(3, assigned[4]);
}

// ---------------------------------------------------------------------------
// resize(n,v) 收缩 / 拷贝赋值「目标不小于源」/ 比较短臂 / erase 三处搬移。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, ResizeCopyAssignCompareEraseBranches)
{
  IntDeque values(10, 42);
  values.resize(static_cast<std::size_t>(3), 99);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  EXPECT_EQ(42, values[0]);
  values.resize(static_cast<std::size_t>(3), 99); // 等长：两条 else-if 均不进入
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
  values.resize(static_cast<std::size_t>(0), 99);
  EXPECT_TRUE(values.empty());

  // 拷贝赋值：目标容量/长度大于源 → copy + _M_erase_at_end。
  IntDeque target(300, 1);
  IntDeque source(100, 5);
  target = source;
  EXPECT_EQ(static_cast<std::size_t>(100), target.size());
  EXPECT_EQ(5, target[99]);

  // operator==：长度不同时短路（不做逐元素比较）。
  IntDeque shorter(2, 1);
  IntDeque longer(3, 1);
  EXPECT_FALSE(shorter == longer);
  EXPECT_TRUE(shorter != longer);
  EXPECT_TRUE(shorter == IntDeque(2, 1));

  // erase 单点：索引落在后半区且后继非尾（__move_a 搬移臂）。
  IntDeque tail;
  for (int i = 0; i < 100; ++i)
    tail.push_back(i);
  tail.erase(tail.begin() + 60);
  EXPECT_EQ(static_cast<std::size_t>(99), tail.size());
  EXPECT_EQ(61, tail[60]);

  // erase 区间：前半区且首非 begin（__move_backward_a 臂）。
  IntDeque front_range;
  for (int i = 0; i < 100; ++i)
    front_range.push_back(i);
  front_range.erase(front_range.begin() + 3, front_range.begin() + 8);
  EXPECT_EQ(static_cast<std::size_t>(95), front_range.size());
  EXPECT_EQ(8, front_range[3]);

  // erase 区间：后半区且尾非 end（__move_a 臂）。
  IntDeque back_range;
  for (int i = 0; i < 100; ++i)
    back_range.push_back(i);
  back_range.erase(back_range.begin() + 90, back_range.begin() + 95);
  EXPECT_EQ(static_cast<std::size_t>(95), back_range.size());
  EXPECT_EQ(95, back_range[90]);
}

// ---------------------------------------------------------------------------
// shrink_to_fit 的「前/后余量足够 → 拷贝到恰好 size 的临时容器后 swap」路径，
// 以及「前有空洞但总余量不足一个节点 → 直接返回 false」路径。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, ShrinkToFitCopyAndSwap)
{
  // 200 push_back + 100 pop_front：前余量 100、后余量 56，合计 >= 一个节点。
  IntDeque values;
  for (int i = 0; i < 200; ++i)
    values.push_back(i);
  for (int i = 0; i < 100; ++i)
    values.pop_front();
  EXPECT_EQ(static_cast<std::size_t>(100), values.size());
  values.shrink_to_fit();
  EXPECT_EQ(static_cast<std::size_t>(100), values.size());
  EXPECT_EQ(100, values.front());
  EXPECT_EQ(199, values.back());

  // 124 push_front + 120 push_back：前余量 4、后余量 8，合计 < 一个节点。
  IntDeque ragged;
  for (int i = 1; i <= 124; ++i)
    ragged.push_front(i);
  for (int i = 125; i <= 244; ++i)
    ragged.push_back(i);
  const std::size_t before = ragged.size();
  ragged.shrink_to_fit();
  EXPECT_EQ(before, ragged.size());
  EXPECT_EQ(244, ragged.back());
}

// ---------------------------------------------------------------------------
// 迭代器 operator<：同节点比较（cur 臂）与跨节点比较（node 臂）。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, IteratorLessBothArms)
{
  IntDeque values;
  for (int i = 0; i < 300; ++i)
    values.push_back(i);

  IntDeque::iterator first = values.begin();
  EXPECT_TRUE(first < first + 5);       // 同节点：cur 比较
  EXPECT_FALSE(first + 5 < first);      // 同节点：cur 比较反向
  EXPECT_TRUE(first < first + 200);     // 跨节点：node 比较
  EXPECT_FALSE(first + 200 < first + 5); // 跨节点反向
  EXPECT_TRUE(values.begin() + 200 < values.end() - 1);
}

// ---------------------------------------------------------------------------
// 单元素 > 512 字节：deque 分块大小为 1（__deque_buf_size 的另一臂）。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, OversizedElementsSingleSlotNodes)
{
  cxx14::deque<DequeBig> values;
  DequeBig item;
  item.data[0] = 1;
  values.push_back(item);
  values.push_back(item);
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
  EXPECT_EQ(1, values.front().data[0]);
  values.push_back(item);
  values.pop_front();
  EXPECT_EQ(static_cast<std::size_t>(2), values.size());
}

// ---------------------------------------------------------------------------
// 异常回滚：fill-insert 在 begin()/end() 的填充构造抛出。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, FillInsertAtEndsRollback)
{
  PathThrower::reset(100000);
  {
    ThrowerDeque values(static_cast<std::size_t>(128));
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());

    PathThrower probe(7);
    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.begin(), static_cast<std::size_t>(5), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
    EXPECT_EQ(0, values.front().value);

    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.end(), static_cast<std::size_t>(5), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
    EXPECT_EQ(0, values[127].value);
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 异常回滚：范围 insert 在 begin()/end() 的拷贝构造抛出。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, RangeInsertAtEndsRollback)
{
  PathThrower::reset(100000);
  {
    ThrowerDeque values(static_cast<std::size_t>(128));
    PathThrower extra[5];
    for (int i = 0; i < 5; ++i)
      extra[i].value = i + 1;

    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.begin(), extra, extra + 5),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());

    PathThrower::copies() = 0;
    EXPECT_THROW(values.insert(values.end(), extra, extra + 5),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 异常回滚：中间 fill-insert 的 __uninitialized_move_a 抛出（仅 __x_copy 成功）。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, FillInsertMiddleMoveRollback)
{
  PathThrower::reset(100000);
  {
    ThrowerDeque values(static_cast<std::size_t>(128));
    PathThrower probe(7);

    // __x_copy 成功（1 次拷贝），随后搬移首元素时抛出 -> move_a 的 catch。
    PathThrower::copies() = 1;
    EXPECT_THROW(values.insert(values.begin() + 10, static_cast<std::size_t>(5), probe),
                 std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(128), values.size());
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 异常/正常路径：__uninitialized_move_fill（前侧搬移 + 填充）与
// __uninitialized_fill_move（后侧填充 + 搬移），各含成功与填充/搬移抛出的 catch 臂。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, MoveFillAndFillMovePaths)
{
  PathThrower::reset(1000000);
  {
    PathThrower probe(7);

    // 前侧 n > elems_before：move_fill 成功路径（2 个搬移 + 8 次填充）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 2, static_cast<std::size_t>(10), probe);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(7, inserted->value);
    }

    // 前侧 move_fill：__x_copy(1) + 2 次搬移后填充抛出（catch 回滚）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 3;
      EXPECT_THROW(values.insert(values.begin() + 2, static_cast<std::size_t>(10),
                                 probe),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }

    // 后侧 elems_after <= n：fill_move 成功路径（4 次填充后再搬移 6 个）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 122, static_cast<std::size_t>(10), probe);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(7, inserted->value);
      EXPECT_EQ(0, values[132].value); // 原有元素（默认构造值 0）被搬到尾部
    }

    // 后侧 fill_move：__x_copy(1) + 4 次填充后搬移抛出（catch 回滚）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 5;
      EXPECT_THROW(values.insert(values.begin() + 122, static_cast<std::size_t>(10),
                                 probe),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 异常/正常路径：范围 insert 的 __uninitialized_move_copy（前侧）与
// __uninitialized_copy_move（后侧），各含成功与抛出 catch 臂。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, MoveCopyAndCopyMovePaths)
{
  PathThrower::reset(1000000);
  {
    PathThrower extra[10];
    for (int i = 0; i < 10; ++i)
      extra[i].value = i + 1;

    // 前侧 n > elemsbefore：move_copy 成功（2 次搬移 + 8 次区间拷贝）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 2, extra, extra + 10);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(1, inserted->value);
    }

    // 前侧 move_copy：2 次搬移后区间拷贝抛出（catch 回滚）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 2;
      EXPECT_THROW(values.insert(values.begin() + 2, extra, extra + 10),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }

    // 后侧 elemsafter <= n：copy_move 成功（尾部 4 个搬到新节点、6 个旧元素后移，
    // 再把区间头部拷回插入点）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      ThrowerDeque::iterator inserted =
          values.insert(values.begin() + 122, extra, extra + 10);
      EXPECT_EQ(static_cast<std::size_t>(138), values.size());
      EXPECT_EQ(1, inserted->value);
      EXPECT_EQ(7, values[128].value);
    }

    // 后侧 copy_move：4 次区间拷贝后搬移抛出（catch 回滚）。
    {
      ThrowerDeque values(static_cast<std::size_t>(128));
      PathThrower::copies() = 4;
      EXPECT_THROW(values.insert(values.begin() + 122, extra, extra + 10),
                   std::runtime_error);
      EXPECT_EQ(static_cast<std::size_t>(128), values.size());
      PathThrower::copies() = 1000000;
    }
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 异常回滚：push_back/push_front 在节点边界（aux 路径）的元素构造抛出。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, NodeBoundaryPushRollback)
{
  PathThrower::reset(100000);
  {
    // push_back 慢路径：127 个元素后下一个 push_back 进入 _M_push_back_aux。
    ThrowerDeque back_values(static_cast<std::size_t>(127));
    PathThrower probe(9);
    PathThrower::copies() = 0;
    EXPECT_THROW(back_values.push_back(probe), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(127), back_values.size());
    EXPECT_EQ(0, back_values.back().value);

    // push_front 慢路径：空 deque 的第一个 push_front 就在 aux 上构造。
    ThrowerDeque front_values;
    PathThrower::copies() = 0;
    EXPECT_THROW(front_values.push_front(probe), std::runtime_error);
    EXPECT_TRUE(front_values.empty());
  }
  EXPECT_EQ(0, PathThrower::alive());

  PathCtorThrower::reset(100000);
  {
    CtorThrowerDeque back_values(static_cast<std::size_t>(127));
    PathCtorThrower::budget() = 0;
    EXPECT_THROW(back_values.emplace_back(5), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(127), back_values.size());

    CtorThrowerDeque front_values;
    PathCtorThrower::budget() = 0;
    EXPECT_THROW(front_values.emplace_front(5), std::runtime_error);
    EXPECT_TRUE(front_values.empty());
  }
  EXPECT_EQ(0, PathCtorThrower::alive());
}

// ---------------------------------------------------------------------------
// 异常回滚：deque(n) 默认构造 / deque(n,v) 填充构造 / resize(n) 默认追加在中途抛出。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, DefaultAndFillInitializeRollback)
{
  PathDefaultThrower::reset(1000);
  {
    // 默认构造成功：逐节点 __uninitialized_default_a 快照。
    DefaultThrowerDeque healthy(static_cast<std::size_t>(300));
    EXPECT_EQ(static_cast<std::size_t>(300), healthy.size());
  }
  EXPECT_EQ(0, PathDefaultThrower::alive());

  PathDefaultThrower::reset(100); // 第 101 个默认构造抛出
  EXPECT_THROW(DefaultThrowerDeque broken(static_cast<std::size_t>(300)),
               std::runtime_error);
  EXPECT_EQ(0, PathDefaultThrower::alive());

  PathDefaultThrower::reset(1000000);
  {
    DefaultThrowerDeque values(static_cast<std::size_t>(10));
    PathDefaultThrower::budget() = 0;
    EXPECT_THROW(values.resize(static_cast<std::size_t>(300)), std::runtime_error);
    EXPECT_EQ(static_cast<std::size_t>(10), values.size());
  }
  EXPECT_EQ(0, PathDefaultThrower::alive());

  PathThrower::reset(1000000);
  {
    ThrowerDeque healthy(static_cast<std::size_t>(300), PathThrower(1));
    EXPECT_EQ(static_cast<std::size_t>(300), healthy.size());
  }
  EXPECT_EQ(0, PathThrower::alive());

  PathThrower::reset(100); // 第 101 次填充拷贝抛出
  EXPECT_THROW(ThrowerDeque broken(static_cast<std::size_t>(300), PathThrower(1)),
               std::runtime_error);
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 异常回滚：区间构造（forward 迭代器）在逐节点拷贝中途抛出。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, RangeInitializeRollback)
{
  PathThrower::reset(1000000);
  {
    PathThrower source[300];
    for (int i = 0; i < 300; ++i)
      source[i].value = i;

    PathThrower::copies() = 100; // 逐节点拷贝到第 101 个时抛出
    EXPECT_THROW(ThrowerDeque broken(source, source + 300), std::runtime_error);
  }
  EXPECT_EQ(0, PathThrower::alive());
}

// ---------------------------------------------------------------------------
// 节点分配失败注入：_M_new_elements_at_front/back 的多节点分配回滚。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, NewElementsAllocationRollback)
{
  // 正常多节点追加（后侧）：_M_new_elements_at_back 的逐节点分配循环。
  IntDeque grown;
  grown.insert(grown.end(), static_cast<std::size_t>(300), 7);
  EXPECT_EQ(static_cast<std::size_t>(300), grown.size());
  EXPECT_EQ(7, grown.back());

  // 正常多节点前插（前侧）：_M_new_elements_at_front。
  IntDeque front_grown;
  front_grown.insert(front_grown.begin(), static_cast<std::size_t>(300), 8);
  EXPECT_EQ(static_cast<std::size_t>(300), front_grown.size());
  EXPECT_EQ(8, front_grown.front());

  seq_support::AllocStats::reset();
  {
    IdIntDeque values;
    // 第 1 次节点分配成功、第 2 次失败 -> 回滚已分配节点后重抛。
    seq_support::AllocStats::fail_after() = 1;
    EXPECT_THROW(values.insert(values.begin(), static_cast<std::size_t>(300), 1),
                 std::bad_alloc);
    EXPECT_TRUE(values.empty());
    seq_support::AllocStats::fail_after() = -1;
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());

  seq_support::AllocStats::reset();
  {
    IdIntDeque values;
    for (int i = 0; i < 10; ++i)
      values.push_back(i); // 非空：insert(end,...) 走尾部扩容路径
    seq_support::AllocStats::fail_after() = 1;
    EXPECT_THROW(values.insert(values.end(), static_cast<std::size_t>(300), 1),
                 std::bad_alloc);
    EXPECT_EQ(static_cast<std::size_t>(10), values.size());
    seq_support::AllocStats::fail_after() = -1;
  }
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// ---------------------------------------------------------------------------
// 上限分配器：超 max_size 的前/后侧扩容插入抛 length_error（不做真实巨分配）。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, NewElementsLengthError)
{
  CapDeque front_values(static_cast<std::size_t>(15));
  EXPECT_EQ(static_cast<std::size_t>(15), front_values.size());
  EXPECT_THROW(front_values.insert(front_values.begin(), static_cast<std::size_t>(6),
                                   CapElement(1)),
               std::length_error);
  EXPECT_EQ(static_cast<std::size_t>(15), front_values.size());

  CapDeque back_values(static_cast<std::size_t>(15));
  EXPECT_THROW(back_values.insert(back_values.end(), static_cast<std::size_t>(6),
                                  CapElement(1)),
               std::length_error);
  EXPECT_EQ(static_cast<std::size_t>(15), back_values.size());
}

// ---------------------------------------------------------------------------
// 拷贝赋值在目标不小于源时走 copy + erase 收尾；顺带验证大小相等（无收尾）与
// 目标更小的增长路径都保持内容正确。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, CopyAssignmentThreeLengths)
{
  IntDeque base;
  for (int i = 0; i < 300; ++i)
    base.push_back(i);

  IntDeque equal_target;
  for (int i = 0; i < 300; ++i)
    equal_target.push_front(-i);
  equal_target = base;
  EXPECT_EQ(static_cast<std::size_t>(300), equal_target.size());
  EXPECT_EQ(0, equal_target.front());
  EXPECT_EQ(299, equal_target.back());

  IntDeque small_target(2, -1);
  small_target = base; // 目标更小：insert 增长路径
  EXPECT_EQ(static_cast<std::size_t>(300), small_target.size());
  EXPECT_EQ(299, small_target.back());

  IntDeque large_target(500, -1);
  large_target = base; // 目标更大：copy + _M_erase_at_end 路径
  EXPECT_EQ(static_cast<std::size_t>(300), large_target.size());
  EXPECT_EQ(150, large_target[150]);
}

// ---------------------------------------------------------------------------
// 有状态分配器下 tag 移动构造的 allocator 相等分支（O(1) 接管存储）。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, TagMoveConstructorEqualAllocator)
{
  typedef seq_support::IdAlloc<seq_support::Tracked> Alloc;
  typedef cxx14::deque<seq_support::Tracked, Alloc> TrackedDeque2;
  seq_support::AllocStats::reset();
  seq_support::Tracked::reset();
  {
    TrackedDeque2 source(Alloc(1));
    source.push_back(seq_support::Tracked(1));
    source.push_back(seq_support::Tracked(2));
    TrackedDeque2 moved(cxx14::move(source), Alloc(1));
    EXPECT_EQ(static_cast<std::size_t>(2), moved.size());
    EXPECT_EQ(1, moved.front().value);
    EXPECT_EQ(2, moved.back().value);
    EXPECT_TRUE(source.empty()); // 相等分配器按 O(1) 语义搬到目标后源为空
  }
  EXPECT_EQ(0, seq_support::Tracked::alive());
  EXPECT_TRUE(seq_support::AllocStats::balanced());
}

// ---------------------------------------------------------------------------
// 中间 range-insert 的 back 侧路径（elemsafter > n 与 <= n 两臂）+ copy_backward
// 的节点边界（__llen / __rlen 为 0 的重整臂）。
// ---------------------------------------------------------------------------
TEST(SeqDequePaths, RangeInsertBackSideAndCopyBackwardBoundaries)
{
  int raw[128];
  for (int i = 0; i < 128; ++i)
    raw[i] = 1000 + i;

  // size 384（3 个整节点）+ 在 250 处插 128 个：finish 与 finish-n 都恰好落在
  // 节点起点，触发 copy_backward 的 __llen==0 / __rlen==0 重整。
  IntDeque values;
  for (int i = 0; i < 384; ++i)
    values.push_back(i);
  values.insert(values.begin() + 250, raw, raw + 128);
  EXPECT_EQ(static_cast<std::size_t>(512), values.size());
  EXPECT_EQ(249, values[249]);
  EXPECT_EQ(1000, values[250]);
  EXPECT_EQ(1127, values[377]);
  EXPECT_EQ(250, values[378]);
  EXPECT_EQ(383, values[511]);

  // elemsafter > n 且非节点边界。
  IntDeque other;
  for (int i = 0; i < 400; ++i)
    other.push_back(i);
  other.insert(other.begin() + 300, raw, raw + 20);
  EXPECT_EQ(static_cast<std::size_t>(420), other.size());
  EXPECT_EQ(1000, other[300]);
  EXPECT_EQ(299, other[299]);
  EXPECT_EQ(300, other[320]);

  // 前侧 range-insert（elemsbefore < length/2，elemsbefore >= n 与 < n 两臂）。
  IntDeque front_values;
  for (int i = 0; i < 384; ++i)
    front_values.push_back(i);
  front_values.insert(front_values.begin() + 150, raw, raw + 100);
  EXPECT_EQ(static_cast<std::size_t>(484), front_values.size());
  EXPECT_EQ(149, front_values[149]);
  EXPECT_EQ(1000, front_values[150]);
  front_values.insert(front_values.begin() + 2, raw, raw + 100);
  EXPECT_EQ(static_cast<std::size_t>(584), front_values.size());
  EXPECT_EQ(1000, front_values[2]);
}
