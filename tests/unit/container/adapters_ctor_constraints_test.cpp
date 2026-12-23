// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container：1.1.9 声明/链接审查——适配器构造约束、默认比较器同型与 swap 回归。
//
// 契约来源：docs/test-contract/container-associative.md §1.3 行 27/28/29、
//   §1.5 行 42/43/44/45（1.1.9 新增）。
//
// 1.1.9 修复口径（P0）：
//   * 适配器分配器扩展构造的 SFINAE 旁路参数原为 `void* = 0`，会把调用点
//     多余的 `0`/指针实参吸收成“合法”实参（比 C++14 `_Uses<_Alloc>` 约束宽松）；
//     1.1.9 改为类类型 `detail::container::__adaptor_ctor_pass`（默认构造、无
//     转换构造），`void*` 等指针实参不可再填入旁路位置；
//   * `cxx14::less` 主模板迁入 `cxx14` 顶层后，适配器默认比较器为公开
//     `cxx14::less`，与 `cxx14::container::less` 同型；`priority_queue::swap`
//     的比较器交换改走 `::std::swap`（避免 ADL 带出 `cxx14::swap` 二义）。
//
// 可观察口径（不依赖实现宏/布局）：
//   * `is_constructible` 判定公开构造约束：合法分配器扩展形态可构造、带多余
//     `void*` 旁路实参的形态不可构造；
//   * 默认 `Compare` 类型与公开 `cxx14::less<...>` 同型（`is_same`）；
//   * `priority_queue::swap`（成员/非成员）交换元素与比较器状态（默认
//     `cxx14::less`、显式 `cxx14::less`、有状态自定义比较器、`greater`）；
//   * 适配器右值底层容器构造（C++14 `queue(_Sequence&&)` 等）无 tag 载体入口
//     （B 类边界，1.1.9 登记 #42）：`tag<Sequence>` 不可构造，`tag<queue>` 可。
// 只经公开聚合头；纯 C++98 + gtest（C++98 / C++14 严格档都可编译）。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

typedef cxx14::queue<int> Queue;
typedef cxx14::stack<int> Stack;
typedef cxx14::priority_queue<int> Pq;
typedef cxx14::allocator<int> Alloc;
typedef cxx14::deque<int> SeqDeque;
typedef cxx14::vector<int> SeqVector;
typedef cxx14::less<int> Less;

// 有状态比较器：scale=1 为大顶，scale=-1 为小顶；用于证明 swap 交换了比较器。
struct ScaledCmp
{
  int scale;
  explicit ScaledCmp(int s = 1) : scale(s) { }
  bool operator()(int a, int b) const { return a * scale < b * scale; }
};

typedef cxx14::priority_queue<int, cxx14::vector<int>, ScaledCmp> ScaledPq;
typedef cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > MinPq;

// ADL 定制 swap 比较器：仅可拷贝、不可赋值 + 命名空间内 friend swap。
// GCC 6.4 的 pq::swap 走两阶段无限定 swap 可交换此类比较器；1.1.9 修复后
// 必须同样可用（::std::swap 会要求可赋值而硬错）。
struct AdlOnlyCmp
{
  AdlOnlyCmp() { }
  AdlOnlyCmp(const AdlOnlyCmp &) { }
  bool operator()(int a, int b) const { return a < b; }

private:
  AdlOnlyCmp &operator=(const AdlOnlyCmp &);
  friend void swap(AdlOnlyCmp &, AdlOnlyCmp &) { }
};
typedef cxx14::priority_queue<int, cxx14::vector<int>, AdlOnlyCmp> AdlOnlyPq;

// ADL 定制 swap 计数器比较器：pq::swap 必须调用定制 swap（两阶段语义）。
struct AdlCountCmp
{
  static int swaps;
  AdlCountCmp() { }
  AdlCountCmp(const AdlCountCmp &) { }
  AdlCountCmp &operator=(const AdlCountCmp &) { return *this; }
  bool operator()(int a, int b) const { return a < b; }
  friend void swap(AdlCountCmp &, AdlCountCmp &) { ++swaps; }
};
int AdlCountCmp::swaps = 0;
typedef cxx14::priority_queue<int, cxx14::vector<int>, AdlCountCmp> AdlCountPq;

