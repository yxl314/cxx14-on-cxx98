// ===========================================================================
// container_unordered_multiset_test.cpp —— cxx14::unordered_multiset 自测
// （GCC 6.4 bits/unordered_set.h 的 unordered_multiset 段 C++98 改造版，
//   底层 _Hashtable + multi traits）
//
// 覆盖：
//   1. 类型别名 / 默认构造 / empty/size/max_size
//   2. 构造族（n/hf/eq/a、range、copy、copy+alloc、tag 移动、allocator 形态）
//      与赋值；range/copy 构造必须保留等价键
//   3. insert（value/hint/range/tag）的多键语义
//   4. emplace 0~8 / emplace_hint（返回 iterator）
//   5. erase（pos/range/key：key 删除全部等价元素）、clear、swap、==/!=
//   6. 迭代器：begin/end/cbegin/cend、find/count/equal_range
//   7. bucket 接口 / hash 策略
//   8. 有状态哈希器/相等谓词
//   9. std::string 键（std 类型参与的 ADL 回归）
//  10. 分配计数（alloc == dealloc）
// ===========================================================================
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <cstdio>
#include <string>

static int g_fails = 0;

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL line %d: %s\n", __LINE__, #cond);                  \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)

namespace
{

struct IdHash
{
  int id;
  IdHash(int i = 0) : id(i) {}
  std::size_t operator()(int x) const
  {
    return static_cast<std::size_t>(x) * 17u + static_cast<std::size_t>(id);
  }
};

struct ModEq
{
  int id;
  ModEq(int i = 0) : id(i) {}
  bool operator()(int a, int b) const { return a == b; }
};

static int g_allocs = 0;
static int g_deallocs = 0;

template <class T>
struct CountingAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <class U>
  struct rebind
  {
    typedef CountingAlloc<U> other;
  };

  CountingAlloc() {}
  template <class U>
  CountingAlloc(const CountingAlloc<U>&) {}

  pointer allocate(size_type n, const void* = 0)
  {
    ++g_allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ++g_deallocs;
    ::operator delete(static_cast<void*>(p));
  }
  size_type max_size() const { return static_cast<size_type>(-1) / sizeof(T); }
};

struct Probe
{
  int sum;
  Probe() : sum(0) {}
  Probe(int a) : sum(a) {}
  Probe(int a, int b) : sum(a + b) {}
  Probe(int a, int b, int c) : sum(a + b + c) {}
  Probe(int a, int b, int c, int d) : sum(a + b + c + d) {}
};

struct ProbeHash
{
  std::size_t operator()(const Probe& p) const
  {
    return static_cast<std::size_t>(p.sum);
  }
};

struct ProbeEq
{
  bool operator()(const Probe& a, const Probe& b) const
  {
    return a.sum == b.sum;
  }
};

} // namespace

