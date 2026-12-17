// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-R1-C2-01 —— 8 类关联/无序容器拷贝构造必须经
// allocator_traits::select_on_container_copy_construction 取得分配器
// （C++14 [container.requirements.general]/8）；当前实现曾恒走兜底（返回源
// 分配器副本），有状态分配器场景下拷贝出的容器使用错误实例。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "regression/container/hunt_r1_c2_support.hpp"

namespace
{

typedef hunt_r1_c2::PropAlloc<int> SetAlloc;
typedef hunt_r1_c2::PropAlloc<cxx14::pair<const int, int> > MapAlloc;

typedef cxx14::map<int, int, cxx14::container::less<int>, MapAlloc> PropMap;
typedef cxx14::multimap<int, int, cxx14::container::less<int>, MapAlloc>
    PropMultiMap;
typedef cxx14::set<int, cxx14::container::less<int>, SetAlloc> PropSet;
typedef cxx14::multiset<int, cxx14::container::less<int>, SetAlloc>
    PropMultiSet;
typedef cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                             MapAlloc>
    PropUnorderedMap;
typedef cxx14::unordered_multimap<int, int, cxx14::hash<int>,
                                  cxx14::equal_to<int>, MapAlloc>
    PropUnorderedMultiMap;
typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>,
                             SetAlloc>
    PropUnorderedSet;
typedef cxx14::unordered_multiset<int, cxx14::hash<int>, cxx14::equal_to<int>,
                                  SetAlloc>
    PropUnorderedMultiSet;

} // namespace

// REGRESSION: HUNT-R1-C2-01
TEST(ContainerRegression, HuntR1C201CopyConstructionUsesSOCCCHook)
{
  hunt_r1_c2::Ledger::reset();
  {
    PropMap m((MapAlloc(1)));
    m.insert(cxx14::make_pair(1, 10));
    m.insert(cxx14::make_pair(2, 20));
    PropMap copy_of_map(m);
    EXPECT_EQ(1001, copy_of_map.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), copy_of_map.size());

    PropMultiMap mm((MapAlloc(2)));
    mm.insert(cxx14::make_pair(1, 10));
    PropMultiMap copy_of_multimap(mm);
    EXPECT_EQ(1002, copy_of_multimap.get_allocator().id());

    PropSet s((SetAlloc(3)));
    s.insert(1);
    PropSet copy_of_set(s);
    EXPECT_EQ(1003, copy_of_set.get_allocator().id());

    PropMultiSet ms((SetAlloc(4)));
    ms.insert(1);
    PropMultiSet copy_of_multiset(ms);
    EXPECT_EQ(1004, copy_of_multiset.get_allocator().id());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());

  hunt_r1_c2::Ledger::reset();
  {
    PropUnorderedMap um((MapAlloc(1)));
    um.insert(cxx14::make_pair(1, 10));
    um.insert(cxx14::make_pair(2, 20));
    PropUnorderedMap copy_of_umap(um);
    EXPECT_EQ(1001, copy_of_umap.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(2), copy_of_umap.size());

    PropUnorderedMultiMap umm((MapAlloc(2)));
    umm.insert(cxx14::make_pair(1, 10));
    PropUnorderedMultiMap copy_of_umultimap(umm);
    EXPECT_EQ(1002, copy_of_umultimap.get_allocator().id());

    PropUnorderedSet us((SetAlloc(3)));
    us.insert(1);
    PropUnorderedSet copy_of_uset(us);
    EXPECT_EQ(1003, copy_of_uset.get_allocator().id());

    PropUnorderedMultiSet ums((SetAlloc(4)));
    ums.insert(1);
    PropUnorderedMultiSet copy_of_umultiset(ums);
    EXPECT_EQ(1004, copy_of_umultiset.get_allocator().id());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}

// REGRESSION: HUNT-R1-C2-01
TEST(ContainerRegression, HuntR1C201CopyConstructionFallsBackWithoutHook)
{
  // 分配器没有 SOCCC 钩子：拷贝构造保持源分配器（钩子缺失回退 _Alloc2 副本）。
  typedef hunt_r1_c2::PlainAlloc<int> PlainSetAlloc;
  typedef hunt_r1_c2::PlainAlloc<cxx14::pair<const int, int> > PlainMapAlloc;
  typedef cxx14::map<int, int, cxx14::container::less<int>, PlainMapAlloc>
      PlainMap;
  typedef cxx14::set<int, cxx14::container::less<int>, PlainSetAlloc>
      PlainSet;

  hunt_r1_c2::Ledger::reset();
  {
    PlainMap m((PlainMapAlloc(6)));
    m.insert(cxx14::make_pair(1, 10));
    PlainMap copy_of_map(m);
    EXPECT_EQ(6, copy_of_map.get_allocator().id());

    PlainSet s((PlainSetAlloc(7)));
    s.insert(1);
    PlainSet copy_of_set(s);
    EXPECT_EQ(7, copy_of_set.get_allocator().id());
  }
  EXPECT_TRUE(hunt_r1_c2::Ledger::balanced());
}
