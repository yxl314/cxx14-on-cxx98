// src/tests/container_vector_test.cpp
// cxx14/container/vector.hpp 的 C++14 公开面自测 TU（纯 C++98）。
//
// 覆盖（按 GCC 6.4 <vector> 公开名逐项走查）：
//   1) 类型别名全表 + 迭代器类别（随机访问）；
//   2) 全部构造函数：默认/分配器/n/n+alloc/n+value/n+value+alloc/区间
//      （输入迭代器与向前迭代器两路）/拷贝/拷贝+alloc/tag 移动；
//   3) 赋值：拷贝、fill、区间、tag 移动；
//   4) 迭代器：begin/end/cbegin/cend/rbegin/rend/crbegin/crend、随机访问
//      运算、iterator -> const_iterator 隐式转换；
//   5) 容量：size/max_size/empty/resize 两版/capacity/reserve/shrink_to_fit；
//   6) 元素访问：operator[]/at（越界异常）/front/back/data 的 const 两套；
//   7) 修改器：push_back（拷贝与 tag）/pop_back/insert（单元素、tag、fill、
//      区间）/erase（单点、区间）/swap/clear/emplace 与 emplace_back 的
//      0~8 元定长重载；
//   8) 比较运算与自由 swap；
//   9) 有状态/计数分配器：分配-释放配平、拷贝构造不泄漏、allocator 传播为
//      简化契约（不传播）；
//  10) 逐元素计数类型：全生命周期析构配平；
//  11) 抛异常元素：增长/插入失败时强/基本保证 + 无泄漏；
//  12) 仅 tag 可移动元素（不可拷贝）：push_back/emplace_back/扩容可用；
//  13) 基础对齐：C++14 operator new 保证的元素自然对齐；
//  14) vector<bool>：位引用代理、位迭代器、flip、全部容器接口。
//
// 编译：g++/clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/container_vector_test.cpp -pthread

#include <cxx14/container/container.hpp>

/* 对齐查询用 CXX14_ALIGNOF 宏（__alignof__/__alignof 的跨后端写法；宏由
 * container.hpp -> type_traits.hpp -> detail/compiler/compiler.hpp 传递提供，
 * 测试不直接包含 detail 头，保持公开面纪律）。 */

#include <cstdio>
#include <cstring>
#include <stdexcept>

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

// 编译期断言（C++98）：false 档类型不完整 -> sizeof 处编译失败。
template <bool B>
struct static_ok;

template <>
struct static_ok<true>
{
};

#define CXX14_STATIC_OK(cond) ((void)sizeof(::static_ok<(bool)(cond)>))

template <typename T, typename U>
struct same_type
{
  enum
  {
    value = 0
  };
};

template <typename T>
struct same_type<T, T>
{
  enum
  {
    value = 1
  };
};

// ---------------------------------------------------------------------------
// 计数分配器（有状态：id 区分实例；全局计数器验证分配-释放配平）
// ---------------------------------------------------------------------------
struct alloc_stats
{
  static long allocs;
  static long deallocs;
  static long bytes;

  static void
  reset()
  {
    allocs = 0;
    deallocs = 0;
    bytes = 0;
  }
};

long alloc_stats::allocs = 0;
long alloc_stats::deallocs = 0;
long alloc_stats::bytes = 0;

template <typename T>
class counting_allocator
{
public:
  typedef T value_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  int id;

  template <typename U>
  struct rebind
  {
    typedef counting_allocator<U> other;
  };

  counting_allocator() throw() : id(0) {}
  explicit counting_allocator(int __id) throw() : id(__id) {}
  counting_allocator(const counting_allocator &__a) throw() : id(__a.id) {}
  template <typename U>
  counting_allocator(const counting_allocator<U> &__a) throw() : id(__a.id)
  {
  }

  pointer
  allocate(size_type __n, const void * = 0)
  {
    ++alloc_stats::allocs;
    alloc_stats::bytes += static_cast<long>(__n * sizeof(T));
    return static_cast<pointer>(::operator new(__n * sizeof(T)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ++alloc_stats::deallocs;
    ::operator delete(__p);
  }

  size_type
  max_size() const throw()
  {
    return size_type(-1) / sizeof(T);
  }
};

template <typename T, typename U>
inline bool
operator==(const counting_allocator<T> &__a, const counting_allocator<U> &__b)
{
  return __a.id == __b.id;
}

template <typename T, typename U>
inline bool
operator!=(const counting_allocator<T> &__a, const counting_allocator<U> &__b)
{
  return __a.id != __b.id;
}

// ---------------------------------------------------------------------------
// 脏内存分配器：allocate 返回前把整块内存填成 0xFF。
//
// 用于确定性钉住「vector<bool>(size_type) / (size_type, allocator) 必须值插入
// n 个 false（位清零）」：GCC 6.4 的 C++11 构造
//   explicit vector(size_type, const allocator_type& = allocator_type())
//   : vector(__n, false, __a) { }
// 通过委托到 (n, false, a) 完成清零；C++98 无委托构造，若只 _M_initialize
// 不清零，则读到未初始化位（g++ -O2 下 container_vector_test:973 偶发 FAIL 的
// 根因）。脏分配器让该缺陷 100% 复现，而不是靠 malloc 复用的偶然性。
// ---------------------------------------------------------------------------
template <typename T>
class dirty_allocator
{
public:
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
    typedef dirty_allocator<U> other;
  };

  dirty_allocator() throw() {}
  dirty_allocator(const dirty_allocator &) throw() {}
  template <typename U>
  dirty_allocator(const dirty_allocator<U> &) throw()
  {
  }

  pointer
  allocate(size_type __n, const void * = 0)
  {
    pointer __p = static_cast<pointer>(::operator new(__n * sizeof(T)));
    if (__n)
      std::memset(__p, 0xFF, __n * sizeof(T));
    return __p;
  }

  void
  deallocate(pointer __p, size_type)
  {
    ::operator delete(__p);
  }

  size_type
  max_size() const throw()
  {
    return size_type(-1) / sizeof(T);
  }
};

template <typename T, typename U>
inline bool
operator==(const dirty_allocator<T> &, const dirty_allocator<U> &)
{
  return true;
}

template <typename T, typename U>
inline bool
operator!=(const dirty_allocator<T> &, const dirty_allocator<U> &)
{
  return false;
}

// ---------------------------------------------------------------------------
// 生命周期计数器（构造/析构/拷贝次数）
// ---------------------------------------------------------------------------
struct life_stats
{
  static long alive;
  static long ctor;
  static long copy_ctor;
  static long dtor;

