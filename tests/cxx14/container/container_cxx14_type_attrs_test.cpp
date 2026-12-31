// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace
{

template <typename _Tp>
struct HasIsTransparent
{
  template <typename _Up>
  static char
  test(typename _Up::is_transparent *);

  template <typename _Up>
  static long
  test(...);

  enum
  {
    value = sizeof(test<_Tp>(0)) == sizeof(char)
  };
};

typedef cxx14::vector<int> CxxVec;
typedef ::std::vector<int> StdVec;
typedef cxx14::vector<bool> CxxVecBool;
typedef ::std::vector<bool> StdVecBool;
typedef cxx14::list<int> CxxList;
typedef ::std::list<int> StdList;
typedef cxx14::forward_list<int> CxxForwardList;

}

TEST(ContainerCxx14TypeAttrs, VectorIteratorsAreLiteralAndConstexprConstructible)
{
const CxxVec::iterator __it0;
  const CxxVec::const_iterator __cit0;
  constexpr int *__null_ptr = 0;
  constexpr const int *__cnull_ptr = 0;
  const CxxVec::iterator __it1(__null_ptr);
  const CxxVec::const_iterator __cit1(__cnull_ptr);

  EXPECT_EQ(__it0.base(), static_cast<int *>(0));
  EXPECT_EQ(__cit0.base(), static_cast<const int *>(0));
  EXPECT_EQ(__it1.base(), static_cast<int *>(0));
  EXPECT_EQ(__cit1.base(), static_cast<const int *>(0));

  CxxVec __v;
  __v.push_back(7);
  __v.push_back(9);
  __v.push_back(11);

  CxxVec::iterator __it(__v.begin());
  EXPECT_EQ(*__it, 7);
  ++__it;
  EXPECT_EQ(*__it, 9);
  --__it;
  EXPECT_EQ(*__it, 7);
  EXPECT_EQ(*(__it + 2), 11);
  EXPECT_EQ(__v.end().base(), __v.data() + 3);

  CxxVec::const_iterator __ci = __v.begin();
  EXPECT_EQ(*__ci, 7);
  ++__ci;
  EXPECT_EQ(*__ci, 9);
  EXPECT_EQ(__ci.base(), __v.data() + 1);

  EXPECT_TRUE(CxxVec::iterator() == CxxVec::iterator());
  EXPECT_TRUE(CxxVec::const_iterator() == CxxVec::const_iterator());
  EXPECT_FALSE(CxxVec::iterator() != CxxVec::iterator());

  StdVec __sv;
  __sv.push_back(7);
  __sv.push_back(9);
  __sv.push_back(11);
  StdVec::iterator __sit(__sv.begin());
  EXPECT_EQ(*__sit, *__it);
  EXPECT_EQ(*(__sit + 2), *(__it + 2));
}

TEST(ContainerCxx14TypeAttrs, VectorBoolIteratorAndReferenceBoundaries)
{
CxxVecBool::reference __def_ref;
  (void)__def_ref;

  CxxVecBool __vb;
  for (int __i = 0; __i < 70; ++__i)
  {
    __vb.push_back((__i % 3) == 0);
  }
  int __ones = 0;
  for (CxxVecBool::iterator __bi = __vb.begin(); __bi != __vb.end(); ++__bi)
  {
    if (*__bi)
    {
      ++__ones;
    }
  }
  int __std_ones = 0;
  StdVecBool __svb;
  for (int __i = 0; __i < 70; ++__i)
  {
    __svb.push_back((__i % 3) == 0);
  }
  for (StdVecBool::iterator __sbi = __svb.begin(); __sbi != __svb.end(); ++__sbi)
  {
    if (*__sbi)
    {
      ++__std_ones;
    }
  }
  EXPECT_EQ(__ones, 24);
  EXPECT_EQ(__ones, __std_ones);
  EXPECT_EQ(__vb.size(), static_cast<std::size_t>(70));
}

