// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

#include "unit/container/allocator_edge_support.hpp"
#include "unit/container/assoc_support_alloc.hpp"
#include "unit/container/assoc_support_types.hpp"

namespace
{

using alloc_edge::ThrowingCopy;
using assoc_support::AllocLedger;
using assoc_support::StatefulEq;
using assoc_support::StatefulHash;
using assoc_support::TagAlloc;

#define CXX14_NOEX_MEM(Pfx, Cls, ret, name, params)                          \
  {                                                                          \
    ret (Cls::*cxx14_noex_ptr_) params throw() = &Cls::name;                 \
    (void)cxx14_noex_ptr_;                                                   \
  }

typedef cxx14::array<int, 3> IntArray;
typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<bool> BoolVector;
typedef cxx14::deque<int> IntDeque;
typedef cxx14::list<int> IntList;
typedef cxx14::forward_list<int> IntForwardList;
typedef cxx14::map<int, int> IntMap;
typedef cxx14::multimap<int, int> IntMultiMap;
typedef cxx14::set<int> IntSet;
typedef cxx14::multiset<int> IntMultiSet;
typedef cxx14::unordered_map<int, int> IntUMap;
typedef cxx14::unordered_multimap<int, int> IntUMultiMap;
typedef cxx14::unordered_set<int> IntUSet;
typedef cxx14::unordered_multiset<int> IntUMultiSet;

void
check_array_member_pointer_specs()
{
  CXX14_NOEX_MEM(ar, IntArray, IntArray::size_type, size, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::size_type, max_size, () const);
  CXX14_NOEX_MEM(ar, IntArray, bool, empty, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::iterator, begin, ());
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_iterator, begin, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::iterator, end, ());
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_iterator, end, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::reverse_iterator, rbegin, ());
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_reverse_iterator, rbegin,
                 () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::reverse_iterator, rend, ());
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_reverse_iterator, rend,
                 () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_iterator, cbegin, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_iterator, cend, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_reverse_iterator, crbegin,
                 () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_reverse_iterator, crend,
                 () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::reference, front, ());
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_reference, front, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::reference, back, ());
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_reference, back, () const);
  CXX14_NOEX_MEM(ar, IntArray, IntArray::pointer, data, ());
  CXX14_NOEX_MEM(ar, IntArray, IntArray::const_pointer, data, () const);
  int& (IntArray::*ar_sub)(IntArray::size_type) throw()
      = &IntArray::operator[];
  const int& (IntArray::*ar_csub)(IntArray::size_type) const throw()
      = &IntArray::operator[];
  (void)ar_sub;
  (void)ar_csub;
}

void
check_vector_member_pointer_specs()
{
  CXX14_NOEX_MEM(v, IntVector, IntVector::const_iterator, cbegin, () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::const_iterator, cend, () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::const_reverse_iterator, crbegin,
                 () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::const_reverse_iterator, crend,
                 () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::size_type, size, () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::size_type, max_size, () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::size_type, capacity, () const);
  CXX14_NOEX_MEM(v, IntVector, bool, empty, () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::reference, front, ());
  CXX14_NOEX_MEM(v, IntVector, IntVector::const_reference, front, () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::reference, back, ());
  CXX14_NOEX_MEM(v, IntVector, IntVector::const_reference, back, () const);
  CXX14_NOEX_MEM(v, IntVector, IntVector::pointer, data, ());
  CXX14_NOEX_MEM(v, IntVector, void, pop_back, ());
  CXX14_NOEX_MEM(v, IntVector, void, clear, ());
  CXX14_NOEX_MEM(v, IntVector, void, swap, (IntVector&));
  int& (IntVector::*v_sub)(IntVector::size_type) throw()
      = &IntVector::operator[];
  (void)v_sub;
  CXX14_NOEX_MEM(bv, BoolVector, BoolVector::const_iterator, cbegin,
                 () const);
  CXX14_NOEX_MEM(bv, BoolVector, BoolVector::const_iterator, cend, () const);
  CXX14_NOEX_MEM(bv, BoolVector, BoolVector::const_reverse_iterator, crbegin,
                 () const);
  CXX14_NOEX_MEM(bv, BoolVector, BoolVector::const_reverse_iterator, crend,
                 () const);
  CXX14_NOEX_MEM(bv, BoolVector, BoolVector::size_type, size, () const);
  CXX14_NOEX_MEM(bv, BoolVector, BoolVector::size_type, max_size, () const);
  CXX14_NOEX_MEM(bv, BoolVector, bool, empty, () const);
  CXX14_NOEX_MEM(bv, BoolVector, void, clear, ());
  CXX14_NOEX_MEM(bv, BoolVector, void, swap, (BoolVector&));
}

