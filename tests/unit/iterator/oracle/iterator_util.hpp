// iterator 测试共享夹具（纯 C++98；放 oracle/ 目录以进入被测 TU 的 include 路径，
// 同时避免 test_scope_matrix 的未登记资产检查）。
#ifndef CXX14_TEST_ITERATOR_UTIL_HPP
#define CXX14_TEST_ITERATOR_UTIL_HPP 1

#include <cstddef>
#include <istream>
#include <iterator>

#include <cxx14/iterator/iterator.hpp>

namespace itest
{

/* ------------------------------------------------------------------------- */
/* 类型相等断言（C++98 无 static_assert；编译期常量 + EXPECT_TRUE）           */
/* ------------------------------------------------------------------------- */
/* 老 GCC（4.4.7）的 SFINAE 缺陷：类模板内的匿名枚举直接传给 EXPECT_TRUE 时，
 * gtest 的 AssertionResult 模板构造会被隐式转换探测误禁用（报
 * "no matching function ... <anonymous enum>"）。改用 static const int 编译期
 * 常量（头内 out-of-line 定义，C++98 合法；模板实例化弱符号不重复），语义不变。 */
template <typename _A, typename _B>
struct same_type
{
	static const int value = 0;
};

template <typename _A>
struct same_type<_A, _A>
{
	static const int value = 1;
};

template <typename _A, typename _B>
const int same_type<_A, _B>::value;

template <typename _A>
const int same_type<_A, _A>::value;

/* ------------------------------------------------------------------------- */
/* tag 派生关系的行为检查（重载：派生 tag 可隐式转基类 tag）                  */
/* ------------------------------------------------------------------------- */
inline const char *tag_kind(cxx14::input_iterator_tag) { return "input"; }
inline const char *tag_kind(cxx14::output_iterator_tag) { return "output"; }
inline const char *tag_kind(cxx14::forward_iterator_tag) { return "forward"; }
inline const char *tag_kind(cxx14::bidirectional_iterator_tag) { return "bidirectional"; }
inline const char *tag_kind(cxx14::random_access_iterator_tag) { return "random_access"; }

inline const char *std_tag_kind(std::input_iterator_tag) { return "std_input"; }
inline const char *std_tag_kind(std::bidirectional_iterator_tag) { return "std_bidirectional"; }
inline const char *std_tag_kind(std::random_access_iterator_tag) { return "std_random_access"; }

/* ------------------------------------------------------------------------- */
/* 自定义普通迭代器：完整五件套（forward 类别，基于指针数组）                 */
/* ------------------------------------------------------------------------- */
struct ForwardArrayIter
{
	typedef cxx14::forward_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int *pointer;
	typedef int &reference;

	int *p;
	ForwardArrayIter() : p(0) {}
	explicit ForwardArrayIter(int *__p) : p(__p) {}
	int &operator*() const { return *p; }
	int *operator->() const { return p; }
	ForwardArrayIter &operator++() { ++p; return *this; }
	ForwardArrayIter operator++(int) { ForwardArrayIter t(*this); ++p; return t; }
	bool operator==(const ForwardArrayIter &o) const { return p == o.p; }
	bool operator!=(const ForwardArrayIter &o) const { return p != o.p; }
};

/* 没有 pointer/reference/iterator_category 的迭代器（P4 文档化：C++14 SFINAE-
 * friendly traits 差异，C++98 回退实现硬错误；负向用例锁定）。 */
struct SparseIter
{
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	int *p;
};

/* 宿主 std tag 的前向迭代器（std::forward_iterator_tag 派生自 std::input_iterator_tag
 * → 可被 BUG-ITERATOR-001 修复的 ::std::input_iterator_tag 互操作重载归一接收，
 * 等价 C++14 的 std::forward_list::iterator 形态）。 */
struct HostStdForwardIter
{
	typedef std::forward_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int *pointer;
	typedef int &reference;

	int *p;
	HostStdForwardIter() : p(0) {}
	explicit HostStdForwardIter(int *__p) : p(__p) {}
	int &operator*() const { return *p; }
	int *operator->() const { return p; }
	HostStdForwardIter &operator++() { ++p; return *this; }
	HostStdForwardIter operator++(int) { HostStdForwardIter t(*this); ++p; return t; }
	bool operator==(const HostStdForwardIter &o) const { return p == o.p; }
	bool operator!=(const HostStdForwardIter &o) const { return p != o.p; }
};

/* ------------------------------------------------------------------------- */
/* 计次迭代器：input / bidirectional / random_access 三类，记录最优路径操作数 */
/* ------------------------------------------------------------------------- */
struct Counters
{
	long inc;
	long dec;
	long add;   /* += / + */
	long sub;   /* -= / - */
	Counters() : inc(0), dec(0), add(0), sub(0) {}
	void reset() { inc = dec = add = sub = 0; }
};

/* input：只能 ++ / != / * */
struct CountingInputIter
{
	typedef cxx14::input_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef const int *pointer;
	typedef const int &reference;