int main()
{
  // 1. 类型别名与基本容量
  {
    typedef cxx14::unordered_multiset<int> S;
    S s;
    CHECK(s.empty());
    CHECK(s.size() == 0);
    CHECK(s.max_size() > 0);
    CHECK(s.begin() == s.end() && s.cbegin() == s.cend());
    static_cast<void>(sizeof(S::key_type));
    static_cast<void>(sizeof(S::value_type));
    static_cast<void>(sizeof(S::hasher));
    static_cast<void>(sizeof(S::key_equal));
    static_cast<void>(sizeof(S::allocator_type));
    static_cast<void>(sizeof(S::pointer));
    static_cast<void>(sizeof(S::const_pointer));
    static_cast<void>(sizeof(S::reference));
    static_cast<void>(sizeof(S::const_reference));
    static_cast<void>(sizeof(S::iterator));
    static_cast<void>(sizeof(S::const_iterator));
    static_cast<void>(sizeof(S::local_iterator));
    static_cast<void>(sizeof(S::const_local_iterator));
    static_cast<void>(sizeof(S::size_type));
    static_cast<void>(sizeof(S::difference_type));
  }

  // 2. 构造族与赋值
  {
    int arr[5] = {3, 3, 1, 2, 3};
    cxx14::unordered_multiset<int> a(arr, arr + 5);
    CHECK(a.size() == 5 && a.count(3) == 3);

    cxx14::unordered_multiset<int> b(a);
    CHECK(b.size() == 5 && b.count(3) == 3);

    cxx14::unordered_multiset<int> c(8);
    CHECK(c.empty());

    cxx14::unordered_multiset<int> d(
        8, cxx14::hash<int>(), cxx14::detail::container::equal_to<int>());
    CHECK(d.empty());

    cxx14::unordered_multiset<int> e(
        8, cxx14::hash<int>(), cxx14::detail::container::equal_to<int>(),
        cxx14::unordered_multiset<int>::allocator_type());
    CHECK(e.empty());

    cxx14::unordered_multiset<int> f(
        arr, arr + 5, 8, cxx14::hash<int>(),
        cxx14::detail::container::equal_to<int>(),
        cxx14::unordered_multiset<int>::allocator_type());
    CHECK(f.size() == 5);

    cxx14::unordered_multiset<int> g(
        (cxx14::unordered_multiset<int>::allocator_type()));
    CHECK(g.empty());

    cxx14::unordered_multiset<int> h(
        a, cxx14::unordered_multiset<int>::allocator_type());
    CHECK(h.size() == 5 && h.count(3) == 3);

    cxx14::unordered_multiset<int> i(cxx14::move(a));
    CHECK(i.size() == 5 && a.empty());

    cxx14::unordered_multiset<int> j(
        arr, arr + 5, 8, cxx14::unordered_multiset<int>::allocator_type());
    CHECK(j.size() == 5);
    cxx14::unordered_multiset<int> k(
        arr, arr + 5, 8, cxx14::hash<int>(),
        cxx14::unordered_multiset<int>::allocator_type());
    CHECK(k.size() == 5);
    cxx14::unordered_multiset<int> l(
        cxx14::move(j), cxx14::unordered_multiset<int>::allocator_type());
    CHECK(l.size() == 5 && j.empty());

    cxx14::unordered_multiset<int> asg;
    asg = l;
    CHECK(asg.size() == 5);
    cxx14::unordered_multiset<int> asg2;
    asg2 = cxx14::move(asg);
    CHECK(asg2.size() == 5 && asg.empty());
    static_cast<void>(asg2.get_allocator());
  }

  // 3. insert 多键语义
  {
    cxx14::unordered_multiset<int> s;
    cxx14::unordered_multiset<int>::iterator it = s.insert(5);
    CHECK(*it == 5);
    s.insert(5);
    s.insert(5);
    CHECK(s.size() == 3 && s.count(5) == 3);
    s.insert(s.cbegin(), 5);
    CHECK(s.size() == 4 && s.count(5) == 4);
    int v = 6;
    s.insert(cxx14::move(v));
    CHECK(s.count(6) == 1);
    int arr[2] = {7, 7};
    s.insert(arr, arr + 2);
    CHECK(s.count(7) == 2 && s.size() == 7);
  }

  // 4. emplace 0~8 / emplace_hint
  {
    cxx14::unordered_multiset<int> s;
    s.emplace(); // 0 元：值初始化 0
    CHECK(s.size() == 1 && s.count(0) == 1);
    s.emplace(1);
    s.emplace(2);
    CHECK(s.count(1) == 1 && s.count(2) == 1);
    cxx14::unordered_multiset<int>::iterator h = s.emplace_hint(s.cbegin(), 3);
    CHECK(*h == 3);
    static_cast<void>(s.emplace_hint(s.cbegin()));
    CHECK(s.count(1) == 1);

    // Probe 多态：set 的键即 value_type，多参 emplace 用 value_type 构造实参
    cxx14::unordered_multiset<Probe, ProbeHash, ProbeEq> ps;
    ps.emplace(1, 2);
    CHECK(ps.begin()->sum == 3);
    ps.emplace(1, 2, 3, 4);
    CHECK(ps.size() == 2);
    ps.emplace(3, 4, 5);
    CHECK(ps.size() == 3);
    ps.emplace(1, 2);
    CHECK(ps.count(Probe(1, 2)) == 2);
  }

  // 5. erase/clear/swap/==
  {
    cxx14::unordered_multiset<int> a;
    a.insert(1);
    a.insert(1);
    a.insert(1);
    a.insert(2);
    cxx14::unordered_multiset<int>::iterator pos = a.find(2);
    a.erase(pos);
    CHECK(a.count(2) == 0 && a.size() == 3);
    CHECK(a.erase(1) == 3);
    CHECK(a.empty());

    cxx14::unordered_multiset<int> b;
    b.insert(1);
    b.insert(2);
    cxx14::unordered_multiset<int>::iterator e = b.erase(b.begin(), b.end());
    CHECK(e == b.end() && b.empty());

    cxx14::unordered_multiset<int> c, d;
    c.insert(1);
    c.insert(1);
    d.insert(9);
    d.swap(c);
    CHECK(d.size() == 2 && c.size() == 1);
    cxx14::swap(c, d);
    CHECK(c.size() == 2 && d.size() == 1);
    CHECK(b == cxx14::unordered_multiset<int>());
    c.clear();
    CHECK(c.empty());
    c.insert(1);
    CHECK(!(b == c));
  }

  // 6. find/count/equal_range（多键）
  {
    cxx14::unordered_multiset<int> s;
    for (int i = 0; i < 5; ++i)
      s.insert(42);
    s.insert(7);
    CHECK(s.count(42) == 5 && s.count(7) == 1 && s.count(8) == 0);
    cxx14::pair<cxx14::unordered_multiset<int>::iterator,
                cxx14::unordered_multiset<int>::iterator> r
      = s.equal_range(42);
    std::size_t n = 0;
    for (; r.first != r.second; ++r.first)
      ++n;
    CHECK(n == 5);
    const cxx14::unordered_multiset<int>& cs = s;
    CHECK(cs.find(7) != cs.end() && cs.find(8) == cs.end());
    cxx14::pair<cxx14::unordered_multiset<int>::const_iterator,
                cxx14::unordered_multiset<int>::const_iterator> cr
      = cs.equal_range(42);
    n = 0;
    for (; cr.first != cr.second; ++cr.first)
      ++n;
    CHECK(n == 5);
  }

  // 7. bucket 接口与 hash 策略
  {
    cxx14::unordered_multiset<int> s;
    s.max_load_factor(0.6f);
    for (int i = 0; i < 150; ++i)
      s.insert(i % 37);
    CHECK(s.load_factor() <= s.max_load_factor());
    CHECK(s.bucket_count() > 0 && s.max_bucket_count() > 0);
    std::size_t total = 0;
    for (std::size_t b = 0; b < s.bucket_count(); ++b)
      total += s.bucket_size(b);
    CHECK(total == s.size());
    std::size_t bk = s.bucket(3);
    CHECK(bk < s.bucket_count());
    std::size_t n = 0;
    for (cxx14::unordered_multiset<int>::local_iterator li = s.begin(bk);
         li != s.end(bk); ++li)
      ++n;
    CHECK(n == s.bucket_size(bk));
    s.rehash(256);
    CHECK(s.bucket_count() >= 256);
    s.reserve(500);
    CHECK(s.load_factor() <= s.max_load_factor());
  }

  // 8. 有状态哈希器/相等谓词
  {
    typedef cxx14::unordered_multiset<int, IdHash, ModEq> S;
    S s(16, IdHash(5), ModEq(2));
    s.insert(1);
    s.insert(1);
    CHECK(s.hash_function().id == 5 && s.key_eq().id == 2);
    CHECK(s.count(1) == 2);
    S t(16, IdHash(6), ModEq(6));
    t.swap(s);
    CHECK(t.hash_function().id == 5 && s.hash_function().id == 6);
  }

  // 9. std::string 键（ADL 回归）
  {
    cxx14::unordered_multiset<std::string> s;
    s.insert(std::string("a"));
    s.insert(std::string("a"));
    s.insert(std::string("b"));
    CHECK(s.size() == 3 && s.count(std::string("a")) == 2);
    CHECK(s.find(std::string("b")) != s.end());
    cxx14::unordered_multiset<std::string> t(s);
    CHECK(t == s);
    t.emplace(std::string("a"));
    CHECK(!(t == s));
    std::string arr[2];
    arr[0] = "c";
    arr[1] = "c";
    s.insert(arr, arr + 2);
    CHECK(s.count(std::string("c")) == 2);
  }

  // 10. 分配计数
  {
    typedef cxx14::unordered_multiset<
      int, cxx14::hash<int>, cxx14::detail::container::equal_to<int>,
      CountingAlloc<int> > S;
    g_allocs = g_deallocs = 0;
    {
      S s;
      for (int i = 0; i < 40; ++i)
        s.insert(i % 5);
      S t(s);
      static_cast<void>(t);
    }
    CHECK(g_allocs == g_deallocs);
  }

  std::printf(g_fails == 0 ? "container_unordered_multiset_test: PASS\n"
                           : "container_unordered_multiset_test: %d FAILURES\n",
              g_fails);
  return g_fails == 0 ? 0 : 1;
}
