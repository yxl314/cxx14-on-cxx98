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
//   7) index_sequence / integer_sequence / make_* / seq_at / index_sequence_for。
//
// 编译：g++/clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/tuple_utility_test.cpp

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstdio>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CXX14_CHECK(cond)                                                      \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_failures;                                                        \
        }                                                                      \
    }                                                                          \
  while (0)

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

void test_construction_and_get()
{
	// 0 元
	cxx14::tuple<> t0;
	CXX14_CHECK((cxx14::tuple_size<cxx14::tuple<> >::value == 0));
	t0.swap(t0);

	// 1..3 元
	cxx14::tuple<int> t1(7);
	cxx14::tuple<int, double> t2(1, 2.5);
	cxx14::tuple<int, double, Point> t3(3, 4.5, Point(5, 6));
	CXX14_CHECK((cxx14::get<0>(t1) == 7));
	CXX14_CHECK((cxx14::get<0>(t2) == 1));
	CXX14_CHECK((cxx14::get<1>(t2) == 2.5));
	CXX14_CHECK((cxx14::get<2>(t3).x == 5 && cxx14::get<2>(t3).y == 6));

	// get<I> 可写 / const 形态
	cxx14::get<0>(t2) = 9;
	CXX14_CHECK((cxx14::get<0>(t2) == 9));
	const cxx14::tuple<int, double> ct2(11, 12.5);
	CXX14_CHECK((cxx14::get<0>(ct2) == 11));
	CXX14_CHECK((cxx14::get<1>(ct2) == 12.5));

	// get<T>（按类型唯一取出；C++14 接口）
	CXX14_CHECK((cxx14::get<int>(t2) == 9));
	CXX14_CHECK((cxx14::get<double>(t2) == 2.5));
	CXX14_CHECK((cxx14::get<int>(ct2) == 11));

	// tuple_size / tuple_element（含 cv 转发）
	CXX14_CHECK((cxx14::tuple_size<cxx14::tuple<int, double> >::value == 2));
	CXX14_CHECK((cxx14::tuple_size<const cxx14::tuple<int, double> >::value == 2));
	typedef cxx14::tuple_element<1, cxx14::tuple<int, double> >::type te_double;
	typedef cxx14::tuple_element<0, const cxx14::tuple<int, double> >::type te_cint;
	CXX14_CHECK((cxx14::is_same<te_double, double>::value));
	CXX14_CHECK((cxx14::is_same<te_cint, const int>::value));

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
	CXX14_CHECK((cxx14::tuple_size<t4>::value == 4));
	CXX14_CHECK((cxx14::tuple_size<t8>::value == 8));
	CXX14_CHECK((cxx14::get<3>(a4) == 4));
	CXX14_CHECK((cxx14::get<7>(a8) == 8));

	// 引用元素：tie 形态
	int a = 1;
	char b = 'x';
	cxx14::tuple<int &, char &> tr(a, b);
	cxx14::get<0>(tr) = 2;
	cxx14::get<1>(tr) = 'y';
	CXX14_CHECK((a == 2 && b == 'y'));
}

void test_make_tie_ignore()
{
	int a = 0;
	char b = 0;
	cxx14::tie(a, b) = cxx14::make_tuple(42, 'z');
	CXX14_CHECK((a == 42 && b == 'z'));

	// ignore：_Swallow_assign 的 const operator=（tie 赋值链）
	cxx14::tie(a, cxx14::ignore, b) = cxx14::make_tuple(7, 8.5, 'q');
	CXX14_CHECK((a == 7 && b == 'q'));

	// make_tuple 对数组/字符串字面量的 decay
	// 注：字符串字面量直接 make_tuple 会走 decay 的数组分支（本库 decay 对
	// const 数组保留的 const 与 std 有差异，见文档边界），这里显式给 const char*。
	cxx14::tuple<const char *, int> mt =
		cxx14::make_tuple(static_cast<const char *>("abc"), 3);
	CXX14_CHECK((cxx14::get<1>(mt) == 3));
	CXX14_CHECK((cxx14::get<0>(mt)[0] == 'a'));

	// forward_as_tuple（C++98 与 tie 同形；需要移动时再对元素 move）
	int x = 5;
	cxx14::tuple<int &> ft = cxx14::forward_as_tuple(x);
	cxx14::get<0>(ft) = 6;
	CXX14_CHECK((x == 6));

	// 0 元 make_tuple / tie
	CXX14_CHECK((cxx14::tuple_size<cxx14::tuple<> >::value == 0));
	cxx14::tie();
	cxx14::make_tuple();
}