void
check_deque_member_pointer_specs()
{
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::allocator_type, get_allocator,
                 () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::iterator, begin, ());
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_iterator, begin, () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::iterator, end, ());
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_iterator, end, () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::reverse_iterator, rbegin, ());
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_reverse_iterator, rbegin,
                 () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::reverse_iterator, rend, ());
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_reverse_iterator, rend,
                 () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_iterator, cbegin, () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_iterator, cend, () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_reverse_iterator, crbegin,
                 () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_reverse_iterator, crend,
                 () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::size_type, size, () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::size_type, max_size, () const);
  CXX14_NOEX_MEM(dq, IntDeque, bool, empty, () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::reference, front, ());
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_reference, front, () const);
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::reference, back, ());
  CXX14_NOEX_MEM(dq, IntDeque, IntDeque::const_reference, back, () const);
  CXX14_NOEX_MEM(dq, IntDeque, void, pop_front, ());
  CXX14_NOEX_MEM(dq, IntDeque, void, pop_back, ());
  CXX14_NOEX_MEM(dq, IntDeque, void, clear, ());
  CXX14_NOEX_MEM(dq, IntDeque, void, swap, (IntDeque&));
  CXX14_NOEX_MEM(dq, IntDeque, void, shrink_to_fit, ());
  int& (IntDeque::*dq_sub)(IntDeque::size_type) throw()
      = &IntDeque::operator[];
  const int& (IntDeque::*dq_csub)(IntDeque::size_type) const throw()
      = &IntDeque::operator[];
  (void)dq_sub;
  (void)dq_csub;
}

void
check_list_member_pointer_specs()
{
  CXX14_NOEX_MEM(ls, IntList, IntList::allocator_type, get_allocator,
                 () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::iterator, begin, ());
  CXX14_NOEX_MEM(ls, IntList, IntList::const_iterator, begin, () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::iterator, end, ());
  CXX14_NOEX_MEM(ls, IntList, IntList::const_iterator, end, () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::reverse_iterator, rbegin, ());
  CXX14_NOEX_MEM(ls, IntList, IntList::const_reverse_iterator, rbegin,
                 () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::reverse_iterator, rend, ());
  CXX14_NOEX_MEM(ls, IntList, IntList::const_reverse_iterator, rend,
                 () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::const_iterator, cbegin, () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::const_iterator, cend, () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::const_reverse_iterator, crbegin,
                 () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::const_reverse_iterator, crend,
                 () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::size_type, size, () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::size_type, max_size, () const);
  CXX14_NOEX_MEM(ls, IntList, bool, empty, () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::reference, front, ());
  CXX14_NOEX_MEM(ls, IntList, IntList::const_reference, front, () const);
  CXX14_NOEX_MEM(ls, IntList, IntList::reference, back, ());
  CXX14_NOEX_MEM(ls, IntList, IntList::const_reference, back, () const);
  CXX14_NOEX_MEM(ls, IntList, void, pop_front, ());
  CXX14_NOEX_MEM(ls, IntList, void, pop_back, ());
  CXX14_NOEX_MEM(ls, IntList, void, clear, ());
  CXX14_NOEX_MEM(ls, IntList, void, reverse, ());
  CXX14_NOEX_MEM(ls, IntList, void, swap, (IntList&));
  void (IntList::*ls_splice)(IntList::const_iterator, IntList&) throw()
      = &IntList::splice;
  (void)ls_splice;
}

void
check_forward_list_member_pointer_specs()
{
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::allocator_type,
                 get_allocator, () const);
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::iterator, before_begin,
                 ());
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::const_iterator,
                 before_begin, () const);
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::const_iterator,
                 cbefore_begin, () const);
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::iterator, begin, ());
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::const_iterator, begin,
                 () const);
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::iterator, end, ());
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::const_iterator, end,
                 () const);
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::const_iterator, cbegin,
                 () const);
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::const_iterator, cend,
                 () const);
  CXX14_NOEX_MEM(fl, IntForwardList, IntForwardList::size_type, max_size,
                 () const);
  CXX14_NOEX_MEM(fl, IntForwardList, bool, empty, () const);
  CXX14_NOEX_MEM(fl, IntForwardList, void, clear, ());
  CXX14_NOEX_MEM(fl, IntForwardList, void, reverse, ());
  CXX14_NOEX_MEM(fl, IntForwardList, void, swap, (IntForwardList&));
  void (IntForwardList::*fl_splice)(IntForwardList::const_iterator,
                                    IntForwardList&) throw()
      = &IntForwardList::splice_after;
  (void)fl_splice;
}

#define CXX14_NOEX_ASSOC_SPECS(Pfx, Cls)                                      \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::allocator_type, get_allocator, () const);     \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::iterator, begin, ());                         \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, begin, () const);             \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::iterator, end, ());                           \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, end, () const);               \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::reverse_iterator, rbegin, ());                \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, rbegin, () const);    \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::reverse_iterator, rend, ());                  \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, rend, () const);      \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, cbegin, () const);            \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, cend, () const);              \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, crbegin, () const);   \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, crend, () const);     \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, size, () const);                   \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, max_size, () const);               \
  CXX14_NOEX_MEM(Pfx, Cls, bool, empty, () const);                            \
  CXX14_NOEX_MEM(Pfx, Cls, void, clear, ())

