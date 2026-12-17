// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-EX-B8 —— 容器 emplace 族“非 const 左值引用”重载。
//
// 缺陷行为（修复前）：vector/deque/list/forward_list 与关联/无序容器的
// emplace / emplace_back / emplace_front / emplace_after / emplace_hint 只有
// `const _A1& ...` 定长重载；非 const 左值实参被升级为 const 引用，导致
// “元素构造函数要求非 const 左值引用形参”的类型（节点池对象、引用成员）
// 无法就地构造，只能先显式构造再 tag 搬移。
//
// 修复后固化：非 const 左值实参按非 const 引用转发（元素构造绑定原对象，
// 地址一致、无额外拷贝）；const 左值/临时量仍走既有 const& 档；tag 移动与
// 异常安全不变。只使用公开聚合头；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

namespace
{

// 可观察构造来源：引用构造记录绑定源地址，拷贝构造只计数。
class SourceProbe
{
public:
  static const void*& bound_source()
  {
    static const void* value = 0;
    return value;
  }
  static int& ref_ctors()
  {
    static int value = 0;
    return value;
  }
  static int& copy_ctors()
  {
    static int value = 0;
    return value;
  }
  static void reset()
  {
    bound_source() = 0;
    ref_ctors() = 0;
    copy_ctors() = 0;
  }

  explicit SourceProbe(int value_ = 0) : value(value_) { }

  SourceProbe(const SourceProbe& other) : value(other.value)
  { ++copy_ctors(); }

  SourceProbe(SourceProbe& other) : value(other.value)
  {
    ++ref_ctors();
    bound_source() = &other;
  }

  SourceProbe(SourceProbe& other, int& a1) : value(other.value + a1)
  {
    ++ref_ctors();
    bound_source() = &other;
  }

  SourceProbe(SourceProbe& other, int& a1, int& a2)
      : value(other.value + a1 + a2)
  {
    ++ref_ctors();
    bound_source() = &other;
  }

  SourceProbe(SourceProbe& other, int& a1, int& a2, int& a3)
      : value(other.value + a1 + a2 + a3)
  {
    ++ref_ctors();
    bound_source() = &other;
  }

  ~SourceProbe() { }

  int value;
};

inline bool operator<(const SourceProbe& lhs, const SourceProbe& rhs)
{
  return lhs.value < rhs.value;
}
struct SourceProbeHash
{
  std::size_t operator()(const SourceProbe& probe) const
  { return static_cast<std::size_t>(probe.value); }
};

struct SourceProbeEqual
{
  bool operator()(const SourceProbe& lhs, const SourceProbe& rhs) const
  { return lhs.value == rhs.value; }
};

// 节点池：元素构造函数要求非 const 引用池对象，并把引用存为成员。
class NodePool
{
public:
  explicit NodePool(int id_ = 0) : id(id_) { }
  int id;
};

class PoolNode
{
public:
  PoolNode(NodePool& pool_, int key_) : pool(pool_), key(key_) { }
  PoolNode(const PoolNode& other) : pool(other.pool), key(other.key) { }
  NodePool& pool;
  int key;
};

inline bool operator<(const PoolNode& lhs, const PoolNode& rhs)
{
  return lhs.key < rhs.key;
}

// 仅 tag 移动入口的类型（C++14 move-only 的 C++98 载体）。
class TagOnly
{
public:
  explicit TagOnly(int value_ = 0) : value(value_) { }

  TagOnly(const cxx14::tag<TagOnly>& other) : value(other.get().value)
  { other.get().value = -1; }

  TagOnly& operator=(const cxx14::tag<TagOnly>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }

  ~TagOnly() { }

  int value;

private:
  TagOnly(const TagOnly&);
  TagOnly& operator=(const TagOnly&);
};

// 构造抛异常 + 存活计数（异常安全回归）。
class ThrowNode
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
  static void reset()
  {
    alive() = 0;
    budget() = 0;
  }

  explicit ThrowNode(int value_ = 0) : value(value_) { ++alive(); }

  ThrowNode(const ThrowNode& other) : value(other.value) { ++alive(); }

  ThrowNode(ThrowNode& other) : value(other.value)
  {
    if (budget() <= 0)
      throw 1;
    --budget();
    ++alive();
  }

  ~ThrowNode() { --alive(); }

  int value;
};

inline bool operator<(const ThrowNode& lhs, const ThrowNode& rhs)
{
  return lhs.value < rhs.value;
}

