// ===========================================================================
// container_unordered_multimap_test.cpp —— cxx14::unordered_multimap 自测
// （GCC 6.4 bits/unordered_map.h 的 unordered_multimap 段 C++98 改造版，
//   底层 _Hashtable + multi traits）
//
// 覆盖：
//   1. 类型别名 / 默认构造 / empty/size/max_size
//   2. 构造族（n/hf/eq/a、range、copy、copy+alloc、tag 移动、allocator 形态）
//      与赋值；range/copy 构造必须保留等价键
//   3. insert（value/hint/range/tag）的多键语义（同一 key 可重复）
//   4. emplace 0~8 / emplace_hint（返回 iterator）
//   5. erase（pos/range/key：key 删除全部等价元素）、clear、swap、==/!=
//   6. 迭代器：begin/end/cbegin/cend、find/count/equal_range
//   7. bucket 接口：bucket_count/bucket/bucket_size/local begin/end
//   8. load_factor/max_load_factor/rehash/reserve 语义与不变量
//   9. 有状态哈希器/相等谓词（hash_function/key_eq 保留状态）
//  10. std::string 键/值（std 类型参与的 ADL 回归：__addressof 历史缺陷）
//  11. 分配计数（alloc == dealloc）
// ===========================================================================
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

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

// 有状态哈希器：hash_function() 应原样保留。
struct IdHash
{
  int id;
  IdHash(int i = 0) : id(i) {}
  std::size_t operator()(int x) const
  {
    return static_cast<std::size_t>(x) * 31u + static_cast<std::size_t>(id);
  }
};

struct ModEq
{
  int id;
  ModEq(int i = 0) : id(i) {}
  bool operator()(int a, int b) const { return a == b; }
};

// 分配计数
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

// emplace 0~8 元探针：各元数构造后 mapped 值可验证
struct Probe
{
  int sum;
  Probe() : sum(0) {}
  Probe(int a) : sum(a) {}
  Probe(int a, int b) : sum(a + b) {}
  Probe(int a, int b, int c) : sum(a + b + c) {}
  Probe(int a, int b, int c, int d) : sum(a + b + c + d) {}
  Probe(int a, int b, int c, int d, int e) : sum(a + b + c + d + e) {}
  Probe(int a, int b, int c, int d, int e, int f) : sum(a + b + c + d + e + f) {}
  Probe(int a, int b, int c, int d, int e, int f, int g)
    : sum(a + b + c + d + e + f + g) {}
};

template <class M>
std::size_t count_key(const M& m, const typename M::key_type& k)
{
  std::size_t n = 0;
  typedef typename M::const_iterator It;
  cxx14::pair<It, It> r = m.equal_range(k);
  for (It i = r.first; i != r.second; ++i)
    ++n;
  return n;
}

} // namespace

