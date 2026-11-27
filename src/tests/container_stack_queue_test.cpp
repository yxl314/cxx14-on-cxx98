// src/tests/container_stack_queue_test.cpp
// cxx14/container/{stack,queue}.hpp 的 C++14 公开面自测 TU（纯 C++98）。
//
// 覆盖：
//   1) 类型别名全表（stack/queue）；
//   2) 构造：默认 / 显式底层容器 / 拷贝 / tag 移动 / tag 移动赋值；
//   3) stack：empty/size/top（const 两套）、push（const& 与 tag）、pop、
//      emplace 0~8、swap（成员 + 自由函数）、六个比较运算符；
//   4) queue：front/back（const 两套）、push/pop/emplace/swap/比较；
//   5) 自定义底层容器（仅提供适配器所需接口）；
//   6) 仅 tag 可移动、不可拷贝元素（用 vector 作 stack 底层）；
//   7) 异常安全（元素拷贝抛异常时容量/计数配平）与分配计数配平；
//   8) 随机操作序列与 std::stack / std::queue 对照（可观察行为一致）。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/container_stack_queue_test.cpp -pthread

#include <cxx14/container/container.hpp>

#include <cstdio>
#include <deque>
#include <stack>
#include <queue>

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
struct Movable
{
  int v;
  Movable() : v(0) {}
  explicit Movable(int __v) : v(__v) {}
  Movable(const cxx14::tag<Movable> &__t) : v(__t.get().v) {}
  Movable &
  operator=(const cxx14::tag<Movable> &__t)
  {
    v = __t.get().v;
    return *this;
  }
};

// 不可拷贝、仅 tag 可移动（vector 底层可用）
struct NonCopyable
{
  int v;
  explicit NonCopyable(int __v) : v(__v) {}
  NonCopyable(const cxx14::tag<NonCopyable> &__t) : v(__t.get().v) {}
  NonCopyable &
  operator=(const cxx14::tag<NonCopyable> &__t)
  {
    v = __t.get().v;
    return *this;
  }

private:
  NonCopyable(const NonCopyable &);
  NonCopyable &operator=(const NonCopyable &);
};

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
};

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

// 抛异常类型：拷贝构造在 throw_now 为真时抛异常；计数存活对象。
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
};
int Throwing::live = 0;
bool Throwing::throw_now = false;

// ---------------------------------------------------------------------------
// 自定义底层容器（仅实现适配器所需接口，证明 container_type 可替换）
// ---------------------------------------------------------------------------
template <typename T>
struct MyStackContainer
{
  typedef T value_type;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;

  cxx14::deque<T> d;

  bool
  empty() const
  {
    return d.empty();
  }
  size_type
  size() const
  {
    return d.size();
  }
  reference
  back()
  {
    return d.back();
  }
  const_reference
  back() const
  {
    return d.back();
  }
  void
  push_back(const T &__x)
  {
    d.push_back(__x);
  }
  void
  push_back(const cxx14::tag<T> &__x)
  {
    d.push_back(__x);
  }
  void
  pop_back()
  {
    d.pop_back();
  }
  void
  swap(MyStackContainer &__o)
  {
    d.swap(__o.d);
  }
  // 适配器比较运算按 [begin,end) 逐元素比较（见 stack.hpp 文档），
  // 自定义底层容器需提供 begin/end。
  typename cxx14::deque<T>::iterator
  begin()
  {
    return d.begin();
  }
  typename cxx14::deque<T>::iterator
  end()
  {
    return d.end();
  }
  typename cxx14::deque<T>::const_iterator
  begin() const
  {
    return d.begin();
  }
  typename cxx14::deque<T>::const_iterator
  end() const
  {
    return d.end();
  }
};

template <typename T>
struct MyQueueContainer
{
  typedef T value_type;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;

  cxx14::deque<T> d;

  bool
  empty() const
  {
    return d.empty();
  }
  size_type
  size() const
  {
    return d.size();
  }
  reference
  front()
  {
    return d.front();
  }
  const_reference
  front() const
  {
    return d.front();
  }
  reference
  back()
  {
    return d.back();
  }
  const_reference
  back() const
  {
    return d.back();
  }
  void
  push_back(const T &__x)
  {
    d.push_back(__x);
  }
  void
  push_back(const cxx14::tag<T> &__x)
  {
    d.push_back(__x);
  }
  void
  pop_front()
  {
    d.pop_front();
  }
  void
  swap(MyQueueContainer &__o)
  {
    d.swap(__o.d);
  }
  typename cxx14::deque<T>::iterator
  begin()
  {
    return d.begin();
  }
  typename cxx14::deque<T>::iterator
  end()
  {
    return d.end();
  }
  typename cxx14::deque<T>::const_iterator
  begin() const
  {
    return d.begin();
  }
  typename cxx14::deque<T>::const_iterator
  end() const
  {
    return d.end();
  }
};

