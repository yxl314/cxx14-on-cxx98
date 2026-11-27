// 哈希表底层（cxx14/detail/container/hashtable.hpp）自测。
//
// 覆盖：insert/emplace(0/1/2/8)/erase(iter,key,range)/find/count/equal_range/
// rehash/reserve/load_factor、local_iterator/bucket_size、cache-hash 开关、
// 迭代器与引用稳定性、分配计数、节点构造异常安全、multi 等值连续语义。
#include <cxx14/detail/container/hashtable.hpp>

#include <cstdio>
#include <new>

using namespace cxx14::detail::container;
using cxx14::pair;

namespace
{

int g_fails = 0;

void check_impl(bool ok, int line, const char *what)
{
	if (!ok)
	{
		++g_fails;
		std::printf("FAIL line %d: %s\n", line, what);
	}
}

#define CHECK(cond) check_impl((cond), __LINE__, #cond)

struct select1st
{
	template <typename P>
	const typename P::first_type &operator()(const P &p) const
	{
		return p.first;
	}
};

struct alloc_stats
{
	static long allocs;
	static long deallocs;
	static void reset() { allocs = deallocs = 0; }
};
long alloc_stats::allocs = 0;
long alloc_stats::deallocs = 0;

template <typename T>
struct counting_allocator
{
	typedef T value_type;
	typedef T *pointer;
	typedef const T *const_pointer;
	typedef T &reference;
	typedef const T &const_reference;
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;

	template <typename U>
	struct rebind
	{
		typedef counting_allocator<U> other;
	};

	counting_allocator() throw() {}
	template <typename U>
	counting_allocator(const counting_allocator<U> &) throw() {}

	pointer allocate(size_type n, const void * = 0)
	{
		++alloc_stats::allocs;
		return static_cast<pointer>(::operator new(n * sizeof(T)));
	}
	void deallocate(pointer p, size_type)
	{
		++alloc_stats::deallocs;
		::operator delete(p);
	}
	size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
};

template <typename T, typename U>
inline bool operator==(const counting_allocator<T> &, const counting_allocator<U> &) { return true; }
template <typename T, typename U>
inline bool operator!=(const counting_allocator<T> &, const counting_allocator<U> &) { return false; }

struct throwing_value
{
	static int alive;
	static int throw_countdown;
	int v;
	explicit throwing_value(int x) : v(x)
	{
		if (throw_countdown >= 0 && throw_countdown-- == 0)
			throw 1;
		++alive;
	}
	throwing_value(const throwing_value &o) : v(o.v)
	{
		if (throw_countdown >= 0 && throw_countdown-- == 0)
			throw 2;
		++alive;
	}
	~throwing_value() { --alive; }
};
int throwing_value::alive = 0;
int throwing_value::throw_countdown = -1;

struct throwing_key
{
	const int &operator()(const throwing_value &v) const { return v.v; }
};
struct int_hash
{
	std::size_t operator()(int v) const { return static_cast<std::size_t>(v); }
};

// 多参数 value（验证 emplace 0/1/2/8 元）。
struct multiarg
{
	int id;
	int a, b, c, d, e, f, g;
	multiarg() : id(0), a(0), b(0), c(0), d(0), e(0), f(0), g(0) {}
	explicit multiarg(int x) : id(x), a(0), b(0), c(0), d(0), e(0), f(0), g(0) {}
	multiarg(int x, int y) : id(x), a(y), b(0), c(0), d(0), e(0), f(0), g(0) {}
	multiarg(int x, int y, int z) : id(x), a(y), b(z), c(0), d(0), e(0), f(0), g(0) {}
	multiarg(int x, int y, int z, int w) : id(x), a(y), b(z), c(w), d(0), e(0), f(0), g(0) {}
	multiarg(int x, int y, int z, int w, int p5) : id(x), a(y), b(z), c(w), d(p5), e(0), f(0), g(0) {}
	multiarg(int x, int y, int z, int w, int p5, int p6) : id(x), a(y), b(z), c(w), d(p5), e(p6), f(0), g(0) {}
	multiarg(int x, int y, int z, int w, int p5, int p6, int p7) : id(x), a(y), b(z), c(w), d(p5), e(p6), f(p7), g(0) {}
	multiarg(int x, int y, int z, int w, int p5, int p6, int p7, int p8) : id(x), a(y), b(z), c(w), d(p5), e(p6), f(p7), g(p8) {}
};
struct multiarg_key
{
	const int &operator()(const multiarg &m) const { return m.id; }
};

} // namespace

typedef _Hashtable<int, int, counting_allocator<int>, _Identity<int>,
				   equal_to<int>, cxx14::hash<int>, _Prime_rehash_policy,
				   _Hashtable_traits<false, true, true> >
	counted_set;
typedef _Hashtable<int, int, allocator<int>, _Identity<int>, equal_to<int>,
				   cxx14::hash<int>, _Prime_rehash_policy,
				   _Hashtable_traits<true, true, false> >
	cached_multi;
