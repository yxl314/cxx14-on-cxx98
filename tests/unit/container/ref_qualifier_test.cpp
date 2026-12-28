// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

class Counted
{
public:
	static int copies;
	static int tag_moves;

	int value;

	Counted() : value(0) { }
	explicit Counted(int v) : value(v) { }
	Counted(const Counted &other) : value(other.value) { ++copies; }
	Counted(const cxx14::tag<Counted> &other) : value(other.get().value)
	{
		++tag_moves;
	}
	Counted &operator=(const Counted &other)
	{
		value = other.value;
		++copies;
		return *this;
	}
};

int Counted::copies = 0;
int Counted::tag_moves = 0;

template <typename _Container>
std::size_t count_elements(const _Container &c)
{
	std::size_t n = 0;
	for (typename _Container::const_iterator it = c.begin(); it != c.end();
	     ++it)
		++n;
	return n;
}

class MoveOnlyElem
{
public:
	int *p;

	MoveOnlyElem() : p(0) { }
	explicit MoveOnlyElem(int v) : p(new int(v)) { }
	MoveOnlyElem(const cxx14::tag<MoveOnlyElem> &other) : p(other.get().p)
	{
		other.get().p = 0;
	}
	~MoveOnlyElem() { delete p; }

private:
	MoveOnlyElem(const MoveOnlyElem &);
	MoveOnlyElem &operator=(const MoveOnlyElem &);
};

}

TEST(ContainerRef, ArrayRvalueGetTagCarrier)
{
	cxx14::array<int, 3> a = {{1, 2, 3}};

	cxx14::tag<int> first = cxx14::get<0>(cxx14::move(a));
	EXPECT_EQ(&a[0], &first.get());
	first.get() = 10;
	EXPECT_EQ(10, a[0]);

	cxx14::tag<int> second = cxx14::get<1>(cxx14::move(a));
	EXPECT_EQ(&a[1], &second.get());
	EXPECT_EQ(2, second.get());

	cxx14::tag<int> third = cxx14::get<2>(cxx14::move(a));
	EXPECT_EQ(&a[2], &third.get());
	EXPECT_EQ(3, third.get());

	int value = cxx14::get<1>(cxx14::move(a)).get();
	EXPECT_EQ(2, value);
}

TEST(ContainerRef, ArrayRvalueGetConstBoundaries)
{
	const cxx14::array<int, 2> ca = {{7, 8}};
	const int &cr = cxx14::get<0>(cxx14::move(ca));
	EXPECT_EQ(&ca[0], &cr);
	EXPECT_EQ(7, cr);

	cxx14::array<const int, 2> ka = {{5, 6}};
	cxx14::tag<const int> ktag = cxx14::get<0>(cxx14::move(ka));
	EXPECT_EQ(&ka[0], &ktag.get());
	EXPECT_EQ(5, ktag.get());
}

TEST(ContainerRef, ArrayLvalueGetUnchanged)
{
	cxx14::array<int, 3> a = {{1, 2, 3}};
	cxx14::get<0>(a) = 100;
	EXPECT_EQ(100, a[0]);
	int *p = &cxx14::get<1>(a);
	EXPECT_EQ(&a[1], p);

	const cxx14::array<int, 3> &ca = a;
	const int *cp = &cxx14::get<1>(ca);
	EXPECT_EQ(&a[1], cp);
	EXPECT_EQ(2, cxx14::get<1>(ca));
	EXPECT_EQ(3u, (cxx14::tuple_size<cxx14::array<int, 3> >::value));
}

TEST(ContainerRef, ArrayRvalueGetFeedsMoveOnlyElement)
{
	cxx14::array<MoveOnlyElem, 1> arr;
	arr[0].p = new int(11);

	cxx14::vector<MoveOnlyElem> v;
	v.push_back(cxx14::get<0>(cxx14::move(arr)));

	ASSERT_EQ(1u, v.size());
	ASSERT_TRUE(v[0].p != 0);
	EXPECT_EQ(11, *v[0].p);
	EXPECT_TRUE(arr[0].p == 0);
}

