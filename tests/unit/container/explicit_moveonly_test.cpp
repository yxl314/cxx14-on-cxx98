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
typedef cxx14::map<int, int> IntMap;
typedef cxx14::multimap<int, int> IntMultiMap;
typedef cxx14::set<int> IntSet;
typedef cxx14::multiset<int> IntMultiSet;
typedef cxx14::unordered_map<int, int> IntUnorderedMap;
typedef cxx14::unordered_set<int> IntUnorderedSet;
typedef cxx14::stack<int> IntStack;
typedef cxx14::queue<int> IntQueue;
typedef cxx14::priority_queue<int> IntPriorityQueue;

class MoveOnly
{
public:
	MoveOnly() : value_(0) { }
	explicit MoveOnly(int v) : value_(v) { }
	MoveOnly(const cxx14::tag<MoveOnly> &other) : value_(other.get().value_)
	{
		other.get().value_ = -1;
	}
	~MoveOnly() { }

	int value() const { return value_; }
	bool operator<(const MoveOnly &other) const
	{
		return value_ < other.value_;
	}

private:
	MoveOnly(const MoveOnly &);
	MoveOnly &operator=(const MoveOnly &);
	int value_;
};

}

TEST(ContainerExplicit, ExplicitConstructorsRequireDirectInitialization)
{
	IntVector v1(3);
	EXPECT_EQ(3u, v1.size());
	IntVector v2(3, IntVector::allocator_type());
	EXPECT_EQ(3u, v2.size());
	IntVector v3(3, 7);
	EXPECT_EQ(3u, v3.size());
	EXPECT_EQ(7, v3[0]);
	IntVector v4(3, 7, IntVector::allocator_type());
	EXPECT_EQ(3u, v4.size());
	EXPECT_EQ(7, v4[2]);

	BoolVector b1(3);
	EXPECT_EQ(3u, b1.size());
	BoolVector b2(3, BoolVector::allocator_type());
	EXPECT_EQ(3u, b2.size());
	BoolVector b3(3, true);
	EXPECT_EQ(3u, b3.size());
	EXPECT_TRUE(b3[0]);
	BoolVector b4(3, true, BoolVector::allocator_type());
	EXPECT_EQ(3u, b4.size());
	EXPECT_TRUE(b4[1]);

	IntList l1(3, IntList::allocator_type());
	EXPECT_EQ(3u, l1.size());
	IntList l2(3, 7, IntList::allocator_type());
	EXPECT_EQ(3u, l2.size());
	EXPECT_EQ(7, l2.front());

	IntDeque d1(3, IntDeque::allocator_type());
	EXPECT_EQ(3u, d1.size());
	IntDeque d2(3, 7, IntDeque::allocator_type());
	EXPECT_EQ(3u, d2.size());

	IntForwardList f1(3, IntForwardList::allocator_type());
	EXPECT_FALSE(f1.empty());
	IntForwardList f2(3, 7, IntForwardList::allocator_type());
	EXPECT_EQ(7, f2.front());

	IntMap::key_compare map_cmp;
	IntMap::allocator_type map_alloc;
	IntMap m1(map_cmp);
	EXPECT_TRUE(m1.empty());
	IntMap m2(map_alloc);
	EXPECT_TRUE(m2.empty());
	IntMap m3(map_cmp, map_alloc);
	EXPECT_TRUE(m3.empty());
	IntSet::key_compare set_cmp;
	IntSet::allocator_type set_alloc;
	IntSet s1(set_cmp);
	EXPECT_TRUE(s1.empty());
	IntSet s2(set_alloc);
	EXPECT_TRUE(s2.empty());
	IntMultiMap::key_compare mm_cmp;
	IntMultiMap mm1(mm_cmp);
	EXPECT_TRUE(mm1.empty());
	IntMultiSet::key_compare ms_cmp;
	IntMultiSet ms1(ms_cmp);
	EXPECT_TRUE(ms1.empty());

	IntUnorderedMap um1(3u);
	EXPECT_TRUE(um1.empty());
	IntUnorderedMap::allocator_type um_alloc;
	IntUnorderedMap um2(um_alloc);
	EXPECT_TRUE(um2.empty());
	IntUnorderedMap::hasher um_hash;
	IntUnorderedMap um3(3u, um_hash);
	EXPECT_TRUE(um3.empty());
	IntUnorderedSet::allocator_type us_alloc;
	IntUnorderedSet us1(us_alloc);
	EXPECT_TRUE(us1.empty());

	IntDeque seq;
	seq.push_back(1);
	seq.push_back(2);
	IntStack st(seq);
	EXPECT_EQ(2u, st.size());
	EXPECT_EQ(2, st.top());
	IntQueue q(seq);
	EXPECT_EQ(1, q.front());
	IntPriorityQueue::container_type pq_seq;
	pq_seq.push_back(1);
	pq_seq.push_back(2);
	IntPriorityQueue::value_compare pq_cmp;
	IntPriorityQueue pq(pq_cmp, pq_seq);
	EXPECT_EQ(2u, pq.size());
	EXPECT_EQ(2, pq.top());
}

