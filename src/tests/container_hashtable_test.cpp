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

void
check_impl(bool ok, int line, const char *what)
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
  const typename P::first_type &
  operator()(const P &p) const
  {
    return p.first;
  }
};

struct alloc_stats
{
  static long allocs;
  static long deallocs;
  static void
  reset()
  {
    allocs = deallocs = 0;
  }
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
  counting_allocator(const counting_allocator<U> &) throw()
  {
  }

  pointer
  allocate(size_type n, const void * = 0)
  {
    ++alloc_stats::allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void
  deallocate(pointer p, size_type)
  {
    ++alloc_stats::deallocs;
    ::operator delete(p);
  }
  size_type
  max_size() const throw()
  {
    return size_type(-1) / sizeof(T);
  }
};

template <typename T, typename U>
inline bool
operator==(const counting_allocator<T> &, const counting_allocator<U> &)
{
  return true;
}
template <typename T, typename U>
inline bool
operator!=(const counting_allocator<T> &, const counting_allocator<U> &)
{
  return false;
}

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
  const int &
  operator()(const throwing_value &v) const
  {
    return v.v;
  }
};
struct int_hash
{
  std::size_t
  operator()(int v) const
  {
    return static_cast<std::size_t>(v);
  }
};

// 多参数 value（验证 emplace 0/1/2/8 元）。
struct multiarg
{
  int id;
  int a, b, c, d, e, f, g;
  multiarg() : id(0), a(0), b(0), c(0), d(0), e(0), f(0), g(0) {}
  explicit multiarg(int x) : id(x), a(0), b(0), c(0), d(0), e(0), f(0), g(0) {}
  multiarg(int x, int y) : id(x), a(y), b(0), c(0), d(0), e(0), f(0), g(0) {}
  multiarg(int x, int y, int z)
    : id(x), a(y), b(z), c(0), d(0), e(0), f(0), g(0)
  {
  }
  multiarg(int x, int y, int z, int w)
    : id(x), a(y), b(z), c(w), d(0), e(0), f(0), g(0)
  {
  }
  multiarg(int x, int y, int z, int w, int p5)
    : id(x), a(y), b(z), c(w), d(p5), e(0), f(0), g(0)
  {
  }
  multiarg(int x, int y, int z, int w, int p5, int p6)
    : id(x), a(y), b(z), c(w), d(p5), e(p6), f(0), g(0)
  {
  }
  multiarg(int x, int y, int z, int w, int p5, int p6, int p7)
    : id(x), a(y), b(z), c(w), d(p5), e(p6), f(p7), g(0)
  {
  }
  multiarg(int x, int y, int z, int w, int p5, int p6, int p7, int p8)
    : id(x), a(y), b(z), c(w), d(p5), e(p6), f(p7), g(p8)
  {
  }
};
struct multiarg_key
{
  const int &
  operator()(const multiarg &m) const
  {
    return m.id;
  }
};

} // namespace

typedef _Hashtable<int,
                   int,
                   counting_allocator<int>,
                   _Identity<int>,
                   equal_to<int>,
                   cxx14::hash<int>,
                   _Prime_rehash_policy,
                   _Hashtable_traits<false, true, true> >
  counted_set;
typedef _Hashtable<int,
                   int,
                   allocator<int>,
                   _Identity<int>,
                   equal_to<int>,
                   cxx14::hash<int>,
                   _Prime_rehash_policy,
                   _Hashtable_traits<true, true, false> >
  cached_multi;
typedef _Hashtable<int,
                   pair<const int, int>,
                   allocator<pair<const int, int> >,
                   select1st,
                   equal_to<int>,
                   cxx14::hash<int>,
                   _Prime_rehash_policy,
                   _Hashtable_traits<false, false, true> >
  plain_map;
typedef _Hashtable<int,
                   multiarg,
                   allocator<multiarg>,
                   multiarg_key,
                   equal_to<int>,
                   int_hash,
                   _Prime_rehash_policy,
                   _Hashtable_traits<false, false, true> >
  multiarg_table;
typedef _Hashtable<int,
                   throwing_value,
                   allocator<throwing_value>,
                   throwing_key,
                   equal_to<int>,
                   int_hash,
                   _Prime_rehash_policy,
                   _Hashtable_traits<false, false, true> >
  throw_table;
typedef _Hashtable<int,
                   pair<const int, int>,
                   allocator<pair<const int, int> >,
                   _Select1st<pair<const int, int> >,
                   equal_to<int>,
                   cxx14::hash<int>,
                   _Prime_rehash_policy,
                   _Hashtable_traits<false, false, true> >
  plain_map_table;

// task-30 bug4 回归：状态化 hasher / key_equal。
struct state_hash
{
  int state;
  state_hash() : state(0) {}
  explicit state_hash(int s) : state(s) {}
  std::size_t
  operator()(int x) const
  {
    return (std::size_t)(x * 2654435761u + (unsigned)state);
  }
};