void test_copy_convert_compare_swap()
{
	cxx14::tuple<int, double> a(1, 2.5);
	cxx14::tuple<int, double> b(a);
	cxx14::get<0>(b) = 2;
	CXX14_CHECK((cxx14::get<0>(a) == 1));

	// 转换构造 / 转换赋值（同元数）
	cxx14::tuple<long, double> c(a);
	CXX14_CHECK((cxx14::get<0>(c) == 1));
	cxx14::tuple<long, double> d(0, 0.0);
	d = a;
	CXX14_CHECK((cxx14::get<0>(d) == 1 && cxx14::get<1>(d) == 2.5));

	// tie 从 make_tuple 赋值（引用元素+不同值类型）
	int i = 0;
	double dd = 0;
	cxx14::tie(i, dd) = cxx14::make_tuple(3, 4.5);
	CXX14_CHECK((i == 3 && dd == 4.5));

	// 比较六件套
	cxx14::tuple<int, int> p(1, 2), q(1, 3), r(1, 2);
	CXX14_CHECK((p == r));
	CXX14_CHECK((p != q));
	CXX14_CHECK((p < q));
	CXX14_CHECK((p <= q));
	CXX14_CHECK((q > p));
	CXX14_CHECK((q >= p));
	cxx14::tuple<int, Point> s(1, Point(1, 2)), t(1, Point(1, 3));
	CXX14_CHECK((s < t));

	// swap：成员 + 自由函数
	cxx14::tuple<int, int> u(1, 2), v(3, 4);
	u.swap(v);
	CXX14_CHECK((cxx14::get<0>(u) == 3 && cxx14::get<1>(v) == 2));
	cxx14::swap(u, v);
	CXX14_CHECK((cxx14::get<0>(u) == 1 && cxx14::get<1>(u) == 2));
}

void test_move_semantics()
{
	Movable m(5);
	cxx14::tuple<Movable> a(cxx14::move(m));
	CXX14_CHECK((cxx14::get<0>(a).v == 5));
	CXX14_CHECK(m.v == -9); // tag 构造移动了源

	// tuple 整体移动（tag<tuple> 载体）
	cxx14::tuple<Movable> b(cxx14::move(a));
	CXX14_CHECK((cxx14::get<0>(b).v == 5));
	CXX14_CHECK((cxx14::get<0>(a).v == -9));

	// 移动赋值
	cxx14::tuple<Movable> c;
	c = cxx14::move(b);
	CXX14_CHECK((cxx14::get<0>(c).v == 5));
	CXX14_CHECK((cxx14::get<0>(b).v == -9));

	// make_tuple(tag<X>)：结果元素类型是 X，不是 tag<X>
	Movable m2(9);
	cxx14::tuple<Movable> d(cxx14::make_tuple(cxx14::move(m2)));
	CXX14_CHECK((cxx14::get<0>(d).v == 9));
	CXX14_CHECK((m2.v == -9));

	// get<0>(tag<tuple>) 返回元素左值，可用 move 继续消费
	Movable m3(11);
	cxx14::tuple<Movable> e(cxx14::move(m3));
	cxx14::get<0>(cxx14::move(e)).v = 12;
	CXX14_CHECK((cxx14::get<0>(e).v == 12));
}

void test_tuple_cat()
{
	cxx14::tuple<int> c1(1);
	cxx14::tuple<char, double> c2('c', 2.5);
	cxx14::tuple<int, char, double> c3 = cxx14::tuple_cat(c1, c2);
	CXX14_CHECK((cxx14::get<0>(c3) == 1));
	CXX14_CHECK((cxx14::get<1>(c3) == 'c'));
	CXX14_CHECK((cxx14::get<2>(c3) == 2.5));

	cxx14::tuple<int, int> d1(1, 2);
	cxx14::tuple<int, int> d2(3, 4);
	cxx14::tuple<int, int, int, int> d3 = cxx14::tuple_cat(d1, d2);
	CXX14_CHECK((cxx14::get<0>(d3) == 1 && cxx14::get<3>(d3) == 4));

	// 空 tuple 与单参数
	cxx14::tuple<> e;
	cxx14::tuple<int, double> f = cxx14::tuple_cat(e, cxx14::tuple<int, double>(9, 9.5));
	CXX14_CHECK((cxx14::get<0>(f) == 9));
	cxx14::tuple<int, double> g = cxx14::tuple_cat(cxx14::tuple<int, double>(8, 8.5));
	CXX14_CHECK((cxx14::get<1>(g) == 8.5));

	// 总元数 8
	cxx14::tuple<int, int, int, int> h1(1, 2, 3, 4);
	cxx14::tuple<int, int, int, int> h2(5, 6, 7, 8);
	cxx14::tuple<int, int, int, int, int, int, int, int> h3 =
		cxx14::tuple_cat(h1, h2);
	CXX14_CHECK((cxx14::get<7>(h3) == 8));
}

