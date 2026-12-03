// src/tests/tuple_utility_test.cpp
// tuple + utility 模块自测 TU（纯 C++98；GCC 6.4 <tuple>/<utility> C++14 源改造）。
//
// 覆盖：
//   1) tuple 0~8 元构造 / get<I> / get<T> / tuple_size / tuple_element（含 cv）；
//   2) 拷贝、转换构造/赋值、tie/ignore/forward_as_tuple、make_tuple；
//   3) 比较运算六件套、swap（成员 + 自由函数）、EBO；
//   4) 移动语义：tag<tuple> 移动构造/赋值、tag<X> 实参的 make_tuple/get；
//   5) tuple_cat 组合（0..8 元，两源相加 <= 8）；
//   6) utility：pair 的 tuple 接口（tuple_size/tuple_element/get/swap）、
//      piecewise_construct 类型可见；
//   7) index_sequence / integer_sequence / make_* / seq_at / index_sequence_for；
//   8) BUG-TUPLE-001~009 回归：tuple_cat 元素类型保留（引用/const）、数组/
//      字符串字面量 make_tuple、ADL 定制 swap 与 move-only 元素 swap、引用元素
//      的移动构造、跨元素类型转换移动构造/赋值、tuple_cat 空 tuple 源、
//      tuple<->pair 互操作、空 tuple 元素的 EBO。
//
// 编译：g++/clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/tuple_utility_test.cpp

#include <gtest/gtest.h>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstdio>

// ---------------------------------------------------------------------------
// BUG-TUPLE-003 回归辅助：ADL 定制 swap 的类型/函数必须与类型同处全局命名空间。
//   * TupleAdlSwap：拷贝赋值私有、ADL swap 可用（std::tuple::swap 语义必须能
//     swap 这类类型；修复前 tuple_swap_one 硬用拷贝三交换 -> 编译失败）；
//   * TupleMoveOnly：仅 tag 移动入口、拷贝删私有（等价于 unique_ptr 这类
//     move-only 元素；修复前 tuple<MoveOnly> swap 编译失败）。
// ---------------------------------------------------------------------------
struct TupleAdlSwap
{
	int v;

	TupleAdlSwap() : v(0) {}
	explicit TupleAdlSwap(int x) : v(x) {}
	TupleAdlSwap(const TupleAdlSwap &o) : v(o.v) {}

private:
	TupleAdlSwap &operator=(const TupleAdlSwap &);
};

int g_tuple_adl_swap_calls = 0;

void swap(TupleAdlSwap &a, TupleAdlSwap &b)
{
	++g_tuple_adl_swap_calls;
	int t = a.v;
	a.v = b.v;
	b.v = t;
}

// BUG-TUPLE-002 回归：make_tuple 结果元素类型探测（重载决议，C++98 无 decltype）。
inline int make_tuple_literal_kind(const cxx14::tuple<const char *, int> &) { return 1; }
inline int make_tuple_literal_kind(const cxx14::tuple<char *, int> &) { return 2; }
inline int make_tuple_array_kind(const cxx14::tuple<int *, int> &) { return 1; }
inline int make_tuple_array_kind(const cxx14::tuple<const int *, int> &) { return 2; }

struct TupleMoveOnly
{
	int v;

	explicit TupleMoveOnly(int x) : v(x) {}
	TupleMoveOnly(const cxx14::tag<TupleMoveOnly> &o) : v(o.get().v) { o.get().v = -1; }

	TupleMoveOnly &operator=(const cxx14::tag<TupleMoveOnly> &o)
	{
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}

private:
	TupleMoveOnly(const TupleMoveOnly &);
	TupleMoveOnly &operator=(const TupleMoveOnly &);
};

namespace
{

int g_checks = 0;
int g_failures = 0;


struct Empty
{
};

struct Movable
{
	int v;

