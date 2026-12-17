// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 关联/无序容器半区：emplace / emplace_hint“非 const 左值引用”重载（B8）。
//
// 缺陷背景（example/移植问题发现.md B8）：set/multiset/map/multimap 与
// unordered_* 的 emplace 族历史上只有 const& 定长重载，非 const 左值实参会被
// 升级成 const 引用，节点内就地构造无法转发给“要求非 const 左值引用形参”的
// 元素构造。修复后：
//   * 非 const 左值实参 → 绑定非 const 引用档（节点内就地构造时绑定原对象）；
//   * const 左值 / 临时量 → 仍走既有 const& 档（拷贝），行为不变；
//   * 0~8 元上限、unique/multi 语义、异常安全与 allocator 行为不变。
// 只使用公开聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>

#include "unit/container/emplace_nonconst_support.hpp"

namespace
{

typedef cxx14::set<emplace_probe::Probe> ProbeSet;
typedef cxx14::multiset<emplace_probe::Probe> ProbeMultiset;
typedef cxx14::map<int, emplace_probe::Probe> ProbeMap;
typedef cxx14::multimap<int, emplace_probe::Probe> ProbeMultimap;
typedef cxx14::unordered_set<emplace_probe::Probe, emplace_probe::ProbeHash,
                             emplace_probe::ProbeEqual> ProbeUnorderedSet;
typedef cxx14::unordered_multiset<emplace_probe::Probe,
                                  emplace_probe::ProbeHash,
                                  emplace_probe::ProbeEqual>
    ProbeUnorderedMultiset;
typedef cxx14::unordered_map<int, emplace_probe::Probe> ProbeUnorderedMap;
typedef cxx14::unordered_multimap<int, emplace_probe::Probe>
    ProbeUnorderedMultimap;

typedef cxx14::set<emplace_probe::ThrowProbe> ThrowProbeSet;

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
// set / multiset：emplace 与 emplace_hint 的 0~8 元非 const 左值档。
// ---------------------------------------------------------------------------
TEST(AssocEmplaceNonConst, SetAndMultisetEmplaceBindNonConstReference)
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
    ProbeSet values;
    emplace_probe::Probe::reset();
    values.emplace(source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace(source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
    EXPECT_EQ(static_cast<std::size_t>(8), values.size()); // 各元数值不同，全部唯一
  }
  {
    ProbeSet values;
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
  }
  {
    ProbeMultiset values;
    emplace_probe::Probe::reset();
    values.emplace(source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace(source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
    EXPECT_EQ(static_cast<std::size_t>(16), values.size());
  }
}

// ---------------------------------------------------------------------------
// map / multimap：1~2 元走树节点内就地构造 pair（键/值均按引用转发到 pair 的
// const& 构造边界）；3~8 元按 mapped_type 就地构造（mapped_type 的引用构造
// 形参此时可直接绑定原对象）。
// ---------------------------------------------------------------------------
TEST(AssocEmplaceNonConst, MapAndMultimapEmplaceBindNonConstReference)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  ProbeMap::value_type item(1, emplace_probe::Probe(2));
  int key = 7;

  {
    ProbeMap values;
    emplace_probe::Probe::reset();
    values.emplace(item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    EXPECT_EQ(1, values.size());

    emplace_probe::Probe::reset();
    values.emplace(key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors()); // pair 的 const& 构造边界
    EXPECT_EQ(1, emplace_probe::Probe::copy_ctors());

    emplace_probe::Probe::reset();
    values.emplace(key, source, a1);
    expect_ref_ctor(&source, 2); // mapped_type(Probe&, int&)
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
  }
  {
    ProbeMap values;
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
  }
  {
    ProbeMultimap values;
    emplace_probe::Probe::reset();
    values.emplace(item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace(key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
  }
}

// ---------------------------------------------------------------------------
// unordered_set / unordered_multiset：emplace 与 emplace_hint 的 0~8 元非 const
// 左值档（1 元在栈上直接构造 value_type，2 元节点内就地构造）。
// ---------------------------------------------------------------------------
TEST(AssocEmplaceNonConst, UnorderedSetAndMultisetBindNonConstReference)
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
    ProbeUnorderedSet values;
    emplace_probe::Probe::reset();
    values.emplace(source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace(source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);

    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
  }
  {
    ProbeUnorderedMultiset values;
    emplace_probe::Probe::reset();
    values.emplace(source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace(source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace(source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source);
    expect_ref_ctor(&source, 1);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), source, a1, a2, a3, a4, a5, a6, a7);
    expect_ref_ctor(&source, 8);
  }
}

// ---------------------------------------------------------------------------
// unordered_map / unordered_multimap：emplace / emplace_hint 的 0~8 元非 const
// 左值档（1~2 元委托支撑层就地构造，3~8 元按 mapped_type 就地构造）。
// ---------------------------------------------------------------------------
TEST(AssocEmplaceNonConst, UnorderedMapAndMultimapBindNonConstReference)
{
  emplace_probe::Probe source(10);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  ProbeUnorderedMap::value_type item(1, emplace_probe::Probe(2));
  int key = 7;

  {
    ProbeUnorderedMap values;
    emplace_probe::Probe::reset();
    values.emplace(item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace(key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);

    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
  }
  {
    ProbeUnorderedMultimap values;
    emplace_probe::Probe::reset();
    values.emplace(item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace(key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace(key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), item);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source);
    EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1);
    expect_ref_ctor(&source, 2);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2);
    expect_ref_ctor(&source, 3);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3);
    expect_ref_ctor(&source, 4);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4);
    expect_ref_ctor(&source, 5);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5);
    expect_ref_ctor(&source, 6);
    emplace_probe::Probe::reset();
    values.emplace_hint(values.begin(), key, source, a1, a2, a3, a4, a5, a6);
    expect_ref_ctor(&source, 7);
  }
}

