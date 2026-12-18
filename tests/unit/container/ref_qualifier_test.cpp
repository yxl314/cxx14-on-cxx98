// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container 单元测试：ref 限定（&/&&）、左/右值对象调用、const&/const&& 边界
// （1.1.2 ref-qualifier 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.2/container.md）：
//   * C++14 容器公开面**无 ref-qualified 成员**（GCC 6.4 参考树 14 个头 0 命中），
//     故 ref 维度的实际差异集中在「右值形态的 C++98 载体」：本库以 tag<T> 承接
//     C++14 的 T&&/T&& 参数与返回值；
//   * C++14 `get<I>(array&&)`（array 右值 get）的 tag 载体：1.1.2 新增
//     `get<I>(const tag<array<T,N>>&) -> tag<T>`，元素绑定原数组（不复制），
//     可经 .get() 写穿/取用，也可直接送入移动入口；const 右值数组按 GCC 6.4
//     语义绑定 const& 重载；
//   * 容器移动构造/赋值、元素右值入口（push_back/push_front/insert/emplace）、
//     list/forward_list 的 merge/splice、适配器 push/emplace 的 tag 载体形态；
//   * 左值 → 拷贝、右值 → 移动、**const 右值 → 拷贝**（不得从 const 对象窃取）；
//     以拷贝/tag 移动计数器在运行期断言；
//   * 右值对象成员调用边界（B）：C++14 `std::move(v).size()` 在 C++98 无对象转发
//     载体（move() 返回 tag），语义等价写法是继续用左值调用（容器无 ref 限定
//     成员，值类别不改变成员函数语义）；
//   * array 聚合性边界（B）：保持聚合语义（无用户构造函数）→ C++14 隐式逐元素
//     移动构造无 C++98 载体，右值形态退化为拷贝（负向用例锁定）。
//
// 契约行：container-sequences #20/#23/#54/#55/#70/#71/#93/#94（tag 载体）、
// #1/#2（array tuple 协议）；证据矩阵见 docs/验证/1.1.2/container.md。
// 只使用公开聚合头 <cxx14/container/container.hpp> 与
// <cxx14/type_traits/type_traits.hpp>；无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

// 计数型元素：拷贝与 tag 移动分别计数，用于锁死「左值拷贝 / tag 移动 /
// const 右值退回拷贝」三条路径。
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

// forward_list 无 size()（C++14 亦无），按迭代器计数。
template <typename _Container>
std::size_t count_elements(const _Container &c)
{
	std::size_t n = 0;
	for (typename _Container::const_iterator it = c.begin(); it != c.end();
	     ++it)
		++n;
	return n;
}

// move-only 元素：只有 tag 移动构造（无拷贝构造/拷贝赋值）。用于验证右值 get
// 的结果（tag 载体）能直接把所有权送入容器移动入口。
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

} // namespace

// ---------------------------------------------------------------------------
// array 右值 get：C++14 get(array&&) 的 tag 载体（1.1.2 P0 修复）
// ---------------------------------------------------------------------------
TEST(ContainerRef, ArrayRvalueGetTagCarrier)
{
	cxx14::array<int, 3> a = {{1, 2, 3}};

	// 载体返回 tag<元素>，元素仍绑定原数组（地址同一），不复制。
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

	// C++14 直接取值的移植形态：经 .get() 读取（C++14 侧写 get(move(a))）。
	int value = cxx14::get<1>(cxx14::move(a)).get();
	EXPECT_EQ(2, value);
}

TEST(ContainerRef, ArrayRvalueGetConstBoundaries)
{
	// const 右值 array：GCC 6.4 C++14 参考实现绑定 const& 重载（无 const&& 重载），
	// cxx14 的 move(const array&) 退回 const array&，同样绑定 const& 重载。
	const cxx14::array<int, 2> ca = {{7, 8}};
	const int &cr = cxx14::get<0>(cxx14::move(ca));
	EXPECT_EQ(&ca[0], &cr);
	EXPECT_EQ(7, cr);

	// 元素类型为 const 的 array：右值 get 返回 tag<const T>（只读载体）。
	cxx14::array<const int, 2> ka = {{5, 6}};
	cxx14::tag<const int> ktag = cxx14::get<0>(cxx14::move(ka));
	EXPECT_EQ(&ka[0], &ktag.get());
	EXPECT_EQ(5, ktag.get());
}

