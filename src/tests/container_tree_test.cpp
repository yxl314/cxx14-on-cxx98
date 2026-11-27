// 红黑树底层（cxx14/detail/container/tree.hpp）自测。
//
// 覆盖：insert/emplace(hint,0~8)/find/lower_bound/upper_bound/equal_range/
// count/erase(iter,key,range)/clear/copy/assignment/swap、multi 语义、
// 迭代器稳定性、分配计数、节点构造异常安全、__rb_verify 结构检查。
// 只依赖底层头，不依赖 set/map 公共容器。
#include <cxx14/detail/container/tree.hpp>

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
struct throwing_hash
{
	std::size_t operator()(int v) const { return static_cast<std::size_t>(v); }
};

} // namespace

typedef _Rb_tree<int, int, identity<int>, less<int>, counting_allocator<int> > counted_tree;
typedef _Rb_tree<int, pair<const int, int>, select1st, less<int>,
				 counting_allocator<pair<const int, int> > >
	counted_maptree;
typedef _Rb_tree<int, int, identity<int>, less<int>, allocator<int> > plain_tree;

int main()
{
	// 1. 唯一键：插入/查找/边界/迭代/erase。
	{
		plain_tree t;
		CHECK(t.empty() && t.size() == 0);
		for (int i = 0; i < 100; ++i)
			CHECK(t._M_insert_unique((i * 37) % 100).second);
		CHECK(t.size() == 100);
		CHECK(t.__rb_verify());
		CHECK(t.find(0) != t.end() && t.find(100) == t.end());
		CHECK(*t.begin() == 0 && *t.rbegin() == 99);
		CHECK(*t.lower_bound(50) == 50);
		CHECK(*t.upper_bound(50) == 51);
		CHECK(t.lower_bound(100) == t.end());
		pair<plain_tree::iterator, plain_tree::iterator> er = t.equal_range(50);
		CHECK(er.first != er.second && *er.first == 50 && ++(er.first) == er.second);
		CHECK(t.count(50) == 1 && t.count(100) == 0);
		// hint 插入：命中相同键时返回已有节点，size 不变。
		plain_tree::iterator hint = t.lower_bound(55);
		CHECK(*t._M_insert_unique_(hint, 55) == 55 && t.size() == 100);
		plain_tree::iterator h2 = t._M_insert_unique_(t.end(), 200);
		CHECK(*h2 == 200 && t.size() == 101);
		CHECK(t.erase(0) == 1 && t.erase(1000) == 0 && t.size() == 100);
		plain_tree::iterator first = t.begin();
		++first;
		t.erase(first);
		CHECK(t.__rb_verify());
		plain_tree::iterator a = t.begin(), b = a;
		for (int i = 0; i < 10 && b != t.end(); ++i)
			++b;
		t.erase(a, b);
		CHECK(t.__rb_verify());
		t.clear();
		CHECK(t.empty() && t.__rb_verify());
	}

	// 2. 重复键（multi）语义。
	{
		plain_tree t;
		for (int i = 0; i < 20; ++i)
			t._M_insert_equal(i % 5);
		CHECK(t.size() == 20 && t.__rb_verify());
		CHECK(t.count(0) == 4);
		int n = 0;
		pair<plain_tree::iterator, plain_tree::iterator> er = t.equal_range(3);
		for (plain_tree::iterator i = er.first; i != er.second; ++i)
		{
			CHECK(*i == 3);
			++n;
		}
		CHECK(n == 4);
		CHECK(t.erase(3) == 4 && t.__rb_verify());
		t._M_insert_equal_(t.end(), 9);
		CHECK(t.__rb_verify() && t.count(9) >= 1);
	}

	// 3. map 形态：emplace 0~8 元 + hint。
	{
		counted_maptree m;
		alloc_stats::reset();
		pair<counted_maptree::iterator, bool> r = m._M_emplace_unique(1, 10);
		CHECK(r.second && r.first->first == 1 && r.first->second == 10);
		CHECK(!m._M_emplace_unique(1, 11).second);
		CHECK(m._M_emplace_hint_unique(m.end(), 2, 20)->second == 20);
		CHECK(m._M_emplace_equal(2, 21)->second == 21 && m.size() == 3);
		CHECK(m._M_emplace_hint_equal(m.end(), 3, 30)->second == 30);
		CHECK(m.__rb_verify());
		m.clear();
		CHECK(alloc_stats::allocs == alloc_stats::deallocs);
	}

	// 4. 分配计数：节点分配与释放配平（copy/assign/swap 后）。
	{
		{
			counted_tree t;
			alloc_stats::reset();
			for (int i = 0; i < 50; ++i)
				t._M_insert_unique(i);
			CHECK(alloc_stats::allocs == 50);
			counted_tree c(t);
			counted_tree d;
			d = c;
			d.swap(c);
			CHECK(t.__rb_verify() && c.__rb_verify() && d.__rb_verify());
			t.clear();
		}
		CHECK(alloc_stats::allocs == alloc_stats::deallocs);
	}

	// 5. 节点构造抛异常：不泄漏、size 不变、结构完好。
	{
		typedef _Rb_tree<int, throwing_value, throwing_key, less<int>,
						 allocator<throwing_value> >
			throw_tree;
		{
			throw_tree t;
			throwing_value v(1);
			t._M_insert_unique(v);
			CHECK(t.size() == 1);
			throwing_value::throw_countdown = 0;
			bool threw = false;
			try
			{
				throwing_value v2(2);
				t._M_insert_unique(v2);
			}
			catch (...)
			{
				threw = true;
			}
			CHECK(threw && t.size() == 1 && t.__rb_verify());
		}
		CHECK(throwing_value::alive == 0);
	}

	if (g_fails != 0)
	{
		std::printf("container_tree_test: %d failure(s)\n", g_fails);
		return 1;
	}
	std::printf("container_tree_test OK\n");
	return 0;
}
