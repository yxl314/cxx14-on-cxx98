// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container · C++14 标准模式 final 用户类型对拍测试（1.1.7 virtual/override/final 审查）。
//
// 目标：
//   * A-CONTAINER-1.1.7-001（P0）：用户提供的 final 且为空的 Hasher/KeyEqual/Allocator
//     必须能用于 unordered_set/unordered_map/unordered_multiset/unordered_multimap。
//     按 GCC 6.4 基线 bits/hashtable_policy.h:966 的
//     `!__is_final(_Tp) && __is_empty(_Tp)` 语义，final 类型不得作为 EBO 基类；
//     本库统一经 CXX14_DETAIL_IS_FINAL 判定，本文件用 final 空类型锁定该行为；
//   * final 有状态 Hasher（非空）同样可用，hash_function()/key_eq() 状态保持且与
//     ::std::unordered_* 对拍；
//   * 有序关联容器使用 final 比较器（含降序比较器）时迭代顺序、find/lower_bound/
//     upper_bound/equal_range/count 与 ::std::map/set/multiset 对拍；
//   * 适配器（stack/queue/priority_queue）使用 final 派生容器与 final 比较器时与
//     ::std:: 同名适配器对拍；
//   * 非 final 空 Hasher/KeyEqual（EBO 启用路径）回归仍可用，且与 ::std 对拍。
//
// B 类边界（不在本文件断言，由 tests/negative/container/ 的 `NEG-STD: c++14` 用例锁定）：
//   * 有序关联容器（tree）与顺序容器（vector/deque/list/forward_list）的 final 分配器
//     不被支持——GCC 6.4 基线与宿主 libstdc++ 15 同样无法从 final 分配器派生；
//   * C++98/C++11 无 final/override 关键字（B 类，C++14 模式才存在该语义面）。
//
// 口径说明：本文件仅用 std 作标准强制可观察语义的对照（容器内容、迭代顺序、查找结果、
// 适配器出队序列），不写宿主 std 实现定义差异断言；不依赖具体桶数量/哈希值。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。
// 不含条件编译/平台探测/实现宏。