TEST(ContainerRef, ArrayLvalueGetUnchanged)
{
	// 1.1.2 的 tag 载体不影响既有左值/const 左值 get 形态。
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
	// 右值 get 的 tag 载体把 move-only 元素所有权直接送入容器移动入口。
	cxx14::array<MoveOnlyElem, 1> arr;
	arr[0].p = new int(11);

	cxx14::vector<MoveOnlyElem> v;
	v.push_back(cxx14::get<0>(cxx14::move(arr)));

	ASSERT_EQ(1u, v.size());
	ASSERT_TRUE(v[0].p != 0);
	EXPECT_EQ(11, *v[0].p);
	EXPECT_TRUE(arr[0].p == 0); // 源元素已被搬空
}

// ---------------------------------------------------------------------------
// 左/右值 / const 左/右值 的元素入口
// ---------------------------------------------------------------------------
TEST(ContainerRef, ElementRvaluePushBoundaries)
{
	Counted::copies = 0;
	Counted::tag_moves = 0;

	cxx14::vector<Counted> v;
	v.reserve(8);

	Counted lvalue(1);
	const Counted const_lvalue(2);
	Counted rvalue(3);

	v.push_back(lvalue);                  // 左值 -> 拷贝
	v.push_back(const_lvalue);            // const 左值 -> 拷贝
	v.push_back(cxx14::move(const_lvalue)); // const 右值 -> 拷贝（不得窃取）
	EXPECT_EQ(3, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);

	v.push_back(cxx14::move(rvalue));     // 右值 -> tag 移动
	EXPECT_EQ(1, Counted::tag_moves);
	EXPECT_EQ(3, Counted::copies);

	v.emplace_back(4);                    // 变参右值入口（临时量）
	EXPECT_EQ(5u, v.size());
}

TEST(ContainerRef, ListAndForwardListElementRvalue)
{
	// B 边界（move.hpp 文件头已登记）：C++98 无右值引用，**裸临时量/字面量不能
	// 作 move 实参**（tag 构造 explicit，临时量只能绑定 const& 拷贝入口）；
	// C++14 `push_back(T(1))` 走 T&& 移动，cxx14 同形态退化为拷贝。
	Counted::copies = 0;
	Counted::tag_moves = 0;

	cxx14::list<Counted> l;
	l.push_back(Counted(1));   // 临时量 -> 拷贝（B：临时量不能打 tag）
	l.push_front(Counted(2));
	EXPECT_EQ(0, Counted::tag_moves);
	EXPECT_EQ(2, Counted::copies);

	// 显式左值经 cxx14::move 打 tag -> 移动。
	Counted lv(5);
	l.push_back(cxx14::move(lv));
	EXPECT_EQ(1, Counted::tag_moves);
	EXPECT_EQ(2, Counted::copies);

	cxx14::forward_list<Counted> f;
	f.push_front(Counted(3));                     // 临时量 -> 拷贝
	f.insert_after(f.before_begin(), Counted(4)); // 临时量 -> 拷贝
	EXPECT_EQ(1, Counted::tag_moves);
	EXPECT_EQ(4, Counted::copies);

	Counted fv(6);
	f.push_front(cxx14::move(fv));                // 显式 tag -> 移动
	EXPECT_EQ(2, Counted::tag_moves);
}

// ---------------------------------------------------------------------------
// 容器移动构造/赋值：tag 载体 + 左右值/const 左右值
// ---------------------------------------------------------------------------
TEST(ContainerRef, ContainerTagMoveCtor)
{
	// 序列容器：tag 移动构造接管存储，源变空（文档化语义）。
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

	// 关联/无序容器：tag 移动构造接管节点。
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

	cxx14::vector<Counted> a(2, Counted(1)); // 2 个元素（构造阶段计数清零前完成）
	Counted::copies = 0;
	Counted::tag_moves = 0;

	// 非 const 左值 -> 拷贝构造
	cxx14::vector<Counted> b(a);
	EXPECT_EQ(2, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);

	// const 左值 & const 右值 -> 拷贝构造（不得窃取 const 对象存储）
	const cxx14::vector<Counted> &ca = a;
	Counted::copies = 0;
	Counted::tag_moves = 0;
	cxx14::vector<Counted> c(ca);
	EXPECT_EQ(2, Counted::copies);
	cxx14::vector<Counted> d(cxx14::move(ca));
	EXPECT_EQ(4, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);
	EXPECT_EQ(2u, a.size()); // const 源未被清空

	// 容器 tag 移动构造：接管存储，不逐元素移动/拷贝。
	Counted::copies = 0;
	Counted::tag_moves = 0;
	cxx14::vector<Counted> e(cxx14::move(b));
	EXPECT_EQ(2u, e.size());
	EXPECT_EQ(0, Counted::copies);
	EXPECT_EQ(0, Counted::tag_moves);
	EXPECT_TRUE(b.empty());
}