	Movable() : v(-1) {}
	explicit Movable(int x) : v(x) {}
	Movable(const Movable &o) : v(o.v) {}
	Movable(const cxx14::tag<Movable> &o) : v(o.get().v) { o.get().v = -9; }

	Movable &operator=(const Movable &o)
	{
		v = o.v;
		return *this;
	}

	Movable &operator=(const cxx14::tag<Movable> &o)
	{
		v = o.get().v;
		o.get().v = -9;
		return *this;
	}
};

struct Point
{
	int x;
	int y;
	Point() : x(0), y(0) {}
	Point(int a, int b) : x(a), y(b) {}
	bool operator==(const Point &o) const { return x == o.x && y == o.y; }
	bool operator<(const Point &o) const
	{
		return x < o.x || (x == o.x && y < o.y);
	}
};

TEST(TupleUtility, construction_and_get)
{
	// 0 元
	cxx14::tuple<> t0;
	EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<> >::value == 0));
	t0.swap(t0);

	// 1..3 元
	cxx14::tuple<int> t1(7);
	cxx14::tuple<int, double> t2(1, 2.5);
	cxx14::tuple<int, double, Point> t3(3, 4.5, Point(5, 6));
	EXPECT_TRUE((cxx14::get<0>(t1) == 7));
	EXPECT_TRUE((cxx14::get<0>(t2) == 1));
	EXPECT_TRUE((cxx14::get<1>(t2) == 2.5));
	EXPECT_TRUE((cxx14::get<2>(t3).x == 5 && cxx14::get<2>(t3).y == 6));

	// get<I> 可写 / const 形态
	cxx14::get<0>(t2) = 9;
	EXPECT_TRUE((cxx14::get<0>(t2) == 9));
	const cxx14::tuple<int, double> ct2(11, 12.5);
	EXPECT_TRUE((cxx14::get<0>(ct2) == 11));
	EXPECT_TRUE((cxx14::get<1>(ct2) == 12.5));

	// get<T>（按类型唯一取出；C++14 接口）
	EXPECT_TRUE((cxx14::get<int>(t2) == 9));
	EXPECT_TRUE((cxx14::get<double>(t2) == 2.5));
	EXPECT_TRUE((cxx14::get<int>(ct2) == 11));

	// tuple_size / tuple_element（含 cv 转发）
	EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<int, double> >::value == 2));
	EXPECT_TRUE((cxx14::tuple_size<const cxx14::tuple<int, double> >::value == 2));
	typedef cxx14::tuple_element<1, cxx14::tuple<int, double> >::type te_double;
	typedef cxx14::tuple_element<0, const cxx14::tuple<int, double> >::type te_cint;
	EXPECT_TRUE(!!(cxx14::is_same<te_double, double>::value));
	EXPECT_TRUE(!!(cxx14::is_same<te_cint, const int>::value));

	// 4..8 元（元数上限 8）
	typedef cxx14::tuple<int, int, int, int> t4;
	typedef cxx14::tuple<int, int, int, int, int> t5;
	typedef cxx14::tuple<int, int, int, int, int, int> t6;
	typedef cxx14::tuple<int, int, int, int, int, int, int> t7;
	typedef cxx14::tuple<int, int, int, int, int, int, int, int> t8;
	t4 a4(1, 2, 3, 4);
	t5 a5(1, 2, 3, 4, 5);
	t6 a6(1, 2, 3, 4, 5, 6);
	t7 a7(1, 2, 3, 4, 5, 6, 7);
	t8 a8(1, 2, 3, 4, 5, 6, 7, 8);
	EXPECT_TRUE((cxx14::tuple_size<t4>::value == 4));
	EXPECT_TRUE((cxx14::tuple_size<t8>::value == 8));
	EXPECT_TRUE((cxx14::get<3>(a4) == 4));
	EXPECT_TRUE((cxx14::get<7>(a8) == 8));

	// 引用元素：tie 形态
	int a = 1;
	char b = 'x';
	cxx14::tuple<int &, char &> tr(a, b);
	cxx14::get<0>(tr) = 2;
	cxx14::get<1>(tr) = 'y';
	EXPECT_TRUE((a == 2 && b == 'y'));
}