	const int *p;
	Counters *c;
	CountingInputIter() : p(0), c(0) {}
	CountingInputIter(const int *__p, Counters *__c) : p(__p), c(__c) {}
	const int &operator*() const { return *p; }
	CountingInputIter &operator++() { ++p; ++c->inc; return *this; }
	CountingInputIter operator++(int) { CountingInputIter t(*this); ++p; ++c->inc; return t; }
	bool operator==(const CountingInputIter &o) const { return p == o.p; }
	bool operator!=(const CountingInputIter &o) const { return p != o.p; }
};

/* bidirectional：++/--/!=/解引用 */
struct CountingBidiIter
{
	typedef cxx14::bidirectional_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int *pointer;
	typedef int &reference;

	int *p;
	Counters *c;
	CountingBidiIter() : p(0), c(0) {}
	CountingBidiIter(int *__p, Counters *__c) : p(__p), c(__c) {}
	int &operator*() const { return *p; }
	CountingBidiIter &operator++() { ++p; ++c->inc; return *this; }
	CountingBidiIter operator++(int) { CountingBidiIter t(*this); ++p; ++c->inc; return t; }
	CountingBidiIter &operator--() { --p; ++c->dec; return *this; }
	CountingBidiIter operator--(int) { CountingBidiIter t(*this); --p; ++c->dec; return t; }
	bool operator==(const CountingBidiIter &o) const { return p == o.p; }
	bool operator!=(const CountingBidiIter &o) const { return p != o.p; }
};

/* random_access：+/-/+=/-=/[]/</- */
struct CountingRandomIter
{
	typedef cxx14::random_access_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int *pointer;
	typedef int &reference;

	int *p;
	Counters *c;
	CountingRandomIter() : p(0), c(0) {}
	CountingRandomIter(int *__p, Counters *__c) : p(__p), c(__c) {}
	int &operator*() const { return *p; }
	int &operator[](std::ptrdiff_t n) const { return p[n]; }
	CountingRandomIter &operator++() { ++p; ++c->inc; return *this; }
	CountingRandomIter operator++(int) { CountingRandomIter t(*this); ++p; ++c->inc; return t; }
	CountingRandomIter &operator--() { --p; ++c->dec; return *this; }
	CountingRandomIter operator--(int) { CountingRandomIter t(*this); --p; ++c->dec; return t; }
	CountingRandomIter &operator+=(std::ptrdiff_t n) { p += n; ++c->add; return *this; }
	CountingRandomIter &operator-=(std::ptrdiff_t n) { p -= n; ++c->sub; return *this; }
	CountingRandomIter operator+(std::ptrdiff_t n) const { CountingRandomIter t(*this); t.p += n; ++t.c->add; return t; }
	CountingRandomIter operator-(std::ptrdiff_t n) const { CountingRandomIter t(*this); t.p -= n; ++t.c->sub; return t; }
	std::ptrdiff_t operator-(const CountingRandomIter &o) const { ++c->sub; return p - o.p; }
	bool operator==(const CountingRandomIter &o) const { return p == o.p; }
	bool operator!=(const CountingRandomIter &o) const { return p != o.p; }
	bool operator<(const CountingRandomIter &o) const { return p < o.p; }
};

/* ------------------------------------------------------------------------- */
/* operator& 三形态（BUG-ITERATOR-002/003 回归）：                            */
/*   AddrProxy  : operator& 返回代理对象（错误地址被读成别的对象）            */
/*   NullAddr   : operator& 返回 0（裸 & 会段错误）                           */
/*   ConstAddr  : 仅 const 版 operator&（裸 & 编译错误）                     */
/* ------------------------------------------------------------------------- */
struct AddrDummy
{
	int marker;
};

struct AddrProxy
{
	int v;
	AddrProxy() : v(0) {}
	explicit AddrProxy(int __v) : v(__v) {}
	AddrDummy *operator&() { return reinterpret_cast<AddrDummy *>(this); }
	const AddrDummy *operator&() const { return reinterpret_cast<const AddrDummy *>(this); }
};

struct NullAddr
{
	int v;
	NullAddr() : v(0) {}
	explicit NullAddr(int __v) : v(__v) {}
	NullAddr *operator&() { return 0; }
	const NullAddr *operator&() const { return 0; }
};

struct ConstAddr
{
	int v;
	ConstAddr() : v(0) {}
	explicit ConstAddr(int __v) : v(__v) {}
};

/* 模拟「重载 operator& 但返回对象自身地址」的类型；实现必须绕开本重载
   （直接写 &__x 会再次选中本函数 → -Winfinite-recursion / 运行时递归）。 */
const ConstAddr *operator&(const ConstAddr &__x)
{
	return reinterpret_cast<const ConstAddr *>(
	    &reinterpret_cast<const char &>(__x));
}

/* 流迭代器需要的 operator>>（ADL：与元素类型同处全局命名空间）。 */
inline std::istream &operator>>(std::istream &__is, AddrProxy &__v)
{ return __is >> __v.v; }
inline std::istream &operator>>(std::istream &__is, NullAddr &__v)
{ return __is >> __v.v; }
inline std::istream &operator>>(std::istream &__is, ConstAddr &__v)
{ return __is >> __v.v; }

/* ------------------------------------------------------------------------- */
/* 代理引用迭代器（vector<bool> 形态；BUG-ITERATOR-004 回归）：               */
/*   value_type = bool，reference = BitRef（非引用）→ move_iterator::reference */
/*   必须原样保留 BitRef（C++14 语义），不能退化为 bool。                     */
/* ------------------------------------------------------------------------- */
struct BitRef
{
	unsigned char *byte;
	int bit;
	BitRef() : byte(0), bit(0) {}
	// 显式拷贝构造：`BitRef` 有用户自定义拷贝赋值，clang -Wextra 会对隐式
	// 拷贝构造报 -Wdeprecated-copy-with-user-provided-copy；C++98 无法用
	// `= default`，手写等价的成员逐一拷贝（hunt/iterator P3-3）。
	BitRef(const BitRef &__o) : byte(__o.byte), bit(__o.bit) {}
	BitRef(unsigned char *__b, int __i) : byte(__b), bit(__i) {}
	operator bool() const { return ((*byte) >> bit) & 1u; }
	BitRef &operator=(bool __v)
	{
		if (__v)
			*byte = (unsigned char)(*byte | (1u << bit));
		else
			*byte = (unsigned char)(*byte & ~(1u << bit));
		return *this;
	}
	BitRef &operator=(const BitRef &__o)
	{
		return *this = (bool)__o;
	}
};

struct BitProxyIter
{
	typedef cxx14::random_access_iterator_tag iterator_category;
	typedef bool value_type;
	typedef std::ptrdiff_t difference_type;
	typedef bool *pointer;
	typedef BitRef reference;