// ---------------------------------------------------------------------------
// list / forward_list merge / splice：左值 + tag 右值载体
// ---------------------------------------------------------------------------
TEST(ContainerRef, ListSpliceMergeTagForms)
{
	cxx14::list<int> a;
	a.push_back(1);
	a.push_back(2);
	cxx14::list<int> b;
	b.push_back(3);

	a.splice(a.end(), b);            // 左值形态（C++14 list& 重载）
	EXPECT_TRUE(b.empty());
	EXPECT_EQ(3u, a.size());

	cxx14::list<int> c;
	c.push_back(0);
	a.splice(a.begin(), cxx14::move(c)); // tag 载体（C++14 list&& 重载）
	EXPECT_TRUE(c.empty());
	EXPECT_EQ(4u, a.size());
	EXPECT_EQ(0, a.front());

	cxx14::list<int> d;
	d.push_back(4);
	a.push_back(5);
	a.merge(cxx14::move(d));         // tag 载体（merge(list&&)）
	EXPECT_TRUE(d.empty());
	EXPECT_EQ(6u, a.size());
}

TEST(ContainerRef, ForwardListSpliceAfterMergeTagForms)
{
	cxx14::forward_list<int> a;
	a.push_front(1);
	cxx14::forward_list<int> b;
	b.push_front(2);

	a.splice_after(a.before_begin(), b); // 左值形态
	EXPECT_TRUE(b.empty());
	EXPECT_EQ(2u, count_elements(a));

	cxx14::forward_list<int> c;
	c.push_front(3);
	a.splice_after(a.before_begin(), cxx14::move(c)); // tag 载体
	EXPECT_TRUE(c.empty());

	cxx14::forward_list<int> d;
	d.push_front(0);
	a.sort();
	d.sort();
	a.merge(cxx14::move(d)); // merge(forward_list&&) tag 载体
	EXPECT_TRUE(d.empty());
	EXPECT_EQ(4u, count_elements(a));
}

// ---------------------------------------------------------------------------
// 适配器：tag 移动构造 / 元素 tag 移动入口
// ---------------------------------------------------------------------------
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

	// 元素 tag 移动入口：move-only 元素经适配器 push(tag) 转移所有权。
	cxx14::stack<MoveOnlyElem> ms;
	MoveOnlyElem elem(9);
	ms.push(cxx14::move(elem));
	EXPECT_TRUE(elem.p == 0);
	ASSERT_TRUE(ms.top().p != 0);
	EXPECT_EQ(9, *ms.top().p);
}

// ---------------------------------------------------------------------------
// tag 载体边界：右值对象成员调用 / const 右值
// ---------------------------------------------------------------------------
TEST(ContainerRef, TagCarrierObjectBoundary)
{
	// cxx14::move(非 const 左值) 返回 tag<T>（调用处标记），不是对象转发：
	// tag 提供 .get() 绑定原对象；C++14 的 std::move(v).size() 属于对象右值
	// 调用形态，C++98 无对应物（容器公开面无 ref-qualified 成员，语义等价写法
	// 是继续用左值调用）。
	cxx14::vector<int> v(3, 7);
	cxx14::tag<cxx14::vector<int> > t = cxx14::move(v);
	EXPECT_EQ(&v, &t.get());
	EXPECT_EQ(3u, t.get().size());

	// const 左值：move() 降级为 const T&（不窃取），右值对象式 const 成员调用
	// 在 C++98 形态下仍可用。
	const cxx14::vector<int> &cv = v;
	const cxx14::vector<int> &moved_cv = cxx14::move(cv);
	EXPECT_EQ(&v, &moved_cv);
	EXPECT_EQ(3u, moved_cv.size());
}