// ---------------------------------------------------------------------------
// 向后兼容：const 左值仍走既有 const& 档（拷贝构造节点元素）。
// ---------------------------------------------------------------------------
TEST(AssocEmplaceNonConst, ConstKeyStillCopies)
{
  const emplace_probe::Probe constant(5);

  ProbeSet values;
  emplace_probe::Probe::reset();
  values.emplace(constant);
  EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
  EXPECT_EQ(1, emplace_probe::Probe::copy_ctors());
  EXPECT_EQ(5, values.begin()->value);

  ProbeMap map_values;
  emplace_probe::Probe::reset();
  map_values.emplace(1, constant);
  EXPECT_EQ(0, emplace_probe::Probe::ref_ctors());
  EXPECT_EQ(1, emplace_probe::Probe::copy_ctors());
  EXPECT_EQ(5, map_values.find(1)->second.value);
}

// ---------------------------------------------------------------------------
// 异常安全：节点内构造抛异常时节点回收、容器保持原状、无泄漏。
// ---------------------------------------------------------------------------
TEST(AssocEmplaceNonConst, NodeCtorThrowKeepsContainerConsistent)
{
  emplace_probe::ThrowProbe::reset();
  {
    ThrowProbeSet values;
    values.emplace(1);
    emplace_probe::ThrowProbe source(2);
    const int alive_before = emplace_probe::ThrowProbe::alive();
    emplace_probe::ThrowProbe::budget() = 0;
    EXPECT_ANY_THROW(values.emplace(source));
    EXPECT_EQ(static_cast<std::size_t>(1), values.size());
    EXPECT_EQ(alive_before, emplace_probe::ThrowProbe::alive());
  }
  {
    cxx14::unordered_set<emplace_probe::ThrowProbe,
                         emplace_probe::ThrowProbeHash,
                         emplace_probe::ThrowProbeEqual>
        values;
    values.emplace(1);
    emplace_probe::ThrowProbe source(2);
    const int alive_before = emplace_probe::ThrowProbe::alive();
    emplace_probe::ThrowProbe::budget() = 0;
    EXPECT_ANY_THROW(values.emplace(source));
    EXPECT_EQ(static_cast<std::size_t>(1), values.size());
    EXPECT_EQ(alive_before, emplace_probe::ThrowProbe::alive());
  }
  EXPECT_EQ(0, emplace_probe::ThrowProbe::alive());
  emplace_probe::ThrowProbe::reset();
}