#define CXX14_NOEX_ASSOC_CONST_SPECS(Pfx, Cls)                                \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::allocator_type, get_allocator, () const);     \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, begin, () const);             \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, end, () const);               \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, rbegin, () const);    \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, rend, () const);      \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, cbegin, () const);            \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, cend, () const);              \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, crbegin, () const);   \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_reverse_iterator, crend, () const);     \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, size, () const);                   \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, max_size, () const);               \
  CXX14_NOEX_MEM(Pfx, Cls, bool, empty, () const);                            \
  CXX14_NOEX_MEM(Pfx, Cls, void, clear, ())

void
check_assoc_member_pointer_specs()
{
  CXX14_NOEX_ASSOC_SPECS(mp, IntMap);
  CXX14_NOEX_ASSOC_SPECS(mmp, IntMultiMap);
  CXX14_NOEX_ASSOC_CONST_SPECS(st, IntSet);
  CXX14_NOEX_ASSOC_CONST_SPECS(mst, IntMultiSet);
}

#define CXX14_NOEX_UNORDERED_SPECS(Pfx, Cls)                                  \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::allocator_type, get_allocator, () const);     \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::iterator, begin, ());                         \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, begin, () const);             \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::iterator, end, ());                           \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, end, () const);               \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, cbegin, () const);            \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::const_iterator, cend, () const);              \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, size, () const);                   \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, max_size, () const);               \
  CXX14_NOEX_MEM(Pfx, Cls, bool, empty, () const);                            \
  CXX14_NOEX_MEM(Pfx, Cls, void, clear, ());                                  \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, bucket_count, () const);           \
  CXX14_NOEX_MEM(Pfx, Cls, Cls::size_type, max_bucket_count, () const);       \
  CXX14_NOEX_MEM(Pfx, Cls, float, load_factor, () const);                     \
  CXX14_NOEX_MEM(Pfx, Cls, float, max_load_factor, () const)

void
check_unordered_member_pointer_specs()
{
  CXX14_NOEX_UNORDERED_SPECS(um, IntUMap);
  CXX14_NOEX_UNORDERED_SPECS(umm, IntUMultiMap);
  CXX14_NOEX_UNORDERED_SPECS(us, IntUSet);
  CXX14_NOEX_UNORDERED_SPECS(ums, IntUMultiSet);
}

#undef CXX14_NOEX_ASSOC_SPECS
#undef CXX14_NOEX_ASSOC_CONST_SPECS
#undef CXX14_NOEX_UNORDERED_SPECS
#undef CXX14_NOEX_MEM

