// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::vector<int> IntVector;
typedef cxx14::vector<bool> BoolVector;
typedef cxx14::deque<int> IntDeque;
typedef cxx14::list<int> IntList;
typedef cxx14::forward_list<int> IntForwardList;
typedef cxx14::array<int, 3> IntArray;
typedef cxx14::array<int, 0> EmptyArray;
typedef cxx14::map<int, int> IntMap;
typedef cxx14::multimap<int, int> IntMultiMap;
typedef cxx14::set<int> IntSet;
typedef cxx14::multiset<int> IntMultiSet;
typedef cxx14::unordered_map<int, int> IntUnorderedMap;
typedef cxx14::unordered_multimap<int, int> IntUnorderedMultiMap;
typedef cxx14::unordered_set<int> IntUnorderedSet;
typedef cxx14::unordered_multiset<int> IntUnorderedMultiSet;
typedef cxx14::stack<int> IntStack;
typedef cxx14::queue<int> IntQueue;
typedef cxx14::priority_queue<int> IntPriorityQueue;

class PrivCopy
{
public:
	PrivCopy() { }
	int value;
private:
	PrivCopy(const PrivCopy &);
	PrivCopy &operator=(const PrivCopy &);
};

class PrivAssign
{
public:
	PrivAssign() { }
	PrivAssign(const PrivAssign &) { }
private:
	PrivAssign &operator=(const PrivAssign &);
};

}

TEST(ContainerSpecialMembers, VectorBoolReferenceTrivialCopy)
{
	typedef BoolVector::reference Ref;

	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<Ref>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<Ref>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<Ref>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<Ref>::value));

	EXPECT_FALSE((cxx14::is_trivially_copy_assignable<Ref>::value));
	EXPECT_FALSE((cxx14::is_trivially_copyable<Ref>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<Ref>::value));

	BoolVector v(3, false);
	Ref r = v[0];
	Ref s(r);
	s = true;
	EXPECT_TRUE(v[0]);
	EXPECT_TRUE(static_cast<bool>(r));
	r = false;
	EXPECT_FALSE(v[0]);
	EXPECT_FALSE(static_cast<bool>(s));
}

namespace
{

template <typename _Container>
void check_allocator_type()
{
	typedef typename _Container::allocator_type _Alloc;
	EXPECT_TRUE((cxx14::is_copy_constructible<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_assignable<_Alloc>::value));
	EXPECT_FALSE((cxx14::is_trivially_copy_constructible<_Alloc>::value));
	EXPECT_TRUE((cxx14::is_empty<_Alloc>::value));

	_Alloc a;
	_Alloc b(a);
	_Alloc c;
	c = b;
	EXPECT_TRUE(a == b);
	EXPECT_TRUE(b == c);
}

}

TEST(ContainerSpecialMembers, AllocatorTypeTrivialCopyAssignment)
{
	check_allocator_type<IntVector>();
	check_allocator_type<BoolVector>();
	check_allocator_type<IntDeque>();
	check_allocator_type<IntList>();
	check_allocator_type<IntForwardList>();
	check_allocator_type<IntMap>();
	check_allocator_type<IntMultiMap>();
	check_allocator_type<IntSet>();
	check_allocator_type<IntMultiSet>();
	check_allocator_type<IntUnorderedMap>();
	check_allocator_type<IntUnorderedMultiMap>();
	check_allocator_type<IntUnorderedSet>();
	check_allocator_type<IntUnorderedMultiSet>();
}

TEST(ContainerSpecialMembers, ArrayAggregateAndTriviality)
{
	EXPECT_TRUE((cxx14::is_trivial<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<IntArray>::value));
	EXPECT_TRUE((cxx14::is_standard_layout<IntArray>::value));
	EXPECT_TRUE((cxx14::is_trivial<EmptyArray>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<EmptyArray>::value));

	IntArray a = {{1, 2, 3}};
	EXPECT_EQ(1, a[0]);
	EXPECT_EQ(2, a[1]);
	EXPECT_EQ(3, a[2]);

	IntArray b(a);
	EXPECT_EQ(3, b[2]);
	IntArray c = {{4, 5, 6}};
	b = c;
	EXPECT_EQ(4, b[0]);
	EXPECT_EQ(6, b[2]);

	EmptyArray e;
	EmptyArray e2(e);
	EXPECT_EQ(0u, e2.size());
	EXPECT_TRUE(e2.empty());
}