typedef _Hashtable<int, pair<const int, int>, allocator<pair<const int, int> >,
				   select1st, equal_to<int>, cxx14::hash<int>,
				   _Prime_rehash_policy, _Hashtable_traits<false, false, true> >
	plain_map;
typedef _Hashtable<int, multiarg, allocator<multiarg>, multiarg_key,
				   equal_to<int>, int_hash, _Prime_rehash_policy,
				   _Hashtable_traits<false, false, true> >
	multiarg_table;
typedef _Hashtable<int, throwing_value, allocator<throwing_value>, throwing_key,
				   equal_to<int>, int_hash, _Prime_rehash_policy,
				   _Hashtable_traits<false, false, true> >
	throw_table;

int main()
{
	// 1. 唯一键基本操作 / rehash / 引用稳定 / local 迭代。
	alloc_stats::reset();
	{
		counted_set h;
		for (int i = 0; i < 200; ++i)
			CHECK(h.insert(i).second);
		CHECK(h.size() == 200);
		CHECK(h.find(199) != h.end() && h.find(200) == h.end());
		CHECK(h.bucket_count() >= 200);
		// rehash/reserve 改变 bucket 数；节点引用/指针稳定（标准契约）。
		const int *keep = &*h.find(123);
		size_t before = h.bucket_count();
		h.rehash(before * 2);
		CHECK(h.bucket_count() >= before);
		CHECK(&*h.find(123) == keep);
		h.reserve(500);
		CHECK(h.bucket_count() >= 500 && h.load_factor() <= h.max_load_factor() + 0.001f);
		// bucket/local iterator 与 size 一致。
		size_t total = 0;
		for (size_t b = 0; b < h.bucket_count(); ++b)
		{
			size_t n = h.bucket_size(b), m = 0;
			for (counted_set::local_iterator i = h.local_begin(b);
				 i != h.local_end(b); ++i)
				++m;
			CHECK(n == m);
			total += n;
		}
		CHECK(total == h.size());
		// erase(iterator/key/range)
		CHECK(h.erase(123) == 1);
		counted_set::iterator a = h.begin(), b = a;
		for (int i = 0; i < 5 && b != h.end(); ++i)
			++b;
		h.erase(a, b);
		CHECK(h.size() == 194);
		h.erase(h.begin());
		CHECK(h.size() == 193);
		h.clear();
		CHECK(h.empty() && h.begin() == h.end());
	}
	CHECK(alloc_stats::allocs == alloc_stats::deallocs);

	// 2. multi（cache hash）：等值连续区间、count、equal_range、erase(key)。
	{
		cached_multi m;
		for (int i = 0; i < 30; ++i)
			m.insert_equal(i % 5);
		CHECK(m.size() == 30 && m.count(0) == 6 && m.count(9) == 0);
		pair<cached_multi::iterator, cached_multi::iterator> r = m.equal_range(2);
		int n = 0;
		for (cached_multi::iterator i = r.first; i != r.second; ++i)
		{
			CHECK(*i == 2);
			++n;
		}
		CHECK(n == 6);
		CHECK(m.erase(2) == 6 && m.size() == 24 && m.count(2) == 0);
		CHECK(m.erase(0) == 6 && m.size() == 18);
	}

	// 3. map 形态 + emplace 0/1/2/8 元 + copy/assign/swap。
	{
		plain_map m;
		CHECK(m.emplace(1, 10).second && m.find(1)->second == 10);
		CHECK(!m.emplace(1, 11).second);
		CHECK(m.emplace(2, 20).second);
		plain_map c(m);
		plain_map d;
		d = c;
		d.swap(c);
		CHECK(d.size() == 2 && c.size() == 2);
		c.clear();
		CHECK(c.empty());

		multiarg_table t;
		CHECK(t.emplace().second);
		CHECK(t.emplace(1).second);
		CHECK(t.emplace(2, 3).second);
		CHECK(t.emplace(4, 5, 6, 7, 8, 9, 10, 11).second);
		CHECK(t.size() == 4);
		CHECK(t.emplace(4).second == false);
	}

	// 4. 节点构造异常安全：size 不变、无泄漏。
	{
		throw_table t;
		throwing_value v(1);
		t.insert(v);
		CHECK(t.size() == 1);
		throwing_value::throw_countdown = 0;
		bool threw = false;
		try
		{
			throwing_value v2(2);
			t.insert(v2);
		}
		catch (...)
		{
			threw = true;
		}
		CHECK(threw && t.size() == 1);
		CHECK(throwing_value::alive == 2); // v + 节点内副本
	}
	CHECK(throwing_value::alive == 0);

	if (g_fails != 0)
	{
		std::printf("container_hashtable_test: %d failure(s)\n", g_fails);
		return 1;
	}
	std::printf("container_hashtable_test OK\n");
	return 0;
}
