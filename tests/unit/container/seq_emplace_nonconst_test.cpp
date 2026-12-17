// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 序列容器半区：emplace 族“非 const 左值引用”重载（B8）。
//
// 缺陷背景（example/移植问题发现.md B8）：容器的 emplace(pos, ...) /
// emplace_back / emplace_front 历史上只有 const& 定长重载，非 const 左值实参
// 会被升级成 const 引用，无法转发给“要求非 const 左值引用形参”的元素构造
// （典型：节点池对象、引用成员）。修复后：
//   * 非 const 左值实参 → 绑定非 const 引用档，元素构造绑定原对象（地址一致）；
//   * const 左值 / 临时量 → 仍走既有 const& 档（拷贝），行为不变；
//   * 0~8 元上限、tag 移动/复制语义、异常安全与 allocator 行为不变。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/emplace_nonconst_support.hpp"
#include "unit/container/seq_support_types.hpp"

namespace
{

typedef cxx14::vector<emplace_probe::Probe> ProbeVector;
typedef cxx14::deque<emplace_probe::Probe> ProbeDeque;
typedef cxx14::list<emplace_probe::Probe> ProbeList;
typedef cxx14::forward_list<emplace_probe::Probe> ProbeForwardList;
typedef cxx14::queue<emplace_probe::Probe> ProbeQueue;
typedef cxx14::stack<emplace_probe::Probe> ProbeStack;
typedef cxx14::priority_queue<emplace_probe::Probe> ProbePriorityQueue;

typedef cxx14::vector<emplace_probe::Pooled> PooledVector;
typedef cxx14::deque<emplace_probe::Pooled> PooledDeque;
typedef cxx14::list<emplace_probe::Pooled> PooledList;
typedef cxx14::forward_list<emplace_probe::Pooled> PooledForwardList;

typedef cxx14::vector<emplace_probe::ThrowProbe> ThrowProbeVector;
typedef cxx14::deque<emplace_probe::ThrowProbe> ThrowProbeDeque;
typedef cxx14::list<emplace_probe::ThrowProbe> ThrowProbeList;

// 断言“刚才那次元素构造是引用构造，且绑定到 source、元数为 arity”。
void expect_ref_ctor(const emplace_probe::Probe* source, int arity)
{
  EXPECT_EQ(1, emplace_probe::Probe::ref_ctors());
  EXPECT_EQ(static_cast<const void*>(source),
            emplace_probe::Probe::last_source());
  EXPECT_EQ(arity, emplace_probe::Probe::last_arity());
}

} // namespace

// ---------------------------------------------------------------------------
// vector::emplace_back：快路径（有备容量）与扩容 aux 路径都按非 const 引用转发；
// 0~8 元全档。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, VectorEmplaceBackBindsNonConstReference)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  // 快路径：容量充足，就地构造（0 次元素自身拷贝）。
  ProbeVector fast;
  fast.reserve(static_cast<std::size_t>(16));
  emplace_probe::Probe::reset();
  fast.emplace_back(source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  fast.emplace_back(source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  fast.emplace_back(source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  fast.emplace_back(source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  fast.emplace_back(source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  fast.emplace_back(source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  fast.emplace_back(source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  fast.emplace_back(source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);
  EXPECT_EQ(static_cast<std::size_t>(8), fast.size());

  // 扩容 aux 路径：每个元数都在“无剩余容量”的 vector 上触发慢路径。
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source);
    expect_ref_ctor(&source, 1);
  }
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source, a1);
    expect_ref_ctor(&source, 2);
  }
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source, a1, a2);
    expect_ref_ctor(&source, 3);
  }
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
  }
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
  }
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
  }
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
  }
  {
    ProbeVector aux;
    aux.reserve(1);
    aux.emplace_back();
    emplace_probe::Probe::reset();
    aux.emplace_back(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
  }
}

// ---------------------------------------------------------------------------
// vector::emplace(pos, ...)：末尾 pos 复用 emplace_back，中间 pos 先按非 const
// 引用构造临时对象再搬移（与既有 const& 档同一路径）；0~8 元全档。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, VectorEmplacePositionBindsNonConstReference)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  ProbeVector values;
  values.reserve(static_cast<std::size_t>(32));
  values.emplace_back();

  emplace_probe::Probe::reset();
  values.emplace(values.end(), source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);

  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);
  EXPECT_TRUE(values.size() >= static_cast<std::size_t>(17));
}