namespace
{

template <typename _Container>
void check_container_special_members(const _Container &seed)
{
	EXPECT_TRUE((cxx14::is_copy_constructible<_Container>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<_Container>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<_Container>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<_Container>::value));

	EXPECT_FALSE((cxx14::is_trivially_copyable<_Container>::value));
	EXPECT_FALSE((cxx14::is_trivially_destructible<_Container>::value));
	EXPECT_FALSE((cxx14::is_trivial<_Container>::value));

	_Container copy(seed);
	_Container assigned(seed);
	assigned = copy;
	(void)assigned;
}

}

TEST(ContainerSpecialMembers, ContainerSpecialMembersAvailable)
{
	IntVector v(2, 7);
	check_container_special_members(v);
	IntDeque d(2, 7);
	check_container_special_members(d);
	IntList l(2, 7);
	check_container_special_members(l);
	IntForwardList f(2, 7);
	check_container_special_members(f);
	IntMap m;
	m[1] = 2;
	check_container_special_members(m);
	IntMultiMap mm;
	mm.insert(cxx14::make_pair(1, 2));
	check_container_special_members(mm);
	IntSet s;
	s.insert(1);
	check_container_special_members(s);
	IntMultiSet ms;
	ms.insert(1);
	check_container_special_members(ms);
	IntUnorderedMap um;
	um[1] = 2;
	check_container_special_members(um);
	IntUnorderedMultiMap umm;
	umm.insert(cxx14::make_pair(1, 2));
	check_container_special_members(umm);
	IntUnorderedSet us;
	us.insert(1);
	check_container_special_members(us);
	IntUnorderedMultiSet ums;
	ums.insert(1);
	check_container_special_members(ums);
	BoolVector bv(3, true);
	check_container_special_members(bv);
	IntStack st;
	st.push(1);
	check_container_special_members(st);
	IntQueue q;
	q.push(1);
	check_container_special_members(q);
	IntPriorityQueue pq;
	pq.push(1);
	check_container_special_members(pq);
}

TEST(ContainerSpecialMembers, PublicNestedTypesAndAccess)
{
	EXPECT_TRUE(sizeof(IntVector::value_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntVector::size_type) == sizeof(std::size_t));
	EXPECT_TRUE(sizeof(IntVector::difference_type) == sizeof(std::ptrdiff_t));
	EXPECT_TRUE(sizeof(IntVector::allocator_type) >= 1u);
	EXPECT_TRUE(sizeof(IntVector::reference) == sizeof(int &));
	EXPECT_TRUE(sizeof(IntMap::key_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntMap::mapped_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntMap::value_type) == sizeof(cxx14::pair<const int, int>));
	EXPECT_TRUE(sizeof(IntSet::key_type) == sizeof(int));
	EXPECT_TRUE(sizeof(IntUnorderedMap::hasher) >= 1u);
	EXPECT_TRUE(sizeof(IntStack::container_type) >= 1u);

	IntVector v(2, 5);
	IntVector::iterator it = v.begin();
	IntVector::const_iterator cit = v.cbegin();
	IntVector::reference ref = *it;
	IntVector::const_reference cref = *cit;
	EXPECT_EQ(5, ref);
	EXPECT_EQ(5, cref);
	IntMap::value_type kv(1, 2);
	EXPECT_EQ(1, kv.first);
	EXPECT_EQ(2, kv.second);
}

TEST(ContainerSpecialMembers, MoveOnlyElementContainerTraits)
{
	EXPECT_TRUE((cxx14::is_copy_constructible<IntVector>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::vector<PrivCopy> >::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::list<PrivCopy> >::value));

	cxx14::vector<PrivCopy> v(2);
	EXPECT_EQ(2u, v.size());
	EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::vector<PrivCopy> >::value));
}
