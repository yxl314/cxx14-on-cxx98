// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// container 单元测试：explicit / safe-bool / 隐式转换 / move-only
// （1.1.4 explicit-safe-bool-隐式转换-move-only 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.4/container.md）：
//   1. **explicit 构造**（直接初始化可用）：vector/vector<bool> 的 (n)/(n,alloc)/
//      (n,value)/(n,value,alloc)；list/deque/forward_list 的 (n,alloc)/(n,value)；
//      map/set/multimap/multiset 的 (comp)/(alloc)；unordered_* 的 (n)/(alloc)；
//      stack/queue 的 (seq)；priority_queue 的 (comp)/(comp,seq)。
//      copy-init / copy-list-init 拒绝由负向用例与 C++14 探针锁定（§报告）。
//   2. **非 explicit 隐式转换（必须可用）**：容器同型拷贝初始化 `C b = a;`；
//      iterator → const_iterator；`reverse_iterator` 由 iterator 构造；
//      `array` 聚合初始化与拷贝；`vector<bool>::reference` 的隐式 bool 转换
//      （C++14 std 的 `_Bit_reference::operator bool` 即为隐式，**不是** safe-bool）。
//   3. **safe-bool 判别**：容器本身无 `operator bool`（`if (v)` 必须失败，负向
//      `neg_container_no_bool_conversion.cpp`）；`vector<bool>::reference` 按
//      C++14 语义允许隐式转 bool/int（`bool b = v[0]`、`int i = v[0]`），
//      与 `explicit operator bool` 类型（safe-bool）不同，也不得误加 safe-bool。
//   4. **move-only 元素**：local `MoveOnly`（tag 移动构造 + 私有拷贝）经
//      `cxx14::move(x)` 的 tag 载体重载进入 vector/list/deque/forward_list/
//      map(mapped)/set(key)/stack/queue；容器 tag 移动构造可用。
//      拷贝拒绝与「临时量不能打 tag」由负向用例锁定。
//
// 契约行：container-sequences #20/#23/#42/#54/#55/#70/#71/#93/#94（tag 载体）、
// container-associative #2/#6/#13/#14；证据矩阵见 docs/验证/1.1.4/container.md。
// 只使用公开聚合头 <cxx14/container/container.hpp> 与
// <cxx14/type_traits/type_traits.hpp>；纯 C++98，无平台/编译器/语言标准分支。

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