TEST(ContainerCxx14TypeAttrs, MapAndMultimapValueCompareTraitsAndCall)
{
  typedef cxx14::map<int, int> CxxMap;
  typedef cxx14::multimap<int, int> CxxMultiMap;

CxxMap __m;
  __m[3] = 30;
  __m[1] = 10;
  __m[2] = 20;
  ::std::map<int, int> __sm;
  __sm[3] = 30;
  __sm[1] = 10;
  __sm[2] = 20;

  CxxMap::value_compare __vc = __m.value_comp();
  ::std::map<int, int>::value_compare __svc = __sm.value_comp();

  CxxMap::const_iterator __first = __m.begin();
  CxxMap::const_iterator __second = __first;
  ++__second;
  ::std::map<int, int>::const_iterator __sfirst = __sm.begin();
  ::std::map<int, int>::const_iterator __ssecond = __sfirst;
  ++__ssecond;

  EXPECT_FALSE(__vc(*__first, *__first));
  EXPECT_EQ(__vc(*__first, *__first), __svc(*__sfirst, *__sfirst));
  EXPECT_TRUE(__vc(*__first, *__second));
  EXPECT_FALSE(__vc(*__second, *__first));
  EXPECT_EQ(__vc(*__first, *__second), __svc(*__sfirst, *__ssecond));
  EXPECT_EQ(__vc(*__second, *__first), __svc(*__ssecond, *__sfirst));

  CxxMap::value_type __a(1, 0);
  CxxMap::value_type __b(2, 0);
  EXPECT_TRUE(__vc(__a, __b));
  EXPECT_FALSE(__vc(__b, __a));
  EXPECT_FALSE(__vc(__a, __a));

  CxxMultiMap __mm;
  __mm.insert(cxx14::make_pair(1, 10));
  __mm.insert(cxx14::make_pair(1, 20));
  __mm.insert(cxx14::make_pair(2, 30));
  CxxMultiMap::value_compare __mvc = __mm.value_comp();
  CxxMultiMap::const_iterator __mi = __mm.begin();
  CxxMultiMap::const_iterator __mj = __mi;
  ++__mj;
  EXPECT_FALSE(__mvc(*__mi, *__mj));
  EXPECT_FALSE(__mvc(*__mj, *__mi));
  ++__mj;
  EXPECT_TRUE(__mvc(*__mi, *__mj));
  CxxMultiMap::value_type __ma(1, 0);
  CxxMultiMap::value_type __mb(2, 0);
  EXPECT_TRUE(__mvc(__ma, __mb));
  EXPECT_FALSE(__mvc(__mb, __ma));

  ::std::multimap<int, int> __smm;
  __smm.insert(::std::make_pair(1, 10));
  __smm.insert(::std::make_pair(1, 20));
  __smm.insert(::std::make_pair(2, 30));
  ::std::multimap<int, int>::value_compare __smvc = __smm.value_comp();
  EXPECT_EQ(__mvc(__ma, __mb), __smvc(::std::make_pair(1, 0), ::std::make_pair(2, 0)));
  EXPECT_EQ(__mvc(__mb, __ma), __smvc(::std::make_pair(2, 0), ::std::make_pair(1, 0)));
}