void test_ebo_and_piecewise()
{
	// EBO：空元素 tuple 不因 _Head_base 多占空间。
	// 两个**同类型**空元素：GCC/Clang 按标准要求它们有不同地址（2 字节）；
	// MSVC 对同类型空基类也做 EBO（已知非标准扩展），尺寸为 1。按平台取期望。
	CXX14_CHECK((sizeof(cxx14::tuple<Empty>) == 1));
#if defined(_MSC_VER)
	// MSVC 19.51 的 EBO 会把不同继承层的**同类型空基址**合并（传统 MSVC
	// 布局优化，非标准但可观察），实测 tuple<Empty,Empty> = 1 字节；
	// GCC/Clang 保持地址互异（标准要求）为 2。两种布局都不影响可观察语义。
	CXX14_CHECK((sizeof(cxx14::tuple<Empty, Empty>) == 1));
#else
	CXX14_CHECK((sizeof(cxx14::tuple<Empty, Empty>) == 2));
#endif
	// piecewise_construct_t 可见（pair piecewise 构造本轮未实现，矩阵记录）
	cxx14::piecewise_construct_t pc;
	(void)pc;
	const cxx14::piecewise_construct_t &pcr = cxx14::piecewise_construct;
	(void)pcr;
}

void test_utility_pair()
{
	cxx14::pair<int, double> p(1, 2.5);
	CXX14_CHECK((cxx14::get<0>(p) == 1));
	CXX14_CHECK((cxx14::get<1>(p) == 2.5));
	CXX14_CHECK((cxx14::tuple_size<cxx14::pair<int, double> >::value == 2));
	typedef cxx14::tuple_element<1, cxx14::pair<int, double> >::type pte;
	CXX14_CHECK((cxx14::is_same<pte, double>::value));
	CXX14_CHECK((cxx14::tuple_size<const cxx14::pair<int, double> >::value == 2));

	// 移动形态：get(tag<pair>) 返回元素 tag 载体
	cxx14::get<0>(p) = 3;
	CXX14_CHECK((cxx14::get<0>(p) == 3));

	cxx14::pair<int, double> q(7, 8.5);
	cxx14::swap(p, q);
	CXX14_CHECK((cxx14::get<0>(p) == 7 && cxx14::get<1>(q) == 2.5));

	// make_pair 仍由容器支撑层提供
	cxx14::pair<int, int> r = cxx14::make_pair(1, 2);
	CXX14_CHECK((cxx14::get<0>(r) == 1 && cxx14::get<1>(r) == 2));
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

void test_index_sequence()
{
	typedef cxx14::make_index_sequence<5>::type seq5;
	CXX14_CHECK((cxx14::tuple_size<seq5>::value == 5));
	CXX14_CHECK((cxx14::seq_at<seq5, 0>::value == 0u));
	CXX14_CHECK((cxx14::seq_at<seq5, 4>::value == 4u));
	CXX14_CHECK((seq_sum_impl<seq5, 0, 5>::apply() == 10u));

	// 折半递归生成 0..N-1（不是全 0）
	cxx14::index_sequence<seq5> iseq;
	CXX14_CHECK((iseq.size == 5));

	typedef cxx14::make_integer_sequence<int, 3>::__type iseq3;
	CXX14_CHECK((cxx14::tuple_size<iseq3>::value == 3));
	CXX14_CHECK((cxx14::seq_at<iseq3, 2>::value == 2));
	cxx14::integer_sequence<int, iseq3> iseq3b;
	CXX14_CHECK((iseq3b.size == 3));

	// index_sequence_for：以类型表代替 C++14 变参类型包
	typedef cxx14::tuple<int, char, double> tup3;
	typedef cxx14::index_sequence_for<tup3>::__type seq_for;
	CXX14_CHECK((cxx14::tuple_size<seq_for>::value == 3));

	// 0 长度
	typedef cxx14::make_index_sequence<0>::type seq0;
	CXX14_CHECK((cxx14::tuple_size<seq0>::value == 0));
}

} // namespace

int main()
{
	test_construction_and_get();
	test_make_tie_ignore();
	test_copy_convert_compare_swap();
	test_move_semantics();
	test_tuple_cat();
	test_ebo_and_piecewise();
	test_utility_pair();
	test_index_sequence();

	std::printf("tuple_utility_test: %d checks, %d failures\n", g_checks,
				g_failures);
	return g_failures ? 1 : 0;
}