TEST(ContainerNoexceptCxx98A, MemberPointerSpecsAreNoexcept)
{
  check_array_member_pointer_specs();
  check_vector_member_pointer_specs();
  check_deque_member_pointer_specs();
  check_list_member_pointer_specs();
  check_forward_list_member_pointer_specs();
  check_assoc_member_pointer_specs();
  check_unordered_member_pointer_specs();

  IntArray ar = {{1, 2, 3}};
  EXPECT_EQ(static_cast<IntArray::size_type>(3), ar.size());
  EXPECT_EQ(static_cast<IntArray::size_type>(3), ar.max_size());
  EXPECT_FALSE(ar.empty());
  EXPECT_EQ(1, ar.front());
  EXPECT_EQ(3, ar.back());
  EXPECT_EQ(2, ar[1]);
  EXPECT_TRUE(ar.data() == &ar[0]);
  EXPECT_EQ(1, *ar.begin());
  EXPECT_EQ(1, *ar.cbegin());
  EXPECT_EQ(3, *ar.rbegin());
  EXPECT_EQ(3, *ar.crbegin());
  EXPECT_TRUE(ar.begin() + 3 == ar.end());
  EXPECT_TRUE(ar.cend() == ar.end());

  IntVector v;
  EXPECT_TRUE(v.empty());
  EXPECT_EQ(static_cast<IntVector::size_type>(0), v.size());
  v.push_back(7);
  v.push_back(8);
  EXPECT_EQ(static_cast<IntVector::size_type>(2), v.size());
  EXPECT_FALSE(v.empty());
  EXPECT_GE(v.capacity(), v.size());
  EXPECT_EQ(7, v.front());
  EXPECT_EQ(8, v.back());
  EXPECT_EQ(7, v[0]);
  EXPECT_EQ(8, v[1]);
  EXPECT_TRUE(v.data() == &v[0]);
  EXPECT_EQ(7, *v.begin());
  EXPECT_EQ(7, *v.cbegin());
  EXPECT_EQ(8, *v.rbegin());
  EXPECT_EQ(8, *v.crbegin());
  v.pop_back();
  EXPECT_EQ(static_cast<IntVector::size_type>(1), v.size());
  v.clear();
  EXPECT_TRUE(v.empty());

  BoolVector bv;
  EXPECT_TRUE(bv.empty());
  bv.push_back(true);
  bv.push_back(false);
  EXPECT_EQ(static_cast<BoolVector::size_type>(2), bv.size());
  EXPECT_GT(bv.max_size(), bv.size());
  EXPECT_TRUE(static_cast<bool>(*bv.cbegin()));
  EXPECT_FALSE(static_cast<bool>(*bv.crbegin()));
  BoolVector bv2;
  bv.swap(bv2);
  EXPECT_TRUE(bv.empty());
  EXPECT_EQ(static_cast<BoolVector::size_type>(2), bv2.size());
  bv2.clear();
  EXPECT_TRUE(bv2.empty());

  IntDeque d;
  d.push_back(1);
  d.push_front(2);
  d.push_back(3);
  EXPECT_EQ(static_cast<IntDeque::size_type>(3), d.size());
  EXPECT_GT(d.max_size(), d.size());
  EXPECT_FALSE(d.empty());
  EXPECT_EQ(2, d.front());
  EXPECT_EQ(3, d.back());
  EXPECT_EQ(2, d[0]);
  EXPECT_EQ(1, d[1]);
  EXPECT_EQ(3, d[2]);
  const IntDeque& cd = d;
  EXPECT_EQ(1, cd[1]);
  EXPECT_EQ(2, *d.begin());
  EXPECT_EQ(2, *d.cbegin());
  EXPECT_EQ(3, *d.rbegin());
  EXPECT_EQ(3, *d.crbegin());
  EXPECT_TRUE(d.get_allocator() == IntDeque::allocator_type());
  d.shrink_to_fit();
  EXPECT_EQ(static_cast<IntDeque::size_type>(3), d.size());
  d.pop_front();
  d.pop_back();
  EXPECT_EQ(static_cast<IntDeque::size_type>(1), d.size());
  EXPECT_EQ(1, d.front());
  d.clear();
  EXPECT_TRUE(d.empty());
  IntDeque d2;
  d2.push_back(8);
  d.swap(d2);
  EXPECT_EQ(static_cast<IntDeque::size_type>(1), d.size());
  EXPECT_EQ(8, d.front());
  EXPECT_TRUE(d2.empty());
  d.clear();
  d2.clear();

  IntList l;
  l.push_back(1);
  l.push_back(3);
  l.push_front(2);
  EXPECT_EQ(static_cast<IntList::size_type>(3), l.size());
  EXPECT_GT(l.max_size(), l.size());
  EXPECT_FALSE(l.empty());
  EXPECT_EQ(2, l.front());
  EXPECT_EQ(3, l.back());
  EXPECT_EQ(2, *l.begin());
  EXPECT_EQ(2, *l.cbegin());
  EXPECT_EQ(3, *l.rbegin());
  EXPECT_EQ(3, *l.crbegin());
  EXPECT_TRUE(l.get_allocator() == IntList::allocator_type());
  l.reverse();
  EXPECT_EQ(3, l.front());
  EXPECT_EQ(2, l.back());
  IntList other;
  other.push_back(7);
  other.push_back(8);
  l.splice(l.begin(), other);
  EXPECT_EQ(static_cast<IntList::size_type>(5), l.size());
  EXPECT_TRUE(other.empty());
  EXPECT_EQ(7, l.front());
  l.pop_front();
  l.pop_back();
  EXPECT_EQ(static_cast<IntList::size_type>(3), l.size());
  l.swap(other);
  EXPECT_TRUE(l.empty());
  EXPECT_EQ(static_cast<IntList::size_type>(3), other.size());
  l.clear();
  other.clear();
  EXPECT_TRUE(l.empty());
  EXPECT_TRUE(other.empty());

  IntForwardList fl;
  fl.push_front(2);
  fl.push_front(1);
  EXPECT_FALSE(fl.empty());
  EXPECT_GT(fl.max_size(), static_cast<IntForwardList::size_type>(0));
  EXPECT_EQ(1, *fl.begin());
  EXPECT_EQ(1, *fl.cbegin());
  EXPECT_TRUE(fl.before_begin() != fl.end());
  EXPECT_TRUE(fl.cbefore_begin() != fl.cend());
  EXPECT_TRUE(fl.get_allocator() == IntForwardList::allocator_type());
  fl.reverse();
  EXPECT_EQ(2, *fl.begin());
  IntForwardList fo;
  fo.push_front(9);
  fl.splice_after(fl.before_begin(), fo);
  EXPECT_EQ(9, *fl.begin());
  EXPECT_TRUE(fo.empty());
  IntForwardList fother;
  fl.swap(fother);
  EXPECT_TRUE(fl.empty());
  EXPECT_EQ(9, *fother.begin());
  fl.clear();
  fother.clear();
  EXPECT_TRUE(fother.empty());

  IntMap m;
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(static_cast<IntMap::size_type>(0), m.size());
  EXPECT_GT(m.max_size(), static_cast<IntMap::size_type>(0));
  m.insert(IntMap::value_type(1, 10));
  m.insert(IntMap::value_type(2, 20));
  EXPECT_EQ(static_cast<IntMap::size_type>(2), m.size());
  EXPECT_EQ(10, m.begin()->second);
  EXPECT_EQ(20, m.rbegin()->second);
  EXPECT_TRUE(m.cbegin() == m.begin());
  EXPECT_TRUE(m.crbegin() == m.rbegin());
  EXPECT_TRUE(m.get_allocator() == IntMap::allocator_type());
  m.clear();
  EXPECT_TRUE(m.empty());

  IntMultiMap mm;
  mm.insert(IntMultiMap::value_type(1, 10));
  mm.insert(IntMultiMap::value_type(1, 20));
  EXPECT_EQ(static_cast<IntMultiMap::size_type>(2), mm.size());
  EXPECT_EQ(1, mm.begin()->first);
  mm.clear();
  EXPECT_TRUE(mm.empty());

  IntSet st;
  st.insert(5);
  st.insert(3);
  EXPECT_EQ(static_cast<IntSet::size_type>(2), st.size());
  EXPECT_EQ(3, *st.begin());
  EXPECT_EQ(5, *st.rbegin());
  EXPECT_TRUE(st.cbegin() == st.begin());
  st.clear();
  EXPECT_TRUE(st.empty());

  IntMultiSet mst;
  mst.insert(4);
  mst.insert(4);
  EXPECT_EQ(static_cast<IntMultiSet::size_type>(2), mst.size());
  EXPECT_EQ(4, *mst.begin());
  mst.clear();
  EXPECT_TRUE(mst.empty());

  IntUMap um;
  EXPECT_TRUE(um.empty());
  EXPECT_EQ(static_cast<IntUMap::size_type>(0), um.size());
  EXPECT_GT(um.bucket_count(), static_cast<IntUMap::size_type>(0));
  EXPECT_GE(um.max_bucket_count(), um.bucket_count());
  EXPECT_GE(um.load_factor(), 0.0f);
  EXPECT_GT(um.max_load_factor(), 0.0f);
  EXPECT_GT(um.max_size(), static_cast<IntUMap::size_type>(0));
  um.insert(IntUMap::value_type(1, 10));
  EXPECT_EQ(static_cast<IntUMap::size_type>(1), um.size());
  EXPECT_EQ(10, um.begin()->second);
  EXPECT_TRUE(um.cbegin() != um.cend());
  EXPECT_GT(um.load_factor(), 0.0f);
  EXPECT_TRUE(um.get_allocator() == IntUMap::allocator_type());
  um.clear();
  EXPECT_TRUE(um.empty());

  IntUMultiMap umm;
  umm.insert(IntUMultiMap::value_type(1, 10));
  umm.insert(IntUMultiMap::value_type(1, 20));
  EXPECT_EQ(static_cast<IntUMultiMap::size_type>(2), umm.size());
  EXPECT_TRUE(umm.cbegin() != umm.cend());
  EXPECT_TRUE(umm.get_allocator() == IntUMultiMap::allocator_type());
  umm.clear();
  EXPECT_TRUE(umm.empty());

  IntUSet us;
  us.insert(6);
  EXPECT_EQ(static_cast<IntUSet::size_type>(1), us.size());
  EXPECT_EQ(6, *us.begin());
  EXPECT_TRUE(us.cbegin() != us.cend());
  EXPECT_GT(us.bucket_count(), static_cast<IntUSet::size_type>(0));
  us.clear();
  EXPECT_TRUE(us.empty());

  IntUMultiSet ums;
  ums.insert(6);
  ums.insert(6);
  EXPECT_EQ(static_cast<IntUMultiSet::size_type>(2), ums.size());
  EXPECT_EQ(6, *ums.begin());
  EXPECT_TRUE(ums.get_allocator() == IntUMultiSet::allocator_type());
  ums.clear();
  EXPECT_TRUE(ums.empty());
}