// 契约 #42（B 类边界）：适配器右值底层容器构造无独立 tag 载体重载，
// 经 `const _Sequence&` + `tag<seq>`→`seq` 隐式转换覆盖（拷贝降级）。
typedef cxx14::tag<SeqDeque> TagDeque;
typedef cxx14::tag<SeqVector> TagVector;
typedef cxx14::tag<Queue> TagQueue;
typedef cxx14::tag<Stack> TagStack;
typedef cxx14::tag<Pq> TagPq;

// 拷贝计数元素：锁“拷贝降级”边界（C++14 标准 / GCC 6.4 的 `_Sequence&&`
// 构造对元素零拷贝；本库此路径逐个拷贝）。
struct CopyCounted
{
  static int copies;
  int value;
  explicit CopyCounted(int v = 0) : value(v) { }
  CopyCounted(const CopyCounted &o) : value(o.value) { ++copies; }
  CopyCounted &operator=(const CopyCounted &o)
  {
    value = o.value;
    ++copies;
    return *this;
  }
};
int CopyCounted::copies = 0;
typedef cxx14::deque<CopyCounted> CopyDeque;
typedef cxx14::queue<CopyCounted> CopyQueue;
typedef cxx14::stack<CopyCounted> CopyStack;

} // namespace

// ---------------------------------------------------------------------------
// 1. 分配器扩展构造约束：合法形态可构造、多余 void* 旁路实参被拒绝
// ---------------------------------------------------------------------------

// CONTRACT: container-associative:43
TEST(AdaptersCtorConstraints, QueueAllocatorCtorsRejectPassArgument)
{
  // 合法分配器扩展形态（C++14 [queue.defn] `_Uses<_Alloc>` 约束为真）。
  // 正测用实际构造而非 `is_constructible`：无 `__is_constructible` 内建的
  // 老编译器（GCC 4.4–4.9）上，本库 `is_constructible` 对 explicit 构造
  // 是既有已登记 B 类假阴性（`type_traits` 契约 §8 #1/#4），断言真值在
  // 真实 GCC 4.4.7 上不可移植。
  Alloc a;
  Queue q1(a);
  SeqDeque d;
  Queue q2(d, a);
  Queue q0;
  Queue q3(q0, a);
  EXPECT_EQ(0u, q1.size());
  EXPECT_EQ(0u, q2.size());
  EXPECT_EQ(0u, q3.size());

  // 修复前 `void* = 0` 旁路参数会把这些形态变成可构造；修复后必须拒绝。
  EXPECT_FALSE((cxx14::is_constructible<Queue, Alloc, void *>::value));
  EXPECT_FALSE(
      (cxx14::is_constructible<Queue, const SeqDeque &, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Queue, const Queue &, Alloc, void *>::value));
}

TEST(AdaptersCtorConstraints, StackAllocatorCtorsRejectPassArgument)
{
  // 正测用实际构造；理由同 QueueAllocatorCtorsRejectPassArgument。
  Alloc a;
  Stack s1(a);
  SeqDeque d;
  Stack s2(d, a);
  Stack s0;
  Stack s3(s0, a);
  EXPECT_EQ(0u, s1.size());
  EXPECT_EQ(0u, s2.size());
  EXPECT_EQ(0u, s3.size());

  EXPECT_FALSE((cxx14::is_constructible<Stack, Alloc, void *>::value));
  EXPECT_FALSE(
      (cxx14::is_constructible<Stack, const SeqDeque &, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Stack, const Stack &, Alloc, void *>::value));
}