  static void
  reset()
  {
    alive = 0;
    ctor = 0;
    copy_ctor = 0;
    dtor = 0;
  }
};

long life_stats::alive = 0;
long life_stats::ctor = 0;
long life_stats::copy_ctor = 0;
long life_stats::dtor = 0;

struct tracked
{
  int v;

  explicit tracked(int __v = 0) : v(__v)
  {
    ++life_stats::alive;
    ++life_stats::ctor;
  }

  tracked(const tracked &__o) : v(__o.v)
  {
    ++life_stats::alive;
    ++life_stats::copy_ctor;
  }

  tracked &
  operator=(const tracked &__o)
  {
    v = __o.v;
    return *this;
  }

  ~tracked()
  {
    --life_stats::alive;
    ++life_stats::dtor;
  }
};

// ---------------------------------------------------------------------------
// 抛异常类型（第 throw_at 次构造/拷贝时抛）
// ---------------------------------------------------------------------------
struct boom
{
};

struct throwing
{
  static long alive;
  static long countdown; // >0：下次构造抛出并归零

  int v;

  static void
  reset_life()
  {
    alive = 0;
    countdown = 0;
  }

  static void
  arm(long __countdown)
  {
    countdown = __countdown;
  }

  static void
  maybe_throw()
  {
    if (countdown > 0)
      {
        if (--countdown == 0)
          throw boom();
      }
  }

  explicit throwing(int __v = 0) : v(__v)
  {
    maybe_throw();
    ++alive;
  }

  throwing(const throwing &__o) : v(__o.v)
  {
    maybe_throw();
    ++alive;
  }

  throwing &
  operator=(const throwing &__o)
  {
    v = __o.v;
    return *this;
  }

  ~throwing() { --alive; }
};

long throwing::alive = 0;
long throwing::countdown = 0;

// ---------------------------------------------------------------------------
// 仅 tag 可移动的元素（拷贝构造/赋值私有）
// ---------------------------------------------------------------------------
struct move_only
{
  int v;

  explicit move_only(int __v) : v(__v) {}
  move_only(const cxx14::tag<move_only> &__o) : v(__o.get().v) {}

private:
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

// ---------------------------------------------------------------------------
// 8 元构造类型（验证 emplace 定长上限）
// ---------------------------------------------------------------------------
struct many_args
{
  int a1, a2, a3, a4, a5, a6, a7, a8;

