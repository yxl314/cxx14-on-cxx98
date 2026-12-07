// -*- C++ -*-
// ===========================================================================
// hunt_iterator.cpp —— M-iterator 狩猎：oracle 双标准差分（cxx14 vs 宿主 std）
//
// 覆盖（现代宿主 C++11+ 全开；老宿主 C++98 只跑 C++98 有 std 对照的 API）：
//   1. reverse_iterator 全算子/混合比较/跨类型/operator[]/operator->/容器；
//   2. back/front/insert_iterator（顺序、返回引用、重复赋值、宿主容器）；
//   3. move_iterator（C++11+ 与 std::move_iterator 行为差分：string 移动、算术）；
//   4. istream/ostream/istreambuf/ostreambuf 迭代器（读/写/EOF/失败/文本）；
//   5. distance/advance/next/prev（rand/bidi/forward/input 自定义迭代器、计次）；
//   6. range access（数组/vector/list/string/valarray、const、rbegin 族）；
//   7. iterator_traits（指针/const 指针/宿主迭代器/自定义迭代器五件套）。
//
// C++98 核心模式（HUNT_CXX11=0）只跑 cxx14 自身语义 + C++98 std oracle；
// C++11-only API（make_reverse_iterator/move_iterator/next/prev/begin/end）
// 的 std 对照由 HUNT_CXX11 控制。
// ===========================================================================
#include <cstdio>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>
#include <list>
#include <sstream>
#include <iterator>
#include <algorithm>
#include <typeinfo>
#include <valarray>

#include <cxx14/type_traits/type_traits.hpp>


#include <cxx14/iterator/iterator.hpp>

#if defined(_MSC_VER)
# define HUNT_CPLUSPLUS ((_MSVC_LANG > 0) ? _MSVC_LANG : __cplusplus)
#else
# define HUNT_CPLUSPLUS __cplusplus
#endif
#define HUNT_CXX11 (HUNT_CPLUSPLUS >= 201103L)

#if HUNT_CXX11
# include <type_traits>
# include <array>
# include <deque>
# include <forward_list>
#endif

static int g_checks = 0;
static int g_fail = 0;
static int g_host_dev = 0;