// ---------------------------------------------------------------------------
// 1) 类型别名
// ---------------------------------------------------------------------------
void
test_type_aliases()
{
  typedef cxx14::stack<int> S;
  typedef cxx14::queue<int> Q;
  CXX14_CHECK((cxx14::is_same<S::value_type, int>::value));
  CXX14_CHECK((cxx14::is_same<S::container_type, cxx14::deque<int> >::value));
  CXX14_CHECK((cxx14::is_same<S::size_type, std::size_t>::value));
  CXX14_CHECK((cxx14::is_same<S::reference, int &>::value));
  CXX14_CHECK((cxx14::is_same<S::const_reference, const int &>::value));
  CXX14_CHECK((cxx14::is_same<Q::value_type, int>::value));
  CXX14_CHECK((cxx14::is_same<Q::container_type, cxx14::deque<int> >::value));
  CXX14_CHECK((cxx14::is_same<Q::reference, int &>::value));
  CXX14_CHECK((cxx14::is_same<Q::const_reference, const int &>::value));
}

// ---------------------------------------------------------------------------
// 2) stack：构造/赋值/访问/修改/比较
// ---------------------------------------------------------------------------
void
test_stack_basic()
{
  cxx14::stack<int> s;
  CXX14_CHECK(s.empty());
  CXX14_CHECK(s.size() == 0);

  s.push(1);
  s.push(2);
  s.push(3);
  CXX14_CHECK(!s.empty());
  CXX14_CHECK(s.size() == 3);
  CXX14_CHECK(s.top() == 3);
  CXX14_CHECK(static_cast<const cxx14::stack<int> &>(s).top() == 3);
  s.top() = 30; // reference 可写
  CXX14_CHECK(s.top() == 30);
  s.top() = 3;

  s.pop();
  CXX14_CHECK(s.size() == 2 && s.top() == 2);

  // 显式底层容器构造（预置元素 1,2,3；top 为 3）
  cxx14::deque<int> seed;
  seed.push_back(1);
  seed.push_back(2);
  seed.push_back(3);
  cxx14::stack<int> from_c(seed);
  CXX14_CHECK(from_c.size() == 3 && from_c.top() == 3);

  // 拷贝构造 / 拷贝赋值
  cxx14::stack<int> copied(from_c);
  CXX14_CHECK(copied == from_c);
  cxx14::stack<int> assigned;
  assigned = from_c;
  CXX14_CHECK(assigned == from_c);
  assigned.push(4);
  CXX14_CHECK(assigned != from_c);

  // tag 移动构造 / tag 移动赋值
  cxx14::stack<int> moved(cxx14::move(from_c));
  CXX14_CHECK(moved.size() == 3 && moved.top() == 3);
  cxx14::stack<int> tag_assigned;
  tag_assigned = cxx14::move(moved);
  CXX14_CHECK(tag_assigned.size() == 3 && tag_assigned.top() == 3);

  // push(tag)/emplace 0~8
  cxx14::stack<Movable> sm;
  Movable m(7);
  sm.push(cxx14::move(m));
  CXX14_CHECK(sm.top().v == 7);

  cxx14::stack<Eight> se;
  se.emplace();
  se.emplace(1);
  se.emplace(1, 2);
  se.emplace(1, 2, 3);
  se.emplace(1, 2, 3, 4);
  se.emplace(1, 2, 3, 4, 5);
  se.emplace(1, 2, 3, 4, 5, 6);
  se.emplace(1, 2, 3, 4, 5, 6, 7);
  se.emplace(1, 2, 3, 4, 5, 6, 7, 8); // 8 元上限
  CXX14_CHECK(se.size() == 9);
  CXX14_CHECK(se.top().total == 36);
  se.pop();
  CXX14_CHECK(se.top().total == 28);

  // swap 成员 / 自由函数
  cxx14::stack<int> a, b;
  a.push(1);
  b.push(2);
  b.push(3);
  a.swap(b);
  CXX14_CHECK(a.size() == 2 && a.top() == 3 && b.top() == 1);
  swap(a, b);
  CXX14_CHECK(a.size() == 1 && a.top() == 1 && b.top() == 3);

  // 六个比较运算符（按底层容器字典序）
  cxx14::stack<int> c1, c2;
  c1.push(1);
  c1.push(2);
  c2.push(1);
  c2.push(3);
  CXX14_CHECK(!(c1 == c2));
  CXX14_CHECK(c1 != c2);
  CXX14_CHECK(c1 < c2);
  CXX14_CHECK(!(c1 > c2));
  CXX14_CHECK(c1 <= c2);
  CXX14_CHECK(!(c1 >= c2));
  CXX14_CHECK(c1 == copied ? false : true); // 不同内容
  cxx14::stack<int> c3(c1);
  CXX14_CHECK(c1 == c3);
  CXX14_CHECK(c1 <= c3);
  CXX14_CHECK(c1 >= c3);
  CXX14_CHECK(c2 > c1);

  // 自定义底层容器
  cxx14::stack<int, MyStackContainer<int> > cs;
  cs.push(5);
  cs.push(6);
  CXX14_CHECK(cs.size() == 2 && cs.top() == 6);
  cs.pop();
  CXX14_CHECK(cs.top() == 5);
  cxx14::stack<int, MyStackContainer<int> > cs2;
  cs2.push(9);
  cs.swap(cs2);
  CXX14_CHECK(cs.top() == 9 && cs2.top() == 5);
  CXX14_CHECK(cs2 == cs2);
}