TEST(TupleUtility, make_tie_ignore)
{
	int a = 0;
	char b = 0;
	cxx14::tie(a, b) = cxx14::make_tuple(42, 'z');
	EXPECT_TRUE((a == 42 && b == 'z'));

	// ignore：_Swallow_assign 的 const operator=（tie 赋值链）
	cxx14::tie(a, cxx14::ignore, b) = cxx14::make_tuple(7, 8.5, 'q');
	EXPECT_TRUE((a == 7 && b == 'q'));

	// make_tuple 对数组/字符串字面量的 decay：字面量直接传（BUG-TUPLE-002 修复后
	// 元素类型按 std 语义保持 const char*；修复前该写法编译失败）。
	cxx14::tuple<const char *, int> mt = cxx14::make_tuple("abc", 3);
	EXPECT_TRUE((cxx14::get<1>(mt) == 3));
	EXPECT_TRUE((cxx14::get<0>(mt)[0] == 'a'));

	// forward_as_tuple（C++98 与 tie 同形；需要移动时再对元素 move）
	int x = 5;
	cxx14::tuple<int &> ft = cxx14::forward_as_tuple(x);
	cxx14::get<0>(ft) = 6;
	EXPECT_TRUE((x == 6));

	// 0 元 make_tuple / tie
	EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<> >::value == 0));
	cxx14::tie();
	cxx14::make_tuple();
}

TEST(TupleUtility, copy_convert_compare_swap)
{
	cxx14::tuple<int, double> a(1, 2.5);
	cxx14::tuple<int, double> b(a);
	cxx14::get<0>(b) = 2;
	EXPECT_TRUE((cxx14::get<0>(a) == 1));

	// 转换构造 / 转换赋值（同元数）
	cxx14::tuple<long, double> c(a);
	EXPECT_TRUE((cxx14::get<0>(c) == 1));
	cxx14::tuple<long, double> d(0, 0.0);
	d = a;
	EXPECT_TRUE((cxx14::get<0>(d) == 1 && cxx14::get<1>(d) == 2.5));

	// tie 从 make_tuple 赋值（引用元素+不同值类型）
	int i = 0;
	double dd = 0;
	cxx14::tie(i, dd) = cxx14::make_tuple(3, 4.5);
	EXPECT_TRUE((i == 3 && dd == 4.5));

	// 比较六件套
	cxx14::tuple<int, int> p(1, 2), q(1, 3), r(1, 2);
	EXPECT_TRUE((p == r));
	EXPECT_TRUE((p != q));
	EXPECT_TRUE((p < q));
	EXPECT_TRUE((p <= q));
	EXPECT_TRUE((q > p));
	EXPECT_TRUE((q >= p));
	cxx14::tuple<int, Point> s(1, Point(1, 2)), t(1, Point(1, 3));
	EXPECT_TRUE((s < t));

	// swap：成员 + 自由函数
	cxx14::tuple<int, int> u(1, 2), v(3, 4);
	u.swap(v);
	EXPECT_TRUE((cxx14::get<0>(u) == 3 && cxx14::get<1>(v) == 2));
	cxx14::swap(u, v);
	EXPECT_TRUE((cxx14::get<0>(u) == 1 && cxx14::get<1>(u) == 2));
}

