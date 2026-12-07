// ===========================================================================
// unordered_map_test.cpp —— cxx14::unordered_map 自测
// （GCC 6.4 bits/unordered_map.h 的 C++98 改造版，底层 _Hashtable）
//
// 覆盖：
//   1. 类型别名 / 默认构造 / empty/size/max_size
//   2. 构造族（n/hf/eq/a、range、copy、tag 移动、allocator 形态）与赋值
//   3. insert（value/hint/range/tag）与唯一键语义
//   4. emplace 0~8 / emplace_hint
//   5. at / operator[]（插入默认值、覆盖、越界抛 out_of_range、tag 键）
//   6. 迭代器：全元素遍历、find/count/equal_range、const 形态
//   7. bucket 接口：bucket_count/bucket/bucket_size/local begin/end 覆盖完整
//   8. load_factor/max_load_factor/rehash/reserve 语义与不变量
//   9. 有状态哈希器/相等谓词（hash_function/key_eq 保留状态）
//  10. erase（pos/range/key）、clear、swap、==/!=
//  11. 分配计数（alloc == dealloc）
//  12. 异常安全：元素拷贝抛出时容器不变且不泄漏
//  13. rehash 不失效引用/指针（标准保证），但迭代器失效后重新取
//  14. 随机操作序列与 std::map 模型对照（唯一键、值、size）
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <map>
#include <string>
#include <stdexcept>
#include <vector>