// ---------------------------------------------------------------------------
// 3) queue：构造/赋值/访问/修改/比较
// ---------------------------------------------------------------------------
void
test_queue_basic()
{
  cxx14::queue<int> q;
  CXX14_CHECK(q.empty() && q.size() == 0);

  q.push(1);
  q.push(2);
  q.push(3);
  CXX14_CHECK(!q.empty() && q.size() == 3);
  CXX14_CHECK(q.front() == 1);
  CXX14_CHECK(q.back() == 3);
  CXX14_CHECK(static_cast<const cxx14::queue<int> &>(q).front() == 1);
  CXX14_CHECK(static_cast<const cxx14::queue<int> &>(q).back() == 3);
  q.front() = 10; // reference 可写
  q.back() = 30;
  CXX14_CHECK(q.front() == 10 && q.back() == 30);
  q.front() = 1;
  q.back() = 3;

  q.pop();
  CXX14_CHECK(q.size() == 2 && q.front() == 2 && q.back() == 3);

  cxx14::deque<int> seed;
  seed.push_back(4);
  seed.push_back(5);
  cxx14::queue<int> from_c(seed);
  CXX14_CHECK(from_c.size() == 2 && from_c.front() == 4 && from_c.back() == 5);

  cxx14::queue<int> copied(from_c);
  CXX14_CHECK(copied == from_c);
  cxx14::queue<int> assigned;
  assigned = from_c;
  CXX14_CHECK(assigned == from_c);

  cxx14::queue<int> moved(cxx14::move(from_c));
  CXX14_CHECK(moved.size() == 2 && moved.front() == 4 && moved.back() == 5);
  cxx14::queue<int> tag_assigned;
  tag_assigned = cxx14::move(moved);
  CXX14_CHECK(tag_assigned.front() == 4);

  cxx14::queue<Movable> qm;
  Movable m(11);
  qm.push(cxx14::move(m));
  CXX14_CHECK(qm.front().v == 11 && qm.back().v == 11);

  cxx14::queue<Eight> qe;
  qe.emplace();
  qe.emplace(1);
  qe.emplace(1, 2);
  qe.emplace(1, 2, 3);
  qe.emplace(1, 2, 3, 4);
  qe.emplace(1, 2, 3, 4, 5);
  qe.emplace(1, 2, 3, 4, 5, 6);
  qe.emplace(1, 2, 3, 4, 5, 6, 7);
  qe.emplace(1, 2, 3, 4, 5, 6, 7, 8);
  CXX14_CHECK(qe.size() == 9);
  CXX14_CHECK(qe.front().total == 0);
  CXX14_CHECK(qe.back().total == 36);
  qe.pop();
  CXX14_CHECK(qe.front().total == 1);

  // swap
  cxx14::queue<int> a, b;
  a.push(1);
  a.push(2);
  b.push(3);
  a.swap(b);
  CXX14_CHECK(a.size() == 1 && a.front() == 3 && b.size() == 2);
  swap(a, b);
  CXX14_CHECK(a.front() == 1 && b.front() == 3);

  // 比较
  cxx14::queue<int> c1, c2;
  c1.push(1);
  c1.push(2);
  c2.push(1);
  c2.push(3);
  CXX14_CHECK(!(c1 == c2));
  CXX14_CHECK(c1 != c2);
  CXX14_CHECK(c1 < c2);
  CXX14_CHECK(!(c1 > c2));
  CXX14_CHECK(c1 <= c2);
  CXX14_CHECK(!(c1 >= c2));
  cxx14::queue<int> c3(c1);
  CXX14_CHECK(c1 == c3);
  CXX14_CHECK(c1 <= c3 && c1 >= c3);

  // 自定义底层容器
  cxx14::queue<int, MyQueueContainer<int> > cq;
  cq.push(5);
  cq.push(6);
  CXX14_CHECK(cq.front() == 5 && cq.back() == 6 && cq.size() == 2);
  cq.pop();
  CXX14_CHECK(cq.front() == 6);
  cxx14::queue<int, MyQueueContainer<int> > cq2;
  cq2.push(9);
  cq.swap(cq2);
  CXX14_CHECK(cq.front() == 9 && cq2.front() == 6);
}