// 断言：恰好一次引用构造，绑定源地址为 source。
void expect_bound_to(const SourceProbe& source)
{
  EXPECT_EQ(1, SourceProbe::ref_ctors());
  EXPECT_EQ(static_cast<const void*>(&source), SourceProbe::bound_source());
}

} // namespace

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8VectorEmplaceForwardsNonConstLvalue)
{
  SourceProbe source(7);
  int extra = 3;

  cxx14::vector<SourceProbe> fast;
  fast.reserve(static_cast<std::size_t>(8));
  SourceProbe::reset();
  fast.emplace_back(source);
  expect_bound_to(source);
  EXPECT_EQ(0, SourceProbe::copy_ctors());
  EXPECT_EQ(7, fast[0].value);

  // 扩容 aux 路径同样绑定原对象（修复前这里只能拷贝）。
  cxx14::vector<SourceProbe> growing;
  growing.reserve(static_cast<std::size_t>(1));
  growing.emplace_back();
  SourceProbe::reset();
  growing.emplace_back(source, extra);
  expect_bound_to(source);
  EXPECT_EQ(10, growing[1].value);

  // 中间位置 emplace：临时对象按引用构造（随后按既有语义搬移进容器）。
  cxx14::vector<SourceProbe> middle;
  middle.reserve(static_cast<std::size_t>(8));
  middle.emplace_back();
  SourceProbe::reset();
  middle.emplace(middle.begin(), source);
  expect_bound_to(source);
  EXPECT_EQ(7, middle[0].value);
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8DequeEmplaceForwardsNonConstLvalue)
{
  SourceProbe source(5);
  int extra = 2;

  cxx14::deque<SourceProbe> values;
  SourceProbe::reset();
  values.emplace_back(source);
  expect_bound_to(source);
  SourceProbe::reset();
  values.emplace_front(source, extra);
  expect_bound_to(source);
  EXPECT_EQ(7, values.front().value);

  cxx14::deque<SourceProbe>::iterator inserted =
      values.emplace(values.begin() + 1, source);
  EXPECT_EQ(5, inserted->value);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8ListAndForwardListForwardNonConstLvalue)
{
  SourceProbe source(9);
  int extra = 4;

  cxx14::list<SourceProbe> values;
  SourceProbe::reset();
  values.emplace_back(source);
  expect_bound_to(source);
  SourceProbe::reset();
  values.emplace_front(source, extra);
  expect_bound_to(source);
  SourceProbe::reset();
  values.emplace(values.begin(), source);
  expect_bound_to(source);
  EXPECT_EQ(static_cast<std::size_t>(3), values.size());

  cxx14::forward_list<SourceProbe> forward;
  SourceProbe::reset();
  forward.emplace_front(source);
  expect_bound_to(source);
  SourceProbe::reset();
  forward.emplace_after(forward.before_begin(), source, extra);
  expect_bound_to(source);
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8VectorBoolKeepsValueSemantics)
{
  cxx14::vector<bool> bits;
  bool yes = true;
  bits.emplace_back(yes);
  bits.emplace(bits.begin(), yes);
  EXPECT_EQ(static_cast<std::size_t>(2), bits.size());
  EXPECT_TRUE(bits[0]);
  EXPECT_TRUE(bits[1]);
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8AssociativeEmplaceForwardsNonConstLvalue)
{
  SourceProbe source(6);
  int extra = 1;
  int key = 4;

  cxx14::set<SourceProbe> unique;
  SourceProbe::reset();
  unique.emplace(source);
  expect_bound_to(source);
  SourceProbe::reset();
  unique.emplace_hint(unique.begin(), source, extra);
  expect_bound_to(source);

  cxx14::multiset<SourceProbe> repeated;
  SourceProbe::reset();
  repeated.emplace(source);
  expect_bound_to(source);

  // map：mapped_type 的引用构造形参（3 元起）直接绑定原对象。
  cxx14::map<int, SourceProbe> mapped;
  SourceProbe::reset();
  mapped.emplace(key, source, extra);
  EXPECT_EQ(1, SourceProbe::ref_ctors());
  EXPECT_EQ(static_cast<const void*>(&source), SourceProbe::bound_source());
  EXPECT_EQ(7, mapped.find(key)->second.value);

  cxx14::multimap<int, SourceProbe> mapped_multi;
  SourceProbe::reset();
  mapped_multi.emplace(key, source, extra);
  EXPECT_EQ(1, SourceProbe::ref_ctors());
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8UnorderedEmplaceForwardsNonConstLvalue)
{
  SourceProbe source(8);
  int extra = 2;
  int key = 3;

  cxx14::unordered_set<SourceProbe, SourceProbeHash, SourceProbeEqual> unique;
  SourceProbe::reset();
  unique.emplace(source);
  expect_bound_to(source);
  SourceProbe::reset();
  unique.emplace_hint(unique.begin(), source, extra);
  expect_bound_to(source);

  cxx14::unordered_map<int, SourceProbe> mapped;
  SourceProbe::reset();
  mapped.emplace(key, source, extra);
  EXPECT_EQ(1, SourceProbe::ref_ctors());
  EXPECT_EQ(10, mapped.find(key)->second.value);

  cxx14::unordered_multimap<int, SourceProbe> mapped_multi;
  SourceProbe::reset();
  mapped_multi.emplace(key, source, extra);
  EXPECT_EQ(1, SourceProbe::ref_ctors());
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8NodePoolReferenceMemberBindsOriginalPool)
{
  NodePool pool(11);
  int key = 2;

  cxx14::vector<PoolNode> vector_values;
  vector_values.reserve(static_cast<std::size_t>(4));
  vector_values.emplace_back(pool, key);
  EXPECT_EQ(&pool, &vector_values[0].pool);
  EXPECT_EQ(2, vector_values[0].key);

  cxx14::deque<PoolNode> deque_values;
  deque_values.emplace_back(pool, key);
  EXPECT_EQ(&pool, &deque_values[0].pool);

  cxx14::list<PoolNode> list_values;
  list_values.emplace_back(pool, key);
  EXPECT_EQ(&pool, &list_values.front().pool);

  cxx14::forward_list<PoolNode> forward_values;
  forward_values.emplace_front(pool, key);
  EXPECT_EQ(&pool, &forward_values.front().pool);

  cxx14::set<PoolNode> set_values;
  set_values.emplace(pool, key);
  EXPECT_EQ(&pool, &set_values.begin()->pool);
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8ConstLvalueAndTemporaryStillUseConstEntry)
{
  const SourceProbe constant(3);

  cxx14::vector<SourceProbe> vector_values;
  vector_values.reserve(static_cast<std::size_t>(4));
  SourceProbe::reset();
  vector_values.emplace_back(constant);
  EXPECT_EQ(0, SourceProbe::ref_ctors());
  EXPECT_EQ(1, SourceProbe::copy_ctors());

  SourceProbe::reset();
  vector_values.emplace_back(SourceProbe(4));
  EXPECT_EQ(0, SourceProbe::ref_ctors());
  EXPECT_EQ(1, SourceProbe::copy_ctors());

  cxx14::list<SourceProbe> list_values;
  SourceProbe::reset();
  list_values.emplace_back(constant);
  EXPECT_EQ(0, SourceProbe::ref_ctors());
  EXPECT_EQ(1, SourceProbe::copy_ctors());
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8TagMoveStillWorksThroughReferenceEntry)
{
  TagOnly source(12);
  {
    cxx14::tag<TagOnly> carrier(cxx14::move(source));
    cxx14::list<TagOnly> values;
    values.emplace_back(carrier);
    EXPECT_EQ(12, values.front().value);
    EXPECT_EQ(-1, source.value);
  }

  TagOnly second(13);
  {
    cxx14::tag<TagOnly> carrier(cxx14::move(second));
    cxx14::vector<TagOnly> values;
    values.reserve(static_cast<std::size_t>(2));
    values.emplace_back(carrier);
    EXPECT_EQ(13, values.front().value);
    EXPECT_EQ(-1, second.value);
  }
}