static void
report(bool ok, const char* what, int line)
{
	++g_checks;
	if (!ok)
	{
		++g_fail;
		std::printf("FAIL %s:%d: %s\n", __FILE__, line, what);
	}
}
#define CHECK(cond) report((cond), #cond, __LINE__)
#define CHECK_EQ(a, b) \
	do { \
		long _a = (long)(a); \
		long _b = (long)(b); \
		++g_checks; \
		if (_a != _b) \
		{ \
			++g_fail; \
			std::printf("FAIL %s:%d: %s == %s (%ld != %ld)\n", \
			            __FILE__, __LINE__, #a, #b, _a, _b); \
		} \
	} while (0)
static void
host_dev(const char* what)
{
	++g_host_dev;
	std::printf("HOST-DEV %s\n", what);
}

namespace
{

// 简单代理迭代器：operator& 返回 0 / 仅 const 版本（DR 2188 用）。
struct AddrProxy
{
	int v;
	AddrProxy* operator&() { return 0; }
	const AddrProxy* operator&() const { return 0; }
};

struct Plain
{
	int a;
	int b;
};

// tag 移动构造载体（C++98 移动协议）：验证 move_iterator 解引用搬空源。
struct TagMoveable
{
	int v;
	bool moved;
	TagMoveable() : v(0), moved(false) { }
	TagMoveable(cxx14::tag<TagMoveable> t)
	    : v(t.get().v), moved(false)
	{ t.get().moved = true; }
};

// 自定义 input iterator（单遍计数用）
struct InputIt
{
	typedef cxx14::input_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef const int* pointer;
	typedef const int& reference;

	const int* p;
	mutable int* steps;

	InputIt() : p(0), steps(0) { }
	InputIt(const int* q, int* s) : p(q), steps(s) { }
	reference operator*() const { return *p; }
	InputIt& operator++() { ++p; if (steps) ++*steps; return *this; }
	InputIt operator++(int) { InputIt t = *this; ++*this; return t; }
	bool operator==(const InputIt& o) const { return p == o.p; }
	bool operator!=(const InputIt& o) const { return p != o.p; }
};

// 自定义类型 + 重载 operator&：验证 istream_iterator::operator-> 走 addressof。
struct HuntVal
{
	int v;
	HuntVal() : v(0) { }
	HuntVal* operator&() { return 0; }
	const HuntVal* operator&() const { return 0; }
};

inline std::istream&
operator>>(std::istream& is, HuntVal& x)
{
	return is >> x.v;
}

inline std::ostream&
operator<<(std::ostream& os, const HuntVal& x)
{
	return os << x.v;
}

// 使用宿主 std tag 的自定义 random access iterator（tag 归一验证）。
struct HostTagIt
{
	typedef std::random_access_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int* pointer;
	typedef int& reference;
	int* p;
};

// 使用宿主 std input tag 的计数迭代器（std::distance 对照侧）。
struct StdInputIt
{
	typedef std::input_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef const int* pointer;
	typedef const int& reference;

	const int* p;
	mutable int* steps;

	StdInputIt() : p(0), steps(0) { }
	StdInputIt(const int* q, int* s) : p(q), steps(s) { }
	reference operator*() const { return *p; }
	StdInputIt& operator++() { ++p; if (steps) ++*steps; return *this; }
	StdInputIt operator++(int) { StdInputIt t = *this; ++*this; return t; }
	bool operator==(const StdInputIt& o) const { return p == o.p; }
	bool operator!=(const StdInputIt& o) const { return p != o.p; }
};

// cxx14 tag 的自定义 random access iterator（非宿主 tag）
struct TaggedIt
{
	typedef cxx14::random_access_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int* pointer;
	typedef int& reference;

	int* p;
	TaggedIt() : p(0) { }
	explicit TaggedIt(int* q) : p(q) { }
	reference operator*() const { return *p; }
	TaggedIt& operator++() { ++p; return *this; }
	TaggedIt operator++(int) { TaggedIt t = *this; ++p; return t; }
	TaggedIt& operator--() { --p; return *this; }
	TaggedIt operator--(int) { TaggedIt t = *this; --p; return t; }
	TaggedIt& operator+=(difference_type n) { p += n; return *this; }
	TaggedIt& operator-=(difference_type n) { p -= n; return *this; }
	TaggedIt operator+(difference_type n) const { TaggedIt t(*this); t += n; return t; }
	TaggedIt operator-(difference_type n) const { TaggedIt t(*this); t -= n; return t; }
	difference_type operator-(const TaggedIt& o) const { return p - o.p; }
	bool operator==(const TaggedIt& o) const { return p == o.p; }
	bool operator!=(const TaggedIt& o) const { return p != o.p; }
	bool operator<(const TaggedIt& o) const { return p < o.p; }
};

// 理解 cxx14 tag 移动协议的容器（验证插入器 tag 载体 B 边界）。
template<typename T>
struct TagVectorLike
{
	typedef T value_type;
	std::vector<T> data;
	int copied;
	int moved;
	TagVectorLike() : copied(0), moved(0) { }
	void push_back(const value_type& __v) { ++copied; data.push_back(__v); }
	void push_back(cxx14::tag<value_type> t)
	{
		++moved;
		data.push_back(T(t.get()));
	}
};
typedef TagVectorLike<std::string> TagVector;

template<typename T>
struct TagListLike
{
	typedef T value_type;
	std::list<T> data;
	int copied;
	int moved;
	TagListLike() : copied(0), moved(0) { }
	void push_front(const value_type& __v) { ++copied; data.push_front(__v); }
	void push_front(cxx14::tag<value_type> t)
	{
		++moved;
		data.push_front(T(t.get()));
	}
};
typedef TagListLike<std::string> TagList;

// 只允许写 N 字节的自定义 streambuf（ostreambuf_iterator::failed 验证）
class LimitedBuf : public std::streambuf
{
public:
	explicit LimitedBuf(int limit) : used_(0), limit_(limit) { }
protected:
	virtual int_type overflow(int_type c)
	{
		if (traits_type::eq_int_type(c, traits_type::eof()))
			return traits_type::not_eof(c);
		if (used_ >= limit_)
			return traits_type::eof();
		++used_;
		out_ += traits_type::to_char_type(c);
		return c;
	}
public:
	std::string out_;
	int used_;
	int limit_;
};

// ---------------------------------------------------------------------------
// 1. reverse_iterator
// ---------------------------------------------------------------------------
static void
test_reverse_iterator()
{
	int a[8] = {10, 20, 30, 40, 50, 60, 70, 80};

	cxx14::reverse_iterator<int*> cr(a + 5);
	std::reverse_iterator<int*> sr(a + 5);
	CHECK_EQ(cr.base() - a, sr.base() - a);
	CHECK_EQ(*cr, *sr);
	CHECK_EQ(cr[0], sr[0]);
	CHECK_EQ(cr[1], sr[1]);
	CHECK_EQ(cr[4], sr[4]);
	CHECK_EQ(cr[-1], sr[-1]);
	CHECK_EQ((cr + 2).base() - a, (sr + 2).base() - a);
	CHECK_EQ((cr - 2).base() - a, (sr - 2).base() - a);
	CHECK_EQ((2 + cr).base() - a, (2 + sr).base() - a);

	/* 自增/自减/复合赋值序列 */
	{
		cxx14::reverse_iterator<int*> x(a + 5);
		std::reverse_iterator<int*> y(a + 5);
		++x; ++y;
		CHECK_EQ(*x, *y);
		x += 2; y += 2;
		CHECK_EQ(*x, *y);
		x -= 1; y -= 1;
		CHECK_EQ(*x, *y);
		CHECK_EQ((x++).base() - a, (y++).base() - a);
		CHECK_EQ((x--).base() - a, (y--).base() - a);
		CHECK_EQ(x.base() - a, y.base() - a);
	}

	/* 比较：同型 + 跨 const 型 */
	{
		cxx14::reverse_iterator<const int*> cc(a + 5);
		CHECK_EQ((cr == cxx14::reverse_iterator<int*>(a + 5)),
		         (sr == std::reverse_iterator<int*>(a + 5)));
		CHECK_EQ((cc < cr), (std::reverse_iterator<const int*>(a + 5)
		                     < std::reverse_iterator<int*>(a + 5)));
		CHECK_EQ((cr != cc), (sr != std::reverse_iterator<const int*>(a + 5)));
		CHECK_EQ((cc > cr), (std::reverse_iterator<const int*>(a + 5)
		                     > std::reverse_iterator<int*>(a + 5)));
		CHECK_EQ((cc <= cr), (std::reverse_iterator<const int*>(a + 5)
		                      <= std::reverse_iterator<int*>(a + 5)));
		CHECK_EQ((cc >= cr), (std::reverse_iterator<const int*>(a + 5)
		                      >= std::reverse_iterator<int*>(a + 5)));
		CHECK_EQ(cr - cc, sr - std::reverse_iterator<const int*>(a + 5));
		CHECK_EQ(cc - cr, std::reverse_iterator<const int*>(a + 5) - sr);
	}

	/* operator->：普通结构体 */
	{
		Plain p[2];
		p[0].a = 1; p[1].a = 2;
		cxx14::reverse_iterator<Plain*> x(p + 2);
		std::reverse_iterator<Plain*> y(p + 2);
		CHECK_EQ(x->a, y->a);
		CHECK_EQ((x + 1)->a, (y + 1)->a);
	}

	/* 代理迭代器（DR 2188：绕过重载 operator&） */
	{
		AddrProxy ap[2];
		ap[0].v = 11; ap[1].v = 22;
		cxx14::reverse_iterator<AddrProxy*> x(ap + 2);
		CHECK(x.operator->() != 0);
		CHECK_EQ(x->v, 22);
		CHECK_EQ((x + 1)->v, 11);
	}

	/* 空区间与单元素 */
	{
		cxx14::reverse_iterator<int*> e(a);
		cxx14::reverse_iterator<int*> b(a);
		CHECK(e == b);
		std::reverse_iterator<int*> se(a);
		CHECK_EQ(e - b, se - std::reverse_iterator<int*>(a));

		cxx14::reverse_iterator<int*> one(a + 1);
		CHECK_EQ(*one, a[0]);
		CHECK_EQ(cxx14::distance(one, cxx14::reverse_iterator<int*>(a)), 1);
	}

	/* 容器上（宿主 std::list，bidirectional） */
	{
		std::list<int> l;
		for (int i = 0; i < 4; ++i) l.push_back(i * 5);
		cxx14::reverse_iterator<std::list<int>::iterator> x(l.end());
		std::reverse_iterator<std::list<int>::iterator> y(l.end());
		for (int i = 0; i < 4; ++i) { CHECK_EQ(*x, *y); ++x; ++y; }
		CHECK(x == cxx14::reverse_iterator<std::list<int>::iterator>(l.begin()));
		--x; --y;
		CHECK_EQ(*x, *y);
	}

	/* 容器上（宿主 std::vector） */
	{
		std::vector<int> v;
		for (int i = 0; i < 5; ++i) v.push_back(i * 10);
		cxx14::reverse_iterator<std::vector<int>::iterator> x(v.end());
		std::reverse_iterator<std::vector<int>::iterator> y(v.end());
		int sum_x = 0, sum_y = 0;
		for (; x != cxx14::reverse_iterator<std::vector<int>::iterator>(v.begin());
		     ++x)
			sum_x += *x;
		for (; y != std::reverse_iterator<std::vector<int>::iterator>(v.begin());
		     ++y)
			sum_y += *y;
		CHECK_EQ(sum_x, sum_y);
		CHECK_EQ(cxx14::distance(
		             cxx14::reverse_iterator<std::vector<int>::iterator>(v.end()),
		             cxx14::reverse_iterator<std::vector<int>::iterator>(v.begin())),
		         5);
	}

	/* make_reverse_iterator（C++14 API；C++98 侧也提供） */
	{
		cxx14::reverse_iterator<int*> x = cxx14::make_reverse_iterator(a + 4);
#if HUNT_CPLUSPLUS >= 201402L
		std::reverse_iterator<int*> y = std::make_reverse_iterator(a + 4);
		CHECK_EQ(x.base() - a, y.base() - a);
		CHECK_EQ(*x, *y);
#else
		CHECK_EQ(x.base() - a, 4);
		CHECK_EQ(*x, 40);
#endif
	}
}

// ---------------------------------------------------------------------------
// 2. 插入迭代器
// ---------------------------------------------------------------------------
static void
test_insert_iterators()
{
	/* back_insert_iterator：顺序 + 返回自身引用（可链式） */
	{
		std::vector<int> cx;
		std::vector<int> sx;
		cxx14::back_insert_iterator<std::vector<int> > ci(cx);
		std::back_insert_iterator<std::vector<int> > si(sx);
		for (int i = 0; i < 5; ++i)
		{
			*ci = i * 2;
			*si = i * 2;
			++ci;
			++si;
		}
		CHECK_EQ(cx.size(), sx.size());
		CHECK_EQ(cx == sx, 1);
		cxx14::back_insert_iterator<std::vector<int> > ci2(cx);
		*ci2 = 99;
		*ci2 = 100;
		CHECK_EQ(cx.size(), 7u);
		CHECK_EQ(cx[5], 99);
		CHECK_EQ(cx[6], 100);
	}

	/* back_inserter 便捷函数 */
	{
		std::vector<int> cx;
		cxx14::back_inserter(cx) = 7;
		cxx14::back_inserter(cx) = 8;
		CHECK_EQ(cx.size(), 2u);
		CHECK_EQ(cx[0], 7);
	}

	/* front_insert_iterator：在 list 头部逆序插入 */
	{
		std::list<int> cx;
		std::list<int> sx;
		cxx14::front_insert_iterator<std::list<int> > ci(cx);
		std::front_insert_iterator<std::list<int> > si(sx);
		for (int i = 0; i < 4; ++i) { *ci = i; *si = i; }
		CHECK_EQ(cx.size(), sx.size());
		CHECK_EQ(std::equal(cx.begin(), cx.end(), sx.begin()), true);
		CHECK_EQ(cx.front(), sx.front());
	}

	/* insert_iterator：指定位置前插入，连续插入顺序 */
	{
		std::vector<int> cx;
		std::vector<int> sx;
		for (int i = 0; i < 3; ++i) { cx.push_back(i); sx.push_back(i); }
		cxx14::insert_iterator<std::vector<int> > ci(cx, cx.begin() + 1);
		std::insert_iterator<std::vector<int> > si(sx, sx.begin() + 1);
		*ci = 10; *si = 10;
		*ci = 20; *si = 20;
		CHECK_EQ(cx.size(), sx.size());
		CHECK_EQ(cx == sx, 1);
		CHECK_EQ(cx[1], 10);
		CHECK_EQ(cx[2], 20);
	}

#if HUNT_CXX11
	/* 插入器赋值：copy 形态与 std 差分；tag 移动形态是 C++98 载体 B 边界
	 * （tag<T> 只能被理解 cxx14 移动协议的容器消费，宿主 std 容器拒绝） */
	{
		std::vector<std::string> cv;
		std::vector<std::string> sv;
		std::string a("copy-a");
		std::string b("copy-a");
		*cxx14::back_inserter(cv) = a;
		*std::back_inserter(sv) = b;
		CHECK_EQ(cv.size(), sv.size());
		CHECK_EQ(cv[0] == sv[0], 1);

		TagVector tc;
		TagVector tf;
		std::string m("move-a");
		*cxx14::back_inserter(tc) = cxx14::move(m);
		CHECK_EQ(tc.copied, 0);
		CHECK_EQ(tc.moved, 1);
		CHECK_EQ(tc.data.size(), 1u);
		TagList tl;
		std::string m2("front-a");
		*cxx14::front_inserter(tl) = cxx14::move(m2);
		CHECK_EQ(tl.moved, 1);
	}
#endif

	/* 五件套 typedef */
	{
		typedef cxx14::back_insert_iterator<std::vector<int> > BI;
		CHECK((cxx14::is_same<BI::iterator_category,
		                    cxx14::output_iterator_tag>::value));
		CHECK((cxx14::is_same<BI::value_type, void>::value));
		CHECK((cxx14::is_same<BI::difference_type, void>::value));
		CHECK((cxx14::is_same<BI::pointer, void>::value));
		CHECK((cxx14::is_same<BI::reference, void>::value));
		CHECK((cxx14::is_same<BI::container_type, std::vector<int> >::value));
		typedef cxx14::insert_iterator<std::vector<int> > II;
		CHECK((cxx14::is_same<II::iterator_category,
		                    cxx14::output_iterator_tag>::value));
	}
}

// ---------------------------------------------------------------------------
// 3. move_iterator（C++11+ 差分；C++98 只验证 B 边界类型/自洽）
// ---------------------------------------------------------------------------
static void
test_move_iterator()
{
#if HUNT_CXX11
	/* 类类型 B 边界：move_iterator 解引用是 tag<T>（C++98 载体），不与
	 * 宿主 std::move_iterator/T&& 互操作；用 tag 移动构造验证“搬空源”语义。 */
	{
		typedef cxx14::move_iterator<TagMoveable*> MC;
		CHECK((cxx14::is_same<MC::reference,
		                    cxx14::tag<TagMoveable> >::value));
		CHECK((cxx14::is_same<MC::value_type, TagMoveable>::value));
		TagMoveable arr[2];
		arr[0].v = 41; arr[1].v = 52; arr[0].moved = arr[1].moved = false;
		MC mi(arr);
		TagMoveable a(*mi);
		CHECK_EQ(a.v, 41);
		CHECK_EQ(a.moved, false);
		CHECK_EQ(arr[0].moved, true);   /* 源被搬空 */
		CHECK_EQ(arr[1].moved, false);
		CHECK_EQ((*(mi + 1)).get().v, 52);
	}

	/* 代理引用（vector<bool>）：解引用写穿透语义与 std::move_iterator 一致 */
	{
		std::vector<bool> cv(3, false);
		std::vector<bool> sv(3, false);
		cxx14::move_iterator<std::vector<bool>::iterator> cxx_mi(cv.begin());
		std::move_iterator<std::vector<bool>::iterator> std_mi(sv.begin());
		*cxx_mi = true;
		*std_mi = true;
		++cxx_mi;
		++std_mi;
		*cxx_mi = true;
		*std_mi = true;
		CHECK_EQ((bool)cv[0], (bool)sv[0]);
		CHECK_EQ((bool)cv[1], (bool)sv[1]);
		CHECK_EQ((bool)cv[2], (bool)sv[2]);
	}

	/* base()/算术/比较/operator[] */
	{
		int arr[8] = {1, 2, 3, 4, 5, 6, 7, 8};
		cxx14::move_iterator<int*> x(arr);
		std::move_iterator<int*> y(arr);
		CHECK_EQ(x.base() - arr, y.base() - arr);
		++x; ++y;
		CHECK_EQ(*x, *y);
		CHECK_EQ((x + 2).base() - arr, (y + 2).base() - arr);
		CHECK_EQ(x[3], y[3]);
		CHECK_EQ((x == cxx14::move_iterator<int*>(arr + 1)),
		         (y == std::move_iterator<int*>(arr + 1)));
		CHECK_EQ((x < cxx14::move_iterator<int*>(arr + 5)),
		         (y < std::move_iterator<int*>(arr + 5)));
		CHECK_EQ((x - cxx14::move_iterator<int*>(arr + 5)),
		         (y - std::move_iterator<int*>(arr + 5)));
		CHECK_EQ(cxx14::make_move_iterator(arr).base() - arr,
		         std::make_move_iterator(arr).base() - arr);
	}

#else
	/* C++98 B 边界：move_iterator<int*> 的 reference = value_type（非 T&&），
	 * 解引用按值返回，移动 = 拷贝；类型层面锁定。 */
	{
		int arr[3] = {1, 2, 3};
		typedef cxx14::move_iterator<int*> MI;
		CHECK((cxx14::is_same<MI::reference, int>::value));
		MI x(arr);
		int v = *x;
		CHECK_EQ(v, 1);
		CHECK_EQ(arr[0], 1);          /* 未移动 */
		CHECK_EQ((x + 1).base() - arr, 1);
	}
#endif
}

// ---------------------------------------------------------------------------
// 4. 流迭代器
// ---------------------------------------------------------------------------
static void
test_stream_iterators_int()
{
	/* istream_iterator<int>：序列/EOF/失败/空流 */
	{
		std::istringstream cxx_in("1 2 3");
		std::istringstream std_in("1 2 3");
		cxx14::istream_iterator<int> cxx_it(cxx_in);
		std::istream_iterator<int> std_it(std_in);
		int got_c[3] = {0, 0, 0};
		int got_s[3] = {0, 0, 0};
		int n_c = 0, n_s = 0;
		while (cxx_it != cxx14::istream_iterator<int>() && n_c < 3)
		{
			got_c[n_c++] = *cxx_it;
			++cxx_it;
		}
		while (std_it != std::istream_iterator<int>() && n_s < 3)
		{
			got_s[n_s++] = *std_it;
			++std_it;
		}
		CHECK_EQ(n_c, 3);
		CHECK_EQ(n_c, n_s);
		for (int i = 0; i < n_c; ++i)
			CHECK_EQ(got_c[i], got_s[i]);
		CHECK(cxx_it == cxx14::istream_iterator<int>());
	}

	/* 空流：begin == end */
	{
		std::istringstream cxx_in("");
		std::istringstream std_in("");
		cxx14::istream_iterator<int> cxx_it(cxx_in);
		std::istream_iterator<int> std_it(std_in);
		CHECK_EQ(cxx_it == cxx14::istream_iterator<int>(),
		         std_it == std::istream_iterator<int>());
	}

	/* 非法输入：读到 1 后失败，之后等于 end */
	{
		std::istringstream cxx_in("7 x 9");
		std::istringstream std_in("7 x 9");
		cxx14::istream_iterator<int> cxx_it(cxx_in);
		std::istream_iterator<int> std_it(std_in);
		CHECK_EQ(*cxx_it, *std_it);
		++cxx_it;
		++std_it;
		CHECK_EQ(cxx_it == cxx14::istream_iterator<int>(),
		         std_it == std::istream_iterator<int>());
	}

	/* 后缀自增返回旧值、operator-> 真实地址（DR 2188） */
	{
		std::istringstream cxx_in("11 22");
		std::istringstream std_in("11 22");
		cxx14::istream_iterator<int> cxx_it(cxx_in);
		std::istream_iterator<int> std_it(std_in);
		cxx14::istream_iterator<int> old_c = cxx_it++;
		std::istream_iterator<int> old_s = std_it++;
		CHECK_EQ(*old_c, *old_s);
		CHECK_EQ(*cxx_it, *std_it);
		const int* p_c = cxx_it.operator->();
		const int* p_s = std_it.operator->();
		CHECK(p_c != 0);
		CHECK_EQ(*p_c, *p_s);
	}

	/* 自定义类型 + 重载 operator&（operator-> 必须用 addressof） */
	{
		std::istringstream cxx_in("5 6");
		std::istringstream std_in("5 6");
		cxx14::istream_iterator<HuntVal> cxx_it(cxx_in);
		std::istream_iterator<HuntVal> std_it(std_in);
		const HuntVal* pc = cxx_it.operator->();
		const HuntVal* ps = std_it.operator->();
		CHECK(pc != 0);
		CHECK_EQ(pc->v, 5);
		if (ps == 0)
		{
			/* 旧 libstdc++（< GCC 7）istream_iterator::operator-> 用裸 &，
			 * 会被用户重载 operator& 劫持成空指针；cxx14 按 DR2188 用
			 * addressof（BUG-ITERATOR-003 修复面）→ 旧宿主上是版本边界。 */
			host_dev("旧 libstdc++ istream_iterator::operator-> 裸 & 被用户 operator& 劫持");
		}
		else
		{
			CHECK_EQ(ps->v, 5);
		}
	}

	/* 两个不同流的 end 迭代器相等；活跃迭代器不相等 */
	{
		std::istringstream cxx_a("");
		std::istringstream cxx_b("");
		cxx14::istream_iterator<int> cxx_ea(cxx_a);
		cxx14::istream_iterator<int> cxx_eb(cxx_b);
		CHECK(cxx_ea == cxx_eb);
		std::istringstream cxx_c("1");
		std::istringstream cxx_d("2");
		cxx14::istream_iterator<int> cxx_ca(cxx_c);
		cxx14::istream_iterator<int> cxx_da(cxx_d);
		CHECK(cxx_ca != cxx_da);
	}

	/* cxx14::distance / advance 作用于宿主 std istream_iterator（互操作） */
	{
		std::istringstream cxx_in("4 5 6 7 8");
		std::istringstream std_in("4 5 6 7 8");
		cxx14::istream_iterator<int> cxx_b(cxx_in), cxx_e;
		std::istream_iterator<int> std_b(std_in), std_e;
		int cxx_d = (int)cxx14::distance(cxx_b, cxx_e);
		int std_d = (int)std::distance(std_b, std_e);
		CHECK_EQ(cxx_d, std_d);

		std::istringstream cxx_in2("1 2 3 4");
		std::istringstream std_in2("1 2 3 4");
		cxx14::istream_iterator<int> cxx_i(cxx_in2);
		std::istream_iterator<int> std_i(std_in2);
		cxx14::advance(cxx_i, 2);
		std::advance(std_i, 2);
		CHECK_EQ(*cxx_i, *std_i);
	}

	/* 宽字符 istream_iterator<wchar_t> */
	{
		std::wistringstream cxx_in(L"10 20");
		std::wistringstream std_in(L"10 20");
		cxx14::istream_iterator<wchar_t, wchar_t, std::char_traits<wchar_t> >
			cxx_it(cxx_in);
		std::istream_iterator<wchar_t, wchar_t, std::char_traits<wchar_t> >
			std_it(std_in);
		CHECK_EQ((long)*cxx_it, (long)*std_it);
		++cxx_it;
		++std_it;
		CHECK_EQ((long)*cxx_it, (long)*std_it);
	}
}

static void
test_ostream_iterator()
{
	{
		std::ostringstream cxx_os;
		std::ostringstream std_os;
		cxx14::ostream_iterator<int> cxx_out(cxx_os, " ");
		std::ostream_iterator<int> std_out(std_os, " ");
		for (int i = 1; i <= 4; ++i)
		{
			*cxx_out = i * 10;
			*std_out = i * 10;
			++cxx_out;
			++std_out;
		}
		CHECK_EQ(cxx_os.str() == std_os.str(), 1);
		CHECK_EQ(cxx_os.str().size(), std_os.str().size());
	}

	{
		std::ostringstream cxx_os;
		std::ostringstream std_os;
		cxx14::ostream_iterator<int> cxx_out(cxx_os);
		std::ostream_iterator<int> std_out(std_os);
		*cxx_out = 7;
		*std_out = 7;
		CHECK_EQ(cxx_os.str() == std_os.str(), 1);
	}

	{
		std::ostringstream cxx_os;
		std::ostringstream std_os;
		cxx14::ostream_iterator<std::string> cxx_out(cxx_os, ",");
		std::ostream_iterator<std::string> std_out(std_os, ",");
		*cxx_out = std::string("ab");
		*std_out = std::string("ab");
		*cxx_out = std::string("cd");
		*std_out = std::string("cd");
		CHECK_EQ(cxx_os.str() == std_os.str(), 1);
	}

	/* 自定义类型（含重载 operator&）：ostream_iterator 文本 vs std */
	{
		std::ostringstream cxx_os;
		std::ostringstream std_os;
		cxx14::ostream_iterator<HuntVal> cxx_out(cxx_os, ";");
		std::ostream_iterator<HuntVal> std_out(std_os, ";");
		HuntVal hv;
		hv.v = 321;
		*cxx_out = hv;
		*std_out = hv;
		CHECK_EQ(cxx_os.str() == std_os.str(), 1);
	}

	/* 返回引用可链式：*o = a; ++o; */
	{
		std::ostringstream cxx_os;
		cxx14::ostream_iterator<int> cxx_out(cxx_os);
		CHECK(&(*cxx_out) == &cxx_out);
		CHECK(&++cxx_out == &cxx_out);
	}
}

static void
test_streambuf_iterators()
{
	/* istreambuf_iterator<char>：字符序列（含空白/换行/'\0'） */
	{
		const char raw[] = {'a', ' ', '\n', '\0', 'z'};
		std::string text(raw, 5);
		std::istringstream cxx_in(text);
		std::istringstream std_in(text);
		cxx14::istreambuf_iterator<char> cxx_it(cxx_in);
		std::istreambuf_iterator<char> std_it(std_in);
		std::string got_c, got_s;
		for (int i = 0; i < 5; ++i)
		{
			got_c += *cxx_it;
			got_s += *std_it;
			++cxx_it;
			++std_it;
		}
		CHECK_EQ(got_c == got_s, 1);
		CHECK_EQ(got_c.size(), 5u);
		CHECK(cxx_it == cxx14::istreambuf_iterator<char>());
		CHECK_EQ(cxx_it == cxx14::istreambuf_iterator<char>(),
		         std_it == std::istreambuf_iterator<char>());
	}

	/* 后缀自增：返回旧值（含字符值），与宿主 std 一致 */
	{
		std::istringstream cxx_in("pq");
		std::istringstream std_in("pq");
		cxx14::istreambuf_iterator<char> cxx_it(cxx_in);
		std::istreambuf_iterator<char> std_it(std_in);
		char cxx_old = *cxx_it++;
		char std_old = *std_it++;
		CHECK_EQ((int)cxx_old, (int)std_old);
		CHECK_EQ((int)*cxx_it, (int)*std_it);
	}

	/* 从 streambuf 构造 + 空 buf */
	{
		std::stringbuf cxx_sb("xy");
		std::stringbuf std_sb("xy");
		cxx14::istreambuf_iterator<char> cxx_it(&cxx_sb);
		std::istreambuf_iterator<char> std_it(&std_sb);
		CHECK_EQ(*cxx_it, *std_it);
		CHECK_EQ((int)(++cxx_it, *cxx_it), (int)(++std_it, *std_it));
	}

	/* operator* 返回类型：C++14 语义为 char_type（LWG 445；与宿主一致） */
	{
		CHECK((cxx14::is_same<
		       cxx14::iterator_traits<cxx14::istreambuf_iterator<char> >
		           ::reference, char>::value));
		CHECK((cxx14::is_same<
		       cxx14::istreambuf_iterator<char>::int_type, int>::value));
	}

	/* ostreambuf_iterator<char>：写入 + failed() 正常为 false */
	{
		std::ostringstream cxx_os;
		std::ostringstream std_os;
		cxx14::ostreambuf_iterator<char> cxx_out(cxx_os);
		std::ostreambuf_iterator<char> std_out(std_os);
		const char* msg = "hello";
		for (const char* p = msg; *p; ++p)
		{
			*cxx_out = *p;
			*std_out = *p;
			++cxx_out;
			++std_out;
		}
		CHECK_EQ(cxx_os.str() == std_os.str(), 1);
		CHECK_EQ(cxx_out.failed(), std_out.failed());

		/* 返回引用可链式 */
		CHECK(&(*cxx_out) == &cxx_out);
		CHECK(&++cxx_out == &cxx_out);
	}

	/* 受限 streambuf：failed() 触发点与 std 一致 */
	{
		LimitedBuf cxx_buf(3);
		LimitedBuf std_buf(3);
		cxx14::ostreambuf_iterator<char> cxx_out(&cxx_buf);
		std::ostreambuf_iterator<char> std_out(&std_buf);
		for (int i = 0; i < 5; ++i)
		{
			*cxx_out = (char)('0' + i);
			*std_out = (char)('0' + i);
			++cxx_out;
			++std_out;
			CHECK_EQ(cxx_out.failed(), std_out.failed());
		}
		CHECK_EQ(cxx_buf.out_ == std_buf.out_, 1);
		CHECK_EQ(cxx_out.failed(), true);
	}
}

// ---------------------------------------------------------------------------
// 5. distance / advance / next / prev
// ---------------------------------------------------------------------------
static void
test_distance_advance()
{
	int a[8] = {10, 20, 30, 40, 50, 60, 70, 80};

	/* 指针：距离/前进/后退/负距离 */
	CHECK_EQ(cxx14::distance(a, a + 8), std::distance(a, a + 8));
	CHECK_EQ(cxx14::distance(a + 5, a), std::distance(a + 5, a));
	CHECK_EQ(cxx14::distance(a, a), 0);
	{
		int* p_c = a;
		int* p_s = a;
		cxx14::advance(p_c, 3);
		std::advance(p_s, 3);
		CHECK_EQ(p_c - a, p_s - a);
		cxx14::advance(p_c, -2);
		std::advance(p_s, -2);
		CHECK_EQ(p_c - a, p_s - a);
	}

	/* vector/list：容器迭代器（宿主 std tag 归一） */
	{
		std::vector<int> v;
		for (int i = 0; i < 6; ++i) v.push_back(i);
		cxx14::distance(v.begin(), v.end());
		CHECK_EQ(cxx14::distance(v.begin(), v.end()),
		         std::distance(v.begin(), v.end()));
		std::vector<int>::iterator it = v.begin();
		cxx14::advance(it, 4);
		CHECK_EQ(*it, 4);
		cxx14::advance(it, -2);
		CHECK_EQ(*it, 2);
	}
	{
		std::list<int> l;
		for (int i = 0; i < 5; ++i) l.push_back(i);
		CHECK_EQ(cxx14::distance(l.begin(), l.end()),
		         std::distance(l.begin(), l.end()));
		std::list<int>::iterator it = l.begin();
		cxx14::advance(it, 3);
		CHECK_EQ(*it, 3);
		cxx14::advance(it, -2);
		CHECK_EQ(*it, 1);
	}

	/* 自定义 input iterator：单遍、计次 */
	{
		int buf[5] = {1, 2, 3, 4, 5};
		int steps_c = 0, steps_s = 0;
		InputIt cxx_begin(buf, &steps_c);
		InputIt cxx_end(buf + 5, &steps_c);
		StdInputIt std_begin(buf, &steps_s);
		StdInputIt std_end(buf + 5, &steps_s);
		CHECK_EQ(cxx14::distance(cxx_begin, cxx_end),
		         std::distance(std_begin, std_end));
		CHECK_EQ(steps_c, steps_s);
		CHECK_EQ(steps_c, 5);

		steps_c = steps_s = 0;
		InputIt cxx_it(buf, &steps_c);
		StdInputIt std_it(buf, &steps_s);
		cxx14::advance(cxx_it, 3);
		std::advance(std_it, 3);
		CHECK_EQ(*cxx_it, *std_it);
		CHECK_EQ(steps_c, steps_s);
	}

#if HUNT_CXX11
	/* std::array / std::deque 上的 range access 与 distance */
	{
		std::array<int, 4> arr = {{9, 8, 7, 6}};
		CHECK(cxx14::begin(arr) == std::begin(arr));
		CHECK(cxx14::end(arr) == std::end(arr));
#if HUNT_CPLUSPLUS >= 201402L
		CHECK_EQ(*cxx14::rbegin(arr), *std::rbegin(arr));
#endif
		std::deque<int> dq;
		for (int i = 0; i < 6; ++i) dq.push_back(i);
		CHECK_EQ(cxx14::distance(dq.begin(), dq.end()),
		         std::distance(dq.begin(), dq.end()));
		std::deque<int>::iterator it = dq.begin();
		cxx14::advance(it, 4);
		CHECK_EQ(*it, 4);
	}
#endif

	/* cxx14 tag 的自定义 random access iterator（O(1) 路径） */
	{
		int buf[7] = {0, 1, 2, 3, 4, 5, 6};
		TaggedIt b(buf), e(buf + 7);
		CHECK_EQ(cxx14::distance(b, e), 7);
		TaggedIt it = b;
		cxx14::advance(it, 5);
		CHECK_EQ(*it, 5);
		cxx14::advance(it, -3);
		CHECK_EQ(*it, 2);
	}

#if HUNT_CXX11
	/* next / prev：默认 1、显式 0/负值（random/bidi） */
	{
		std::vector<int> v;
		for (int i = 0; i < 5; ++i) v.push_back(i * 2);
		CHECK_EQ(*cxx14::next(v.begin()), *std::next(v.begin()));
		CHECK_EQ(*cxx14::next(v.begin(), 3), *std::next(v.begin(), 3));
		CHECK_EQ(*cxx14::next(v.begin(), 0), *std::next(v.begin(), 0));
		CHECK_EQ(*cxx14::prev(v.end(), 2), *std::prev(v.end(), 2));
		std::vector<int>::iterator mid = v.begin() + 3;
		CHECK_EQ(*cxx14::prev(mid, -1), *std::next(mid, 1));
		CHECK_EQ(*cxx14::next(mid, -1), *std::prev(mid, 1));
	}
	{
		std::list<int> l;
		for (int i = 0; i < 4; ++i) l.push_back(i);
		CHECK_EQ(*cxx14::next(l.begin(), 3), *std::next(l.begin(), 3));
		CHECK_EQ(*cxx14::prev(l.end(), 2), *std::prev(l.end(), 2));
	}
#endif


#if HUNT_CXX11
	/* 宿主 forward_iterator（std::forward_list）互操作：distance/advance 归一 */
	{
		std::forward_list<int> fl;
		for (int i = 0; i < 5; ++i) fl.push_front(i);
		CHECK_EQ(cxx14::distance(fl.begin(), fl.end()),
		         std::distance(fl.begin(), fl.end()));
		std::forward_list<int>::iterator it = fl.begin();
		cxx14::advance(it, 3);
		std::forward_list<int>::iterator it2 = fl.begin();
		std::advance(it2, 3);
		CHECK_EQ(*it, *it2);
		CHECK_EQ(*cxx14::next(fl.begin(), 2), *std::next(fl.begin(), 2));
	}
	/* istreambuf_iterator 单遍计数：distance 字节数 */
	{
		std::istringstream cxx_is("abcdefg");
		cxx14::istreambuf_iterator<char> cxx_b(cxx_is), cxx_e;
		CHECK_EQ(cxx14::distance(cxx_b, cxx_e), 7);
	}
#endif
	/* 空区间：distance 0、next/prev n=0 原位 */
	{
		std::vector<int> empty;
		CHECK_EQ(cxx14::distance(empty.begin(), empty.end()), 0);
		CHECK(cxx14::next(empty.begin(), 0) == empty.begin());
	}

	/* difference_type 宽度与宿主 ptrdiff_t 一致（含 32 位构建） */
	{
		CHECK_EQ(sizeof(cxx14::iterator_traits<int*>::difference_type),
		         sizeof(std::ptrdiff_t));
		CHECK_EQ(sizeof(cxx14::iterator_traits<
		             std::vector<int>::iterator>::difference_type),
		         sizeof(std::ptrdiff_t));
		CHECK_EQ(sizeof(cxx14::reverse_iterator<int*>::difference_type),
		         sizeof(std::ptrdiff_t));
	}
}

// ---------------------------------------------------------------------------
// 6. range access
// ---------------------------------------------------------------------------
static void
test_range_access()
{
	int a[5] = {1, 2, 3, 4, 5};
	const int ca[3] = {7, 8, 9};

	CHECK(cxx14::begin(a) == a);
	CHECK(cxx14::end(a) == a + 5);
	CHECK(cxx14::cbegin(a) == a);
	CHECK(cxx14::cend(a) == a + 5);
	CHECK(cxx14::begin(ca) == ca);
	CHECK(cxx14::end(ca) == ca + 3);
	CHECK(*cxx14::rbegin(a) == 5);
	CHECK(cxx14::rend(a) == cxx14::reverse_iterator<int*>(a));
	CHECK(*cxx14::crbegin(a) == 5);
	CHECK_EQ(cxx14::crend(a) == cxx14::crbegin(a) + 5, 1);

	{
		std::vector<int> v;
		for (int i = 0; i < 4; ++i) v.push_back(i * 3);
		CHECK(cxx14::begin(v) == v.begin());
		CHECK(cxx14::end(v) == v.end());
		CHECK(cxx14::cbegin(v) == v.begin());
		CHECK_EQ(*cxx14::rbegin(v), *v.rbegin());
		CHECK_EQ(cxx14::rend(v) == v.rend(), 1);
#if HUNT_CXX11
		CHECK_EQ(*cxx14::crbegin(v), *v.crbegin());
#endif

		const std::vector<int>& cv = v;
		CHECK(cxx14::begin(cv) == cv.begin());
		CHECK(cxx14::cbegin(cv) == cv.begin());
	}

	{
		std::list<int> l;
		l.push_back(3);
		l.push_back(4);
		CHECK(cxx14::begin(l) == l.begin());
		CHECK_EQ(*cxx14::rbegin(l), *l.rbegin());
	}

#if HUNT_CXX11
	{
		std::vector<int> v;
		for (int i = 0; i < 3; ++i) v.push_back(i);
		CHECK(cxx14::begin(v) == std::begin(v));
		CHECK(cxx14::end(v) == std::end(v));
#if HUNT_CPLUSPLUS >= 201402L
		CHECK_EQ(*cxx14::rbegin(v), *std::rbegin(v));
		CHECK(cxx14::rbegin(v).base() == std::rbegin(v).base());
#endif
	}
	{
		int b[4] = {4, 3, 2, 1};
		CHECK(cxx14::begin(b) == std::begin(b));
#if HUNT_CPLUSPLUS >= 201402L
		CHECK_EQ(*cxx14::rbegin(b), *std::rbegin(b));
		CHECK(cxx14::rbegin(b).base() == std::rbegin(b).base());
#endif
	}
#endif

	/* valarray 互操作（BUG-ITERATOR-005 修复面）：begin/end 指针与首元素一致 */
	{
		std::valarray<int> va(4);
		for (int i = 0; i < 4; ++i) va[i] = i + 1;
		CHECK(cxx14::begin(va) == &va[0]);
		CHECK(cxx14::end(va) == &va[0] + 4);
		CHECK(cxx14::cbegin(va) == &va[0]);
		CHECK_EQ(*cxx14::begin(va), va[0]);
		const std::valarray<int>& cva = va;
		CHECK(cxx14::begin(cva) == &cva[0]);
	}

	/* string */
	{
		std::string s("abc");
		CHECK(cxx14::begin(s) == s.begin());
		CHECK_EQ(*cxx14::rbegin(s), 'c');
	}
}

// ---------------------------------------------------------------------------
// 7. iterator_traits
// ---------------------------------------------------------------------------
static void
test_iterator_traits()
{
	typedef cxx14::iterator_traits<int*> P;
	CHECK((cxx14::is_same<P::value_type, int>::value));
	CHECK((cxx14::is_same<P::difference_type, std::ptrdiff_t>::value));
	CHECK((cxx14::is_same<P::reference, int&>::value));
	CHECK((cxx14::is_same<P::pointer, int*>::value));
	CHECK((cxx14::is_same<P::iterator_category,
	                      cxx14::random_access_iterator_tag>::value));

	typedef cxx14::iterator_traits<const int*> CP;
	CHECK((cxx14::is_same<CP::value_type, int>::value));
	CHECK((cxx14::is_same<CP::reference, const int&>::value));
	CHECK((cxx14::is_same<CP::pointer, const int*>::value));

	/* 宿主 std 迭代器：五件套 + tag 归一 */
	{
		typedef cxx14::iterator_traits<std::vector<int>::iterator> VI;
		CHECK((cxx14::is_same<VI::value_type, int>::value));
		CHECK((cxx14::is_same<VI::reference, int&>::value));
		/* 契约 #7：通用转发“原样”转五件套 → 宿主迭代器 category 仍是
		 * std tag（互操作由 distance/advance 的 6 个 host-tag 归一重载完成，
		 * 见契约 #35；不是 traits 层改写）。 */
		CHECK((cxx14::is_same<VI::iterator_category,
		                      std::random_access_iterator_tag>::value));
		typedef cxx14::iterator_traits<std::list<int>::iterator> LI;
		CHECK((cxx14::is_same<LI::iterator_category,
		                      std::bidirectional_iterator_tag>::value));
	}

	/* 自定义迭代器：原样转发 */
	{
		typedef cxx14::iterator_traits<TaggedIt> TI;
		CHECK((cxx14::is_same<TI::value_type, int>::value));
		CHECK((cxx14::is_same<TI::iterator_category,
		                      cxx14::random_access_iterator_tag>::value));
	}

	/* 自定义迭代器使用宿主 std tag：归一成 cxx14 tag */
	{
		typedef cxx14::iterator_traits<HostTagIt> HI;
		CHECK((cxx14::is_same<HI::iterator_category,
		                      std::random_access_iterator_tag>::value));
	}

	/* reverse_iterator/move_iterator 的 traits 转发 */
	{
		typedef cxx14::iterator_traits<cxx14::reverse_iterator<int*> > RI;
		CHECK((cxx14::is_same<RI::value_type, int>::value));
		CHECK((cxx14::is_same<RI::iterator_category,
		                      cxx14::random_access_iterator_tag>::value));
		typedef cxx14::iterator_traits<cxx14::move_iterator<int*> > MI;
		CHECK((cxx14::is_same<MI::value_type, int>::value));
		CHECK((cxx14::is_same<MI::iterator_category,
		                      cxx14::random_access_iterator_tag>::value));
	}

	/* tag 继承关系与宿主 std 镜像 */
	CHECK((cxx14::is_base_of<cxx14::input_iterator_tag,
	                         cxx14::forward_iterator_tag>::value));
	CHECK((cxx14::is_base_of<cxx14::forward_iterator_tag,
	                         cxx14::bidirectional_iterator_tag>::value));
	CHECK((cxx14::is_base_of<cxx14::bidirectional_iterator_tag,
	                         cxx14::random_access_iterator_tag>::value));
	CHECK((cxx14::is_base_of<std::input_iterator_tag,
	                       std::forward_iterator_tag>::value));
	CHECK((cxx14::is_base_of<std::forward_iterator_tag,
	                       std::bidirectional_iterator_tag>::value));
	CHECK((cxx14::is_base_of<std::bidirectional_iterator_tag,
	                       std::random_access_iterator_tag>::value));
}

} // namespace

int
main()
{
	test_reverse_iterator();
	test_insert_iterators();
	test_move_iterator();
	test_stream_iterators_int();
	test_ostream_iterator();
	test_streambuf_iterators();
	test_distance_advance();
	test_range_access();
	test_iterator_traits();
	std::printf("[hunt_iterator] part1 checks=%d fail=%d host_dev=%d\n",
	            g_checks, g_fail, g_host_dev);
	return g_fail == 0 ? 0 : 1;
}