// ---------------------------------------------------------------------------
// 4) 仅 tag 可移动、不可拷贝元素（stack + vector 底层）
//    边界：deque 的 tag push 是拷贝语义（deque 文档写明），因此默认 deque
//    不能承载不可拷贝元素；vector 的 tag push 才是转移。
// ---------------------------------------------------------------------------
void
test_move_only()
{
  cxx14::stack<NonCopyable, cxx14::vector<NonCopyable> > s;
  NonCopyable a(1);
  s.push(cxx14::move(a));
  s.emplace(2);
  s.emplace(3);
  CXX14_CHECK(s.size() == 3 && s.top().v == 3);
  s.pop();
  CXX14_CHECK(s.top().v == 2);
  CXX14_CHECK(s.size() == 2);
}

// ---------------------------------------------------------------------------
// 5) 异常安全 + 分配计数
// ---------------------------------------------------------------------------
void
test_exception_and_alloc()
{
  // stack<vector>：push 拷贝抛异常，vector 强保证，size 不变、存活计数配平
  {
    cxx14::stack<Throwing, cxx14::vector<Throwing> > s;
    s.push(Throwing(1));
    Throwing::throw_now = true;
    bool caught = false;
    try
      {
        Throwing t(2);
        s.push(t);
      }
    catch (int)
      {
        caught = true;
      }
    Throwing::throw_now = false;
    CXX14_CHECK(caught);
    CXX14_CHECK(s.size() == 1);
    CXX14_CHECK(Throwing::live == 1);
    s.pop();
    CXX14_CHECK(s.empty());
    CXX14_CHECK(Throwing::live == 0);
  }

  // queue<deque>：push 拷贝抛异常，size 不变、计数配平
  {
    cxx14::queue<Throwing> q;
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
  }

  // 计数分配器配平（stack + vector / queue + deque）
  {
    CountState::allocs = 0;
    CountState::deallocs = 0;
    {
      cxx14::stack<int, cxx14::vector<int, CountAlloc<int> > > s;
      for (int i = 0; i < 100; ++i)
        s.push(i);
      CXX14_CHECK(s.size() == 100 && s.top() == 99);
      CXX14_CHECK(CountState::allocs > 0);
    }
    CXX14_CHECK(CountState::allocs == CountState::deallocs);

    CountState::allocs = 0;
    CountState::deallocs = 0;
    {
      cxx14::queue<int, cxx14::deque<int, CountAlloc<int> > > q;
      for (int i = 0; i < 100; ++i)
        q.push(i);
      CXX14_CHECK(q.size() == 100 && q.front() == 0 && q.back() == 99);
      CXX14_CHECK(CountState::allocs > 0);
    }
    CXX14_CHECK(CountState::allocs == CountState::deallocs);
  }
}

// ---------------------------------------------------------------------------
// 6) 随机操作序列与 std::stack / std::queue 差分
// ---------------------------------------------------------------------------
void
test_differential()
{
  cxx14::stack<int> a;
  std::stack<int> b;
  for (int i = 0; i < 400; ++i)
    {
      int op = (i * 37) % 4;
      int v = (i * 53) % 23;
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
        }
      CXX14_CHECK(a.size() == b.size());
      CXX14_CHECK(a.empty() == b.empty());
      if (!a.empty())
        CXX14_CHECK(a.top() == b.top());
    }

  cxx14::queue<int> c;
  std::queue<int> d;
  for (int i = 0; i < 400; ++i)
    {
      int op = (i * 41) % 4;
      int v = (i * 59) % 17;
      if (op < 2)
        {
          c.push(v);
          d.push(v);
        }
      else if (!c.empty())
        {
          CXX14_CHECK(c.front() == d.front());
          c.pop();
          d.pop();
        }
      CXX14_CHECK(c.size() == d.size());
      if (!c.empty())
        CXX14_CHECK(c.front() == d.front() && c.back() == d.back());
    }
}

} // namespace

int
main()
{
  std::printf("== cxx14 stack/queue C++14 公开面自测（C++98）==\n");

  test_type_aliases();
  test_stack_basic();
  test_queue_basic();
  test_move_only();
  test_exception_and_alloc();
  test_differential();

  std::printf("== %d checks, %d failures ==\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