#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <map>
#include <new>
#include <queue>
#include <set>
#include <stack>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace
{

// ===========================================================================
// 1. 测试用 final 用户类型（空类型确保 EBO 守卫被真正触达）
// ===========================================================================
template <class _Tp>
struct FinalAlloc final
{
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef ::std::size_t size_type;
  typedef ::std::ptrdiff_t difference_type;

  template <class _Up>
  struct rebind
  {
    typedef FinalAlloc<_Up> other;
  };

  FinalAlloc() {}
  template <class _Up>
  FinalAlloc(const FinalAlloc<_Up>&) {}

  pointer
  allocate(size_type __n, const void* = 0)
  {
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ::operator delete(static_cast<void*>(__p));
  }
};

template <class _Tp, class _Up>
bool
operator==(const FinalAlloc<_Tp>&, const FinalAlloc<_Up>&)
{
  return true;
}

template <class _Tp, class _Up>
bool
operator!=(const FinalAlloc<_Tp>&, const FinalAlloc<_Up>&)
{
  return false;
}

// final 且为空：若 EBO 仍按 is_empty 启用，将直接尝试从 final 类型派生而报错。
struct FinalHash final
{
  ::std::size_t
  operator()(int __v) const
  {
    return static_cast<::std::size_t>(__v) * static_cast<::std::size_t>(2654435761u);
  }
};

struct FinalEq final
{
  bool
  operator()(int __a, int __b) const
  {
    return __a == __b;
  }
};

// final 但有状态（非空）：EBO 本来就不启用，用于验证状态保持与对拍。
struct FinalHashState final
{
  ::std::size_t seed;

  FinalHashState() : seed(0) {}
  explicit FinalHashState(::std::size_t __s) : seed(__s) {}

  ::std::size_t
  operator()(int __v) const
  {
    return (static_cast<::std::size_t>(__v) + seed) * static_cast<::std::size_t>(2246822519u);
  }
};

struct FinalLess final
{
  bool
  operator()(int __a, int __b) const
  {
    return __a < __b;
  }
};

struct FinalLessDesc final
{
  bool
  operator()(int __a, int __b) const
  {
    return __a > __b;
  }
};

// final 派生容器：仅继承公开接口，用于适配器容器参数。
struct FinalVec final : cxx14::vector<int>
{
};

struct FinalDeque final : cxx14::deque<int>
{
};

// 非 final 空类型：EBO 启用路径回归。
struct EmptyHash
{
  ::std::size_t
  operator()(int __v) const
  {
    return static_cast<::std::size_t>(__v) * static_cast<::std::size_t>(40503u);
  }
};

struct EmptyEq
{
  bool
  operator()(int __a, int __b) const
  {
    return __a == __b;
  }
};

// 证明测试前提：final 与空性同时成立，否则 P0 触发条件不成立。
static_assert(::std::is_final<FinalHash>::value && ::std::is_empty<FinalHash>::value,
              "FinalHash must be final and empty to trigger the EBO guard");
static_assert(::std::is_final<FinalEq>::value && ::std::is_empty<FinalEq>::value,
              "FinalEq must be final and empty to trigger the EBO guard");
static_assert(::std::is_final<FinalAlloc<int> >::value && ::std::is_empty<FinalAlloc<int> >::value,
              "FinalAlloc must be final and empty to trigger the EBO guard");
static_assert(::std::is_final<FinalHashState>::value && !::std::is_empty<FinalHashState>::value,
              "FinalHashState must be final and non-empty");
static_assert(::std::is_final<FinalLess>::value && ::std::is_final<FinalLessDesc>::value,
              "comparators must be final");
static_assert(::std::is_final<FinalVec>::value && ::std::is_final<FinalDeque>::value,
              "adapter containers must be final");
static_assert(!::std::is_final<EmptyHash>::value && ::std::is_empty<EmptyHash>::value,
              "EmptyHash must stay non-final and empty");

// ===========================================================================
// 2. 对拍辅助（无断言、无提前返回；只在 TEST 内断言）
// ===========================================================================
template <class _Set>
::std::vector<int>
keys_of_set(const _Set& __s)
{
  ::std::vector<int> __r;
  for (typename _Set::const_iterator __i = __s.begin(); __i != __s.end(); ++__i)
    __r.push_back(*__i);
  ::std::sort(__r.begin(), __r.end());
  return __r;
}

template <class _Map>
::std::vector<::std::pair<int, int> >
pairs_of_map(const _Map& __m)
{
  ::std::vector<::std::pair<int, int> > __r;
  for (typename _Map::const_iterator __i = __m.begin(); __i != __m.end(); ++__i)
    __r.push_back(::std::make_pair(__i->first, __i->second));
  ::std::sort(__r.begin(), __r.end());
  return __r;
}

// ===========================================================================
// 3. 无序容器：final 空 Hasher/KeyEqual/Allocator（P0 核心回归）
// ===========================================================================
TEST(ContainerCxx14Final, UnorderedFinalEmptyTypesBaseline)
{
  typedef cxx14::unordered_set<int, FinalHash, FinalEq, FinalAlloc<int> > CxxSet;
  typedef ::std::unordered_set<int, FinalHash, FinalEq, FinalAlloc<int> > StdSet;

  CxxSet __cs;
  StdSet __ss;
  for (int __i = 0; __i < 64; ++__i)
  {
    __cs.insert(__i);
    __ss.insert(__i);
  }
  EXPECT_EQ(__cs.size(), 64u);
  EXPECT_EQ(__cs.size(), __ss.size());
  EXPECT_EQ(__cs.count(63), 1u);
  EXPECT_EQ(__cs.count(1000), 0u);
  EXPECT_EQ(__cs.find(17) != __cs.end(), __ss.find(17) != __ss.end());
  EXPECT_EQ(__cs.erase(5), 1u);
  EXPECT_EQ(__ss.erase(5), 1u);
  EXPECT_EQ(__cs.count(5), 0u);
  EXPECT_EQ(__cs.size(), 63u);

  // 重复插入不改变大小。
  __cs.insert(42);
  __cs.insert(42);
  EXPECT_EQ(__cs.size(), 63u);
  EXPECT_EQ(__cs.find(42) != __cs.end(), true);

  // 拷贝构造 / 拷贝赋值 / tag 载体移动后内容保持。
  CxxSet __copy(__cs);
  EXPECT_EQ(keys_of_set(__copy), keys_of_set(__cs));
  CxxSet __assigned;
  __assigned = __cs;
  EXPECT_EQ(keys_of_set(__assigned), keys_of_set(__cs));
  CxxSet __moved(cxx14::move(__copy));
  EXPECT_EQ(keys_of_set(__moved), keys_of_set(__cs));
  EXPECT_TRUE(__moved == __cs);

  // 迭代器删除与 clear。
  __moved.erase(__moved.find(63));
  EXPECT_EQ(__moved.count(63), 0u);
  __moved.clear();
  EXPECT_TRUE(__moved.empty());
}

// ===========================================================================
// 4. 无序容器：final 有状态 Hasher（EBO 不启用路径）与 std 对拍
// ===========================================================================
TEST(ContainerCxx14Final, UnorderedStatefulFinalHashVsStd)
{
  typedef cxx14::unordered_set<int, FinalHashState, FinalEq, FinalAlloc<int> > CxxSet;
  typedef ::std::unordered_set<int, FinalHashState, FinalEq, FinalAlloc<int> > StdSet;

  CxxSet __cs(0, FinalHashState(11), FinalEq(), FinalAlloc<int>());
  StdSet __ss(0, FinalHashState(11), FinalEq(), FinalAlloc<int>());
  for (int __i = 0; __i < 40; ++__i)
  {
    __cs.insert(__i * 3);
    __ss.insert(__i * 3);
  }
  EXPECT_EQ(keys_of_set(__cs), keys_of_set(__ss));
  EXPECT_EQ(__cs.hash_function().seed, 11u);
  EXPECT_EQ(__ss.hash_function().seed, 11u);
  EXPECT_EQ(__cs.key_eq()(7, 7), true);
  EXPECT_EQ(__cs.key_eq()(7, 8), false);
  EXPECT_EQ(__cs.find(21) != __cs.end(), true);
  EXPECT_EQ(__cs.find(22) != __cs.end(), false);

  // 拷贝构造保持哈希器状态与内容。
  CxxSet __copy(__cs);
  EXPECT_EQ(__copy.hash_function().seed, 11u);
  EXPECT_EQ(keys_of_set(__copy), keys_of_set(__ss));

  // 从不同种子状态赋值后，内容/哈希器与源一致。
  CxxSet __other(0, FinalHashState(99), FinalEq(), FinalAlloc<int>());
  __other.insert(5);
  __other.insert(21);
  __other = __cs;
  EXPECT_EQ(keys_of_set(__other), keys_of_set(__ss));
  EXPECT_EQ(__other.find(21) != __other.end(), true);
}

// ===========================================================================
// 5. 无序关联：map/multimap/multiset + final 空类型与 std 对拍
// ===========================================================================
TEST(ContainerCxx14Final, UnorderedFinalMapAndMultiVsStd)
{
  typedef cxx14::pair<const int, int> CxxValue;
  typedef ::std::pair<const int, int> StdValue;
  typedef cxx14::unordered_map<int, int, FinalHash, FinalEq, FinalAlloc<CxxValue> > CxxMap;
  typedef ::std::unordered_map<int, int, FinalHash, FinalEq, FinalAlloc<StdValue> > StdMap;

  CxxMap __cm;
  StdMap __sm;
  for (int __i = 0; __i < 32; ++__i)
  {
    __cm[__i % 13] = __i;
    __sm[__i % 13] = __i;
  }
  EXPECT_EQ(pairs_of_map(__cm), pairs_of_map(__sm));
  EXPECT_EQ(__cm.at(0), __sm.at(0));
  EXPECT_EQ(__cm.size(), __sm.size());
  __cm.erase(3);
  __sm.erase(3);
  EXPECT_EQ(pairs_of_map(__cm), pairs_of_map(__sm));
  EXPECT_EQ(__cm.find(3) != __cm.end(), __sm.find(3) != __sm.end());
  EXPECT_EQ(__cm.count(4), __sm.count(4));

  cxx14::unordered_multimap<int, int, FinalHash, FinalEq, FinalAlloc<CxxValue> > __cmm;
  ::std::unordered_multimap<int, int, FinalHash, FinalEq, FinalAlloc<StdValue> > __smm;
  for (int __i = 0; __i < 12; ++__i)
  {
    __cmm.insert(CxxValue(__i % 4, __i));
    __smm.insert(StdValue(__i % 4, __i));
  }
  EXPECT_EQ(pairs_of_map(__cmm), pairs_of_map(__smm));
  EXPECT_EQ(__cmm.count(1), __smm.count(1));

  cxx14::unordered_multiset<int, FinalHash, FinalEq, FinalAlloc<int> > __cms;
  ::std::unordered_multiset<int, FinalHash, FinalEq, FinalAlloc<int> > __sms;
  for (int __i = 0; __i < 10; ++__i)
  {
    __cms.insert(__i % 3);
    __sms.insert(__i % 3);
  }
  EXPECT_EQ(keys_of_set(__cms), keys_of_set(__sms));
  EXPECT_EQ(__cms.count(0), __sms.count(0));
}

// ===========================================================================
// 6. 有序关联：final 比较器（升序/降序）与 std 对拍
// ===========================================================================
TEST(ContainerCxx14Final, OrderedFinalComparatorVsStd)
{
  cxx14::map<int, int, FinalLess> __cm;
  ::std::map<int, int, FinalLess> __sm;
  cxx14::set<int, FinalLessDesc> __cd;
  ::std::set<int, FinalLessDesc> __sd;
  for (int __i = 20; __i > 0; --__i)
  {
    __cm[__i % 5] = __i;
    __sm[__i % 5] = __i;
    __cd.insert(__i);
    __sd.insert(__i);
  }
  EXPECT_EQ(pairs_of_map(__cm), pairs_of_map(__sm));
  EXPECT_EQ(keys_of_set(__cd), keys_of_set(__sd));

  // 降序比较器：首元素为最大、尾元素为最小。
  EXPECT_EQ(*__cd.begin(), 20);
  EXPECT_EQ(*__cd.rbegin(), 1);

  // 查找/范围/观察器。
  cxx14::set<int, FinalLess> __cs;
  __cs.insert(10);
  __cs.insert(20);
  __cs.insert(30);
  __cs.insert(40);
  EXPECT_EQ(*__cs.lower_bound(20), 20);
  EXPECT_EQ(*__cs.upper_bound(20), 30);
  EXPECT_EQ(*__cs.find(30), 30);
  EXPECT_TRUE(__cs.equal_range(20).first == __cs.find(20));
  EXPECT_EQ(__cs.key_comp()(1, 2), true);
  EXPECT_EQ(__cs.key_comp()(2, 1), false);

  cxx14::multiset<int, FinalLessDesc> __cms;
  ::std::multiset<int, FinalLessDesc> __sms;
  for (int __i = 0; __i < 8; ++__i)
  {
    __cms.insert(__i % 3);
    __sms.insert(__i % 3);
  }
  EXPECT_EQ(keys_of_set(__cms), keys_of_set(__sms));
  EXPECT_EQ(__cms.count(1), __sms.count(1));
}

// ===========================================================================
// 7. 适配器：final 派生容器 + final 比较器与 std 对拍
// ===========================================================================
TEST(ContainerCxx14Final, AdaptorsFinalContainerAndComparatorVsStd)
{
  // std 适配器对照使用标准容器：std::priority_queue 的堆算法经
  // std::iterator_traits 取迭代器类别，cxx14 迭代器不保证可被宿主 std 的
  // iterator_traits 识别（libc++/libstdc++ 实现差异）；final 派生容器只用于
  // cxx14 适配器侧，仍覆盖 final 容器与 final 比较器组合。
  cxx14::stack<int, FinalVec> __cst;
  ::std::stack<int, ::std::vector<int> > __sst;
  cxx14::queue<int, FinalDeque> __cq;
  ::std::queue<int, ::std::deque<int> > __sq;
  for (int __i = 0; __i < 12; ++__i)
  {
    __cst.push(__i);
    __sst.push(__i);
    __cq.push(__i * 2);
    __sq.push(__i * 2);
  }
  ::std::vector<int> __cs_out, __ss_out;
  while (!__cst.empty())
  {
    __cs_out.push_back(__cst.top());
    __cst.pop();
  }
  while (!__sst.empty())
  {
    __ss_out.push_back(__sst.top());
    __sst.pop();
  }
  EXPECT_EQ(__cs_out, __ss_out);

  ::std::vector<int> __cq_out, __sq_out;
  while (!__cq.empty())
  {
    __cq_out.push_back(__cq.front());
    __cq.pop();
  }
  while (!__sq.empty())
  {
    __sq_out.push_back(__sq.front());
    __sq.pop();
  }
  EXPECT_EQ(__cq_out, __sq_out);

  cxx14::priority_queue<int, FinalVec, FinalLess> __cpq;
  ::std::priority_queue<int, ::std::vector<int>, FinalLess> __spq;
  cxx14::priority_queue<int, FinalVec, FinalLessDesc> __cmin;
  ::std::priority_queue<int, ::std::vector<int>, FinalLessDesc> __smin;
  const int __vals[] = {7, 2, 9, 4, 4, 1, 8};
  for (int __i = 0; __i < 7; ++__i)
  {
    __cpq.push(__vals[__i]);
    __spq.push(__vals[__i]);
    __cmin.push(__vals[__i]);
    __smin.push(__vals[__i]);
  }
  ::std::vector<int> __co, __so;
  while (!__cpq.empty())
  {
    __co.push_back(__cpq.top());
    __cpq.pop();
  }
  while (!__spq.empty())
  {
    __so.push_back(__spq.top());
    __spq.pop();
  }
  EXPECT_EQ(__co, __so);

  ::std::vector<int> __cmo, __smo;
  while (!__cmin.empty())
  {
    __cmo.push_back(__cmin.top());
    __cmin.pop();
  }
  while (!__smin.empty())
  {
    __smo.push_back(__smin.top());
    __smin.pop();
  }
  EXPECT_EQ(__cmo, __smo);
  EXPECT_EQ(__cmo.front(), 1);
}

// ===========================================================================
// 8. 回归：非 final 空类型仍走 EBO 启用路径
// ===========================================================================
TEST(ContainerCxx14Final, NonFinalEmptyTypesStillWork)
{
  cxx14::unordered_set<int, EmptyHash, EmptyEq> __cs;
  ::std::unordered_set<int, EmptyHash, EmptyEq> __ss;
  for (int __i = 0; __i < 24; ++__i)
  {
    __cs.insert(__i);
    __ss.insert(__i);
  }
  EXPECT_EQ(keys_of_set(__cs), keys_of_set(__ss));
  EXPECT_EQ(__cs.find(23) != __cs.end(), true);
  EXPECT_EQ(__cs.find(24) != __cs.end(), false);
  __cs.erase(0);
  __ss.erase(0);
  EXPECT_EQ(keys_of_set(__cs), keys_of_set(__ss));
  EXPECT_EQ(__cs.size(), 23u);
}

} // namespace