// REGRESSION: HUNT-EX-B8
TEST(ContainerRegression, HuntExB8CtorThrowKeepsContainerAndLeakFree)
{
  ThrowNode::reset();
  {
    cxx14::vector<ThrowNode> vector_values;
    vector_values.reserve(static_cast<std::size_t>(1));
    vector_values.emplace_back();
    ThrowNode source(1);
    const int alive_before = ThrowNode::alive();
    ThrowNode::budget() = 0;
    EXPECT_ANY_THROW(vector_values.emplace_back(source));
    EXPECT_EQ(static_cast<std::size_t>(1), vector_values.size());
    EXPECT_EQ(alive_before, ThrowNode::alive());
  }
  {
    cxx14::list<ThrowNode> list_values;
    list_values.emplace_back();
    ThrowNode source(2);
    const int alive_before = ThrowNode::alive();
    ThrowNode::budget() = 0;
    EXPECT_ANY_THROW(list_values.emplace_back(source));
    EXPECT_EQ(static_cast<std::size_t>(1), list_values.size());
    EXPECT_EQ(alive_before, ThrowNode::alive());
  }
  {
    cxx14::set<ThrowNode> set_values;
    set_values.emplace(5);
    ThrowNode source(6);
    const int alive_before = ThrowNode::alive();
    ThrowNode::budget() = 0;
    EXPECT_ANY_THROW(set_values.emplace(source));
    EXPECT_EQ(static_cast<std::size_t>(1), set_values.size());
    EXPECT_EQ(alive_before, ThrowNode::alive());
  }
  EXPECT_EQ(0, ThrowNode::alive());
  ThrowNode::reset();
}