TEST(TupleUtility, move_semantics)
{
	Movable m(5);
	cxx14::tuple<Movable> a(cxx14::move(m));
	EXPECT_TRUE((cxx14::get<0>(a).v == 5));
	EXPECT_TRUE(m.v == -9); // tag 构造移动了源

	// tuple 整体移动（tag<tuple> 载体）
	cxx14::tuple<Movable> b(cxx14::move(a));
	EXPECT_TRUE((cxx14::get<0>(b).v == 5));
	EXPECT_TRUE((cxx14::get<0>(a).v == -9));

	// 移动赋值
	cxx14::tuple<Movable> c;
	c = cxx14::move(b);
	EXPECT_TRUE((cxx14::get<0>(c).v == 5));
	EXPECT_TRUE((cxx14::get<0>(b).v == -9));

	// make_tuple(tag<X>)：结果元素类型是 X，不是 tag<X>
	Movable m2(9);
	cxx14::tuple<Movable> d(cxx14::make_tuple(cxx14::move(m2)));
	EXPECT_TRUE((cxx14::get<0>(d).v == 9));
	EXPECT_TRUE((m2.v == -9));

	// get<0>(tag<tuple>) 返回元素左值，可用 move 继续消费
	Movable m3(11);
	cxx14::tuple<Movable> e(cxx14::move(m3));
	cxx14::get<0>(cxx14::move(e)).v = 12;
	EXPECT_TRUE((cxx14::get<0>(e).v == 12));
}

TEST(TupleUtility, tuple_cat)
{
	cxx14::tuple<int> c1(1);
	cxx14::tuple<char, double> c2('c', 2.5);
	cxx14::tuple<int, char, double> c3 = cxx14::tuple_cat(c1, c2);
	EXPECT_TRUE((cxx14::get<0>(c3) == 1));
	EXPECT_TRUE((cxx14::get<1>(c3) == 'c'));
	EXPECT_TRUE((cxx14::get<2>(c3) == 2.5));

	cxx14::tuple<int, int> d1(1, 2);
	cxx14::tuple<int, int> d2(3, 4);
	cxx14::tuple<int, int, int, int> d3 = cxx14::tuple_cat(d1, d2);
	EXPECT_TRUE((cxx14::get<0>(d3) == 1 && cxx14::get<3>(d3) == 4));

	// 空 tuple 与单参数
	cxx14::tuple<> e;
	cxx14::tuple<int, double> f = cxx14::tuple_cat(e, cxx14::tuple<int, double>(9, 9.5));
	EXPECT_TRUE((cxx14::get<0>(f) == 9));
	cxx14::tuple<int, double> g = cxx14::tuple_cat(cxx14::tuple<int, double>(8, 8.5));
	EXPECT_TRUE((cxx14::get<1>(g) == 8.5));

	// 总元数 8
	cxx14::tuple<int, int, int, int> h1(1, 2, 3, 4);
	cxx14::tuple<int, int, int, int> h2(5, 6, 7, 8);
	cxx14::tuple<int, int, int, int, int, int, int, int> h3 =
		cxx14::tuple_cat(h1, h2);
	EXPECT_TRUE((cxx14::get<7>(h3) == 8));
}

TEST(TupleUtility, ebo_and_piecewise)
{
	// EBO：空元素 tuple 不因 _Head_base 多占空间。
	// 两个**同类型**空元素：GCC/Clang 按标准要求它们有不同地址（2 字节）；
	// MSVC 对同类型空基类也做 EBO（已知非标准扩展），尺寸为 1。按平台取期望。
	EXPECT_TRUE((sizeof(cxx14::tuple<Empty>) == 1));
#if defined(_MSC_VER)
	// MSVC 19.51 的 EBO 会把不同继承层的**同类型空基址**合并（传统 MSVC
	// 布局优化，非标准但可观察），实测 tuple<Empty,Empty> = 1 字节；
	// GCC/Clang 保持地址互异（标准要求）为 2。两种布局都不影响可观察语义。
	EXPECT_TRUE((sizeof(cxx14::tuple<Empty, Empty>) == 1));
#else
	EXPECT_TRUE((sizeof(cxx14::tuple<Empty, Empty>) == 2));
#endif
	// piecewise_construct_t 可见（pair piecewise 构造本轮未实现，矩阵记录）
	cxx14::piecewise_construct_t pc;
	(void)pc;
	const cxx14::piecewise_construct_t &pcr = cxx14::piecewise_construct;
	(void)pcr;
}