TEST(ContainerRef, ElementRvaluePushBoundaries)
{
	Counted::copies = 0;
	Counted::tag_moves = 0;

	cxx14::vector<Counted> v;
	v.reserve(8);

	Counted lvalue(1);
	const Counted const_lvalue(2);
	Counted rvalue(3);

	v.push_back(lvalue);
	v.push_back(const_lvalue);
	v.push_back(cxx14::move(const_lvalue));
	EXPECT_EQ(3, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);

	v.push_back(cxx14::move(rvalue));
	EXPECT_EQ(1, Counted::tag_moves);
	EXPECT_EQ(3, Counted::copies);

	v.emplace_back(4);
	EXPECT_EQ(5u, v.size());
}

TEST(ContainerRef, ListAndForwardListElementRvalue)
{
	Counted::copies = 0;
	Counted::tag_moves = 0;

	cxx14::list<Counted> l;
	l.push_back(Counted(1));
	l.push_front(Counted(2));
	EXPECT_EQ(0, Counted::tag_moves);
	EXPECT_EQ(2, Counted::copies);

	Counted lv(5);
	l.push_back(cxx14::move(lv));
	EXPECT_EQ(1, Counted::tag_moves);
	EXPECT_EQ(2, Counted::copies);

	cxx14::forward_list<Counted> f;
	f.push_front(Counted(3));
	f.insert_after(f.before_begin(), Counted(4));
	EXPECT_EQ(1, Counted::tag_moves);
	EXPECT_EQ(4, Counted::copies);

	Counted fv(6);
	f.push_front(cxx14::move(fv));
	EXPECT_EQ(2, Counted::tag_moves);
}

TEST(ContainerRef, ContainerTagMoveCtor)
{
	cxx14::vector<int> v(3, 7);
	cxx14::vector<int> v2(cxx14::move(v));
	EXPECT_TRUE(v.empty());
	EXPECT_EQ(3u, v2.size());
	EXPECT_EQ(7, v2[0]);

	cxx14::deque<int> d(2, 5);
	cxx14::deque<int> d2(cxx14::move(d));
	EXPECT_TRUE(d.empty());
	EXPECT_EQ(2u, d2.size());

	cxx14::list<int> l(2, 4);
	cxx14::list<int> l2(cxx14::move(l));
	EXPECT_TRUE(l.empty());
	EXPECT_EQ(2u, l2.size());

	cxx14::forward_list<int> f(2, 6);
	cxx14::forward_list<int> f2(cxx14::move(f));
	EXPECT_TRUE(f.empty());
	EXPECT_EQ(2u, count_elements(f2));

	cxx14::vector<bool> bv(3, true);
	cxx14::vector<bool> bv2(cxx14::move(bv));
	EXPECT_TRUE(bv.empty());
	EXPECT_EQ(3u, bv2.size());

	cxx14::map<int, int> m;
	m[1] = 10;
	cxx14::map<int, int> m2(cxx14::move(m));
	EXPECT_TRUE(m.empty());
	EXPECT_EQ(1u, m2.size());
	EXPECT_EQ(10, m2[1]);

	cxx14::set<int> s;
	s.insert(1);
	cxx14::set<int> s2(cxx14::move(s));
	EXPECT_TRUE(s.empty());
	EXPECT_EQ(1u, s2.size());

	cxx14::unordered_map<int, int> um;
	um[1] = 20;
	cxx14::unordered_map<int, int> um2(cxx14::move(um));
	EXPECT_TRUE(um.empty());
	EXPECT_EQ(1u, um2.size());
	EXPECT_EQ(20, um2[1]);
}

TEST(ContainerRef, ContainerTagMoveAssign)
{
	cxx14::vector<int> a(3, 7);
	cxx14::vector<int> b(1, 1);
	b = cxx14::move(a);
	EXPECT_TRUE(a.empty());
	EXPECT_EQ(3u, b.size());
	EXPECT_EQ(7, b[0]);

	cxx14::list<int> la(2, 4);
	cxx14::list<int> lb;
	lb = cxx14::move(la);
	EXPECT_TRUE(la.empty());
	EXPECT_EQ(2u, lb.size());

	cxx14::map<int, int> ma;
	ma[1] = 5;
	cxx14::map<int, int> mb;
	mb = cxx14::move(ma);
	EXPECT_TRUE(ma.empty());
	EXPECT_EQ(1u, mb.size());
}

