// src/tests/container_priority_queue_test.cpp
// cxx14/container/priority_queue.hpp 的 C++14 公开面自测 TU（纯 C++98）。
//
// 覆盖：
//   1) 类型别名全表（含 value_compare）；
//   2) 构造：默认（大顶堆）/ compare-only（小顶堆）/ 容器 / compare+容器 /
//      迭代器区间 / 区间+比较器 / 拷贝 / tag 移动 / tag 移动赋值；
//   3) empty/size/top（const）、push（const& 与 tag）、pop、emplace 0~8、
//      swap（成员 + 自由函数）；**不含比较运算符**（C++14 口径，编译期固化：
//      GCC 6.4 stl_queue.h:613 与 GCC 4.4.7 均明写 priority_queue 不提供）；
//   4) 有状态比较器（比较次数、swap 后比较器状态随容器交换）；
//   5) 仅 tag 可移动元素（可拷贝；堆算法按值拷贝，见矩阵文档 §2.2）的
//   push/pop/emplace； 6)
//   异常安全（元素拷贝抛异常）与计数分配器配平（不泄漏）； 7) 随机操作序列与
//   std::priority_queue 对照（大顶/小顶/自定义比较器），
//      并验证 pop 序列有序。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/container_priority_queue_test.cpp -pthread

#include <cxx14/container/container.hpp>

#include <cstdio>
#include <vector>
#include <queue>
#include <functional>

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

// ---------------------------------------------------------------------------
// 测试用类型
// ---------------------------------------------------------------------------
struct Eight
{
  int total;
  Eight() : total(0) {}
  Eight(int a) : total(a) {}
  Eight(int a, int b) : total(a + b) {}
  Eight(int a, int b, int c) : total(a + b + c) {}
  Eight(int a, int b, int c, int d) : total(a + b + c + d) {}
  Eight(int a, int b, int c, int d, int e) : total(a + b + c + d + e) {}
  Eight(int a, int b, int c, int d, int e, int f) : total(a + b + c + d + e + f)
  {
  }
  Eight(int a, int b, int c, int d, int e, int f, int g)
    : total(a + b + c + d + e + f + g)
  {
  }
  Eight(int a, int b, int c, int d, int e, int f, int g, int h)
    : total(a + b + c + d + e + f + g + h)
  {
  }
  bool
  operator<(const Eight &__o) const
  {
    return total < __o.total;
  }
};

// 可拷贝、且支持 tag 移动的元素（priority_queue 的堆算法按值搬运，元素必须
// 可拷贝；tag 移动用于 push 入容器阶段）。
struct Movable
{
  int v;
  Movable() : v(0) {}
  explicit Movable(int __v) : v(__v) {}
  Movable(const Movable &__o) : v(__o.v) {}
  Movable(const cxx14::tag<Movable> &__t) : v(__t.get().v) {}
  Movable &
  operator=(const Movable &__o)
  {
    v = __o.v;
    return *this;
  }
  Movable &
  operator=(const cxx14::tag<Movable> &__t)
  {
    v = __t.get().v;
    return *this;
  }
  bool
  operator<(const Movable &__o) const
  {
    return v < __o.v;
  }
};

// 有状态比较器：mode == 1 时为“小于”（大顶堆），mode == 2 时为“大于”
// （小顶堆）；calls 记录比较次数，用于确认比较器确实被容器持有并使用。
struct StatefulCmp
{
  static int calls;
  int mode;
  StatefulCmp(int __m = 1) : mode(__m) {}
  bool
  operator()(int __a, int __b)
  {
    ++calls;
    return mode == 1 ? __a < __b : __a > __b;
  }
};
int StatefulCmp::calls = 0;

struct CountState
{
  static int allocs;
  static int deallocs;
};
int CountState::allocs = 0;
int CountState::deallocs = 0;

template <typename T>
struct CountAlloc
{
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef T value_type;

  template <typename U>
  struct rebind
  {
    typedef CountAlloc<U> other;
  };

  CountAlloc() {}
  CountAlloc(const CountAlloc &) {}
  template <typename U>
  CountAlloc(const CountAlloc<U> &)
  {
  }