TEST(TupleUtility, utility_pair)
{
	cxx14::pair<int, double> p(1, 2.5);
	EXPECT_TRUE((cxx14::get<0>(p) == 1));
	EXPECT_TRUE((cxx14::get<1>(p) == 2.5));
	EXPECT_TRUE((cxx14::tuple_size<cxx14::pair<int, double> >::value == 2));
	typedef cxx14::tuple_element<1, cxx14::pair<int, double> >::type pte;
	EXPECT_TRUE(!!(cxx14::is_same<pte, double>::value));
	EXPECT_TRUE((cxx14::tuple_size<const cxx14::pair<int, double> >::value == 2));

	// 移动形态：get(tag<pair>) 返回元素 tag 载体
	cxx14::get<0>(p) = 3;
	EXPECT_TRUE((cxx14::get<0>(p) == 3));

	cxx14::pair<int, double> q(7, 8.5);
	cxx14::swap(p, q);
	EXPECT_TRUE((cxx14::get<0>(p) == 7 && cxx14::get<1>(q) == 2.5));

	// make_pair 仍由容器支撑层提供
	cxx14::pair<int, int> r = cxx14::make_pair(1, 2);
	EXPECT_TRUE((cxx14::get<0>(r) == 1 && cxx14::get<1>(r) == 2));
}

template <typename _TL, std::size_t _I, std::size_t _N>
struct seq_sum_impl
{
	static std::size_t apply()
	{
		return static_cast<std::size_t>(cxx14::seq_at<_TL, _I>::value) +
			   seq_sum_impl<_TL, _I + 1, _N>::apply();
	}
};

template <typename _TL, std::size_t _N>
struct seq_sum_impl<_TL, _N, _N>
{
	static std::size_t apply() { return 0; }
};

TEST(TupleUtility, index_sequence)
{
	typedef cxx14::make_index_sequence<5>::type seq5;
	EXPECT_TRUE((cxx14::tuple_size<seq5>::value == 5));
	EXPECT_TRUE((cxx14::seq_at<seq5, 0>::value == 0u));
	EXPECT_TRUE((cxx14::seq_at<seq5, 4>::value == 4u));
	EXPECT_TRUE((seq_sum_impl<seq5, 0, 5>::apply() == 10u));

	// 折半递归生成 0..N-1（不是全 0）
	cxx14::index_sequence<seq5> iseq;
	EXPECT_TRUE((iseq.size == 5));

	typedef cxx14::make_integer_sequence<int, 3>::__type iseq3;
	EXPECT_TRUE((cxx14::tuple_size<iseq3>::value == 3));
	EXPECT_TRUE((cxx14::seq_at<iseq3, 2>::value == 2));
	cxx14::integer_sequence<int, iseq3> iseq3b;
	EXPECT_TRUE((iseq3b.size == 3));

	// index_sequence_for：以类型表代替 C++14 变参类型包
	typedef cxx14::tuple<int, char, double> tup3;
	typedef cxx14::index_sequence_for<tup3>::__type seq_for;
	EXPECT_TRUE((cxx14::tuple_size<seq_for>::value == 3));

	// 0 长度
	typedef cxx14::make_index_sequence<0>::type seq0;
	EXPECT_TRUE((cxx14::tuple_size<seq0>::value == 0));
}


// ===========================================================================
// BUG-TUPLE-001~009 回归（修复前全部失败/编译失败；对应 reports/tuple.md）
// ===========================================================================