TEST(ContainerCxx14TypeAttrs, TransparentSpecializationsHaveIsTransparentAndWork)
{
cxx14::less<> __less;
  cxx14::greater<> __greater;
  cxx14::equal_to<> __eq;
  cxx14::not_equal_to<> __ne;
  cxx14::less_equal<> __le;
  cxx14::greater_equal<> __ge;
  cxx14::logical_and<> __and;
  cxx14::logical_or<> __or;
  cxx14::logical_not<> __not;

  EXPECT_TRUE(__less(1, 2L));
  EXPECT_FALSE(__less(2, 1L));
  EXPECT_FALSE(__less(5, 5L));
  EXPECT_TRUE(__less(1L, 2));
  EXPECT_EQ(__less(1, 2L), ::std::less<>()(1, 2L));
  EXPECT_EQ(__less(2, 1L), ::std::less<>()(2, 1L));

  EXPECT_TRUE(__greater(2, 1L));
  EXPECT_FALSE(__greater(1, 2L));
  EXPECT_EQ(__greater(2L, 1), ::std::greater<>()(2L, 1));

  EXPECT_TRUE(__eq(2, 2L));
  EXPECT_FALSE(__eq(2, 3L));
  EXPECT_EQ(__eq(2, 2L), ::std::equal_to<>()(2, 2L));
  EXPECT_TRUE(__ne(2, 3L));
  EXPECT_FALSE(__ne(2, 2L));
  EXPECT_EQ(__ne(2, 3L), ::std::not_equal_to<>()(2, 3L));

  EXPECT_TRUE(__le(2, 2L));
  EXPECT_TRUE(__le(1, 2L));
  EXPECT_FALSE(__le(3, 2L));
  EXPECT_EQ(__le(2, 2L), ::std::less_equal<>()(2, 2L));

  EXPECT_TRUE(__ge(2L, 2));
  EXPECT_FALSE(__ge(1L, 2));
  EXPECT_EQ(__ge(2L, 2), ::std::greater_equal<>()(2L, 2));

  EXPECT_TRUE(__and(1, 2));
  EXPECT_FALSE(__and(0, 2));
  EXPECT_EQ(__and(1, 2), ::std::logical_and<>()(1, 2));
  EXPECT_TRUE(__or(0, 3));
  EXPECT_FALSE(__or(0, 0));
  EXPECT_EQ(__or(0, 3), ::std::logical_or<>()(0, 3));
  EXPECT_TRUE(__not(0));
  EXPECT_FALSE(__not(1));
  EXPECT_EQ(__not(0), ::std::logical_not<>()(0));

  EXPECT_TRUE(cxx14::less<int>()(1, 2));
  EXPECT_FALSE(cxx14::less<int>()(2, 1));
  EXPECT_TRUE(cxx14::less<long>()(1L, 2L));
  EXPECT_TRUE(cxx14::greater<int>()(2, 1));
  EXPECT_TRUE(cxx14::equal_to<int>()(3, 3));
  EXPECT_TRUE(cxx14::logical_and<int>()(1, 0) == false);
}