  T *
  allocate(size_type __n, const void * = 0)
  {
    ++CountState::allocs;
    return static_cast<T *>(::operator new(__n * sizeof(T)));
  }
  void
  deallocate(T *__p, size_type)
  {
    ++CountState::deallocs;
    ::operator delete(__p);
  }
  size_type
  max_size() const
  {
    return size_type(-1) / sizeof(T);
  }
};

struct Throwing
{
  static int live;
  static bool throw_now;
  int v;
  Throwing(int __v = 0) : v(__v) { ++live; }
  Throwing(const Throwing &__o) : v(__o.v)
  {
    if (throw_now)
      throw 7;
    ++live;
  }
  ~Throwing() { --live; }
  bool
  operator<(const Throwing &__o) const
  {
    return v < __o.v;
  }
};
int Throwing::live = 0;
bool Throwing::throw_now = false;

// 编译期检测「表达式 __a == __b 是否合法」（C++98 SFINAE，仅用于固化接口
// 有无比较运算符）。GCC 6.4 bits/stl_queue.h:613 与 GCC 4.4.7 均明写
// "No equality/comparison operators are provided for priority_queue"，C++14
// 标准亦不提供；六个运算符同批删除，用 == 探针即可覆盖。
template <typename _Tp>
class has_equal_operator
{
  template <typename _U>
  static char
  __test(char (*)[sizeof(*(static_cast<_U *>(0)) == *(static_cast<_U *>(0)))]);
  template <typename _U>
  static long __test(...);

public:
  enum
  {
    value = sizeof(__test<_Tp>(0)) == 1
  };
};

// 依次 pop 得到完整序列，用于“没有比较运算符”时断言两个堆的可观察语义等价
// （pop 序列由堆语义唯一决定，比逐元素 == 更强）。
template <typename _PQ>
std::vector<int>
__drain(_PQ __q)
{
  std::vector<int> __out;
  while (!__q.empty())
    {
      __out.push_back(__q.top());
      __q.pop();
    }
  return __out;
}

// ---------------------------------------------------------------------------
// 1) 类型别名
// ---------------------------------------------------------------------------
void
test_type_aliases()
{
  typedef cxx14::priority_queue<int> PQ;
  CXX14_CHECK((cxx14::is_same<PQ::value_type, int>::value));
  CXX14_CHECK((cxx14::is_same<PQ::container_type, cxx14::vector<int> >::value));
  CXX14_CHECK((cxx14::is_same<PQ::size_type, std::size_t>::value));
  CXX14_CHECK((cxx14::is_same<PQ::reference, int &>::value));
  CXX14_CHECK((cxx14::is_same<PQ::const_reference, const int &>::value));
  CXX14_CHECK((cxx14::is_same<PQ::value_compare,
                              cxx14::detail::container::less<int> >::value));
}

// ---------------------------------------------------------------------------
// 1b) 比较运算符口径：不提供（探针自检 + 与 std 一致）
// ---------------------------------------------------------------------------
void
test_no_comparison_operators()
{
  // 探针自检：std::queue 在 C++98 标准里提供 operator==，探针应能检出
  CXX14_CHECK(has_equal_operator<std::queue<int> >::value == 1);
  // 本库：GCC 6.4 / C++14 口径不提供
  CXX14_CHECK(has_equal_operator<cxx14::priority_queue<int> >::value == 0);
  // 与 std::priority_queue 行为一致（<queue> 已包含）
  CXX14_CHECK(has_equal_operator<std::priority_queue<int> >::value == 0);
}