// ---------------------------------------------------------------------------
// vector<bool>：元素是位代理，非 const 左值实参按值写入（引用档与 const 档
// 可观察的位语义一致）。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, VectorBoolKeepsValueSemantics)
{
  cxx14::vector<bool> bits;
  bool yes = true;
  bool no = false;
  const bool const_yes = true;

  bits.emplace_back(yes);
  bits.emplace_back(no);
  bits.emplace_back(const_yes);
  bits.emplace_back(true);
  EXPECT_EQ(static_cast<std::size_t>(4), bits.size());
  EXPECT_TRUE(bits[0]);
  EXPECT_FALSE(bits[1]);
  EXPECT_TRUE(bits[2]);
  EXPECT_TRUE(bits[3]);

  cxx14::vector<bool>::iterator inserted = bits.emplace(bits.begin(), yes);
  EXPECT_TRUE(*inserted);
  EXPECT_EQ(static_cast<std::size_t>(5), bits.size());
  EXPECT_TRUE(bits[0]);
}

// ---------------------------------------------------------------------------
// deque：两端 emplace 的快路径与节点边界 aux 路径都按非 const 引用转发；
// 0~8 元全档（每条循环跨过节点边界触发 aux）。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, DequeBackAndFrontBindNonConstReferenceAtBoundaries)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source);
    EXPECT_EQ(static_cast<std::size_t>(140), values.size());
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
    EXPECT_EQ(static_cast<const void*>(&source),
              emplace_probe::Probe::last_source());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source, a1);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source, a1, a2);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source, a1, a2, a3);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source, a1, a2, a3, a4);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source, a1, a2, a3, a4, a5);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source, a1, a2, a3, a4, a5, a6);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_back(source, a1, a2, a3, a4, a5, a6, a7);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }

  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source);
    EXPECT_EQ(static_cast<std::size_t>(140), values.size());
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
    EXPECT_EQ(static_cast<const void*>(&source),
              emplace_probe::Probe::last_source());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source, a1);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source, a1, a2);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source, a1, a2, a3);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source, a1, a2, a3, a4);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source, a1, a2, a3, a4, a5);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source, a1, a2, a3, a4, a5, a6);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
  {
    emplace_probe::Probe::reset();
    ProbeDeque values;
    for (int i = 0; i < 140; ++i)
      values.emplace_front(source, a1, a2, a3, a4, a5, a6, a7);
    EXPECT_EQ(140, emplace_probe::Probe::ref_ctors());
  }
}