TEST(AdaptersCtorConstraints, PriorityQueueAllocatorCtorsRejectPassArgument)
{
  // 正测用实际构造；理由同 QueueAllocatorCtorsRejectPassArgument。
  Alloc a;
  Pq p1(a);
  Pq p2(Less(), a);
  Pq p3(Less(), SeqVector(), a);
  Pq p0;
  Pq p4(p0, a);
  EXPECT_EQ(0u, p1.size());
  EXPECT_EQ(0u, p2.size());
  EXPECT_EQ(0u, p3.size());
  EXPECT_EQ(0u, p4.size());

  EXPECT_FALSE((cxx14::is_constructible<Pq, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Pq, const Less &, Alloc, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Pq, const Less &, const SeqVector &, Alloc,
                                         void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<Pq, const Pq &, Alloc, void *>::value));
}

// ---------------------------------------------------------------------------
// 2. 默认比较器 = 公开 cxx14::less 同型；用户可用 cxx14::less 显式构造
// ---------------------------------------------------------------------------

// CONTRACT: container-associative:44
TEST(AdaptersCtorConstraints, DefaultCompareIsPublicLessType)
{
  typedef cxx14::map<int, int> Map;
  typedef cxx14::multimap<int, int> Multimap;
  typedef cxx14::set<int> Set;
  typedef cxx14::multiset<int> Multiset;

  // 公开面可观察类型：key_compare 与 cxx14::less 同型（非仅语义等价）。
  EXPECT_TRUE((cxx14::is_same<Map::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Multimap::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Set::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Multiset::key_compare, cxx14::less<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Pq::value_compare, cxx14::less<int> >::value));
  EXPECT_TRUE(
      (cxx14::is_same<Pq::value_compare, cxx14::container::less<int> >::value));
  EXPECT_TRUE(
      (cxx14::is_same<cxx14::container::less<int>, cxx14::less<int> >::value));

  // 自定义比较器类型保持不变。
  EXPECT_TRUE((cxx14::is_same<MinPq::value_compare, cxx14::greater<int> >::value));
  EXPECT_TRUE((cxx14::is_same<ScaledPq::value_compare, ScaledCmp>::value));

  // 用公开 cxx14::less 显式构造（修复前 map(cxx14::less<int>()) 无匹配）。
  Less less_cmp;
  Map m(less_cmp);
  m[2] = 20;
  m[1] = 10;
  m[3] = 30;
  EXPECT_EQ(3u, m.size());
  EXPECT_EQ(1, m.begin()->first);
  EXPECT_EQ(10, m.begin()->second);

  Set s(less_cmp);
  s.insert(3);
  s.insert(1);
  EXPECT_EQ(2u, s.size());
  EXPECT_EQ(1, *s.begin());

  // 默认构造的 map/set 与显式 less 构造行为一致（同一比较器类型）。
  Map md;
  md[2] = 20;
  md[1] = 10;
  EXPECT_EQ(1, md.begin()->first);

  // C++14 [priority.queue]：默认比较器为 less<value_type>，大顶堆。
  Pq pq;
  pq.push(3);
  pq.push(1);
  pq.push(2);
  EXPECT_EQ(3, pq.top());
  EXPECT_EQ(3u, pq.size());

  MinPq min_pq;
  min_pq.push(3);
  min_pq.push(1);
  min_pq.push(2);
  EXPECT_EQ(1, min_pq.top());
  EXPECT_EQ(3u, min_pq.size());
}

// ---------------------------------------------------------------------------
// 3. priority_queue::swap 回归（默认 less / 显式 less / 有状态比较器）
// ---------------------------------------------------------------------------