// ---------------------------------------------------------------------------
// 2) 构造 / 赋值
// ---------------------------------------------------------------------------
void
test_constructors()
{
  // 默认：大顶堆
  cxx14::priority_queue<int> a;
  CXX14_CHECK(a.empty() && a.size() == 0);
  int vals[6] = { 3, 1, 4, 1, 5, 9 };
  for (int i = 0; i < 6; ++i)
    a.push(vals[i]);
  CXX14_CHECK(a.size() == 6 && a.top() == 9);

  // compare-only：cxx14::greater<int> → 小顶堆
  cxx14::greater<int> gcmp;
  cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > b(gcmp);
  for (int i = 0; i < 6; ++i)
    b.push(vals[i]);
  CXX14_CHECK(b.top() == 1);

  // compare + 预置容器（容器内容会被堆化）
  cxx14::vector<int> seed;
  for (int i = 0; i < 6; ++i)
    seed.push_back(vals[i]);
  cxx14::priority_queue<int> c(cxx14::detail::container::less<int>(), seed);
  CXX14_CHECK(c.size() == 6 && c.top() == 9);

  // 迭代器区间 / 区间 + 比较器
  cxx14::priority_queue<int> d(vals, vals + 6);
  CXX14_CHECK(d.size() == 6 && d.top() == 9);
  cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > e(
    vals, vals + 6, cxx14::greater<int>());
  CXX14_CHECK(e.size() == 6 && e.top() == 1);

  // 拷贝 / 拷贝赋值 / tag 移动 / tag 移动赋值
  cxx14::priority_queue<int> f(d);
  CXX14_CHECK(__drain(f) == __drain(d));
  cxx14::priority_queue<int> g;
  g = d;
  CXX14_CHECK(__drain(g) == __drain(d));
  cxx14::priority_queue<int> h(cxx14::move(d));
  CXX14_CHECK(h.size() == 6 && h.top() == 9);
  cxx14::priority_queue<int> i;
  i = cxx14::move(h);
  CXX14_CHECK(i.size() == 6 && i.top() == 9);

  // 自定义容器（cxx14::deque 也是随机访问容器）
  int vals2[4] = { 2, 7, 1, 8 };
  cxx14::priority_queue<int, cxx14::deque<int> > j(vals2, vals2 + 4);
  CXX14_CHECK(j.size() == 4 && j.top() == 8);
}

// ---------------------------------------------------------------------------
// 3) 访问 / 修改 / swap（不含比较运算符）
// ---------------------------------------------------------------------------
void
test_modifiers()
{
  cxx14::priority_queue<int> q;
  q.push(5);
  q.push(2);
  q.push(8);
  CXX14_CHECK(!q.empty() && q.size() == 3);
  CXX14_CHECK(q.top() == 8);
  CXX14_CHECK(static_cast<const cxx14::priority_queue<int> &>(q).top() == 8);
  q.pop();
  CXX14_CHECK(q.top() == 5 && q.size() == 2);

  // push(tag)：可拷贝且支持 tag 移动的元素
  cxx14::priority_queue<Movable> qm;
  Movable m1(4), m2(9), m3(1);
  qm.push(cxx14::move(m1));
  qm.push(cxx14::move(m2));
  qm.push(cxx14::move(m3));
  CXX14_CHECK(qm.size() == 3 && qm.top().v == 9);
  qm.pop();
  CXX14_CHECK(qm.top().v == 4);

  // emplace 0~8
  cxx14::priority_queue<Eight> qe;
  qe.emplace();
  qe.emplace(1);
  qe.emplace(1, 2);
  qe.emplace(1, 2, 3);
  qe.emplace(1, 2, 3, 4);
  qe.emplace(1, 2, 3, 4, 5);
  qe.emplace(1, 2, 3, 4, 5, 6);
  qe.emplace(1, 2, 3, 4, 5, 6, 7);
  qe.emplace(1, 2, 3, 4, 5, 6, 7, 8);
  CXX14_CHECK(qe.size() == 9 && qe.top().total == 36);

  // swap 成员 / 自由函数
  cxx14::priority_queue<int> a, b;
  a.push(1);
  a.push(2);
  b.push(7);
  a.swap(b);
  CXX14_CHECK(a.top() == 7 && b.top() == 2);
  swap(a, b);
  CXX14_CHECK(a.top() == 2 && b.top() == 7);
}