	unsigned char *bytes;
	int idx;
	BitProxyIter() : bytes(0), idx(0) {}
	BitProxyIter(unsigned char *__b, int __i) : bytes(__b), idx(__i) {}
	reference operator*() const { return BitRef(bytes + idx / 8, idx % 8); }
	reference operator[](difference_type __n) const { return BitRef(bytes + (idx + (int)__n) / 8, (idx + (int)__n) % 8); }
	BitProxyIter &operator++() { ++idx; return *this; }
	BitProxyIter operator++(int) { BitProxyIter t(*this); ++idx; return t; }
	BitProxyIter &operator--() { --idx; return *this; }
	BitProxyIter operator--(int) { BitProxyIter t(*this); --idx; return t; }
	BitProxyIter &operator+=(std::ptrdiff_t n) { idx += (int)n; return *this; }
	BitProxyIter &operator-=(std::ptrdiff_t n) { idx -= (int)n; return *this; }
	BitProxyIter operator+(std::ptrdiff_t n) const { BitProxyIter t(*this); t.idx += (int)n; return t; }
	BitProxyIter operator-(std::ptrdiff_t n) const { BitProxyIter t(*this); t.idx -= (int)n; return t; }
	std::ptrdiff_t operator-(const BitProxyIter &o) const { return idx - o.idx; }
	bool operator==(const BitProxyIter &o) const { return idx == o.idx && bytes == o.bytes; }
	bool operator!=(const BitProxyIter &o) const { return !(*this == o); }
	bool operator<(const BitProxyIter &o) const { return idx < o.idx; }
};

/* ------------------------------------------------------------------------- */
/* tag 移动计数类（move_iterator / 插入迭代器的 tag 载体回归）                */
/* ------------------------------------------------------------------------- */
struct Counted
{
	int v;
	Counted() : v(0) {}
	explicit Counted(int __v) : v(__v) {}
	Counted(const Counted &__o) : v(__o.v) { ++copies(); }
	/* tag 移动构造：搬走源值（模拟移动语义） */
	explicit Counted(const cxx14::tag<Counted> &__t) : v(__t.get().v)
	{
		__t.get().v = -1;
		++moves();
	}
	Counted &operator=(const Counted &__o) { v = __o.v; ++copies(); return *this; }
	Counted &operator=(const cxx14::tag<Counted> &__t) { v = __t.get().v; __t.get().v = -1; ++moves(); return *this; }
	bool operator<(const Counted &__o) const { return v < __o.v; }
	bool operator==(const Counted &__o) const { return v == __o.v; }

	static long &copies() { static long n = 0; return n; }
	static long &moves() { static long n = 0; return n; }
	static void reset() { copies() = 0; moves() = 0; }
};

} // namespace itest

#endif