// CONTRACT: container-associative:45
TEST(AdaptersCtorConstraints, PriorityQueueSwapWithDefaultLess)
{
  Pq a;
  a.push(5);
  a.push(1);
  Pq b;
  b.push(7);
  b.push(2);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());

  a.swap(b);
  EXPECT_EQ(2u, a.size());
  EXPECT_EQ(2u, b.size());
  EXPECT_EQ(7, a.top());
  EXPECT_EQ(5, b.top());

  // 非成员 swap（C++14 [priority.queue] 选中分支；经 ADL/限定调用均可）。
  cxx14::swap(a, b);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapWithExplicitPublicLess)
{
  typedef cxx14::priority_queue<int, cxx14::vector<int>, cxx14::less<int> > ExplicitPq;
  Less less_cmp;
  ExplicitPq a(less_cmp);
  a.push(9);
  a.push(4);
  ExplicitPq b(less_cmp);
  b.push(8);
  b.push(6);
  EXPECT_EQ(9, a.top());
  EXPECT_EQ(8, b.top());

  a.swap(b);
  EXPECT_EQ(8, a.top());
  EXPECT_EQ(9, b.top());

  // 交换后再插入，堆序仍由同一 cxx14::less 比较器维持。
  a.push(10);
  EXPECT_EQ(10, a.top());
  b.push(11);
  EXPECT_EQ(11, b.top());
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapExchangesStatefulComparator)
{
  ScaledPq a(ScaledCmp(1)); // 大顶
  a.push(3);
  a.push(1);
  ScaledPq b(ScaledCmp(-1)); // 小顶
  b.push(1);
  b.push(3);
  EXPECT_EQ(3, a.top());
  EXPECT_EQ(1, b.top());

  a.swap(b);
  EXPECT_EQ(2u, a.size());
  EXPECT_EQ(2u, b.size());
  // 元素与比较器一起交换：a 现在是 scale=-1 的 {1,3} → top=1。
  EXPECT_EQ(1, a.top());
  EXPECT_EQ(3, b.top());

  // 继续插入：a 仍为小顶、b 仍为大顶 → 证明比较器状态确实交换。
  a.push(2);
  b.push(2);
  EXPECT_EQ(1, a.top());
  EXPECT_EQ(3, b.top());
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapCallsAdlComparatorSwap)
{
  AdlCountCmp::swaps = 0;
  AdlCountPq a;
  a.push(5);
  a.push(1);
  AdlCountPq b;
  b.push(7);
  b.push(2);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());

  a.swap(b);
  EXPECT_EQ(7, a.top());
  EXPECT_EQ(5, b.top());
  // C++14 [priority.queue] swap 的两阶段比较器交换：定制 swap 必须被调用一次。
  EXPECT_EQ(1, AdlCountCmp::swaps);

  cxx14::swap(a, b);
  EXPECT_EQ(5, a.top());
  EXPECT_EQ(7, b.top());
  EXPECT_EQ(2, AdlCountCmp::swaps);
}

TEST(AdaptersCtorConstraints, PriorityQueueSwapWorksForAdlSwappableOnlyComparator)
{
  AdlOnlyPq a;
  a.push(4);
  a.push(9);
  AdlOnlyPq b;
  b.push(1);
  b.push(6);
  EXPECT_EQ(9, a.top());
  EXPECT_EQ(6, b.top());

  a.swap(b);
  EXPECT_EQ(6, a.top());
  EXPECT_EQ(9, b.top());
  EXPECT_EQ(2u, a.size());
  EXPECT_EQ(2u, b.size());

  cxx14::swap(a, b);
  EXPECT_EQ(9, a.top());
  EXPECT_EQ(6, b.top());
}

// ---------------------------------------------------------------------------
// 4. 适配器右值底层容器构造的 tag 载体缺口（B 类边界 #42）
// ---------------------------------------------------------------------------