TEST(ContainerNoexceptCxx98A, DequeShrinkToFitSwallowsThrowingCopy)
{
  ThrowingCopy::reset(-1);
  {
    cxx14::deque<ThrowingCopy> d;
    for (int i = 0; i < 300; ++i)
      d.push_back(ThrowingCopy(i));
    for (int i = 0; i < 184; ++i)
      d.pop_front();
    for (int i = 0; i < 20; ++i)
      d.pop_back();
    ASSERT_EQ(static_cast<std::size_t>(96), d.size());
    ASSERT_EQ(184, d.front().value);
    ASSERT_EQ(279, d.back().value);
    const std::size_t size_before = d.size();
    const int alive_before = ThrowingCopy::alive();

    ThrowingCopy::budget() = 0;
    d.shrink_to_fit();
    ThrowingCopy::budget() = -1;

    EXPECT_EQ(size_before, d.size());
    EXPECT_EQ(184, d.front().value);
    EXPECT_EQ(279, d.back().value);
    EXPECT_EQ(alive_before, ThrowingCopy::alive());
    for (int i = 0; i < 96; ++i)
      EXPECT_EQ(184 + i, d[static_cast<std::size_t>(i)].value);
  }
  EXPECT_EQ(0, ThrowingCopy::alive());
  ThrowingCopy::reset(-1);
}