int main()
{
  // 1. 类型别名与基本容量
  {
    typedef cxx14::unordered_multimap<int, int> M;
    M m;
    CHECK(m.empty());
    CHECK(m.size() == 0);
    CHECK(m.max_size() > 0);
    CHECK(m.begin() == m.end());
    CHECK(m.cbegin() == m.cend());
    static_cast<void>(sizeof(M::key_type));
    static_cast<void>(sizeof(M::mapped_type));
    static_cast<void>(sizeof(M::value_type));
    static_cast<void>(sizeof(M::hasher));
    static_cast<void>(sizeof(M::key_equal));
    static_cast<void>(sizeof(M::allocator_type));
    static_cast<void>(sizeof(M::pointer));
    static_cast<void>(sizeof(M::const_pointer));
    static_cast<void>(sizeof(M::reference));
    static_cast<void>(sizeof(M::const_reference));
    static_cast<void>(sizeof(M::iterator));
    static_cast<void>(sizeof(M::const_iterator));
    static_cast<void>(sizeof(M::local_iterator));
    static_cast<void>(sizeof(M::const_local_iterator));
    static_cast<void>(sizeof(M::size_type));
    static_cast<void>(sizeof(M::difference_type));
  }

  // 2. 构造族与赋值
  {
    typedef cxx14::unordered_multimap<int, int> M;
    typedef M::value_type value_type;
    // 用普通数组而不是 std::vector：pair<const K, V> 的 first 是 const
    // （不可赋值），GCC 4.4.7 的 vector 扩容/插入路径要求可赋值会编译失败。
    const value_type arr[4] = {
      value_type(1, 10), value_type(1, 11),
      value_type(2, 20), value_type(1, 12)};
    const value_type* arr_end = arr + 4;

    M a(arr, arr_end);
    CHECK(a.size() == 4);
    CHECK(a.count(1) == 3);

    M b(a); // copy：保留等价键
    CHECK(b.size() == 4 && b.count(1) == 3);

    M c(8); // bucket 数构造
    CHECK(c.empty());

    M d(8, cxx14::hash<int>(), cxx14::detail::container::equal_to<int>());
    CHECK(d.empty());

    M e(4, cxx14::hash<int>(), cxx14::detail::container::equal_to<int>(),
        M::allocator_type());
    CHECK(e.empty());

    M f(arr, arr + 4, 8, cxx14::hash<int>(),
        cxx14::detail::container::equal_to<int>(), M::allocator_type());
    CHECK(f.size() == 4);

    M g((M::allocator_type()));
    CHECK(g.empty());

    M h(a, M::allocator_type()); // copy + alloc：保留等价键
    CHECK(h.size() == 4 && h.count(1) == 3);

    M i(cxx14::move(a)); // tag 移动
    CHECK(i.size() == 4 && a.empty());

    M j(arr, arr + 4, 8, M::allocator_type());
    CHECK(j.size() == 4);
    M k(arr, arr + 4, 8, cxx14::hash<int>(), M::allocator_type());
    CHECK(k.size() == 4);

    M l(cxx14::move(j), M::allocator_type());
    CHECK(l.size() == 4 && j.empty());

    cxx14::unordered_multimap<int, int> asg;
    asg = l;
    CHECK(asg.size() == 4);
    cxx14::unordered_multimap<int, int> asg2;
    asg2 = cxx14::move(asg);
    CHECK(asg2.size() == 4 && asg.empty());
    static_cast<void>(asg2.get_allocator());
  }

  // 3. insert 多键语义
  {
    cxx14::unordered_multimap<int, int> m;
    cxx14::unordered_multimap<int, int>::iterator it
      = m.insert(cxx14::pair<const int, int>(5, 50));
    CHECK(it->first == 5 && it->second == 50);
    m.insert(cxx14::pair<const int, int>(5, 51));
    m.insert(cxx14::pair<const int, int>(5, 52));
    CHECK(m.size() == 3 && m.count(5) == 3);

    m.insert(m.cbegin(), cxx14::pair<const int, int>(5, 53)); // hint 也插入
    CHECK(m.size() == 4 && m.count(5) == 4);

    cxx14::pair<const int, int> v(6, 60);
    m.insert(cxx14::move(v)); // tag 载体
    CHECK(m.count(6) == 1);

    // 普通数组：GCC 4.4.7 的 std::vector<pair<const K,V>>::push_back 实例化
    // 会要求可赋值，而 first 是 const（不可赋值）。
    const cxx14::pair<const int, int> av2[2] = {
      cxx14::pair<const int, int>(7, 70),
      cxx14::pair<const int, int>(7, 71)};
    m.insert(av2, av2 + 2); // range insert 必须保留重复键
    CHECK(m.count(7) == 2 && m.size() == 7);
  }

  // 4. emplace 0~8 / emplace_hint（mapped_type 用可多参构造的类）
  {
    typedef cxx14::unordered_multimap<int, Probe> M;
    M m;
    m.emplace(); // 0 元：键/值值初始化
    CHECK(m.size() == 1 && m.find(0)->second.sum == 0);
    m.emplace(2, 20); // 2 元：mapped = Probe(20)
    CHECK(m.find(2)->second.sum == 20);
    m.emplace(3, 30, 31); // 3 元：mapped = Probe(30, 31)
    CHECK(m.find(3)->second.sum == 61);
    m.emplace(4, 40, 41, 42);
    CHECK(m.find(4)->second.sum == 123);
    m.emplace(5, 50, 51, 52, 53);
    CHECK(m.find(5)->second.sum == 206);
    m.emplace(6, 60, 61, 62, 63, 64);
    CHECK(m.find(6)->second.sum == 310);
    m.emplace(7, 70, 71, 72, 73, 74, 75);
    CHECK(m.find(7)->second.sum == 435);
    m.emplace(8, 80, 81, 82, 83, 84, 85, 86);
    CHECK(m.find(8)->second.sum == 581);

    M::iterator h = m.emplace_hint(m.cbegin(), 9, 90, 91, 92);
    CHECK(h->first == 9 && h->second.sum == 273);
    M::iterator h0 = m.emplace_hint(m.cbegin());
    static_cast<void>(h0);
    CHECK(m.size() == 10);
  }

  // 5. erase/clear/swap/==
  {
    cxx14::unordered_multimap<int, int> a;
    for (int i = 0; i < 3; ++i)
      a.insert(cxx14::pair<const int, int>(1, i));
    a.insert(cxx14::pair<const int, int>(2, 20));

    cxx14::unordered_multimap<int, int>::iterator pos = a.find(2);
    cxx14::unordered_multimap<int, int>::iterator nxt = a.erase(pos);
    static_cast<void>(nxt);
    CHECK(a.count(2) == 0 && a.size() == 3);

    CHECK(a.erase(1) == 3); // 删除全部等价键
    CHECK(a.empty());

    cxx14::unordered_multimap<int, int> b;
    b.insert(cxx14::pair<const int, int>(1, 1));
    b.insert(cxx14::pair<const int, int>(2, 2));
    cxx14::unordered_multimap<int, int>::iterator e = b.erase(b.begin(), b.end());
    CHECK(e == b.end() && b.empty());

    cxx14::unordered_multimap<int, int> c;
    c.insert(cxx14::pair<const int, int>(1, 1));
    c.insert(cxx14::pair<const int, int>(1, 2));
    cxx14::unordered_multimap<int, int> d;
    d.insert(cxx14::pair<const int, int>(9, 9));
    d.swap(c);
    CHECK(d.size() == 2 && c.size() == 1);
    cxx14::swap(c, d);
    CHECK(c.size() == 2 && d.size() == 1);

    CHECK((b == cxx14::unordered_multimap<int, int>()));
    c.clear();
    CHECK(c.empty());
    c.insert(cxx14::pair<const int, int>(3, 3));
    CHECK(!(b == c));
  }

  // 6. find/count/equal_range（多键）
  {
    cxx14::unordered_multimap<int, int> m;
    for (int i = 0; i < 5; ++i)
      m.insert(cxx14::pair<const int, int>(42, i));
    m.insert(cxx14::pair<const int, int>(7, 70));
    CHECK(m.count(42) == 5);
    CHECK(m.count(7) == 1);
    CHECK(m.count(8) == 0);
    CHECK(count_key(m, 42) == 5);
    const cxx14::unordered_multimap<int, int>& cm = m;
    CHECK(cm.find(7) != cm.end());
    CHECK(cm.find(8) == cm.end());
    CHECK(count_key(cm, 42) == 5);
  }

  // 7. bucket 接口
  {
    cxx14::unordered_multimap<int, int> m;
    for (int i = 0; i < 100; ++i)
      m.insert(cxx14::pair<const int, int>(i, i));
    CHECK(m.bucket_count() > 0);
    CHECK(m.max_bucket_count() > 0);
    std::size_t total = 0;
    for (std::size_t b = 0; b < m.bucket_count(); ++b)
      total += m.bucket_size(b);
    CHECK(total == m.size());
    std::size_t bk = m.bucket(42);
    CHECK(bk < m.bucket_count());
    cxx14::unordered_multimap<int, int>::local_iterator li = m.begin(bk);
    std::size_t n = 0;
    for (; li != m.end(bk); ++li)
      ++n;
    CHECK(n == m.bucket_size(bk));
    const cxx14::unordered_multimap<int, int>& cm = m;
    static_cast<void>(cm.begin(bk));
    static_cast<void>(cm.end(bk));
    static_cast<void>(cm.cbegin(bk));
    static_cast<void>(cm.cend(bk));
  }

  // 8. hash 策略
  {
    cxx14::unordered_multimap<int, int> m;
    m.max_load_factor(0.7f);
    CHECK(m.max_load_factor() > 0.69f && m.max_load_factor() < 0.71f);
    for (int i = 0; i < 200; ++i)
      m.insert(cxx14::pair<const int, int>(i, i));
    CHECK(m.load_factor() <= m.max_load_factor());
    m.rehash(512);
    CHECK(m.bucket_count() >= 512);
    m.reserve(1000);
    CHECK(m.load_factor() <= m.max_load_factor());
    CHECK(m.count(123) == 1);
  }

  // 9. 有状态哈希器/相等谓词
  {
    typedef cxx14::unordered_multimap<int, int, IdHash, ModEq> M;
    M m(16, IdHash(9), ModEq(3));
    m.insert(cxx14::pair<const int, int>(1, 1));
    m.insert(cxx14::pair<const int, int>(1, 2));
    CHECK(m.hash_function().id == 9);
    CHECK(m.key_eq().id == 3);
    CHECK(m.count(1) == 2);

    M n(16, IdHash(1), ModEq(1));
    n.swap(m);
    CHECK(n.hash_function().id == 9 && m.hash_function().id == 1);
    CHECK(m.count(1) == 0 && n.count(1) == 2);
  }

  // 10. std::string 键/值（ADL 回归：__addressof 二义曾导致无法编译）
  {
    cxx14::unordered_multimap<std::string, std::string> m;
    m.insert(cxx14::make_pair(std::string("k"), std::string("a")));
    m.insert(cxx14::make_pair(std::string("k"), std::string("b")));
    m.insert(cxx14::make_pair(std::string("x"), std::string("c")));
    CHECK(m.size() == 3 && m.count(std::string("k")) == 2);
    CHECK(m.find(std::string("x"))->second == std::string("c"));
    cxx14::unordered_multimap<std::string, std::string> n(m);
    CHECK(n == m);
    n.emplace(std::string("y"), std::string("d"));
    CHECK(n.count(std::string("y")) == 1);
    // 值类型含 std 类型的 emplace 2 元路径
    m.emplace(std::string("z"), std::string("e"));
    CHECK(m.count(std::string("z")) == 1);
  }

  // 11. 分配计数
  {
    typedef cxx14::unordered_multimap<
      int, int, cxx14::hash<int>, cxx14::detail::container::equal_to<int>,
      CountingAlloc<cxx14::pair<const int, int> > > M;
    g_allocs = g_deallocs = 0;
    {
      M m;
      for (int i = 0; i < 50; ++i)
        m.insert(cxx14::pair<const int, int>(i % 7, i));
      M n(m);
      static_cast<void>(n);
    }
    CHECK(g_allocs == g_deallocs);
  }

  std::printf(g_fails == 0 ? "container_unordered_multimap_test: PASS\n"
                           : "container_unordered_multimap_test: %d FAILURES\n",
              g_fails);
  return g_fails == 0 ? 0 : 1;
}