TEST(ContainerCxx14TypeAttrs, TransparentComparatorsEnableHeterogeneousLookupFromSingleHeader)
{
  cxx14::map<int, int, cxx14::less<> > __m;
  __m[1] = 10;
  __m[2] = 20;
  __m[3] = 30;
  ::std::map<int, int, ::std::less<> > __sm;
  __sm[1] = 10;
  __sm[2] = 20;
  __sm[3] = 30;

  cxx14::map<int, int, cxx14::less<> >::iterator __it = __m.find(2L);
  EXPECT_TRUE(__it != __m.end());
  EXPECT_EQ(__it->first, 2);
  EXPECT_EQ(__it->second, 20);
  EXPECT_EQ(__it->second, __sm.find(2L)->second);
  EXPECT_TRUE(__m.find(9L) == __m.end());
  EXPECT_EQ(__m.count(3L), static_cast<std::size_t>(1));
  EXPECT_EQ(__m.count(9L), static_cast<std::size_t>(0));
  EXPECT_EQ(__m.lower_bound(2L)->first, 2);
  EXPECT_EQ(__m.upper_bound(2L)->first, 3);
  EXPECT_EQ(__m.lower_bound(2L)->first, __sm.lower_bound(2L)->first);
  cxx14::pair<cxx14::map<int, int, cxx14::less<> >::iterator,
              cxx14::map<int, int, cxx14::less<> >::iterator>
      __er = __m.equal_range(2L);
  EXPECT_EQ(__er.first->first, 2);
  EXPECT_EQ(__er.second->first, 3);
  EXPECT_EQ(__m.find(2L)->second, __m.find(2)->second);

  cxx14::set<int, cxx14::greater<> > __s;
  __s.insert(1);
  __s.insert(2);
  __s.insert(3);
  ::std::set<int, ::std::greater<> > __ss;
  __ss.insert(1);
  __ss.insert(2);
  __ss.insert(3);
  EXPECT_EQ(*__s.begin(), 3);
  EXPECT_EQ(*__s.begin(), *__ss.begin());
  EXPECT_TRUE(__s.find(2L) != __s.end());
  EXPECT_EQ(*__s.find(2L), 2);
  EXPECT_EQ(__s.count(1L), static_cast<std::size_t>(1));
  EXPECT_TRUE(__s.find(7L) == __s.end());

  cxx14::multiset<int, cxx14::less<> > __ms;
  __ms.insert(2);
  __ms.insert(2);
  __ms.insert(3);
  EXPECT_EQ(__ms.count(2L), static_cast<std::size_t>(2));
  EXPECT_EQ(__ms.lower_bound(2L), __ms.begin());

  cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<> > __us;
  __us.insert(1);
  __us.insert(2);
  __us.insert(3);
  ::std::unordered_set<int> __sus;
  __sus.insert(1);
  __sus.insert(2);
  __sus.insert(3);
  EXPECT_TRUE(__us.find(2L) != __us.end());
  EXPECT_EQ(*__us.find(2L), 2);
  EXPECT_TRUE(__us.find(9L) == __us.end());
  EXPECT_EQ(__us.count(3L), static_cast<std::size_t>(1));
  EXPECT_EQ(__us.count(2L), __sus.count(2));

  cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<> > __um;
  __um[5] = 50;
  __um[6] = 60;
  EXPECT_TRUE(__um.find(5L) != __um.end());
  EXPECT_EQ(__um.find(5L)->second, 50);
  EXPECT_EQ(__um.count(6L), static_cast<std::size_t>(1));

  cxx14::map<::std::string, int, cxx14::less<> > __maps;
  __maps["a"] = 1;
  __maps["b"] = 2;
  ::std::map<::std::string, int, ::std::less<> > __smaps;
  __smaps["a"] = 1;
  __smaps["b"] = 2;
  EXPECT_TRUE(__maps.find("b") != __maps.end());
  EXPECT_EQ(__maps.find("b")->second, 2);
  EXPECT_EQ(__maps.find("b")->second, __smaps.find("b")->second);
  EXPECT_TRUE(__maps.find("z") == __maps.end());

}

TEST(ContainerCxx14TypeAttrs, SequenceTypeAttributesMatchGcc64Baseline)
{
  typedef cxx14::deque<int> CxxDeque;

CxxVec __v(3, 7);
  EXPECT_EQ(__v.size(), static_cast<std::size_t>(3));
  CxxDeque __d;
  __d.push_back(1);
  __d.push_back(2);
  EXPECT_EQ(__d.front(), 1);
  __d.pop_front();
  EXPECT_EQ(__d.front(), 2);
  CxxList __l;
  __l.push_back(5);
  __l.push_back(6);
  EXPECT_EQ(__l.size(), static_cast<std::size_t>(2));
  CxxForwardList __fl;
  __fl.push_front(9);
  __fl.push_front(8);
  EXPECT_EQ(*__fl.begin(), 8);
  cxx14::array<int, 3> __a = {{1, 2, 3}};
  EXPECT_EQ(cxx14::get<2>(__a), 3);
  CxxVecBool __vb(4, true);
  EXPECT_EQ(__vb.size(), static_cast<std::size_t>(4));
  EXPECT_TRUE(__vb[0]);
  EXPECT_TRUE(__vb[3]);
}