TEST(ContainerRef, ContainerCopyFromConstLvalueAndConstRvalue)
{
	Counted::copies = 0;
	Counted::tag_moves = 0;

	cxx14::vector<Counted> a(2, Counted(1));
	Counted::copies = 0;
	Counted::tag_moves = 0;

	cxx14::vector<Counted> b(a);
	EXPECT_EQ(2, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);

	const cxx14::vector<Counted> &ca = a;
	Counted::copies = 0;
	Counted::tag_moves = 0;
	cxx14::vector<Counted> c(ca);
	EXPECT_EQ(2, Counted::copies);
	cxx14::vector<Counted> d(cxx14::move(ca));
	EXPECT_EQ(4, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);
	EXPECT_EQ(2u, a.size());

	Counted::copies = 0;
	Counted::tag_moves = 0;
	cxx14::vector<Counted> e(cxx14::move(b));
	EXPECT_EQ(2u, e.size());
	EXPECT_EQ(0, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);
	EXPECT_TRUE(b.empty());
}

TEST(ContainerRef, ListSpliceMergeTagForms)
{
	cxx14::list<int> a;
	a.push_back(1);
	a.push_back(2);
	cxx14::list<int> b;
	b.push_back(3);

	a.splice(a.end(), b);
	EXPECT_TRUE(b.empty());
	EXPECT_EQ(3u, a.size());

	cxx14::list<int> c;
	c.push_back(0);
	a.splice(a.begin(), cxx14::move(c));
	EXPECT_TRUE(c.empty());
	EXPECT_EQ(4u, a.size());
	EXPECT_EQ(0, a.front());

	cxx14::list<int> d;
	d.push_back(4);
	a.push_back(5);
	a.merge(cxx14::move(d));
	EXPECT_TRUE(d.empty());
	EXPECT_EQ(6u, a.size());
}

TEST(ContainerRef, ForwardListSpliceAfterMergeTagForms)
{
	cxx14::forward_list<int> a;
	a.push_front(1);
	cxx14::forward_list<int> b;
	b.push_front(2);

	a.splice_after(a.before_begin(), b);
	EXPECT_TRUE(b.empty());
	EXPECT_EQ(2u, count_elements(a));

	cxx14::forward_list<int> c;
	c.push_front(3);
	a.splice_after(a.before_begin(), cxx14::move(c));
	EXPECT_TRUE(c.empty());

	cxx14::forward_list<int> d;
	d.push_front(0);
	a.sort();
	d.sort();
	a.merge(cxx14::move(d));
	EXPECT_TRUE(d.empty());
	EXPECT_EQ(4u, count_elements(a));
}

TEST(ContainerRef, AdapterTagMoveAndTagPush)
{
	cxx14::stack<int> s;
	s.push(1);
	cxx14::stack<int> s2(cxx14::move(s));
	EXPECT_TRUE(s.empty());
	EXPECT_EQ(1, s2.top());

	cxx14::queue<int> q;
	q.push(2);
	cxx14::queue<int> q2(cxx14::move(q));
	EXPECT_TRUE(q.empty());
	EXPECT_EQ(2, q2.front());

	cxx14::priority_queue<int> pq;
	pq.push(3);
	cxx14::priority_queue<int> pq2(cxx14::move(pq));
	EXPECT_TRUE(pq.empty());
	EXPECT_EQ(3, pq2.top());

	cxx14::stack<MoveOnlyElem> ms;
	MoveOnlyElem elem(9);
	ms.push(cxx14::move(elem));
	EXPECT_TRUE(elem.p == 0);
	ASSERT_TRUE(ms.top().p != 0);
	EXPECT_EQ(9, *ms.top().p);
}

TEST(ContainerRef, TagCarrierObjectBoundary)
{
	cxx14::vector<int> v(3, 7);
	cxx14::tag<cxx14::vector<int> > t = cxx14::move(v);
	EXPECT_EQ(&v, &t.get());
	EXPECT_EQ(3u, t.get().size());

	const cxx14::vector<int> &cv = v;
	const cxx14::vector<int> &moved_cv = cxx14::move(cv);
	EXPECT_EQ(&v, &moved_cv);
	EXPECT_EQ(3u, moved_cv.size());
}