TEST(ContainerNoexceptCxx98A, DequeShrinkToFitActuallyShrinks)
{
  alloc_edge::Ledger::reset();
  {
    cxx14::deque<int, alloc_edge::PoccaAlloc<int> > d(
        alloc_edge::PoccaAlloc<int>(1));
    for (int i = 0; i < 300; ++i)
      d.push_back(i);
    for (int i = 0; i < 184; ++i)
      d.pop_front();
    for (int i = 0; i < 20; ++i)
      d.pop_back();
    ASSERT_EQ(static_cast<std::size_t>(96), d.size());
    const long net_before
        = alloc_edge::Ledger::allocated_bytes()[1]
          - alloc_edge::Ledger::freed_bytes()[1];
    d.shrink_to_fit();
    EXPECT_EQ(static_cast<std::size_t>(96), d.size());
    const long net_after
        = alloc_edge::Ledger::allocated_bytes()[1]
          - alloc_edge::Ledger::freed_bytes()[1];
    EXPECT_LT(net_after, net_before);
    for (int i = 0; i < 96; ++i)
      EXPECT_EQ(184 + i, d[static_cast<std::size_t>(i)]);
    d.push_front(1000);
    d.push_back(2000);
    EXPECT_EQ(static_cast<std::size_t>(98), d.size());
    EXPECT_EQ(1000, d.front());
    EXPECT_EQ(2000, d.back());
  }
  EXPECT_TRUE(alloc_edge::Ledger::balanced());
}

TEST(ContainerNoexceptCxx98A, UnconditionalOpsDoNotTouchThrowingElements)
{
  ThrowingCopy::reset(-1);
  {
    cxx14::deque<ThrowingCopy> d;
    for (int i = 0; i < 10; ++i)
      d.push_back(ThrowingCopy(i));
    cxx14::deque<ThrowingCopy> d2;
    for (int i = 0; i < 5; ++i)
      d2.push_back(ThrowingCopy(100 + i));
    cxx14::list<ThrowingCopy> l;
    for (int i = 0; i < 6; ++i)
      l.push_back(ThrowingCopy(i));
    cxx14::list<ThrowingCopy> l2;
    for (int i = 0; i < 4; ++i)
      l2.push_back(ThrowingCopy(50 + i));

    ThrowingCopy::budget() = 0;

    EXPECT_EQ(static_cast<std::size_t>(10), d.size());
    EXPECT_FALSE(d.empty());
    EXPECT_EQ(0, d.front().value);
    EXPECT_EQ(9, d.back().value);
    EXPECT_EQ(5, d[static_cast<std::size_t>(5)].value);
    d.swap(d2);
    EXPECT_EQ(5, d.size());
    EXPECT_EQ(100, d.front().value);
    EXPECT_EQ(10, d2.size());
    EXPECT_EQ(0, d2.front().value);
    d.pop_front();
    d.pop_back();
    d.clear();

    EXPECT_EQ(static_cast<std::size_t>(6), l.size());
    EXPECT_FALSE(l.empty());
    EXPECT_EQ(0, l.front().value);
    EXPECT_EQ(5, l.back().value);
    l.reverse();
    EXPECT_EQ(5, l.front().value);
    EXPECT_EQ(0, l.back().value);
    l.splice(l.begin(), l2);
    EXPECT_EQ(static_cast<std::size_t>(10), l.size());
    EXPECT_TRUE(l2.empty());
    l.swap(l2);
    EXPECT_EQ(static_cast<std::size_t>(10), l2.size());
    l2.clear();

    ThrowingCopy::budget() = -1;
  }
  EXPECT_EQ(0, ThrowingCopy::alive());
  ThrowingCopy::reset(-1);
}

struct CountCopy
{
  static int copies;
  static int alive;
  int value;

  CountCopy(int v = 0) : value(v) { ++alive; }
  CountCopy(const CountCopy& o) : value(o.value)
  {
    ++copies;
    ++alive;
  }
  CountCopy& operator=(const CountCopy& o)
  {
    value = o.value;
    return *this;
  }
  ~CountCopy() { --alive; }
};
int CountCopy::copies = 0;
int CountCopy::alive = 0;

typedef TagAlloc<CountCopy> CountAlloc;
typedef cxx14::list<CountCopy, CountAlloc> CountList;
typedef cxx14::forward_list<CountCopy, CountAlloc> CountForwardList;