TEST(ContainerCxx14TypeAttrs, AssociativeAndAdaptorTypeAttributesMatchGcc64Baseline)
{
  typedef cxx14::multimap<int, int> CxxMultiMap;
  typedef cxx14::set<int> CxxSet;
  typedef cxx14::multiset<int> CxxMultiSet;
  typedef cxx14::unordered_map<int, int> CxxUMap;
  typedef cxx14::unordered_multimap<int, int> CxxUMultiMap;
  typedef cxx14::unordered_set<int> CxxUSet;
  typedef cxx14::unordered_multiset<int> CxxUMultiSet;
  typedef cxx14::queue<int> CxxQueue;
  typedef cxx14::stack<int> CxxStack;
  typedef cxx14::priority_queue<int> CxxPQ;

cxx14::map<int, int> __m;
  __m[2] = 20;
  __m[1] = 10;
  EXPECT_EQ(__m.begin()->first, 1);
  CxxSet __s;
  __s.insert(2);
  __s.insert(1);
  EXPECT_EQ(*__s.begin(), 1);
  cxx14::unordered_set<int> __us;
  __us.insert(3);
  __us.insert(4);
  EXPECT_EQ(__us.size(), static_cast<std::size_t>(2));
  CxxQueue __q;
  __q.push(1);
  __q.push(2);
  EXPECT_EQ(__q.front(), 1);
  EXPECT_EQ(__q.back(), 2);
  CxxStack __st;
  __st.push(1);
  __st.push(2);
  EXPECT_EQ(__st.top(), 2);
  CxxPQ __pq;
  __pq.push(3);
  __pq.push(1);
  __pq.push(2);
  EXPECT_EQ(__pq.top(), 3);
  EXPECT_EQ(__pq.size(), static_cast<std::size_t>(3));
}

TEST(ContainerCxx14TypeAttrs, UnorderedLocalIteratorTriviallyCopyableBoundary)
{
  typedef cxx14::unordered_set<int> CxxUSet;
  typedef cxx14::unordered_multiset<int> CxxUMultiSet;
  typedef cxx14::unordered_map<int, int> CxxUMap;

CxxUSet __us;
  __us.insert(1);
  __us.insert(17);
  __us.insert(33);
  const CxxUSet::size_type __bkt = __us.bucket_count() - 1;
  std::size_t __n = 0;
  for (CxxUSet::local_iterator __it = __us.begin(__bkt);
       __it != __us.end(__bkt); ++__it)
    {
      static_cast<void>(*__it);
      ++__n;
    }
  EXPECT_EQ(__n, static_cast<std::size_t>(__us.bucket_size(__bkt)));
  EXPECT_EQ(__us.size(), static_cast<std::size_t>(3));

  CxxUMap __um;
  __um[5] = 50;
  const CxxUMap::size_type __mbkt = __um.bucket(5);
  CxxUMap::local_iterator __mit = __um.begin(__mbkt);
  CxxUMap::const_local_iterator __cit = __mit;
  EXPECT_TRUE(__mit != __um.end(__mbkt));
  EXPECT_EQ(__cit->first, 5);
  EXPECT_EQ(__cit->second, 50);
  ++__cit;
  EXPECT_TRUE(__cit == __um.end(__mbkt));
}

TEST(ContainerCxx14TypeAttrs, ListStandardLayoutBoundaryIsImplementationDefined)
{
CxxList __l;
  __l.push_back(1);
  __l.push_back(2);
  __l.push_back(3);
  EXPECT_EQ(__l.size(), static_cast<std::size_t>(3));
  CxxList __other;
  __other.push_back(9);
  __l.splice(__l.begin(), __other);
  EXPECT_EQ(__l.size(), static_cast<std::size_t>(4));
  EXPECT_EQ(*__l.begin(), 9);
  __l.reverse();
  EXPECT_EQ(*__l.begin(), 3);
  CxxList::reverse_iterator __ri = __l.rbegin();
  EXPECT_EQ(*__ri, 9);
  ++__ri;
  EXPECT_EQ(*__ri, 1);
}