// ---------------------------------------------------------------------------
// 4) 有状态比较器（拷贝进容器 + swap 随容器交换）
// ---------------------------------------------------------------------------
void
test_stateful_compare()
{
  StatefulCmp::calls = 0;
  StatefulCmp cmp(1); // mode 1：小于 → 大顶堆
  cxx14::priority_queue<int, cxx14::vector<int>, StatefulCmp> a(cmp);
  a.push(3);
  a.push(8);
  a.push(1);
  a.push(6);
  CXX14_CHECK(a.top() == 8);
  CXX14_CHECK(StatefulCmp::calls > 0); // 比较器确实被使用

  StatefulCmp cmp2(2); // mode 2：大于 → 小顶堆
  cxx14::priority_queue<int, cxx14::vector<int>, StatefulCmp> b(cmp2);
  b.push(3);
  b.push(8);
  b.push(1);
  b.push(6);
  CXX14_CHECK(b.top() == 1);

  // swap 后比较器状态随之交换：a 变成小顶堆语义、b 变成大顶堆语义
  a.swap(b);
  CXX14_CHECK(a.top() == 1);
  CXX14_CHECK(b.top() == 8);
  int before = StatefulCmp::calls;
  a.push(0);
  CXX14_CHECK(a.top() == 0); // 小顶堆
  CXX14_CHECK(StatefulCmp::calls > before);
}

// ---------------------------------------------------------------------------
// 5) 异常安全 + 分配计数配平
// ---------------------------------------------------------------------------
void
test_exception_and_alloc()
{
  // vector 强保证：push 拷贝抛异常时 size 不变、存活计数配平
  {
    cxx14::priority_queue<Throwing> q;
    q.push(Throwing(1));
    Throwing::throw_now = true;
    bool caught = false;
    try
      {
        Throwing t(2);
        q.push(t);
      }
    catch (int)
      {
        caught = true;
      }
    Throwing::throw_now = false;
    CXX14_CHECK(caught);
    CXX14_CHECK(q.size() == 1);
    CXX14_CHECK(Throwing::live == 1);
    q.pop();
    CXX14_CHECK(q.empty());
    CXX14_CHECK(Throwing::live == 0);
  }

  // 计数分配器：多次扩容后全部归还
  {
    CountState::allocs = 0;
    CountState::deallocs = 0;
    {
      cxx14::priority_queue<int, cxx14::vector<int, CountAlloc<int> > > q;
      for (int i = 0; i < 200; ++i)
        q.push((i * 37) % 101);
      CXX14_CHECK(q.size() == 200);
      CXX14_CHECK(CountState::allocs > 0);
    }
    CXX14_CHECK(CountState::allocs == CountState::deallocs);
  }
}

// ---------------------------------------------------------------------------
// 6) 随机操作序列与 std::priority_queue 差分 + pop 有序性
// ---------------------------------------------------------------------------
void
test_differential()
{
  // 大顶堆
  cxx14::priority_queue<int> a;
  std::priority_queue<int> b;
  int removed_a = 0;
  std::vector<int> removed_b;
  for (int i = 0; i < 400; ++i)
    {
      int op = (i * 43) % 4;
      int v = (i * 61) % 31;
      if (op < 2)
        {
          a.push(v);
          b.push(v);
        }
      else if (!a.empty())
        {
          CXX14_CHECK(a.top() == b.top());
          a.pop();
          b.pop();
          ++removed_a;
        }
      CXX14_CHECK(a.size() == b.size());
      if (!a.empty())
        CXX14_CHECK(a.top() == b.top());
    }
  CXX14_CHECK(removed_a > 0 && removed_a < 400);

  // 小顶堆
  cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > c;
  std::priority_queue<int, std::vector<int>, std::greater<int> > d;
  for (int i = 0; i < 200; ++i)
    {
      int v = (i * 67) % 23;
      c.push(v);
      d.push(v);
    }
  while (!c.empty())
    {
      CXX14_CHECK(c.top() == d.top());
      c.pop();
      d.pop();
    }

  // pop 序列有序（大顶堆：降序）
  int data[8] = { 5, 2, 9, 1, 7, 3, 8, 4 };
  cxx14::priority_queue<int> e(data, data + 8);
  int prev = e.top();
  e.pop();
  while (!e.empty())
    {
      CXX14_CHECK(e.top() <= prev);
      prev = e.top();
      e.pop();
    }
}

} // namespace

int
main()
{
  std::printf("== cxx14 priority_queue C++14 公开面自测（C++98）==\n");

  test_type_aliases();
  test_no_comparison_operators();
  test_constructors();
  test_modifiers();
  test_stateful_compare();
  test_exception_and_alloc();
  test_differential();

  std::printf("== %d checks, %d failures ==\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