TEST(ContainerNoexceptCxx98A, ListTagMoveStealsNodes)
{
  AllocLedger::reset();
  CountCopy::copies = 0;
  {
    CountList l(CountAlloc(5));
    EXPECT_EQ(5, l.get_allocator().id());
    for (int i = 0; i < 5; ++i)
      l.push_back(CountCopy(i));
    CountCopy::copies = 0;
    const long alloc_before = AllocLedger::allocations(5);
    const long dealloc_before = AllocLedger::deallocations(5);

    CountList moved(cxx14::move(l));

    EXPECT_EQ(0, CountCopy::copies);
    EXPECT_EQ(alloc_before, AllocLedger::allocations(5));
    EXPECT_EQ(dealloc_before, AllocLedger::deallocations(5));
    EXPECT_EQ(5, moved.get_allocator().id());
    EXPECT_EQ(static_cast<std::size_t>(5), moved.size());
    EXPECT_EQ(0, moved.front().value);
    EXPECT_EQ(4, moved.back().value);
    EXPECT_TRUE(l.empty());
    EXPECT_EQ(static_cast<std::size_t>(0), l.size());
    l.push_back(CountCopy(42));
    EXPECT_EQ(static_cast<std::size_t>(1), l.size());
    EXPECT_EQ(42, l.front().value);
  }
  EXPECT_EQ(0, CountCopy::alive);
  EXPECT_TRUE(AllocLedger::balanced());
}

TEST(ContainerNoexceptCxx98A, ForwardListTagMoveStealsNodes)
{
  AllocLedger::reset();
  CountCopy::copies = 0;
  {
    CountForwardList l(CountAlloc(6));
    EXPECT_EQ(6, l.get_allocator().id());
    for (int i = 0; i < 5; ++i)
      l.push_front(CountCopy(i));
    CountCopy::copies = 0;
    const long alloc_before = AllocLedger::allocations(6);
    const long dealloc_before = AllocLedger::deallocations(6);

    CountForwardList moved(cxx14::move(l));

    EXPECT_EQ(0, CountCopy::copies);
    EXPECT_EQ(alloc_before, AllocLedger::allocations(6));
    EXPECT_EQ(dealloc_before, AllocLedger::deallocations(6));
    EXPECT_EQ(6, moved.get_allocator().id());
    EXPECT_FALSE(moved.empty());
    int expect = 4;
    for (CountForwardList::const_iterator it = moved.begin();
         it != moved.end(); ++it, --expect)
      EXPECT_EQ(expect, it->value);
    EXPECT_TRUE(l.empty());
    l.push_front(CountCopy(42));
    EXPECT_FALSE(l.empty());
    EXPECT_EQ(42, l.front().value);
  }
  EXPECT_EQ(0, CountCopy::alive);
  EXPECT_TRUE(AllocLedger::balanced());
}

typedef TagAlloc<cxx14::pair<const int, int> > MoveMapAlloc;
typedef cxx14::unordered_map<int, int, StatefulHash, StatefulEq, MoveMapAlloc>
    MoveUmap;

TEST(ContainerNoexceptCxx98A, UnorderedMapTagMoveStealsBucketsAndNodes)
{
  AllocLedger::reset();
  {
    int hash_calls = 0;
    int eq_calls = 0;
    MoveUmap m(11, StatefulHash(7, &hash_calls), StatefulEq(8, &eq_calls),
               MoveMapAlloc(3));
    for (int i = 1; i <= 40; ++i)
      m.insert(cxx14::make_pair(i, i * 10));
    EXPECT_EQ(static_cast<std::size_t>(40), m.size());
    EXPECT_GT(m.bucket_count(), static_cast<std::size_t>(1));
    const std::size_t bc = m.bucket_count();
    const long alloc_before = AllocLedger::allocations(3);
    const long dealloc_before = AllocLedger::deallocations(3);

    MoveUmap moved(cxx14::move(m));

    EXPECT_EQ(alloc_before, AllocLedger::allocations(3));
    EXPECT_EQ(dealloc_before, AllocLedger::deallocations(3));
    EXPECT_EQ(bc, moved.bucket_count());
    EXPECT_EQ(static_cast<std::size_t>(40), moved.size());
    EXPECT_EQ(7, moved.hash_function().id);
    EXPECT_EQ(8, moved.key_eq().id);
    EXPECT_EQ(3, moved.get_allocator().id());
    EXPECT_TRUE(moved.find(17) != moved.end());
    EXPECT_EQ(170, moved.find(17)->second);

    EXPECT_TRUE(m.empty());
    EXPECT_EQ(static_cast<std::size_t>(0), m.size());
    EXPECT_EQ(static_cast<std::size_t>(1), m.bucket_count());
    m.insert(cxx14::make_pair(100, 1));
    EXPECT_EQ(static_cast<std::size_t>(1), m.size());
    EXPECT_TRUE(m.find(100) != m.end());
    EXPECT_EQ(7, m.hash_function().id);
    EXPECT_EQ(8, m.key_eq().id);
  }
  EXPECT_TRUE(AllocLedger::balanced());
}