// deque::emplace(pos, ...)：begin / end / 中间三条分支，0~8 元全档。
TEST(SeqEmplaceNonConst, DequeEmplacePositionPathsBindNonConstReference)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  ProbeDeque values;
  for (int i = 0; i < 20; ++i)
    values.emplace_back(source);

  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace(values.begin(), source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);

  emplace_probe::Probe::reset();
  values.emplace(values.end(), source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace(values.end(), source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);

  ProbeDeque::iterator middle = values.begin() + 10;
  emplace_probe::Probe::reset();
  values.emplace(middle, source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace(middle, source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace(middle, source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace(middle, source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace(middle, source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace(middle, source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace(middle, source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace(middle, source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);
  EXPECT_TRUE(values.size() >= static_cast<std::size_t>(44));
}

// ---------------------------------------------------------------------------
// list：emplace / emplace_back / emplace_front 三入口，节点内就地构造。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, ListAllEntryPointsBindNonConstReference)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  ProbeList values;
  emplace_probe::Probe::reset();
  values.emplace_back(source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace_back(source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace_back(source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace_back(source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace_back(source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace_back(source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace_back(source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace_back(source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);

  emplace_probe::Probe::reset();
  values.emplace_front(source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);

  ProbeList::iterator at = values.begin();
  ++at;
  emplace_probe::Probe::reset();
  values.emplace(at, source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace(at, source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace(at, source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace(at, source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace(at, source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace(at, source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace(at, source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace(at, source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);
  EXPECT_EQ(static_cast<std::size_t>(24), values.size());
}

// ---------------------------------------------------------------------------
// forward_list：emplace_front / emplace_after 两入口。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, ForwardListEntryPointsBindNonConstReference)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  ProbeForwardList values;
  emplace_probe::Probe::reset();
  values.emplace_front(source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace_front(source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);

  ProbeForwardList::iterator at = values.begin();
  ++at;
  emplace_probe::Probe::reset();
  values.emplace_after(at, source);
  expect_ref_ctor(&source, 1);
  emplace_probe::Probe::reset();
  values.emplace_after(at, source, a1);
  expect_ref_ctor(&source, 2);
  emplace_probe::Probe::reset();
  values.emplace_after(at, source, a1, a2);
  expect_ref_ctor(&source, 3);
  emplace_probe::Probe::reset();
  values.emplace_after(at, source, a1, a2, a3);
  expect_ref_ctor(&source, 4);
  emplace_probe::Probe::reset();
  values.emplace_after(at, source, a1, a2, a3, a4);
  expect_ref_ctor(&source, 5);
  emplace_probe::Probe::reset();
  values.emplace_after(at, source, a1, a2, a3, a4, a5);
  expect_ref_ctor(&source, 6);
  emplace_probe::Probe::reset();
  values.emplace_after(at, source, a1, a2, a3, a4, a5, a6);
  expect_ref_ctor(&source, 7);
  emplace_probe::Probe::reset();
  values.emplace_after(at, source, a1, a2, a3, a4, a5, a6, a7);
  expect_ref_ctor(&source, 8);
  std::size_t count = 0;
  for (ProbeForwardList::const_iterator i = values.begin(); i != values.end();
       ++i)
    ++count;
  EXPECT_EQ(static_cast<std::size_t>(16), count);
}

// ---------------------------------------------------------------------------
// 适配器：queue / stack / priority_queue 的 emplace 委派底层容器，非 const
// 引用应一路透传（0~8 元全档）。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, AdaptersForwardNonConstReferences)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  {
    ProbeQueue queue;
    emplace_probe::Probe::reset();
    queue.emplace(source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    queue.emplace(source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    queue.emplace(source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    queue.emplace(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    queue.emplace(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    queue.emplace(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    queue.emplace(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    queue.emplace(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
    EXPECT_EQ(static_cast<std::size_t>(8), queue.size());
  }
  {
    ProbeStack stack;
    emplace_probe::Probe::reset();
    stack.emplace(source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    stack.emplace(source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    stack.emplace(source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    stack.emplace(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    stack.emplace(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    stack.emplace(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    stack.emplace(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    stack.emplace(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
    EXPECT_EQ(static_cast<std::size_t>(8), stack.size());
  }
  {
    ProbePriorityQueue heap;
    emplace_probe::Probe::reset();
    heap.emplace(source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    heap.emplace(source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    heap.emplace(source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    heap.emplace(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    heap.emplace(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    heap.emplace(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    heap.emplace(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    heap.emplace(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
    EXPECT_EQ(static_cast<std::size_t>(8), heap.size());
    EXPECT_EQ(10 + 28, heap.top().value);
  }
}

// ---------------------------------------------------------------------------
// 向后兼容：const 左值、临时量仍走既有 const& 档（拷贝构造，不绑定非 const 引用）。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, ConstLvalueAndTemporaryKeepConstSemantics)
{
  const emplace_probe::Probe constant(5);

  ProbeVector values;
  values.reserve(static_cast<std::size_t>(8));

  emplace_probe::Probe::reset();
  values.emplace_back(constant);
  EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
  EXPECT_EQ(1, emplace_probe::Probe::copy_ctors());
  EXPECT_EQ(5, values[0].value);

  emplace_probe::Probe::reset();
  values.emplace_back(emplace_probe::Probe(6));
  EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
  EXPECT_EQ(1, emplace_probe::Probe::copy_ctors());
  EXPECT_EQ(6, values[1].value);

  emplace_probe::Probe::reset();
  values.emplace(values.end(), constant);
  EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
  EXPECT_EQ(1, emplace_probe::Probe::copy_ctors());

  // 非 const 左值走引用构造：值语义与 const 档一致（都只做一次值复制）。
  emplace_probe::Probe mutable_source(7);
  emplace_probe::Probe::reset();
  values.emplace_back(mutable_source);
  EXPECT_EQ(1, emplace_probe::Probe::ref_ctors());
  EXPECT_EQ(0, emplace_probe::Probe::copy_ctors());
  EXPECT_EQ(7, values.back().value);
}

// ---------------------------------------------------------------------------
// 引用成员 / 节点池场景：元素持非 const 引用成员时，emplace 后成员必须绑定
// 调用方传入的原池对象（不是 const 副本、不是中间临时对象）。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, ReferenceMemberBindsOriginalPool)
{
  emplace_probe::Pool pool(7);
  int key = 3;

  {
    PooledVector values;
    values.reserve(static_cast<std::size_t>(4));
    values.emplace_back(pool, key);
    EXPECT_EQ(&pool, &values[0].pool);
    EXPECT_EQ(3, values[0].key);

    values.emplace_back(pool, key); // 扩容路径也绑定原池
    EXPECT_EQ(&pool, &values[1].pool);
    EXPECT_EQ(&pool, &values[0].pool); // 旧元素拷贝仍绑定原池
  }
  {
    PooledDeque values;
    values.emplace_back(pool, key);
    values.emplace_front(pool, key);
    EXPECT_EQ(&pool, &values[0].pool);
    EXPECT_EQ(&pool, &values[1].pool);
  }
  {
    PooledList values;
    values.emplace_back(pool, key);
    values.emplace_front(pool, key);
    EXPECT_EQ(&pool, &values.front().pool);
    EXPECT_EQ(&pool, &values.back().pool);
  }
  {
    PooledForwardList values;
    values.emplace_front(pool, key);
    EXPECT_EQ(&pool, &values.front().pool);
  }
}

// ---------------------------------------------------------------------------
// tag 载体不冲突：非 const 左值的 tag 对象经引用档转发，元素仍走 tag 移动构造。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, MoveOnlyTagElementStillMovesThroughNonConstEntry)
{
  seq_support::MoveOnly source(11);
  {
    cxx14::tag<seq_support::MoveOnly> carrier(cxx14::move(source));
    cxx14::list<seq_support::MoveOnly> values;
    values.emplace_back(carrier);
    EXPECT_EQ(11, values.front().value);
    EXPECT_EQ(-1, source.value);
  }
  EXPECT_EQ(-1, source.value);

  seq_support::MoveOnly second(12);
  {
    cxx14::tag<seq_support::MoveOnly> carrier(cxx14::move(second));
    cxx14::vector<seq_support::MoveOnly> values;
    values.reserve(static_cast<std::size_t>(2));
    values.emplace_back(carrier);
    EXPECT_EQ(12, values.front().value);
    EXPECT_EQ(-1, second.value);
  }
}

// ---------------------------------------------------------------------------
// 异常安全：元素构造抛异常时，非 const 引用档与 const 档走同一回收路径：
// 容器保持原状、无泄漏（存活计数不变）。
// ---------------------------------------------------------------------------
TEST(SeqEmplaceNonConst, CtorThrowLeavesContainerConsistent)
{
  emplace_probe::ThrowProbe::reset();
  {
    // vector 快路径：就地构造抛异常 → size 不变、无泄漏。
    ThrowProbeVector values;
    values.reserve(static_cast<std::size_t>(4));
    values.emplace_back();
    emplace_probe::ThrowProbe source(1);
    int extra = 2;
    const int alive_before = emplace_probe::ThrowProbe::alive();
    emplace_probe::ThrowProbe::budget() = 0;
    EXPECT_ANY_THROW(values.emplace_back(source, extra));
    EXPECT_EQ(static_cast<std::size_t>(1), values.size());
    EXPECT_EQ(alive_before, emplace_probe::ThrowProbe::alive());

    // vector 扩容 aux 路径：新存储上构造抛异常 → 原容器不变、无泄漏。
    ThrowProbeVector growing;
    growing.reserve(static_cast<std::size_t>(1));
    growing.emplace_back();
    const int growing_alive = emplace_probe::ThrowProbe::alive();
    emplace_probe::ThrowProbe::budget() = 0;
    EXPECT_ANY_THROW(growing.emplace_back(source, extra));
    EXPECT_EQ(static_cast<std::size_t>(1), growing.size());
    EXPECT_EQ(growing_alive, emplace_probe::ThrowProbe::alive());
  }
  {
    // list 节点：构造抛异常 → 节点回收、size 不变、无泄漏。
    ThrowProbeList values;
    values.emplace_back();
    emplace_probe::ThrowProbe source(3);
    int extra = 4;
    const int alive_before = emplace_probe::ThrowProbe::alive();
    emplace_probe::ThrowProbe::budget() = 0;
    EXPECT_ANY_THROW(values.emplace_back(source, extra));
    EXPECT_EQ(static_cast<std::size_t>(1), values.size());
    EXPECT_EQ(alive_before, emplace_probe::ThrowProbe::alive());
  }
  {
    // deque：构造抛异常 → 无泄漏、已有元素不变。
    ThrowProbeDeque values;
    values.emplace_back();
    emplace_probe::ThrowProbe source(5);
    int extra = 6;
    const int alive_before = emplace_probe::ThrowProbe::alive();
    emplace_probe::ThrowProbe::budget() = 0;
    EXPECT_ANY_THROW(values.emplace_back(source, extra));
    EXPECT_EQ(static_cast<std::size_t>(1), values.size());
    EXPECT_EQ(alive_before, emplace_probe::ThrowProbe::alive());
  }
  EXPECT_EQ(0, emplace_probe::ThrowProbe::alive());
  emplace_probe::ThrowProbe::reset();
}