TEST(TupleRegression, bug001_tuple_cat_keeps_element_types)
{
	// 单源 tuple<int&>：结果元素仍是 int&（写结果即写源对象）
	int x = 1;
	cxx14::tuple<int &> tr(x);
	cxx14::tuple<int &> r = cxx14::tuple_cat(tr);
	cxx14::get<0>(r) = 42;
	EXPECT_EQ(42, x);

	// 两源：引用元素 + 值元素混合，类型逐个保留
	int y = 5;
	cxx14::tuple<int &> ty(y);
	cxx14::tuple<int &, int> r2 = cxx14::tuple_cat(ty, cxx14::make_tuple(9));
	cxx14::get<0>(r2) = 6;
	EXPECT_EQ(6, y);
	EXPECT_EQ(9, cxx14::get<1>(r2));

	// 源元素带顶层 const：结果元素保留 const（GCC __tuple_element_t 语义）
	cxx14::tuple<const int> tc(3);
	cxx14::tuple<const int> rc = cxx14::tuple_cat(tc);
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::tuple_element<0, cxx14::tuple<const int> >::type,
								  const int>::value));
	EXPECT_EQ(3, cxx14::get<0>(rc));

	// 8 元单源 + 尾部引用元素
	int z = 7;
	cxx14::tuple<int, int, int, int, int, int, int, int &> t8(1, 2, 3, 4, 5, 6, 7, z);
	cxx14::tuple<int, int, int, int, int, int, int, int &> r8 = cxx14::tuple_cat(t8);
	cxx14::get<7>(r8) = 8;
	EXPECT_EQ(8, z);
}

TEST(TupleRegression, bug002_make_tuple_array_and_literal)
{
	// 字符串字面量可直接传：元素类型 const char*（修复前编译失败）
	cxx14::tuple<const char *, int> t = cxx14::make_tuple("abc", 3);
	EXPECT_EQ(3, cxx14::get<1>(t));
	EXPECT_TRUE(cxx14::get<0>(t)[0] == 'a');
	EXPECT_EQ(1, make_tuple_literal_kind(cxx14::make_tuple("abc", 1)));

	// 单参数字面量
	cxx14::tuple<const char *> solo = cxx14::make_tuple("xyz");
	EXPECT_TRUE(cxx14::get<0>(solo)[1] == 'y');

	// 非 const 数组左值：元素类型 T*（与 std 一致，可写）
	int arr[3] = {1, 2, 3};
	cxx14::tuple<int *, int> ta = cxx14::make_tuple(arr, 2);
	EXPECT_EQ(1, cxx14::get<0>(ta)[0]);
	EXPECT_EQ(1, make_tuple_array_kind(cxx14::make_tuple(arr, 2)));

	// const 数组左值：元素类型 const T*（只读）
	const int carr[2] = {5, 6};
	cxx14::tuple<const int *, int> tca = cxx14::make_tuple(carr, 1);
	EXPECT_EQ(5, cxx14::get<0>(tca)[0]);
}

TEST(TupleRegression, bug003_swap_adl_and_move_only)
{
	// ADL 定制 swap 必须被调用；私有拷贝赋值（不可赋值）类型也能 swap
	TupleAdlSwap s1(1), s2(2);
	cxx14::tuple<TupleAdlSwap, TupleAdlSwap> a(s1, s2);
	cxx14::tuple<TupleAdlSwap, TupleAdlSwap> b(TupleAdlSwap(3), TupleAdlSwap(4));
	g_tuple_adl_swap_calls = 0;
	a.swap(b);
	EXPECT_EQ(2, g_tuple_adl_swap_calls);
	EXPECT_EQ(3, cxx14::get<0>(a).v);
	EXPECT_EQ(4, cxx14::get<1>(a).v);
	EXPECT_EQ(1, cxx14::get<0>(b).v);
	EXPECT_EQ(2, cxx14::get<1>(b).v);

	// move-only 元素（仅 tag 移动入口、拷贝私有）：swap 必须可用（tag 三交换）
	TupleMoveOnly m1(11), m2(22);
	cxx14::tuple<TupleMoveOnly> c(cxx14::move(m1));
	cxx14::tuple<TupleMoveOnly> d(cxx14::move(m2));
	c.swap(d);
	EXPECT_EQ(22, cxx14::get<0>(c).v);
	EXPECT_EQ(11, cxx14::get<0>(d).v);

	// 引用元素 swap：交换被引用对象的值（C++ 不能重绑引用）
	int x = 1, y = 2;
	cxx14::tuple<int &, int &> ra(x, y), rb(y, x);
	cxx14::swap(ra, rb);
	EXPECT_TRUE((x == 1 && y == 2));
}