TEST(ContainerExplicit, ImplicitConversionsStayAvailable)
{
	IntVector v(3, 7);
	IntVector vcopy = v;
	EXPECT_EQ(3u, vcopy.size());
	IntList l(2, 4);
	IntList lcopy = l;
	EXPECT_EQ(2u, lcopy.size());
	IntMap m;
	m[1] = 2;
	IntMap mcopy = m;
	EXPECT_EQ(1u, mcopy.size());
	IntStack st;
	st.push(5);
	IntStack stcopy = st;
	EXPECT_EQ(5, stcopy.top());
	IntArray a = {{1, 2, 3}};
	IntArray acopy = a;
	EXPECT_EQ(2, acopy[1]);

	IntVector::const_iterator ci = v.begin();
	EXPECT_EQ(7, *ci);
	IntList::const_iterator lci = l.begin();
	EXPECT_EQ(4, *lci);
	IntMap::const_iterator mci = m.begin();
	EXPECT_EQ(2, mci->second);
	BoolVector bv(3, true);
	BoolVector::const_iterator bci = bv.begin();
	EXPECT_TRUE(*bci);

	IntVector::reverse_iterator ri(v.end());
	EXPECT_EQ(7, *ri);

	IntArray agg = {{4, 5, 6}};
	EXPECT_EQ(4, agg[0]);
	IntArray empty = {{0, 0, 0}};
	(void)empty;

	IntVector v2(1, 1);
	v2 = v;
	EXPECT_EQ(3u, v2.size());
}

TEST(ContainerExplicit, VectorBoolReferenceImplicitBoolConversions)
{
	BoolVector v(3, false);
	v[0] = true;

	bool b = v[0];
	EXPECT_TRUE(b);
	int i = v[0];
	EXPECT_EQ(1, i);
	if (v[0])
		SUCCEED();
	EXPECT_TRUE(!v[1]);
	EXPECT_TRUE(v[0] == true);
	EXPECT_TRUE(static_cast<bool>(v[0]));
	v[1] = true;
	v[2] = v[1];
	EXPECT_TRUE(v[2]);
}

TEST(ContainerExplicit, MoveOnlyTagEntries)
{
	{
		cxx14::vector<MoveOnly> v;
		MoveOnly m1(1);
		v.push_back(cxx14::move(m1));
		EXPECT_EQ(-1, m1.value());
		ASSERT_EQ(1u, v.size());
		EXPECT_EQ(1, v[0].value());

		MoveOnly m2(2);
		v.emplace_back(cxx14::move(m2));
		ASSERT_EQ(2u, v.size());
		EXPECT_EQ(2, v[1].value());

		cxx14::vector<MoveOnly> v2(cxx14::move(v));
		EXPECT_TRUE(v.empty());
		ASSERT_EQ(2u, v2.size());
		EXPECT_EQ(1, v2[0].value());
	}

	{
		cxx14::list<MoveOnly> l;
		MoveOnly m(3);
		l.push_back(cxx14::move(m));
		ASSERT_EQ(1u, l.size());
		EXPECT_EQ(3, l.front().value());

		cxx14::deque<MoveOnly> d;
		MoveOnly m2(4);
		d.push_back(cxx14::move(m2));
		EXPECT_EQ(4, d.back().value());

		cxx14::forward_list<MoveOnly> f;
		MoveOnly m3(5);
		f.push_front(cxx14::move(m3));
		EXPECT_EQ(5, f.front().value());
	}

	{
		cxx14::map<int, MoveOnly> m;
		MoveOnly m1(6);
		m.emplace(1, cxx14::move(m1));
		ASSERT_EQ(1u, m.size());
		EXPECT_EQ(6, m.find(1)->second.value());

		cxx14::map<int, MoveOnly> m2(cxx14::move(m));
		EXPECT_TRUE(m.empty());
		EXPECT_EQ(6, m2.find(1)->second.value());
	}

	{
		cxx14::set<MoveOnly> s;
		MoveOnly m(7);
		s.insert(cxx14::move(m));
		EXPECT_EQ(1u, s.size());
		EXPECT_EQ(7, s.begin()->value());

		cxx14::set<MoveOnly> s2(cxx14::move(s));
		EXPECT_TRUE(s.empty());
		EXPECT_EQ(7, s2.begin()->value());
	}

	{
		cxx14::stack<MoveOnly> st;
		MoveOnly m(8);
		st.push(cxx14::move(m));
		EXPECT_EQ(8, st.top().value());

		cxx14::queue<MoveOnly> q;
		MoveOnly m2(9);
		q.push(cxx14::move(m2));
		EXPECT_EQ(9, q.front().value());
	}
}