TEST(ContainerNoexceptCxx98A, UnorderedMapTagMoveEmptySingleBucketSource)
{
  AllocLedger::reset();
  {
    MoveUmap m;
    EXPECT_EQ(static_cast<std::size_t>(1), m.bucket_count());
    EXPECT_TRUE(m.empty());
    MoveUmap moved(cxx14::move(m));
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(static_cast<std::size_t>(1), moved.bucket_count());
    moved.insert(cxx14::make_pair(1, 10));
    EXPECT_EQ(static_cast<std::size_t>(1), moved.size());
    m.insert(cxx14::make_pair(2, 20));
    EXPECT_EQ(static_cast<std::size_t>(1), m.size());
    EXPECT_TRUE(moved.find(1) != moved.end());
    EXPECT_TRUE(m.find(2) != m.end());
  }
  EXPECT_TRUE(AllocLedger::balanced());
}

struct ArmedLess
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  ArmedLess() { }
  ArmedLess(const ArmedLess&)
  {
    if (armed())
      throw std::runtime_error("ArmedLess: copy");
  }
  ArmedLess& operator=(const ArmedLess&)
  {
    if (armed())
      throw std::runtime_error("ArmedLess: assign");
    return *this;
  }
  bool operator()(int a, int b) const
  {
    if (armed())
      throw std::runtime_error("ArmedLess: compare");
    return a < b;
  }
};

struct ArmedAssign
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  int value;
  ArmedAssign(int v = 0) : value(v) { }
  ArmedAssign(const ArmedAssign& o) : value(o.value)
  {
    if (armed())
      throw std::runtime_error("ArmedAssign: copy");
  }
  ArmedAssign& operator=(const ArmedAssign& o)
  {
    if (armed())
      throw std::runtime_error("ArmedAssign: assign");
    value = o.value;
    return *this;
  }
};

struct ArmedHash
{
  static bool& armed()
  {
    static bool value = false;
    return value;
  }
  std::size_t operator()(int key) const
  {
    if (armed())
      throw std::runtime_error("ArmedHash: hash");
    return static_cast<std::size_t>(key);
  }
};

TEST(ContainerNoexceptCxx98A, ThrowingComparatorInMapInsertPropagates)
{
  ArmedLess::armed() = false;
  cxx14::map<int, int, ArmedLess> m;
  m.insert(cxx14::make_pair(1, 10));
  m.insert(cxx14::make_pair(2, 20));
  ASSERT_EQ(static_cast<std::size_t>(2), m.size());

  ArmedLess::armed() = true;
  bool threw = false;
  try
    {
      m.insert(cxx14::make_pair(3, 30));
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedLess::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(2), m.size());
  EXPECT_TRUE(m.find(1) != m.end());
}

TEST(ContainerNoexceptCxx98A, ThrowingComparatorInMapSwapPropagates)
{
  ArmedLess::armed() = false;
  cxx14::map<int, int, ArmedLess> a;
  cxx14::map<int, int, ArmedLess> b;
  a.insert(cxx14::make_pair(1, 10));
  b.insert(cxx14::make_pair(2, 20));

  ArmedLess::armed() = true;
  bool threw = false;
  try
    {
      a.swap(b);
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedLess::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(1), a.size() + b.size() - 1);
}

TEST(ContainerNoexceptCxx98A, ThrowingHashInUnorderedInsertPropagates)
{
  ArmedHash::armed() = false;
  cxx14::unordered_map<int, int, ArmedHash> m;
  m.insert(cxx14::make_pair(1, 10));
  ASSERT_EQ(static_cast<std::size_t>(1), m.size());

  ArmedHash::armed() = true;
  bool threw = false;
  try
    {
      m.insert(cxx14::make_pair(2, 20));
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedHash::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(static_cast<std::size_t>(1), m.size());
  EXPECT_TRUE(m.find(1) != m.end());
}

TEST(ContainerNoexceptCxx98A, ThrowingElementInArraySwapPropagates)
{
  ArmedAssign::armed() = false;
  cxx14::array<ArmedAssign, 2> a = {{ArmedAssign(1), ArmedAssign(2)}};
  cxx14::array<ArmedAssign, 2> b = {{ArmedAssign(3), ArmedAssign(4)}};

  ArmedAssign::armed() = true;
  bool threw = false;
  try
    {
      a.swap(b);
    }
  catch (const std::runtime_error&)
    {
      threw = true;
    }
  ArmedAssign::armed() = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(2u, a.size());
}

TEST(ContainerNoexceptCxx98A, ThrowingElementInListPushBackPropagates)
{
  ThrowingCopy::reset(-1);
  {
    cxx14::list<ThrowingCopy> l;
    l.push_back(ThrowingCopy(1));
    const int alive_before = ThrowingCopy::alive();
    ThrowingCopy::budget() = 0;
    bool threw = false;
    try
      {
        l.push_back(ThrowingCopy(2));
      }
    catch (const std::runtime_error&)
      {
        threw = true;
      }
    ThrowingCopy::budget() = -1;
    EXPECT_TRUE(threw);
    EXPECT_EQ(static_cast<std::size_t>(1), l.size());
    EXPECT_EQ(alive_before, ThrowingCopy::alive());
  }
  EXPECT_EQ(0, ThrowingCopy::alive());
  ThrowingCopy::reset(-1);
}

}