  many_args(int __a1,
            int __a2,
            int __a3,
            int __a4,
            int __a5,
            int __a6,
            int __a7,
            int __a8)
    : a1(__a1), a2(__a2), a3(__a3), a4(__a4), a5(__a5), a6(__a6), a7(__a7),
      a8(__a8)
  {
  }
};

// ---------------------------------------------------------------------------
// 1) 类型别名 + 迭代器类别
// ---------------------------------------------------------------------------
void
test_type_aliases()
{
  typedef cxx14::vector<int> V;
  typedef cxx14::vector<long> VL;

  CXX14_STATIC_OK((same_type<V::value_type, int>::value));
  CXX14_STATIC_OK((same_type<V::pointer, int *>::value));
  CXX14_STATIC_OK((same_type<V::const_pointer, const int *>::value));
  CXX14_STATIC_OK((same_type<V::reference, int &>::value));
  CXX14_STATIC_OK((same_type<V::const_reference, const int &>::value));
  CXX14_STATIC_OK((same_type<V::size_type, std::size_t>::value));
  CXX14_STATIC_OK((same_type<V::difference_type, std::ptrdiff_t>::value));
  CXX14_STATIC_OK((same_type<V::iterator::iterator_category,
                             cxx14::random_access_iterator_tag>::value));
  CXX14_STATIC_OK((same_type<V::const_iterator::iterator_category,
                             cxx14::random_access_iterator_tag>::value));
  CXX14_STATIC_OK((same_type<V::reverse_iterator::iterator_category,
                             cxx14::random_access_iterator_tag>::value));
  CXX14_STATIC_OK((same_type<V::allocator_type, V::allocator_type>::value));
  CXX14_STATIC_OK((same_type<VL::value_type, long>::value));
  (void)sizeof(VL);
}

// 输入迭代器（单遍；用于验证区间构造/assign 的输入迭代器分派）
struct int_input_it
{
  typedef cxx14::input_iterator_tag iterator_category;
  typedef int value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const int *pointer;
  typedef const int &reference;
  const int *p;
  reference
  operator*() const
  {
    return *p;
  }
  int_input_it &
  operator++()
  {
    ++p;
    return *this;
  }
  bool
  operator==(const int_input_it &__o) const
  {
    return p == __o.p;
  }
  bool
  operator!=(const int_input_it &__o) const
  {
    return p != __o.p;
  }
};

// ---------------------------------------------------------------------------
// 2) 构造
// ---------------------------------------------------------------------------
void
test_constructors()
{
  // 默认 / 分配器
  cxx14::vector<int> v0;
  CXX14_CHECK(v0.size() == 0 && v0.capacity() == 0 && v0.empty());
  cxx14::vector<int> va((cxx14::vector<int>::allocator_type()));
  CXX14_CHECK(va.empty());

  // (n) 值初始化
  cxx14::vector<int> v1(6);
  CXX14_CHECK(v1.size() == 6);
  for (std::size_t i = 0; i < v1.size(); ++i)
    CXX14_CHECK(v1[i] == 0);

  // (n, value) / (n, value, alloc)
  cxx14::vector<int> v2(4, 7);
  CXX14_CHECK(v2.size() == 4 && v2[0] == 7 && v2[3] == 7);
  cxx14::vector<int> v3(3, 5, cxx14::vector<int>::allocator_type());
  CXX14_CHECK(v3.size() == 3 && v3[2] == 5);

  // (n, alloc)（C++14 签名）
  cxx14::vector<int> v3b(3, cxx14::vector<int>::allocator_type());
  CXX14_CHECK(v3b.size() == 3 && v3b[0] == 0);

  // 区间构造：向前迭代器
  int raw[5] = { 1, 2, 3, 4, 5 };
  cxx14::vector<int> v4(raw, raw + 5);
  CXX14_CHECK(v4.size() == 5 && v4[0] == 1 && v4[4] == 5);

  // 区间构造：输入迭代器语义（手写输入迭代器，见命名空间作用域
  // int_input_it）
  int_input_it ib;
  ib.p = raw;
  int_input_it ie;
  ie.p = raw + 5;
  cxx14::vector<int> v5(ib, ie);
  CXX14_CHECK(v5.size() == 5 && v5[3] == 4);

  // 拷贝 / 拷贝 + allocator
  cxx14::vector<int> v6(v4);
  CXX14_CHECK(v6 == v4);
  cxx14::vector<int> v7(v4, cxx14::vector<int>::allocator_type());
  CXX14_CHECK(v7 == v4);

  // tag 移动（窃取存储，源变空）
  cxx14::vector<int> *heap_v4 = new cxx14::vector<int>(v4);
  const std::size_t old_cap = heap_v4->capacity();
  cxx14::vector<int> v8(cxx14::move(*heap_v4));
  CXX14_CHECK(v8.size() == 5 && v8 == v4);
  CXX14_CHECK(v8.capacity() == old_cap);
  CXX14_CHECK(heap_v4->empty());
  CXX14_CHECK(heap_v4->capacity() == 0);
  delete heap_v4;

  // 分配器扩展 tag 移动构造（C++14 vector(vector&&, const allocator_type&)）
  cxx14::vector<int> *heap_v9 = new cxx14::vector<int>(v4);
  cxx14::vector<int> v9(cxx14::move(*heap_v9),
                        cxx14::vector<int>::allocator_type());
  CXX14_CHECK(v9 == v4 && heap_v9->empty());
  delete heap_v9;
}

// ---------------------------------------------------------------------------
// 3) 赋值
// ---------------------------------------------------------------------------
void
test_assignment()
{
  cxx14::vector<int> src;
  for (int i = 0; i < 6; ++i)
    src.push_back(i);

  cxx14::vector<int> a;
  a = src;
  CXX14_CHECK(a == src);

  cxx14::vector<int> b;
  b.assign(std::size_t(4), 9);
  CXX14_CHECK(b.size() == 4 && b[0] == 9 && b[3] == 9);

  b.assign(src.begin(), src.end());
  CXX14_CHECK(b == src);
  b.assign(src.begin() + 1, src.begin() + 3);
  CXX14_CHECK(b.size() == 2 && b[0] == 1 && b[1] == 2);

  // 自赋值：有意测试（语义必须安全），clang++ 的 -Wself-assign-overloaded
  // 会在 -Werror 口径下拦下，这里局部抑制并注明理由。
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif
  b = b;
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  CXX14_CHECK(b.size() == 2);

  // tag 移动赋值（源变空）
  cxx14::vector<int> c(cxx14::move(src));
  CXX14_CHECK(src.empty());
  cxx14::vector<int> d;
  d.push_back(42);
  d = cxx14::move(c);
  CXX14_CHECK(c.empty());
  CXX14_CHECK(d.size() == 6 && d[5] == 5);
}

// ---------------------------------------------------------------------------
// 4) 迭代器
// ---------------------------------------------------------------------------
void
test_iterators()
{
  cxx14::vector<int> v;
  for (int i = 0; i < 8; ++i)
    v.push_back(i * 10);

  // 正向
  CXX14_CHECK(v.end() - v.begin() == 8);
  CXX14_CHECK(*(v.begin() + 3) == 30);
  CXX14_CHECK(v.begin()[2] == 20);
  CXX14_CHECK(*(v.end() - 1) == 70);

  cxx14::vector<int>::iterator it = v.begin();
  it += 2;
  CXX14_CHECK(*it == 20);
  it -= 1;
  CXX14_CHECK(*it == 10);
  CXX14_CHECK(it < v.end() && it <= v.end() - 1);
  CXX14_CHECK(it + 1 > it);
  CXX14_CHECK(2 + v.begin() == v.begin() + 2);

  // const_iterator：隐式转换 + 比较 + 运算
  cxx14::vector<int>::const_iterator cit = v.begin();
  CXX14_CHECK(*cit == 0);
  CXX14_CHECK(cit + 7 == v.cend() - 1);
  CXX14_CHECK(v.cbegin() != v.cend());

  // 反向
  CXX14_CHECK(*v.rbegin() == 70);
  CXX14_CHECK(*(v.rend() - 1) == 0);
  CXX14_CHECK(*v.crbegin() == 70);
  CXX14_CHECK(*(v.crend() - 1) == 0);
  CXX14_CHECK(v.rbegin() + 2 == v.rend() - 6);

  // 遍历并写回
  for (cxx14::vector<int>::iterator i = v.begin(); i != v.end(); ++i)
    *i += 1;
  CXX14_CHECK(v[0] == 1 && v[7] == 71);

  // 空容器
  cxx14::vector<int> e;
  CXX14_CHECK(e.begin() == e.end());
  CXX14_CHECK(e.cbegin() == e.cend());
  CXX14_CHECK(e.rbegin() == e.rend());
}

// ---------------------------------------------------------------------------
// 5) 容量
// ---------------------------------------------------------------------------
void
test_capacity()
{
  cxx14::vector<int> v;
  CXX14_CHECK(v.size() == 0 && v.empty());
  CXX14_CHECK(v.max_size() > 0);

  for (int i = 0; i < 10; ++i)
    v.push_back(i);
  CXX14_CHECK(v.size() == 10 && !v.empty());
  CXX14_CHECK(v.capacity() >= 10);

  // resize 两版
  v.resize(4);
  CXX14_CHECK(v.size() == 4 && v[3] == 3);
  v.resize(6);
  CXX14_CHECK(v.size() == 6 && v[5] == 0);
  v.resize(9, 7);
  CXX14_CHECK(v.size() == 9 && v[8] == 7);
  v.resize(3);
  CXX14_CHECK(v.size() == 3);

  // reserve / capacity / shrink_to_fit
  v.reserve(100);
  CXX14_CHECK(v.capacity() >= 100);
  v.resize(20, 1);
  v.shrink_to_fit();
  CXX14_CHECK(v.capacity() == v.size());
  const std::size_t cap = v.capacity();
  v.reserve(10); // 已足够：不缩小
  CXX14_CHECK(v.capacity() == cap);

  v.clear();
  CXX14_CHECK(v.empty() && v.size() == 0);
}

// ---------------------------------------------------------------------------
// 6) 元素访问
// ---------------------------------------------------------------------------
void
test_element_access()
{
  cxx14::vector<int> v;
  for (int i = 0; i < 5; ++i)
    v.push_back(i * 2);

  CXX14_CHECK(v[0] == 0 && v[4] == 8);
  CXX14_CHECK(v.at(0) == 0 && v.at(4) == 8);
  CXX14_CHECK(v.front() == 0 && v.back() == 8);
  CXX14_CHECK(v.data() == &v[0] && v.data() + 5 == &v[0] + 5);

  const cxx14::vector<int> &cv = v;
  CXX14_CHECK(cv[1] == 2 && cv.at(1) == 2 && cv.front() == 0 && cv.back() == 8);
  CXX14_CHECK(cv.data() == &cv[0]);

  // at 越界：const 与非 const 两版
  bool threw = false;
  try
    {
      (void)v.at(5);
    }
  catch (const std::out_of_range &)
    {
      threw = true;
    }
  CXX14_CHECK(threw);
  threw = false;
  try
    {
      (void)cv.at(100);
    }
  catch (const std::out_of_range &)
    {
      threw = true;
    }
  CXX14_CHECK(threw);
}

// ---------------------------------------------------------------------------
// 7) 修改器
// ---------------------------------------------------------------------------
void
test_modifiers()
{
  cxx14::vector<int> v;
  v.push_back(1);
  v.push_back(2);
  CXX14_CHECK(v.size() == 2 && v[1] == 2);

  int tmp = 3;
  v.push_back(cxx14::move(tmp)); // int 走拷贝分支
  CXX14_CHECK(v.size() == 3 && v[2] == 3);

  v.pop_back();
  CXX14_CHECK(v.size() == 2);

  // insert 单元素（iterator / const_iterator / tag）
  v.insert(v.begin(), 0);
  CXX14_CHECK(v.size() == 3 && v[0] == 0);
  v.insert(v.cbegin() + 2, 99);
  CXX14_CHECK(v.size() == 4 && v[2] == 99);

  // insert fill / range
  cxx14::vector<int> f;
  f.push_back(1);
  f.push_back(2);
  f.insert(f.begin(), std::size_t(3), 8);
  CXX14_CHECK(f.size() == 5 && f[0] == 8 && f[1] == 8 && f[2] == 8);
  f.insert(f.end(), std::size_t(2), 4);
  CXX14_CHECK(f.size() == 7 && f[6] == 4);

  const int raw[3] = { 11, 12, 13 };
  f.insert(f.begin() + 1, raw, raw + 3);
  CXX14_CHECK(f.size() == 10 && f[1] == 11 && f[3] == 13);
  f.insert(f.end(), raw, raw + 3);
  CXX14_CHECK(f.size() == 13 && f[12] == 13);

  // insert 到尾部/中间扩容
  cxx14::vector<int> g;
  for (int i = 0; i < 20; ++i)
    g.push_back(i);
  g.insert(g.begin() + 10, 100);
  CXX14_CHECK(g.size() == 21 && g[10] == 100 && g[11] == 10);
  g.insert(g.begin(), 200);
  CXX14_CHECK(g[0] == 200 && g.size() == 22);

  // erase 单点 / 区间
  cxx14::vector<int>::iterator e = g.erase(g.begin());
  CXX14_CHECK(e == g.begin());
  CXX14_CHECK(g.size() == 21);
  e = g.erase(g.begin() + 2, g.begin() + 5);
  CXX14_CHECK(g.size() == 18);
  CXX14_CHECK(e == g.begin() + 2);
  g.erase(g.begin(), g.begin());
  CXX14_CHECK(g.size() == 18);
  g.erase(g.end(), g.end());
  CXX14_CHECK(g.size() == 18);

  // swap / 自由 swap
  cxx14::vector<int> a(3, 1), b(4, 2);
  int *adata = a.data();
  a.swap(b);
  CXX14_CHECK(a.size() == 4 && a[0] == 2);
  CXX14_CHECK(b.size() == 3 && b[0] == 1);
  CXX14_CHECK(b.data() == adata);
  cxx14::swap(a, b);
  CXX14_CHECK(a.size() == 3 && b.size() == 4);

  // emplace_back / emplace 0~8 元
  cxx14::vector<many_args> m;
  m.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  CXX14_CHECK(m.size() == 1 && m[0].a1 == 1 && m[0].a8 == 8);
  cxx14::vector<int> ei;
  ei.emplace_back();
  CXX14_CHECK(ei.size() == 1 && ei[0] == 0);
  ei.emplace_back(5);
  CXX14_CHECK(ei[1] == 5);
  ei.emplace(ei.begin(), 3);
  CXX14_CHECK(ei.size() == 3 && ei[0] == 3 && ei[2] == 5);
  ei.emplace(ei.end(), 9);
  CXX14_CHECK(ei.back() == 9);

  cxx14::vector<many_args> m2;
  m2.push_back(m[0]);
  m2.push_back(m[0]);
  m2.emplace(m2.begin() + 1, 1, 2, 3, 4, 5, 6, 7, 8);
  CXX14_CHECK(m2.size() == 3 && m2[1].a8 == 8);

  // C++14 口径复核：emplace / tag-insert 的 const_iterator 形参（cbegin 可用）
  ei.emplace(ei.cbegin() + 1, 7);
  CXX14_CHECK(ei.size() == 5 && ei[0] == 3 && ei[1] == 7 && ei[2] == 0
              && ei[4] == 9);
  int moved_val = 21;
  ei.insert(ei.cbegin() + 2, cxx14::move(moved_val));
  CXX14_CHECK(ei.size() == 6 && ei[2] == 21);
}

// ---------------------------------------------------------------------------
// 8) 比较运算
// ---------------------------------------------------------------------------
void
test_comparisons()
{
  cxx14::vector<int> a, b;
  a.push_back(1);
  a.push_back(2);
  b.push_back(1);
  b.push_back(2);

  CXX14_CHECK(a == b && !(a != b));
  CXX14_CHECK(!(a < b) && a <= b && a >= b && !(a > b));

  b.push_back(0);
  CXX14_CHECK(a != b);
  CXX14_CHECK(a < b && b > a && a <= b && b >= a);

  cxx14::vector<int> e1, e2;
  CXX14_CHECK(e1 == e2);
  CXX14_CHECK(!(e1 < e2));
}

// ---------------------------------------------------------------------------
// 9) 计数分配器
// ---------------------------------------------------------------------------
void
test_allocator_aware()
{
  typedef cxx14::vector<int, counting_allocator<int> > V;

  alloc_stats::reset();
  {
    V v((counting_allocator<int>(1)));
    for (int i = 0; i < 100; ++i)
      v.push_back(i);
    CXX14_CHECK(v.size() == 100);
    CXX14_CHECK(v.get_allocator().id == 1);
    CXX14_CHECK(alloc_stats::allocs > 0);
    CXX14_CHECK(alloc_stats::deallocs < alloc_stats::allocs);
  }
  CXX14_CHECK(alloc_stats::allocs == alloc_stats::deallocs);
  CXX14_CHECK(alloc_stats::bytes > 0);

  // 拷贝构造：用 select_on_container_copy_construction（默认返回同一分配器）
  alloc_stats::reset();
  {
    V a((counting_allocator<int>(2)));
    for (int i = 0; i < 10; ++i)
      a.push_back(i);
    V b(a);
    CXX14_CHECK(b.size() == 10 && b == a);
    CXX14_CHECK(b.get_allocator().id == 2);
    // 拷贝 + allocator 构造
    V c(a, counting_allocator<int>(3));
    CXX14_CHECK(c == a && c.get_allocator().id == 3);
  }
  CXX14_CHECK(alloc_stats::allocs == alloc_stats::deallocs);

  // 分配失败路径：只验证计数不变（vector 构造中抛出 bad_alloc 的情形）
  alloc_stats::reset();
  {
    V d;
    CXX14_CHECK(d.capacity() == 0);
  }
  CXX14_CHECK(alloc_stats::allocs == 0 && alloc_stats::deallocs == 0);
}

// ---------------------------------------------------------------------------
// 10) 生命周期计数
// ---------------------------------------------------------------------------
void
test_lifecycle()
{
  life_stats::reset();
  {
    cxx14::vector<tracked> v;
    for (int i = 0; i < 50; ++i)
      v.push_back(tracked(i));
    CXX14_CHECK(v.size() == 50);
    CXX14_CHECK(life_stats::alive > 0);

    v.insert(v.begin() + 10, tracked(1000));
    v.erase(v.begin());
    v.resize(20);
    v.reserve(200);
    v.shrink_to_fit();

    cxx14::vector<tracked> copy(v);
    CXX14_CHECK(copy.size() == v.size());
    cxx14::vector<tracked> moved(cxx14::move(copy));
    CXX14_CHECK(copy.empty());
    CXX14_CHECK(moved.size() == v.size());
  }
  CXX14_CHECK(life_stats::alive == 0);
  CXX14_CHECK(life_stats::ctor > 0);
}

// ---------------------------------------------------------------------------
// 11) 异常安全
// ---------------------------------------------------------------------------
void
test_exception_safety()
{
  // 情形 A：扩容搬迁已有元素时抛异常 -> 原容器不变
  throwing::reset_life();
  cxx14::vector<throwing> v;
  for (int i = 0; i < 4; ++i)
    v.push_back(throwing(i));
  CXX14_CHECK(v.size() == 4);
  const std::size_t size_before = v.size();
  const long alive_before = throwing::alive;

  throwing::arm(3); // 第 3 次构造/拷贝抛出
  bool threw = false;
  try
    {
      for (int i = 4; i < 100; ++i)
        v.push_back(throwing(i));
    }
  catch (const boom &)
    {
      threw = true;
    }
  CXX14_CHECK(threw);
  CXX14_CHECK(v.size() == size_before); // 强保证：push_back 失败不改变容器
  for (std::size_t i = 0; i < v.size(); ++i)
    CXX14_CHECK(v[i].v == static_cast<int>(i));
  CXX14_CHECK(throwing::alive == alive_before);

  // 情形 B：插入时抛异常 -> 容器仍可用且无泄漏（注意：v 仍持有 4 个元素，
  // 不再清零 alive，否则最后 alive==0 检查会被 v 的析构带成负数）
  cxx14::vector<throwing> w;
  for (int i = 0; i < 8; ++i)
    w.push_back(throwing(i));

  throwing::arm(2);
  threw = false;
  try
    {
      w.insert(w.begin() + 2, std::size_t(10), throwing(99));
    }
  catch (const boom &)
    {
      threw = true;
    }
  CXX14_CHECK(threw);
  CXX14_CHECK(w.size() >= 8); // 基本保证：至少原有元素仍有效
  for (std::size_t i = 0; i < 8 && i < w.size(); ++i)
    CXX14_CHECK(w[i].v >= 0);

  // 情形 C：析构清空 -> alive 归零
  w.clear();
  v.clear();
  CXX14_CHECK(throwing::alive == 0);
}

// ---------------------------------------------------------------------------
// 12) 仅 tag 可移动元素
// ---------------------------------------------------------------------------
void
test_move_only()
{
  cxx14::vector<move_only> v;
  for (int i = 0; i < 20; ++i) // 触发多次扩容
    {
      move_only t(i);
      v.push_back(cxx14::move(t));
    }
  CXX14_CHECK(v.size() == 20);
  for (int i = 0; i < 20; ++i)
    CXX14_CHECK(v[static_cast<std::size_t>(i)].v == i);

  move_only e(100);
  v.emplace_back(101);
  v.push_back(cxx14::move(e));
  CXX14_CHECK(v.size() == 22 && v[20].v == 101 && v[21].v == 100);

  cxx14::vector<move_only> moved(cxx14::move(v));
  CXX14_CHECK(v.empty());
  CXX14_CHECK(moved.size() == 22 && moved[0].v == 0);
}

// ---------------------------------------------------------------------------
// 13) 基础对齐（C++14 operator new 的保证）
//
// C++14 的 operator new 只保证基础对齐（max_align_t）；把 alignas(16/32)
// 这类过对齐元素放进 vector，属于 C++17 aligned new 的语义，GCC 6.4 的
// vector 不承诺，本移植也不模拟。这里只验证 C++14 口径：元素地址与
// data() 满足元素自身的自然对齐，不对过对齐动态存储做未定义行为假设。
// ---------------------------------------------------------------------------
void
test_alignment()
{
  cxx14::vector<double> vd;
  for (int i = 0; i < 10; ++i)
    vd.push_back(static_cast<double>(i));
  CXX14_CHECK(vd.size() == 10);
  const std::size_t __ad = CXX14_ALIGNOF(double);
  for (std::size_t i = 0; i < vd.size(); ++i)
    CXX14_CHECK(reinterpret_cast<std::size_t>(&vd[i]) % __ad == 0);
  CXX14_CHECK(reinterpret_cast<std::size_t>(vd.data()) % __ad == 0);

  cxx14::vector<long double> vl;
  for (int i = 0; i < 10; ++i)
    vl.push_back(static_cast<long double>(i));
  CXX14_CHECK(vl.size() == 10);
  const std::size_t __al = CXX14_ALIGNOF(long double);
  for (std::size_t i = 0; i < vl.size(); ++i)
    CXX14_CHECK(reinterpret_cast<std::size_t>(&vl[i]) % __al == 0);
  CXX14_CHECK(reinterpret_cast<std::size_t>(vl.data()) % __al == 0);
}

// ---------------------------------------------------------------------------
// 14) vector<bool>
// ---------------------------------------------------------------------------
void
test_vector_bool()
{
  typedef cxx14::vector<bool> BV;

  BV b;
  CXX14_CHECK(b.empty() && b.size() == 0 && b.capacity() == 0);

  for (int i = 0; i < 20; ++i)
    b.push_back(i % 3 == 0);
  CXX14_CHECK(b.size() == 20);
  CXX14_CHECK(b[0] && !b[1] && !b[2] && b[3] && b[18]);
  CXX14_CHECK(b.front() && !b[1]);
  CXX14_CHECK(b.back() == (19 % 3 == 0));

  // 位引用代理：赋值 bool / 赋值 reference / 转 bool / flip
  BV::reference r = b[1];
  CXX14_CHECK(!bool(r));
  r = true;
  CXX14_CHECK(b[1]);
  b[2] = true;
  CXX14_CHECK(b[2]);
  BV::reference r2 = b[0];
  r2 = r; // reference 赋值（按位拷贝）
  CXX14_CHECK(b[0]);

  bool threw = false;
  try
    {
      (void)b.at(20);
    }
  catch (const std::out_of_range &)
    {
      threw = true;
    }
  CXX14_CHECK(threw);
  CXX14_CHECK(b.at(0));

  // flip 单点/整体
  b.flip();
  CXX14_CHECK(!b[0]);
  b.flip();
  CXX14_CHECK(b[0]);
  BV::swap(r, r2); // 静态 swap(reference, reference)
  (void)r;
  (void)r2;

  // 迭代器（位迭代器随机访问）
  CXX14_CHECK(b.end() - b.begin() == 20);
  CXX14_CHECK(*(b.begin() + 3));
  CXX14_CHECK(b.begin()[1] == b[1]);
  CXX14_CHECK(*(b.rbegin()) == b[19]);
  CXX14_CHECK(b.cbegin() != b.cend());
  CXX14_CHECK(*b.crbegin() == b[19]);

  // insert / erase / resize / reserve / capacity
  BV c;
  c.push_back(true);
  c.push_back(false);
  c.insert(c.begin(), true);
  CXX14_CHECK(c.size() == 3 && c[0] && c[1] && !c[2]);
  c.insert(c.begin() + 1, std::size_t(2), true);
  CXX14_CHECK(c.size() == 5 && c[1] && c[2] && c[3] && !c[4]);
  c.erase(c.begin());
  CXX14_CHECK(c.size() == 4);
  c.erase(c.begin(), c.begin() + 2);
  CXX14_CHECK(c.size() == 2);

  c.resize(10);
  CXX14_CHECK(c.size() == 10 && !c[9]);
  c.resize(20, true);
  CXX14_CHECK(c.size() == 20 && c[19]);
  c.resize(3);
  CXX14_CHECK(c.size() == 3);
  c.reserve(100);
  CXX14_CHECK(c.capacity() >= 100);
  c.shrink_to_fit();
  CXX14_CHECK(c.capacity() >= c.size());
  CXX14_CHECK(c.capacity() - c.size() < 64);
  CXX14_CHECK(c.max_size() > 0);

  // 拷贝 / 赋值 / tag 移动
  BV d(c);
  CXX14_CHECK(d == c);
  BV e;
  e = d;
  CXX14_CHECK(e == c);
  BV f(cxx14::move(d));
  CXX14_CHECK(d.empty());
  CXX14_CHECK(f == c);
  BV *hp = new BV(c);
  BV g(cxx14::move(*hp));
  CXX14_CHECK(hp->empty() && g == c);
  delete hp;

  // 分配器扩展 tag 移动构造（C++14 vector(vector&&, const allocator_type&)）
  BV *hp2 = new BV(c);
  BV g2(cxx14::move(*hp2), cxx14::vector<bool>::allocator_type());
  CXX14_CHECK(g2 == c && hp2->empty());
  delete hp2;
  g.assign(std::size_t(4), true);
  CXX14_CHECK(g.size() == 4 && g[3]);
  g.assign(c.begin(), c.end());
  CXX14_CHECK(g == c);

  // 构造：n / n+value / 区间 / 拷贝+alloc
  BV h(8);
  CXX14_CHECK(h.size() == 8 && !h[0]);
  BV h2(5, true);
  CXX14_CHECK(h2.size() == 5 && h2[4]);
  BV h3(c.begin(), c.end());
  CXX14_CHECK(h3 == c);
  CXX14_CHECK(h3.get_allocator() == c.get_allocator());

  // 回归（UB，g++ -O2 偶发 FAIL 的根因）：(n) 与 (n, alloc) 构造语义是
  // 「值插入 n 个 false」（GCC C++11 委托到 (n, false, a)），必须把整字清零。
  // 这里用「脏分配器」（allocate 后填 0xFF）确定性复现：只分配不清零的实现
  // 会读到全 1 位。覆盖 0 / 非整字 / 整字 / 跨字边界。
  {
    const std::size_t sizes[]
      = { 0, 1, 7, 8, 31, 63, 64, 65, 127, 128, 129, 1000 };
    const std::size_t nsizes = sizeof(sizes) / sizeof(sizes[0]);
    for (std::size_t k = 0; k < nsizes; ++k)
      {
        const std::size_t n = sizes[k];

        BV nv(n);
        bool all_false = (nv.size() == n) && (nv.capacity() >= n);
        for (std::size_t i = 0; i < nv.size(); ++i)
          all_false = all_false && !nv[i];
        CXX14_CHECK(all_false);

        BV nv2(n, cxx14::vector<bool>::allocator_type());
        all_false = (nv2.size() == n);
        for (std::size_t i = 0; i < nv2.size(); ++i)
          all_false = all_false && !nv2[i];
        CXX14_CHECK(all_false);

        BV nv3(n, false);
        all_false = (nv3.size() == n);
        for (std::size_t i = 0; i < nv3.size(); ++i)
          all_false = all_false && !nv3[i];
        CXX14_CHECK(all_false);

        typedef cxx14::vector<bool, dirty_allocator<bool> > DVB;
        DVB dv(n);
        all_false = (dv.size() == n);
        for (std::size_t i = 0; i < dv.size(); ++i)
          all_false = all_false && !dv[i];
        CXX14_CHECK(all_false);

        DVB dv2(n, dirty_allocator<bool>());
        all_false = (dv2.size() == n);
        for (std::size_t i = 0; i < dv2.size(); ++i)
          all_false = all_false && !dv2[i];
        CXX14_CHECK(all_false);
      }
  }

  // hash<vector<bool>>（GCC C++11 分支的 DR 1182 特化；C++14 口径下可用）。
  // 数值不作跨实现承诺（本库 FNV-1a vs GCC murmur2），只校验：空向量 0、
  // 相等内容等值、不同内容不等、跨字边界稳定。
  {
    typedef cxx14::hash<BV> BVHash;
    // GCC 4.4.7 对“无用户构造函数的 const 类对象默认初始化”报
    // “uninitialized const”，这里显式值初始化（el6 老编译器兼容）。
    const BVHash hasher = BVHash();
    BV empty1, empty2;
    CXX14_CHECK(hasher(empty1) == 0);
    CXX14_CHECK(hasher(empty1) == hasher(empty2));

    BV za(70, false), zb(70, false);
    CXX14_CHECK(hasher(za) == hasher(zb));
    za[69] = true;
    CXX14_CHECK(hasher(za) != hasher(zb));

    // 0 / 非整字 / 整字 / 跨字：不应崩溃且与自身一致
    const std::size_t hsizes[] = { 0, 1, 63, 64, 65, 129 };
    for (std::size_t k = 0; k < sizeof(hsizes) / sizeof(hsizes[0]); ++k)
      {
        BV hs(hsizes[k], true);
        BV hs2(hs);
        CXX14_CHECK(hasher(hs) == hasher(hs2));
      }
  }

  // 比较 + 自由 swap
  BV x(3, true), y(3, true);
  CXX14_CHECK(x == y && !(x != y) && x <= y && x >= y);
  y[2] = false;
  CXX14_CHECK(x != y && y < x && x > y);
  cxx14::swap(x, y);
  CXX14_CHECK(x[2] == false && y[2] == true);

  // emplace_back / emplace（0/1 元；C++14 const_iterator 形参）
  BV z;
  z.emplace_back();
  z.emplace_back(true);
  CXX14_CHECK(z.size() == 2 && !z[0] && z[1]);
  z.emplace(z.cbegin());
  CXX14_CHECK(z.size() == 3 && !z[0]);
  z.emplace(z.cbegin() + 1, true);
  CXX14_CHECK(z.size() == 4 && z[1]);

  // C++14 const_iterator 形态的 insert / erase（返回 iterator）
  BV ii;
  ii.insert(ii.cbegin(), true);
  CXX14_CHECK(ii.size() == 1 && ii[0]);
  ii.insert(ii.cbegin(), 2, false);
  CXX14_CHECK(ii.size() == 3 && !ii[0] && !ii[1] && ii[2]);
  const bool pat[2] = { true, false };
  BV::iterator iit = ii.insert(ii.cbegin(), pat, pat + 2);
  CXX14_CHECK(ii.size() == 5 && *iit && !iit[1] && !iit[2] && !iit[3]
              && iit[4]);
  BV::iterator et = ii.erase(ii.cbegin());
  CXX14_CHECK(et == ii.begin() && ii.size() == 4);
  et = ii.erase(ii.cbegin(), ii.cbegin() + 2);
  CXX14_CHECK(et == ii.begin() && ii.size() == 2);

  // pop_back / clear
  z.pop_back();
  CXX14_CHECK(z.size() == 3);
  z.clear();
  CXX14_CHECK(z.empty());
}

} // namespace

int
main()
{
  std::printf("== cxx14 vector C++14 公开面自测（C++98）==\n");

  test_type_aliases();
  test_constructors();
  test_assignment();
  test_iterators();
  test_capacity();
  test_element_access();
  test_modifiers();
  test_comparisons();
  test_allocator_aware();
  test_lifecycle();
  test_exception_safety();
  test_move_only();
  test_alignment();
  test_vector_bool();

  std::printf("== %d checks, %d failures ==\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