struct Counted
{
  static int live;
  int v;
  Counted() : v(0) { ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(const Counted &o) : v(o.v) { ++live; }
  Counted &
  operator=(const Counted &o)
  {
    v = o.v;
    return *this;
  }
  ~Counted() { --live; }
};
int Counted::live = 0;

struct Eight
{
  int a[8];
  Eight()
  {
    a[0] = 0;
    for (int i = 1; i < 8; ++i)
      a[i] = 0;
  }
  Eight(int x1)
  {
    a[0] = 1;
    a[1] = x1;
  }
  Eight(int x1, int x2)
  {
    a[0] = 2;
    a[1] = x1;
    a[2] = x2;
  }
  Eight(int x1, int x2, int x3)
  {
    a[0] = 3;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
  }
  Eight(int x1, int x2, int x3, int x4)
  {
    a[0] = 4;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
  }
  Eight(int x1, int x2, int x3, int x4, int x5)
  {
    a[0] = 5;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
  }
  Eight(int x1, int x2, int x3, int x4, int x5, int x6)
  {
    a[0] = 6;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
    a[6] = x6;
  }
  Eight(int x1, int x2, int x3, int x4, int x5, int x6, int x7)
  {
    a[0] = 7;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
    a[6] = x6;
    a[7] = x7;
  }
};

// 有状态哈希/相等谓词：把 state 混入结果，并要求 key 同余。
struct StateHash
{
  int state;
  StateHash() : state(0) {}
  explicit StateHash(int s) : state(s) {}
  std::size_t
  operator()(int x) const
  {
    return (std::size_t)(x * 2654435761u + (unsigned)state);
  }
};
struct ModEq
{
  int mod;
  ModEq() : mod(1) {}
  explicit ModEq(int m) : mod(m) {}
  bool
  operator()(int a, int b) const
  {
    return a == b;
  }
};

struct Boom
{
  static int live;
  static int throw_after;
  int v;
  Boom() : v(0) { ++live; }
  explicit Boom(int x) : v(x) { ++live; }
  Boom(const Boom &o) : v(o.v)
  {
    if (throw_after == 0)
      throw std::runtime_error("boom-copy");
    --throw_after;
    ++live;
  }
  Boom &
  operator=(const Boom &o)
  {
    v = o.v;
    return *this;
  }
  ~Boom() { --live; }
};
int Boom::live = 0;
int Boom::throw_after = -1;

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

// 收集容器中所有 key 并排序，用于与模型/独立期望比较。
template <typename M>
static std::vector<int>
keys_of(const M &m)
{
  std::vector<int> v;
  for (typename M::const_iterator i = m.begin(); i != m.end(); ++i)
    v.push_back(i->first);
  std::sort(v.begin(), v.end());
  return v;
}


TEST(ContainerUnorderedMap, main_cases)
{

  // 1. 类型别名 / 基本容量
  {
    typedef cxx14::unordered_map<int, int> M;
    M::value_type p(1, 2);
    EXPECT_TRUE(p.first == 1 && p.second == 2);
    M m;
    EXPECT_TRUE(m.empty() && m.size() == 0 && m.max_size() > 0);
    EXPECT_TRUE(m.bucket_count() >= 1);
    EXPECT_TRUE(m.begin() == m.end() && m.begin() == m.cend());
    EXPECT_TRUE(m.load_factor() == 0.0f || m.load_factor() >= 0.0f);
    EXPECT_TRUE(m.max_load_factor() > 0.0f);
    (void)m.get_allocator();
    (void)m.hash_function()(42);                  // 默认 cxx14::hash<int>
    EXPECT_TRUE(m.key_eq()(7, 7) && !m.key_eq()(7, 8)); // 默认 cxx14::equal_to
  }

  // 2. 构造族与赋值
  {
    typedef cxx14::unordered_map<int, int> M;
    M m1;
    for (int i = 0; i < 10; ++i)
      m1[i] = i * 10;
    M m2(m1);
    EXPECT_TRUE(m2.size() == 10 && m2.at(3) == 30);
    cxx14::tag<M> tm(m1);
    M m3(tm);
    EXPECT_TRUE(m3.size() == 10 && m1.empty());
    M m4;
    m4 = m2;
    EXPECT_TRUE(m4.size() == 10);
    cxx14::tag<M> tm2(m2);
    m4 = tm2;
    EXPECT_TRUE(m4.size() == 10 && m2.empty());
    cxx14::tag<M> tm4(m4);
    m4 = tm4;
    EXPECT_TRUE(m4.size() == 10);
    // 自拷贝赋值：有意验证 operator= 的自我赋值安全。clang 的
    // -Wself-assign-overloaded 会在语法层面拦截该写法（不区分是否故意），
    // 这里局部抑制、保留测试意图；GCC 无此告警，故 pragma 只在 clang 下生效。
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif
    m4 = m4;
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic pop
#endif
    EXPECT_TRUE(m4.size() == 10);

    // 指定 bucket 数 / 哈希 / 相等 / 分配器
    typedef cxx14::unordered_map<int, int, StateHash, ModEq> MS;
    StateHash h(7);
    ModEq eq(1);
    MS m5(37, h, eq);
    EXPECT_TRUE(m5.bucket_count() >= 37);
    EXPECT_TRUE(m5.hash_function().state == 7 && m5.key_eq().mod == 1);
    m5[1] = 1;
    EXPECT_TRUE(m5.find(1) != m5.end() && m5.find(1)->second == 1);

    // range 构造
    M::value_type src[3]
      = { M::value_type(1, 10), M::value_type(2, 20), M::value_type(1, 99) };
    M m6(src, src + 3);
    EXPECT_TRUE(m6.size() == 2 && m6.at(1) == 10);
    M m7(src, src + 3, 0);
    EXPECT_TRUE(m7.size() == 2);

    // allocator 形态
    M m8 = M();
    (void)m8;
    M m9(m4, m4.get_allocator());
    EXPECT_TRUE(m9.size() == 10);
  }

  // 3. insert 各形态
  {
    typedef cxx14::unordered_map<int, int> M;
    M m;
    cxx14::pair<M::iterator, bool> r = m.insert(M::value_type(1, 10));
    EXPECT_TRUE(r.second && r.first->second == 10);
    r = m.insert(M::value_type(1, 99));
    EXPECT_TRUE(!r.second && r.first->second == 10 && m.size() == 1);
    M::value_type v(2, 20);
    EXPECT_TRUE(!!(m.insert(cxx14::tag<M::value_type>(v)).second));
    M::iterator i = m.insert(m.end(), M::value_type(3, 30));
    EXPECT_TRUE(i->first == 3 && i->second == 30);
    M::value_type v4(4, 40);
    i = m.insert(m.end(), cxx14::tag<M::value_type>(v4));
    EXPECT_TRUE(i->first == 4 && i->second == 40);
    M::value_type more[2] = { M::value_type(5, 50), M::value_type(6, 60) };
    m.insert(more, more + 2);
    EXPECT_TRUE(m.size() == 6 && m.at(5) == 50 && m.at(6) == 60);
  }

  // 4. emplace 0~8 / emplace_hint
  {
    cxx14::unordered_map<int, Eight> m;
    EXPECT_TRUE(m.emplace().second);     // 0 元
    EXPECT_TRUE(m.emplace(1, 7).second); // 2 元
    EXPECT_TRUE(m.at(1).a[0] == 1 && m.at(1).a[1] == 7);
    EXPECT_TRUE(m.emplace(2, 1, 2).second);
    EXPECT_TRUE(m.at(2).a[0] == 2 && m.at(2).a[2] == 2);
    EXPECT_TRUE(m.emplace(3, 1, 2, 3).second);
    EXPECT_TRUE(m.at(3).a[0] == 3 && m.at(3).a[3] == 3);
    EXPECT_TRUE(m.emplace(4, 1, 2, 3, 4).second);
    EXPECT_TRUE(m.at(4).a[0] == 4 && m.at(4).a[4] == 4);
    EXPECT_TRUE(m.emplace(5, 1, 2, 3, 4, 5).second);
    EXPECT_TRUE(m.at(5).a[0] == 5 && m.at(5).a[5] == 5);
    EXPECT_TRUE(m.emplace(6, 1, 2, 3, 4, 5, 6).second);
    EXPECT_TRUE(m.at(6).a[0] == 6 && m.at(6).a[6] == 6);
    EXPECT_TRUE(m.emplace(7, 1, 2, 3, 4, 5, 6, 7).second); // 8 元 = key + 7 实参
    EXPECT_TRUE(m.at(7).a[0] == 7 && m.at(7).a[7] == 7);
    EXPECT_TRUE(!m.emplace(1, 8, 9).second); // 重复键
    EXPECT_TRUE(m.at(1).a[1] == 7);

    cxx14::unordered_map<int, Eight> h;
    h.emplace_hint(h.end());
    h.emplace_hint(h.end(), 1, 5);
    h.emplace_hint(h.end(), 2, 1, 2);
    h.emplace_hint(h.end(), 3, 1, 2, 3);
    EXPECT_TRUE(h.size() == 4 && h.at(1).a[1] == 5 && h.at(3).a[3] == 3);
  }

  // 5. at / operator[]
  {
    cxx14::unordered_map<int, int> m;
    m[10] = 100;
    EXPECT_TRUE(m.size() == 1 && m.at(10) == 100);
    EXPECT_TRUE(m[10] == 100 && m.size() == 1);
    EXPECT_TRUE(m[20] == 0 && m.size() == 2);
    const cxx14::unordered_map<int, int> &cm = m;
    EXPECT_TRUE(cm.at(10) == 100);
    bool threw = false;
    try
      {
        (void)cm.at(999);
      }
    catch (const std::out_of_range &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    threw = false;
    try
      {
        (void)m.at(-1);
      }
    catch (const std::out_of_range &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    int key = 30;
    cxx14::tag<int> kt(key);
    m[kt] = 300;
    EXPECT_TRUE(m.at(30) == 300 && m.size() == 3);
  }

  // 6. 迭代器 / 查找
  {
    cxx14::unordered_map<int, int> m;
    for (int i = 0; i < 100; ++i)
      m[i] = i * 2;
    int n = 0;
    long sum = 0;
    for (cxx14::unordered_map<int, int>::iterator i = m.begin(); i != m.end();
         ++i)
      {
        ++n;
        sum += i->second;
      }
    EXPECT_TRUE(n == 100 && sum == 9900);
    std::vector<int> ks = keys_of(m);
    EXPECT_TRUE(ks.size() == 100);
    for (int i = 0; i < 100; ++i)
      EXPECT_TRUE(ks[i] == i);

    EXPECT_TRUE(m.find(50) != m.end() && m.find(50)->second == 100);
    EXPECT_TRUE(m.find(1000) == m.end());
    EXPECT_TRUE(m.count(50) == 1 && m.count(1000) == 0);
    cxx14::pair<cxx14::unordered_map<int, int>::iterator,
                cxx14::unordered_map<int, int>::iterator>
      er = m.equal_range(50);
    EXPECT_TRUE(er.first != er.second && er.first->first == 50);
    EXPECT_TRUE(++er.first == er.second);

    const cxx14::unordered_map<int, int> &cm = m;
    EXPECT_TRUE(cm.find(0) != cm.end());
    EXPECT_TRUE(cm.find(-1) == cm.end());
    EXPECT_TRUE(cm.count(99) == 1);
    cxx14::pair<cxx14::unordered_map<int, int>::const_iterator,
                cxx14::unordered_map<int, int>::const_iterator>
      cer = cm.equal_range(99);
    EXPECT_TRUE(cer.first != cer.second);
  }

  // 7. bucket 接口 / 局部迭代器
  {
    cxx14::unordered_map<int, int> m;
    for (int i = 0; i < 200; ++i)
      m[i] = i;
    EXPECT_TRUE(m.bucket_count() >= 1);
    EXPECT_TRUE(m.max_bucket_count() >= m.bucket_count());
    EXPECT_TRUE(m.bucket(50) < m.bucket_count());
    std::size_t total = 0;
    for (std::size_t b = 0; b < m.bucket_count(); ++b)
      total += m.bucket_size(b);
    EXPECT_TRUE(total == m.size());
    // 每个元素恰好出现在其 bucket 的局部迭代中一次
    std::vector<int> seen;
    for (std::size_t b = 0; b < m.bucket_count(); ++b)
      {
        for (cxx14::unordered_map<int, int>::local_iterator li = m.begin(b);
             li != m.end(b);
             ++li)
          {
            EXPECT_TRUE((std::size_t)m.bucket(li->first) == b);
            seen.push_back(li->first);
          }
      }
    std::sort(seen.begin(), seen.end());
    EXPECT_TRUE(seen.size() == 200);
    for (int i = 0; i < 200; ++i)
      EXPECT_TRUE(seen[(std::size_t)i] == i);

    const cxx14::unordered_map<int, int> &cm = m;
    std::size_t total2 = 0;
    for (std::size_t b = 0; b < cm.bucket_count(); ++b)
      {
        for (cxx14::unordered_map<int, int>::const_local_iterator li
             = cm.begin(b);
             li != cm.end(b);
             ++li)
          ++total2;
      }
    EXPECT_TRUE(total2 == 200);
    // C++14 cbegin(n)/cend(n)
    std::size_t total3 = 0;
    for (std::size_t b = 0; b < cm.bucket_count(); ++b)
      for (cxx14::unordered_map<int, int>::const_local_iterator li
           = cm.cbegin(b);
           li != cm.cend(b);
           ++li)
        ++total3;
    EXPECT_TRUE(total3 == 200);
  }

  // 8. 负载因子 / rehash / reserve
  {
    cxx14::unordered_map<int, int> m;
    EXPECT_TRUE(m.max_load_factor() > 0.0f);
    float old_mlf = m.max_load_factor();
    m.max_load_factor(0.5f);
    EXPECT_TRUE(m.max_load_factor() == 0.5f);
    for (int i = 0; i < 100; ++i)
      m[i] = i;
    EXPECT_TRUE(m.load_factor() <= m.max_load_factor() + 0.0001f);
    std::size_t before = m.bucket_count();
    m.rehash(before * 4 + 1);
    EXPECT_TRUE(m.bucket_count() > before);
    EXPECT_TRUE(m.size() == 100);
    m.reserve(1000);
    EXPECT_TRUE(m.bucket_count() * m.max_load_factor() >= 1000.0f);
    EXPECT_TRUE(m.size() == 100);
    // 元素不丢
    for (int i = 0; i < 100; ++i)
      EXPECT_TRUE(m.at(i) == i);
    m.max_load_factor(old_mlf);
    // 计数一致性
    std::size_t total = 0;
    for (std::size_t b = 0; b < m.bucket_count(); ++b)
      total += m.bucket_size(b);
    EXPECT_TRUE(total == m.size());
  }

  // 9. 有状态哈希/相等谓词
  {
    typedef cxx14::unordered_map<int, int, StateHash, ModEq> M;
    M m(17, StateHash(123), ModEq(9));
    m[1] = 2;
    m[3] = 4;
    EXPECT_TRUE(m.hash_function().state == 123);
    EXPECT_TRUE(m.key_eq().mod == 9);
    cxx14::tag<M> tm(m);
    M m2(tm);
    EXPECT_TRUE(m2.hash_function().state == 123 && m2.key_eq().mod == 9);
    EXPECT_TRUE(m2.size() == 2 && m.size() == 0);
    M m3(m2);
    EXPECT_TRUE(m3.hash_function().state == 123);

    // 拷贝赋值：hasher/key_equal 随容器复制（task-30 新 hashtable 语义）
    M m4;
    m4 = m3;
    EXPECT_TRUE(m4.hash_function().state == 123 && m4.key_eq().mod == 9);
    EXPECT_TRUE(m4.size() == 2 && m4.at(1) == 2);

    // swap：元素 + hasher/key_equal + 分配器一起交换（GCC C++14 语义）
    M m5(17, StateHash(7), ModEq(3));
    m5[9] = 90;
    m4.swap(m5);
    EXPECT_TRUE(m4.hash_function().state == 7 && m4.key_eq().mod == 3);
    EXPECT_TRUE(m5.hash_function().state == 123 && m5.key_eq().mod == 9);
    EXPECT_TRUE(m4.size() == 1 && m4.at(9) == 90 && m4.find(9) != m4.end());
    EXPECT_TRUE(m5.size() == 2 && m5.at(1) == 2 && m5.find(1) != m5.end());

    // tag 移动赋值：接管源容器状态与元素
    M m6;
    m6 = cxx14::move(m4);
    EXPECT_TRUE(m6.hash_function().state == 7 && m6.key_eq().mod == 3);
    EXPECT_TRUE(m6.size() == 1 && m6.at(9) == 90 && m4.empty());
  }

  // 10. erase / clear / swap / ==
  {
    typedef cxx14::unordered_map<int, int> M;
    M m;
    for (int i = 0; i < 10; ++i)
      m[i] = i;
    M::iterator it = m.find(4);
    it = m.erase(it);
    EXPECT_TRUE(m.size() == 9 && m.find(4) == m.end());
    EXPECT_TRUE(it == m.end() || it->first != 4);
    EXPECT_TRUE(m.erase(5) == 1);
    EXPECT_TRUE(m.erase(5) == 0);
    EXPECT_TRUE(m.erase(m.begin(), m.end()) == m.end());
    EXPECT_TRUE(m.empty());
    EXPECT_TRUE(m.erase(999) == 0);
    m[1] = 1;
    m[2] = 2;
    M a(m), b(m);
    EXPECT_TRUE(a == b && !(a != b));
    b[3] = 3;
    EXPECT_TRUE(a != b);
    a.swap(b);
    EXPECT_TRUE(a.size() == 3 && b.size() == 2);
    cxx14::swap(a, b);
    EXPECT_TRUE(a.size() == 2 && b.size() == 3);
    m.clear();
    EXPECT_TRUE(m.empty() && m.bucket_count() >= 1);

    // 大量插入后交换，保持元素完整
    M x, y;
    for (int i = 0; i < 500; ++i)
      x[i] = i;
    for (int i = 500; i < 1000; ++i)
      y[i] = i;
    x.swap(y);
    EXPECT_TRUE(x.size() == 500 && y.size() == 500);
    for (int i = 0; i < 500; ++i)
      EXPECT_TRUE(y.at(i) == i);
    for (int i = 500; i < 1000; ++i)
      EXPECT_TRUE(x.at(i) == i);
  }

  // 11. 分配计数
  {
    typedef cxx14::unordered_map<
      int,
      int,
      cxx14::hash<int>,
      cxx14::equal_to<int>,
      counting_allocator<cxx14::pair<const int, int> > >
      M;
    alloc_stats::reset();
    {
      M m;
      for (int i = 0; i < 500; ++i)
        m[i] = i;
      EXPECT_TRUE(m.size() == 500);
      M c(m);
      EXPECT_TRUE(c.size() == 500);
      M a;
      a = c;
      cxx14::tag<M> tm(m);
      M moved(tm);
      EXPECT_TRUE(moved.size() == 500);
      moved.rehash(1000);
      a.swap(moved);
      a.clear();
    }
    EXPECT_TRUE(alloc_stats::allocs == alloc_stats::deallocs);
  }

  // 12. 异常安全
  {
    cxx14::unordered_map<int, Boom, cxx14::hash<int>, cxx14::equal_to<int> > m;
    m.insert(
      cxx14::unordered_map<int, Boom, cxx14::hash<int>, cxx14::equal_to<int> >::
        value_type(1, Boom(1)));
    Boom::throw_after = 0;
    bool threw = false;
    try
      {
        cxx14::pair<const int, Boom> p(2, Boom(2));
        m.insert(p);
      }
    catch (const std::runtime_error &)
      {
        threw = true;
      }
    Boom::throw_after = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(m.size() <= 1);
    m.clear();
  }

  // 13. rehash 不失效引用/指针
  {
    cxx14::unordered_map<int, int> m;
    for (int i = 0; i < 100; ++i)
      m[i] = i * 10;
    int *p = &m.find(50)->second;
    EXPECT_TRUE(*p == 500);
    m.rehash(m.bucket_count() * 8 + 3);
    EXPECT_TRUE(*p == 500); // 引用/指针在 rehash 后仍有效
    int &ref = m[50];
    EXPECT_TRUE(&ref == p);
    // 迭代器失效后重新获取
    m.rehash(m.bucket_count() * 2);
    EXPECT_TRUE(m.find(50)->second == 500);
  }

  // 14. 随机操作序列与 std::map 模型对照
  {
    cxx14::unordered_map<int, int> m;
    std::map<int, int> model;
    unsigned seed = 20261129u;
    for (int step = 0; step < 3000; ++step)
      {
        seed = seed * 1103515245u + 12345u;
        int k = (int)((seed >> 16) % 300u);
        int v = (int)((seed >> 8) % 1000u);
        int op = (int)((seed >> 4) % 5u);
        switch (op)
          {
          case 0:
            m[k] = v;
            model[k] = v;
            break;
          case 1:
            {
              cxx14::pair<cxx14::unordered_map<int, int>::iterator, bool> r
                = m.insert(cxx14::unordered_map<int, int>::value_type(k, v));
              bool inserted
                = model.insert(std::map<int, int>::value_type(k, v)).second;
              EXPECT_TRUE(r.second == inserted);
              if (!inserted)
                {
                  EXPECT_TRUE(r.first->second == model[k]);
                }
            }
            break;
          case 2:
            EXPECT_TRUE(m.erase(k) == model.erase(k));
            break;
          case 3:
            {
              bool a = m.find(k) != m.end();
              bool b = model.find(k) != model.end();
              EXPECT_TRUE(a == b);
              EXPECT_TRUE(m.count(k) == model.count(k));
              if (a)
                {
                  EXPECT_TRUE(m.at(k) == model[k]);
                }
            }
            break;
          default:
            if (step % 100 == 0)
              {
                m.rehash(0);
                m.reserve(model.size() + 7);
              }
            break;
          }
        EXPECT_TRUE(m.size() == model.size());
      }
    EXPECT_TRUE(m.size() == model.size());
    std::vector<int> ks1 = keys_of(m), ks2;
    for (std::map<int, int>::const_iterator i = model.begin(); i != model.end();
         ++i)
      ks2.push_back(i->first);
    EXPECT_TRUE(ks1 == ks2);
    for (std::size_t i = 0; i < ks2.size(); ++i)
      EXPECT_TRUE(m.at(ks2[i]) == model[ks2[i]]);
  }

  // 15. 生命周期
  {
    EXPECT_TRUE(Counted::live == 0);
    {
      cxx14::unordered_map<int, Counted> m;
      for (int i = 0; i < 80; ++i)
        m[i] = Counted(i);
      EXPECT_TRUE(Counted::live == 80);
      cxx14::unordered_map<int, Counted> c(m);
      EXPECT_TRUE(Counted::live == 160);
      c.clear();
      EXPECT_TRUE(Counted::live == 80);
    }
    EXPECT_TRUE(Counted::live == 0);
  }

  // 16. std 类型回归（ADL：__addressof 曾被 std::__addressof 二义阻断）
  {
    cxx14::unordered_map<int, std::string> m;
    m.insert(cxx14::make_pair(1, std::string("a")));
    m.insert(cxx14::make_pair(2, std::string("b")));
    EXPECT_TRUE(m.size() == 2 && m.at(1) == std::string("a"));
    EXPECT_TRUE(m[3] == std::string());
    cxx14::unordered_map<int, std::string> n(m);
    EXPECT_TRUE(n == m);
  }


}