// CONTRACT: container-associative:42
TEST(AdaptersCtorConstraints, RvalueSequenceCtorUsesCopyFallbackBoundary)
{
  // 适配器自身 tag 移动可构造（既有 A 面）。正测用实际构造而非
  // `is_constructible`：无 `__is_constructible` 内建的老编译器（GCC 4.4–4.9）
  // 上本库 `is_constructible` 对 explicit 构造是既有 B 类假阴性（type_traits
  // 契约 §8 #1/#4），且 2 参及以上形态在该档恒假；断言真值在真实 GCC 4.4.7
  // 上不可移植。
  Queue qa;
  TagQueue tq(qa);
  Queue qb(tq);
  Stack sa;
  TagStack ts(sa);
  Stack sb(ts);
  Pq pa;
  TagPq tp(pa);
  Pq pb(tp);
  EXPECT_EQ(0u, qb.size());
  EXPECT_EQ(0u, sb.size());
  EXPECT_EQ(0u, pb.size());

  // C++14 `queue(_Sequence&&)` / `stack(_Sequence&&)` /
  // `priority_queue(const Compare&, _Sequence&&)` 无独立 tag 载体重载（B 类
  // 边界 #42）：调用点 `queue(cxx14::move(seq))` 经 `const _Sequence&` 构造 +
  // `tag<seq>`→`seq`（底层容器自身 tag 构造）隐式转换可用，故以下实际构造
  // 可编译；但会先构造临时容器再拷贝进适配器（多 N 次元素拷贝，见
  // RvalueSequenceCtorCopiesElements 用例），并非真正移动。
  SeqDeque td;
  TagDeque ttd(td);
  Queue q2(ttd);
  Stack s2(ttd);
  SeqVector tv;
  TagVector ttv(tv);
  Pq p2(Less(), ttv);
  EXPECT_EQ(0u, q2.size());
  EXPECT_EQ(0u, s2.size());
  EXPECT_EQ(0u, p2.size());

  // 左值底层容器构造仍可用（C++14 `queue(const _Sequence&)` 等）。
  SeqDeque ld;
  Queue q4(ld);
  Stack s4(ld);
  SeqVector lv;
  Pq p4(Less(), lv);
  EXPECT_EQ(0u, q4.size());
  EXPECT_EQ(0u, s4.size());
  EXPECT_EQ(0u, p4.size());

  // 调用面实际可用且结果正确（源容器被搬空）。
  SeqDeque d;
  d.push_back(1);
  d.push_back(2);
  Queue q(cxx14::move(d));
  EXPECT_EQ(2u, q.size());
  EXPECT_EQ(1, q.front());
  EXPECT_EQ(2, q.back());
  EXPECT_EQ(0u, d.size());

  SeqVector v;
  v.push_back(3);
  v.push_back(1);
  Pq pq(Less(), cxx14::move(v));
  EXPECT_EQ(2u, pq.size());
  EXPECT_EQ(3, pq.top());
  EXPECT_EQ(0u, v.size());
}

TEST(AdaptersCtorConstraints, RvalueSequenceCtorCopiesElementsAtBoundary)
{
  CopyDeque dq;
  dq.push_back(CopyCounted(1));
  dq.push_back(CopyCounted(2));
  dq.push_back(CopyCounted(3));
  CopyCounted::copies = 0;
  CopyQueue q(cxx14::move(dq));
  EXPECT_EQ(3u, q.size());
  // B 边界 #42：调用面可用但元素逐个拷贝（C++14 标准 / GCC 6.4 为 0 拷贝）。
  EXPECT_EQ(3, CopyCounted::copies);
  EXPECT_EQ(0u, dq.size());

  CopyDeque ds;
  ds.push_back(CopyCounted(4));
  ds.push_back(CopyCounted(5));
  CopyCounted::copies = 0;
  CopyStack s(cxx14::move(ds));
  EXPECT_EQ(2u, s.size());
  EXPECT_EQ(2, CopyCounted::copies);
  EXPECT_EQ(0u, ds.size());
}

// ---------------------------------------------------------------------------
// 5. 公开 cxx14::less 从聚合头可见且可调用（容器默认比较器的公开消费点）
// ---------------------------------------------------------------------------

TEST(AdaptersCtorConstraints, PublicLessIsCallableAndUsableAsComparator)
{
  Less cmp;
  EXPECT_TRUE(cmp(1, 2));
  EXPECT_FALSE(cmp(2, 1));
  EXPECT_FALSE(cmp(1, 1));

  // 作为 map/set 的比较器直接构造并工作；作为 priority_queue 值比较器工作。
  cxx14::map<int, int, cxx14::less<int> > m(cmp);
  m[5] = 50;
  m[2] = 20;
  EXPECT_EQ(2, m.begin()->first);
  EXPECT_EQ(50, m.rbegin()->second);

  ScaledPq pq(ScaledCmp(1));
  pq.push(4);
  pq.push(6);
  EXPECT_EQ(6, pq.top());
}