struct mod_equal
{
  int mod;
  mod_equal() : mod(1) {}
  explicit mod_equal(int m) : mod(m) {}
  bool
  operator()(int a, int b) const
  {
    return a == b;
  }
};

typedef _Hashtable<int,
                   pair<const int, int>,
                   allocator<pair<const int, int> >,
                   _Select1st<pair<const int, int> >,
                   mod_equal,
                   state_hash,
                   _Prime_rehash_policy,
                   _Hashtable_traits<false, false, true> >
  stateful_map_table;

int
main()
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
    CHECK(h.bucket_count() >= 500
          && h.load_factor() <= h.max_load_factor() + 0.001f);
    // bucket/local iterator 与 size 一致。
    size_t total = 0;
    for (size_t b = 0; b < h.bucket_count(); ++b)
      {
        size_t n = h.bucket_size(b), m = 0;
        for (counted_set::local_iterator i = h.local_begin(b);
             i != h.local_end(b);
             ++i)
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

  // 5. task-30 回归 1：erase 后 bucket 头/前驱更新（旧版 erase bucket 头后
  // 再 insert/find/local 迭代会解引用已释放节点段错误）。
  {
    plain_map_table m;
    for (int i = 0; i < 50; ++i)
      m.insert(pair<const int, int>(i, i));
    for (int i = 0; i < 50; ++i)
      m.erase(i);
    CHECK(m.empty());
    for (int round = 0; round < 5; ++round)
      {
        for (int i = 0; i < 30; ++i)
          m.insert(pair<const int, int>(i, round * 100 + i));
        // 删一批（含 bucket 头候选），再插入/查找/局部遍历。
        for (int i = 0; i < 30; i += 3)
          m.erase(i);
        for (int i = 0; i < 30; ++i)
          CHECK((m.find(i) == m.end()) == (i % 3 == 0));
        for (size_t b = 0; b < m.bucket_count(); ++b)
          for (plain_map_table::local_iterator it = m.local_begin(b);
               it != m.local_end(b);
               ++it)
            CHECK(it->first >= 0);
        m.clear();
      }
    // range erase 后重建。
    for (int i = 0; i < 20; ++i)
      m.insert(pair<const int, int>(i, i));
    m.erase(m.begin(), m.end());
    CHECK(m.empty());
    m.insert(pair<const int, int>(42, 42));
    CHECK(m.find(42) != m.end());
  }

  // 6. task-30 回归 2：const find/equal_range 必须可编译并返回 const_iterator。
  {
    plain_map_table m;
    m.insert(pair<const int, int>(1, 2));
    const plain_map_table &cm = m;
    plain_map_table::const_iterator ci = cm.find(1);
    CHECK(ci != cm.end() && ci->second == 2);
    pair<plain_map_table::const_iterator, plain_map_table::const_iterator> r
      = cm.equal_range(1);
    CHECK(r.first != r.second && r.first->first == 1);
    CHECK(cm.find(999) == cm.end());
  }

  // 7. task-30 回归 3：任意 max_load_factor 下 load_factor <= max_load_factor。
  {
    plain_map_table m;
    for (int pass = 0; pass < 3; ++pass)
      {
        float mlf = (pass == 0) ? 0.5f : (pass == 1 ? 0.25f : 1.5f);
        m.clear();
        m.max_load_factor(mlf);
        for (int i = 0; i < 100; ++i)
          {
            m.insert(pair<const int, int>(i, i));
            CHECK(m.load_factor() <= m.max_load_factor() + 0.0001f);
          }
      }
  }

  // 8. task-30 回归 4：swap 必须一起交换 hasher/key_equal（含状态）。
  {
    stateful_map_table a(
      17, state_hash(1), mod_equal(1), allocator<pair<const int, int> >());
    stateful_map_table b(
      17, state_hash(99), mod_equal(1), allocator<pair<const int, int> >());
    a.insert(pair<const int, int>(1, 10));
    b.insert(pair<const int, int>(2, 20));
    a.swap(b);
    CHECK(a.hash_function().state == 99);
    CHECK(b.hash_function().state == 1);
    CHECK(a.find(2) != a.end() && a.find(2)->second == 20);
    CHECK(b.find(1) != b.end() && b.find(1)->second == 10);
    // copy assignment 也应保留源 hasher 状态（copy-swap 语义）。
    stateful_map_table c(
      17, state_hash(7), mod_equal(1), allocator<pair<const int, int> >());
    c = a;
    CHECK(c.hash_function().state == 99 && c.find(2) != c.end());
  }

  // 9. task-30 回归 5：带 bucket hint 的构造不再读未初始化 rehash policy
  // （valgrind 门禁覆盖；此处断言可正常构造并插入）。
  {
    plain_map_table m(37);
    CHECK(m.bucket_count() >= 37);
    m.insert(pair<const int, int>(1, 1));
    CHECK(m.find(1) != m.end());
  }

  if (g_fails != 0)
    {
      std::printf("container_hashtable_test: %d failure(s)\n", g_fails);
      return 1;
    }
  std::printf("container_hashtable_test OK\n");
  return 0;
}