// move-only 元素（C++98 形态）：仅 tag 移动构造，拷贝构造/赋值私有。
// 用于验证 tag 移动入口（push/emplace/insert/tag 移动构造）不复制元素。
class MoveOnly
{
public:
	MoveOnly() : value_(0) { }
	explicit MoveOnly(int v) : value_(v) { }
	MoveOnly(const cxx14::tag<MoveOnly> &other) : value_(other.get().value_)
	{
		other.get().value_ = -1; // 源被搬空（有效但未指定）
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

} // namespace

// ---------------------------------------------------------------------------
// explicit 构造：直接初始化可用
// ---------------------------------------------------------------------------
TEST(ContainerExplicit, ExplicitConstructorsRequireDirectInitialization)
{
	// 序列容器：size / allocator / (n, value) / (n, value, alloc)。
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

	// 关联 / 无序：比较器 / 分配器 / 桶数（先具名对象，避免 most vexing parse）。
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

	// 适配器：底层容器 / 比较器 显式构造。
	IntDeque seq;
	seq.push_back(1);
	seq.push_back(2);
	IntStack st(seq);
	EXPECT_EQ(2u, st.size());
	EXPECT_EQ(2, st.top());
	IntQueue q(seq);
	EXPECT_EQ(1, q.front());
	// priority_queue 默认底层容器是 vector（C++14 [priority.queue]）。
	IntPriorityQueue::container_type pq_seq;
	pq_seq.push_back(1);
	pq_seq.push_back(2);
	IntPriorityQueue::value_compare pq_cmp;
	IntPriorityQueue pq(pq_cmp, pq_seq);
	EXPECT_EQ(2u, pq.size());
	EXPECT_EQ(2, pq.top());
}

// ---------------------------------------------------------------------------
// 非 explicit 隐式转换：copy-init / iterator / array 聚合
// ---------------------------------------------------------------------------
TEST(ContainerExplicit, ImplicitConversionsStayAvailable)
{
	// 同型拷贝初始化（copy ctor 非 explicit）。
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

	// iterator -> const_iterator 隐式（单向）。
	IntVector::const_iterator ci = v.begin();
	EXPECT_EQ(7, *ci);
	IntList::const_iterator lci = l.begin();
	EXPECT_EQ(4, *lci);
	IntMap::const_iterator mci = m.begin();
	EXPECT_EQ(2, mci->second);
	BoolVector bv(3, true);
	BoolVector::const_iterator bci = bv.begin();
	EXPECT_TRUE(*bci);

	// reverse_iterator 由 iterator 构造（非 explicit）；由 end() 构造后解引用末元素。
	IntVector::reverse_iterator ri(v.end());
	EXPECT_EQ(7, *ri);

	// array 聚合初始化（C++98 双层花括号）与 copy-init。
	IntArray agg = {{4, 5, 6}};
	EXPECT_EQ(4, agg[0]);
	IntArray empty = {{0, 0, 0}};
	(void)empty;

	// 容器同型赋值（copy assignment 非 explicit）。
	IntVector v2(1, 1);
	v2 = v;
	EXPECT_EQ(3u, v2.size());
}

// ---------------------------------------------------------------------------
// vector<bool>::reference 的隐式 bool 转换（非 safe-bool；C++14 std 即隐式）
// ---------------------------------------------------------------------------
TEST(ContainerExplicit, VectorBoolReferenceImplicitBoolConversions)
{
	BoolVector v(3, false);
	v[0] = true;

	// 隐式转 bool（C++14 std::_Bit_reference::operator bool 非 explicit）。
	bool b = v[0];
	EXPECT_TRUE(b);
	// 隐式 bool -> int 标准转换同样可用（与 std 一致；safe-bool 会禁止）。
	int i = v[0];
	EXPECT_EQ(1, i);
	// 布尔上下文。
	if (v[0])
		SUCCEED();
	EXPECT_TRUE(!v[1]);
	EXPECT_TRUE(v[0] == true);
	EXPECT_TRUE(static_cast<bool>(v[0]));
	// 赋值（bool / 代理）。
	v[1] = true;
	v[2] = v[1];
	EXPECT_TRUE(v[2]);
}

// ---------------------------------------------------------------------------
// move-only 元素：tag 移动入口（不复制元素）
// ---------------------------------------------------------------------------
TEST(ContainerExplicit, MoveOnlyTagEntries)
{
	// vector：push_back(tag) / emplace_back(tag) / tag 移动构造。
	{
		cxx14::vector<MoveOnly> v;
		MoveOnly m1(1);
		v.push_back(cxx14::move(m1));
		EXPECT_EQ(-1, m1.value()); // 源被搬空
		ASSERT_EQ(1u, v.size());
		EXPECT_EQ(1, v[0].value());

		MoveOnly m2(2);
		v.emplace_back(cxx14::move(m2));
		ASSERT_EQ(2u, v.size());
		EXPECT_EQ(2, v[1].value());

		cxx14::vector<MoveOnly> v2(cxx14::move(v)); // 容器 tag 移动构造
		EXPECT_TRUE(v.empty());
		ASSERT_EQ(2u, v2.size());
		EXPECT_EQ(1, v2[0].value());
	}

	// list / deque / forward_list。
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

	// map：mapped_type move-only，emplace(key, tag)。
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

	// set：key move-only，insert(tag)。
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

	// 适配器：push(tag)。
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