TEST(TupleRegression, bug004_ref_element_move_ctor)
{
	int x = 1, y = 2;
	cxx14::tuple<int &, int &> a(x, y);
	cxx14::tuple<int &, int &> b(cxx14::move(a));
	EXPECT_TRUE(&cxx14::get<0>(b) == &x);
	EXPECT_TRUE(&cxx14::get<1>(b) == &y);
	cxx14::get<0>(b) = 9;
	EXPECT_EQ(9, x);

	cxx14::tuple<int &> c(x);
	cxx14::tuple<int &> d(cxx14::move(c));
	EXPECT_TRUE(&cxx14::get<0>(d) == &x);

	// 非平凡 referent：移动仍按引用绑定，不搬 referent 对象
	Movable m(5);
	cxx14::tuple<Movable &> e(m);
	cxx14::tuple<Movable &> f(cxx14::move(e));
	EXPECT_TRUE(&cxx14::get<0>(f) == &m);
	EXPECT_EQ(5, cxx14::get<0>(f).v);
	EXPECT_EQ(5, m.v);

	// const 引用元素
	const int ci = 3;
	cxx14::tuple<const int &> g(ci);
	cxx14::tuple<const int &> h(cxx14::move(g));
	EXPECT_TRUE(&cxx14::get<0>(h) == &ci);
	EXPECT_EQ(3, cxx14::get<0>(h));
}

TEST(TupleRegression, bug005_converting_move_ctor)
{
	cxx14::tuple<int, int> a2(1, 2);
	cxx14::tuple<long, long> b2(cxx14::move(a2));
	EXPECT_EQ(1L, cxx14::get<0>(b2));
	EXPECT_EQ(2L, cxx14::get<1>(b2));

	cxx14::tuple<int, char, double> a3(3, 'c', 4.5);
	cxx14::tuple<long, char, double> b3(cxx14::move(a3));
	EXPECT_EQ(3L, cxx14::get<0>(b3));
	EXPECT_EQ('c', cxx14::get<1>(b3));
	EXPECT_EQ(4.5, cxx14::get<2>(b3));

	cxx14::tuple<int, int, int, int, int, int, int, int> a8(1, 2, 3, 4, 5, 6, 7, 8);
	cxx14::tuple<long, long, long, long, long, long, long, long> b8(cxx14::move(a8));
	EXPECT_EQ(8L, cxx14::get<7>(b8));

	// 非平凡 tag 移动元素 + 元素类型转换
	Movable m(5);
	cxx14::tuple<Movable, int> am(cxx14::move(m), 1);
	cxx14::tuple<Movable, long> bm(cxx14::move(am));
	EXPECT_EQ(5, cxx14::get<0>(bm).v);
	EXPECT_EQ(-9, cxx14::get<0>(am).v);
}

TEST(TupleRegression, bug006_converting_move_assign)
{
	cxx14::tuple<int, double> a(1, 2.5);
	cxx14::tuple<long, double> b(0, 0.0);
	b = cxx14::move(a);
	EXPECT_EQ(1L, cxx14::get<0>(b));
	EXPECT_EQ(2.5, cxx14::get<1>(b));

	cxx14::tuple<int, int, int> a3(7, 8, 9);
	cxx14::tuple<long, long, long> b3(0, 0, 0);
	b3 = cxx14::move(a3);
	EXPECT_EQ(9L, cxx14::get<2>(b3));

	// 非平凡 tag 移动元素：赋值走移动，源被搬空
	Movable m(5);
	cxx14::tuple<Movable, int> am(cxx14::move(m), 1);
	cxx14::tuple<Movable, long> bm;
	bm = cxx14::move(am);
	EXPECT_EQ(5, cxx14::get<0>(bm).v);
	EXPECT_EQ(-9, cxx14::get<0>(am).v);
}

TEST(TupleRegression, bug007_tuple_cat_empty_sources)
{
	cxx14::tuple<> e;
	cxx14::tuple<> r0 = cxx14::tuple_cat(e);
	cxx14::tuple<> r00 = cxx14::tuple_cat(e, e);
	EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<> >::value == 0u));

	cxx14::tuple<int> r1 = cxx14::tuple_cat(cxx14::make_tuple(1), e);
	EXPECT_EQ(1, cxx14::get<0>(r1));

	cxx14::tuple<int, double> r2 = cxx14::tuple_cat(cxx14::make_tuple(2, 3.5), e);
	EXPECT_EQ(2, cxx14::get<0>(r2));
	EXPECT_EQ(3.5, cxx14::get<1>(r2));

	cxx14::tuple<int, int, int, int, int, int, int, int> a8(1, 2, 3, 4, 5, 6, 7, 8);
	cxx14::tuple<int, int, int, int, int, int, int, int> r8 = cxx14::tuple_cat(a8, e);
	EXPECT_EQ(8, cxx14::get<7>(r8));
	(void)r0;
	(void)r00;
}

TEST(TupleRegression, bug008_pair_interop)
{
	cxx14::pair<int, double> p(1, 2.5);
	cxx14::tuple<int, double> a(p);
	EXPECT_EQ(1, cxx14::get<0>(a));
	EXPECT_EQ(2.5, cxx14::get<1>(a));

	// 元素类型可转换的 pair
	cxx14::pair<long, float> q(3, 4.5f);
	cxx14::tuple<int, double> b(q);
	EXPECT_EQ(3, cxx14::get<0>(b));
	EXPECT_EQ(4.5, cxx14::get<1>(b));

	// pair -> tuple 赋值
	cxx14::tuple<int, double> c(0, 0.0);
	c = p;
	EXPECT_EQ(1, cxx14::get<0>(c));
	EXPECT_EQ(2.5, cxx14::get<1>(c));

	// pair 右值（tag 载体）构造/赋值
	cxx14::pair<int, double> p2(7, 8.5);
	cxx14::tuple<int, double> d(cxx14::move(p2));
	EXPECT_EQ(7, cxx14::get<0>(d));
	EXPECT_EQ(8.5, cxx14::get<1>(d));
	cxx14::tuple<int, double> e2(0, 0.0);
	cxx14::pair<int, double> p3(9, 9.5);
	e2 = cxx14::move(p3);
	EXPECT_EQ(9, cxx14::get<0>(e2));
	EXPECT_EQ(9.5, cxx14::get<1>(e2));

	// tie = make_pair（tuple 的 operator=(const pair&)）
	int i = 0;
	double dd = 0;
	cxx14::tie(i, dd) = cxx14::make_pair(4, 5.5);
	EXPECT_EQ(4, i);
	EXPECT_EQ(5.5, dd);
}

TEST(TupleRegression, bug009_empty_tuple_ebo)
{
	// GCC6.4 的元素 EBO 排除只针对“至少 1 个元素”的 tuple：空 tuple 元素仍吃
	// EBO，sizeof 与 std 一致（sizeof(int)），修复前为 2*sizeof(int)。
	EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<cxx14::tuple<>, int>));
	EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<cxx14::tuple<> >));

	// 空 tuple 元素可正常构造 / get
	cxx14::tuple<cxx14::tuple<>, int> t(cxx14::tuple<>(), 3);
	EXPECT_EQ(3, cxx14::get<1>(t));
}

} // namespace


TEST(TupleUtility, main_cases)
{









	std::printf("tuple_utility_test: %d checks, %d failures\n", g_checks,
				g_failures);
	EXPECT_EQ(g_failures, 0);

}

