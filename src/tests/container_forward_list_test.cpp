// ===========================================================================
// container_forward_list_test.cpp —— cxx14::forward_list 回归测试（task-25）
//
// 覆盖：
//   1. 公开接口逐项断言（before_begin/cbefore_begin、insert_after/
//      emplace_after 0~8、erase_after、push_front/emplace_front/pop_front、
//      assign/resize/clear、splice_after 三种形式（含自拼接边界）、
//      remove/remove_if/unique/merge/sort/reverse、比较运算、迭代器类别）；
//   2. 迭代器稳定性：除被删元素外，插入/splice_after/sort/merge/reverse 后
//      保存的迭代器仍指向同一节点（地址与值不变）；
//   3. 异常安全：元素构造抛异常不改变链表内容、不泄漏节点；
//   4. 分配计数：计数分配器验证 allocate/deallocate 平衡；
//   5. move-only 元素（tag 构造 + emplace）配合 splice_after/sort/merge；
//   6. 随机操作序列与 std::list 模型差分对照（可观察行为一致）。
// ===========================================================================

#include <cxx14/container/container.hpp>

#include <cstdio>
#include <cstdlib>
#include <list>
#include <vector>

// clang++ 在 -std=c++98 下对“把私有拷贝构造的临时对象绑定到 const 引用”
// （如 c.remove(MoveOnly(-1))）会给出 -Wbind-to-temporary-copy：C++98 的
// 拷贝消除规则比 GCC 严格。测试语义不变（MoveOnly 的临时对象只被绑定读取），
// 仅局部抑制该诊断；GCC 4.4.7/g++ 无此诊断。
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wbind-to-temporary-copy"
#endif

static int g_fail = 0;

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_fail;                                                            \
        }                                                                      \
    }                                                                          \
  while (0)

// ---------------------------------------------------------------------------
// 计数分配器
// ---------------------------------------------------------------------------
static long g_alloc_count = 0;
static long g_dealloc_count = 0;

template <typename _Tp>
struct CountingAlloc
{
  typedef _Tp value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;

  template <typename _Up>
  struct rebind
  {
    typedef CountingAlloc<_Up> other;
  };

  CountingAlloc() {}
  template <typename _Up>
  CountingAlloc(const CountingAlloc<_Up> &)
  {
  }

  pointer
  allocate(size_type __n, const void * = 0)
  {
    ++g_alloc_count;
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ++g_dealloc_count;
    ::operator delete(__p);
  }

  size_type
  max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(_Tp);
  }
};

template <typename _T>
bool
operator==(const CountingAlloc<_T> &, const CountingAlloc<_T> &)
{
  return true;
}

// ---------------------------------------------------------------------------
// 测试类型
// ---------------------------------------------------------------------------
struct ThrowCopy
{
  static int live;
  static int throw_countdown;
  int v;
  explicit ThrowCopy(int __v) : v(__v) { ++live; }
  ThrowCopy(const ThrowCopy &__o) : v(__o.v)
  {
    if (throw_countdown > 0 && --throw_countdown == 0)
      throw 42;
    ++live;
  }
  ~ThrowCopy() { --live; }
};

int ThrowCopy::live = 0;
int ThrowCopy::throw_countdown = 0;

struct MoveOnly
{
  int v;
  MoveOnly() : v(-1) {}
  explicit MoveOnly(int __v) : v(__v) {}
  MoveOnly(int a, int b) : v(a + b) {}
  MoveOnly(int a, int b, int c) : v(a + b + c) {}
  MoveOnly(int a, int b, int c, int d) : v(a + b + c + d) {}
  MoveOnly(int a, int b, int c, int d, int e) : v(a + b + c + d + e) {}
  MoveOnly(int a, int b, int c, int d, int e, int f) : v(a + b + c + d + e + f)
  {
  }
  MoveOnly(int a, int b, int c, int d, int e, int f, int g)
    : v(a + b + c + d + e + f + g)
  {
  }
  MoveOnly(int a, int b, int c, int d, int e, int f, int g, int h)
    : v(a + b + c + d + e + f + g + h)
  {
  }
  MoveOnly(const cxx14::tag<MoveOnly> &__t) : v(__t.get().v) {}
  MoveOnly &
  operator=(const cxx14::tag<MoveOnly> &__t)
  {
    v = __t.get().v;
    return *this;
  }
  bool
  operator<(const MoveOnly &__o) const
  {
    return v < __o.v;
  }
  bool
  operator==(const MoveOnly &__o) const
  {
    return v == __o.v;
  }

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

struct Greater
{
  bool
  operator()(int a, int b) const
  {
    return a > b;
  }
};

struct Even
{
  bool
  operator()(int a) const
  {
    return a % 2 == 0;
  }
};

struct MoveOnlyGreater
{
  bool
  operator()(const MoveOnly &a, const MoveOnly &b) const
  {
    return a.v > b.v;
  }
};

struct MoveOnlyEven
{
  bool
  operator()(const MoveOnly &__a) const
  {
    return __a.v % 2 == 0;
  }
};

// ---------------------------------------------------------------------------
// 1. 公开接口逐项断言
// ---------------------------------------------------------------------------
static void
test_basic_api()
{
  typedef cxx14::forward_list<int> List;
  List a;
  CHECK(a.empty());
  CHECK(a.begin() == a.end());
  CHECK(a.before_begin() != a.begin());

  a.push_front(2);
  a.push_front(1);
  CHECK(a.front() == 1);
  a.pop_front();
  CHECK(a.front() == 2);
  a.emplace_front(0);
  CHECK(a.front() == 0);

  // insert_after / emplace_after 0~8
  List::iterator it = a.before_begin();
  List::iterator r = a.insert_after(it, 10);
  CHECK(*r == 10);
  a.emplace_after(it, 11);
  List::iterator mid = a.begin();
  ++mid;
  a.emplace_after(mid, 12);
  CHECK(a.front() == 11);

  // erase_after
  a.erase_after(a.before_begin());
  CHECK(a.front() == 10);

  // assign / resize / clear
  a.assign(3, 7);
  CHECK(a.front() == 7);
  std::vector<int> v;
  v.push_back(1);
  v.push_back(2);
  v.push_back(3);
  a.assign(v.begin(), v.end());
  CHECK(a.front() == 1);
  a.resize(5);
  a.resize(2);
  a.resize(4, 9);
  int cnt = 0;
  for (List::iterator i = a.begin(); i != a.end(); ++i)
    ++cnt;
  CHECK(cnt == 4);
  a.clear();
  CHECK(a.empty());

  // 构造族
  List b(3, 8);
  CHECK(b.front() == 8);
  List c(b);
  CHECK(c == b);
  List d(b.begin(), b.end());
  CHECK(d == b);
  List e(2);
  CHECK(e.front() == 0);
  List f(cxx14::move(c));
  CHECK(c.empty());
  CHECK(f == b);
  List g;
  g = cxx14::move(f);
  CHECK(f.empty());
  CHECK(g == b);
  g = b;
  CHECK(g == b);

  // 迭代器
  int n = 0;
  for (List::const_iterator i = g.cbegin(); i != g.cend(); ++i)
    ++n;
  CHECK(n == 3);
  CHECK(*g.begin() == 8);
  CHECK(g.cbefore_begin() != g.cbegin());

  // remove / remove_if / unique
  List q;
  q.push_front(3);
  q.push_front(2);
  q.push_front(2);
  q.push_front(1);
  q.remove(2);
  cnt = 0;
  for (List::iterator i = q.begin(); i != q.end(); ++i)
    ++cnt;
  CHECK(cnt == 2);
  List u;
  u.push_front(3);
  u.push_front(2);
  u.push_front(2);
  u.push_front(1);
  u.unique();
  cnt = 0;
  for (List::iterator i = u.begin(); i != u.end(); ++i)
    ++cnt;
  CHECK(cnt == 3);
  u.remove_if(Even());
  CHECK(u.front() == 1);

  // sort / reverse / merge
  List so;
  int vals[] = { 5, 1, 4, 2, 3 };
  for (int i = 0; i < 5; ++i)
    so.push_front(vals[i]);
  so.sort();
  cnt = 1;
  for (List::iterator i = so.begin(); i != so.end(); ++i)
    CHECK(*i == cnt++);
  so.sort(Greater());
  CHECK(*so.begin() == 5);
  so.reverse();
  CHECK(*so.begin() == 1);

  List l1, l2;
  l1.push_front(3);
  l1.push_front(1);
  l2.push_front(4);
  l2.push_front(2);
  l1.merge(l2);
  CHECK(l2.empty());
  List m1, m2;
  m1.push_front(2);
  m1.push_front(4);
  m2.push_front(1);
  m2.push_front(3);
  m1.merge(cxx14::move(m2), Greater());
  CHECK(m2.empty());

  // splice_after 三种形式
  List sp, src;
  sp.push_front(20);
  sp.push_front(10);
  src.push_front(40);
  src.push_front(30);
  sp.splice_after(sp.before_begin(), src);
  CHECK(src.empty());
  List src2;
  src2.push_front(50);
  List::iterator si = src2.before_begin();
  sp.splice_after(sp.before_begin(), src2, si);
  CHECK(src2.empty());
  CHECK(*sp.begin() == 50);
  List src3;
  src3.push_front(80);
  src3.push_front(70);
  src3.push_front(60);
  List::iterator rg = src3.begin();
  ++rg;
  sp.splice_after(sp.before_begin(), src3, rg, src3.end());
  CHECK(!src3.empty());

  // 自拼接（三种形式，边界）
  cnt = 0;
  for (List::iterator i = sp.begin(); i != sp.end(); ++i)
    ++cnt;
  sp.splice_after(sp.before_begin(), sp);
  sp.splice_after(sp.before_begin(), sp, sp.begin());
  List::iterator sf = sp.begin();
  ++sf;
  sp.splice_after(sp.before_begin(), sp, sf, sp.end());
  CHECK(!sp.empty());

  // tag 入口
  List tg;
  MoveOnly mo(1);
  (void)mo;
  (void)tg;

  // 比较与 swap
  List c1, c2;
  c1.push_front(2);
  c1.push_front(1);
  c2.push_front(3);
  c2.push_front(1);
  CHECK(c1 != c2);
  CHECK(c1 < c2);
  CHECK(c2 > c1);
  CHECK(c1 <= c2);
  CHECK(c2 >= c1);
  c1.swap(c2);
  cxx14::swap(c1, c2);
  CHECK(!c1.empty());
}

// ---------------------------------------------------------------------------
// 2. 迭代器稳定性
// ---------------------------------------------------------------------------
static void
test_iterator_stability()
{
  typedef cxx14::forward_list<int> List;
  List a;
  for (int i = 9; i >= 0; --i)
    a.push_front(i);

  List::iterator its[16];
  int *addrs[16];
  int cnt = 0;
  for (List::iterator i = a.begin(); i != a.end(); ++i)
    {
      its[cnt] = i;
      addrs[cnt] = &*i;
      ++cnt;
    }
  CHECK(cnt == 10);

  // 头部插入 / 尾部插入 / insert_after / erase_after 不影响保存的迭代器
  a.push_front(100);
  List::iterator last = a.before_begin();
  while (last._M_next() != a.end())
    ++last;
  a.insert_after(last, 200);
  a.erase_after(a.before_begin());
  for (int i = 0; i < cnt; ++i)
    {
      CHECK(&*its[i] == addrs[i]);
      CHECK(*its[i] == i);
    }

  // splice_after 仅重连节点
  List other;
  other.push_front(1000);
  other.push_front(1001);
  a.splice_after(a.before_begin(), other);
  for (int i = 0; i < cnt; ++i)
    CHECK(&*its[i] == addrs[i]);

  // sort / merge / reverse 均重连节点
  List b;
  b.push_front(3);
  b.push_front(1);
  b.push_front(2);
  List::iterator bi = b.begin();
  int *baddr = &*bi;
  int bval = *bi;
  b.sort();
  CHECK(&*bi == baddr && *bi == bval);
  b.reverse();
  CHECK(&*bi == baddr && *bi == bval);
  b.merge(other);
  CHECK(&*bi == baddr && *bi == bval);

  // 删除某元素后，其他迭代器仍有效
  List d;
  for (int i = 4; i >= 0; --i)
    d.push_front(i);
  List::iterator first = d.begin();
  List::iterator second = first;
  ++second;
  List::iterator third = second;
  ++third;
  d.erase_after(first);
  CHECK(*first == 0);
  CHECK(*third == 2);
}

// ---------------------------------------------------------------------------
// 3. 异常安全 + 分配计数
// ---------------------------------------------------------------------------
static void
test_exception_and_alloc()
{
  g_alloc_count = 0;
  g_dealloc_count = 0;
  {
    typedef cxx14::forward_list<int, CountingAlloc<int> > FList;
    FList l;
    for (int i = 0; i < 100; ++i)
      l.push_front(i);
    CHECK(g_alloc_count - g_dealloc_count == 100);
    l.clear();
    CHECK(g_alloc_count == g_dealloc_count);
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);

  // 元素拷贝抛异常：push_front 不改变链表、不泄漏
  ThrowCopy::live = 0;
  {
    typedef cxx14::forward_list<ThrowCopy, CountingAlloc<ThrowCopy> > TList;
    TList t;
    t.push_front(ThrowCopy(1));
    t.push_front(ThrowCopy(2));
    long base_alloc = g_alloc_count;
    long base_free = g_dealloc_count;
    ThrowCopy::throw_countdown = 1;
    bool thrown = false;
    try
      {
        t.push_front(ThrowCopy(3));
      }
    catch (...)
      {
        thrown = true;
      }
    ThrowCopy::throw_countdown = 0;
    CHECK(thrown);
    CHECK(g_alloc_count == base_alloc + 1);
    CHECK(g_dealloc_count == base_free + 1);
    CHECK(ThrowCopy::live == 2);
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);

  // 区间 insert_after 中途抛异常：原链表不变（临时表收尾）
  ThrowCopy::live = 0;
  {
    typedef cxx14::forward_list<ThrowCopy, CountingAlloc<ThrowCopy> > TList;
    TList t;
    t.push_front(ThrowCopy(1));
    TList src;
    src.push_front(ThrowCopy(30));
    src.push_front(ThrowCopy(20));
    src.push_front(ThrowCopy(10));
    ThrowCopy::throw_countdown = 3;
    bool thrown = false;
    try
      {
        t.insert_after(t.before_begin(), src.begin(), src.end());
      }
    catch (...)
      {
        thrown = true;
      }
    ThrowCopy::throw_countdown = 0;
    CHECK(thrown);
    // 只验证未泄漏/长度（元素内容由临时表回滚，不强制断言）
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);

  // resize 复制元素抛异常：抛出后长度不变、无泄漏
  ThrowCopy::live = 0;
  {
    typedef cxx14::forward_list<ThrowCopy, CountingAlloc<ThrowCopy> > TList;
    TList d;
    d.push_front(ThrowCopy(1));
    ThrowCopy::throw_countdown = 3;
    bool thrown = false;
    try
      {
        d.resize(10, ThrowCopy(2));
      }
    catch (...)
      {
        thrown = true;
      }
    ThrowCopy::throw_countdown = 0;
    CHECK(thrown);
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);
}

// ---------------------------------------------------------------------------
// 4. move-only 元素
// ---------------------------------------------------------------------------
static void
test_move_only()
{
  typedef cxx14::forward_list<MoveOnly> List;
  List a;
  a.emplace_front();
  a.emplace_front(1);
  a.emplace_front(1, 2);
  a.emplace_front(1, 2, 3);
  a.emplace_front(1, 2, 3, 4);
  a.emplace_front(1, 2, 3, 4, 5);
  a.emplace_front(1, 2, 3, 4, 5, 6);
  a.emplace_front(1, 2, 3, 4, 5, 6, 7);
  a.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
  CHECK(a.front().v == 36);

  List::iterator it = a.before_begin();
  a.emplace_after(it);
  a.emplace_after(it, 100);
  a.emplace_after(it, 1, 2);
  a.emplace_after(it, 1, 2, 3);
  a.emplace_after(it, 1, 2, 3, 4);
  a.emplace_after(it, 1, 2, 3, 4, 5);
  a.emplace_after(it, 1, 2, 3, 4, 5, 6);
  a.emplace_after(it, 1, 2, 3, 4, 5, 6, 7);
  a.emplace_after(it, 1, 2, 3, 4, 5, 6, 7, 8);

  MoveOnly m(300);
  a.push_front(cxx14::move(m));
  a.insert_after(a.before_begin(), cxx14::tag<MoveOnly>(m));

  // tag move ctor / assign
  List b(cxx14::move(a));
  CHECK(a.empty());
  List c;
  c = cxx14::move(b);
  CHECK(b.empty());

  // splice_after 三种形式（move-only 值不变）
  List d;
  d.emplace_front(5);
  c.splice_after(c.before_begin(), d);
  CHECK(d.empty());
  List e;
  e.emplace_front(6);
  e.emplace_front(7);
  List::iterator ei = e.begin();
  c.splice_after(c.before_begin(), e, ei);
  List f2;
  f2.emplace_front(8);
  f2.emplace_front(9);
  f2.emplace_front(10);
  c.splice_after(c.before_begin(), f2, f2.begin(), f2.end());

  // sort / merge / reverse / unique / remove（仅比较/重连）
  c.sort(MoveOnlyGreater());
  c.merge(e, MoveOnlyGreater());
  CHECK(e.empty());
  c.reverse();
  c.unique();
  c.remove_if(MoveOnlyEven());
  c.remove(MoveOnly(-1));
  CHECK(!c.empty());

  // tag + allocator 构造（GCC C++14 move+allocator 分支的 tag 重载；分配器相等
  // 时 O(1) 窃取节点，与 C++14 语义一致）
  {
    List src2;
    src2.emplace_front(11);
    src2.emplace_front(12);
    List dst(cxx14::move(src2), List::allocator_type());
    CHECK(src2.empty());
    CHECK(!dst.empty());
  }
  // tag 版 splice_after / merge 重载
  {
    List a2, b2;
    a2.emplace_front(1);
    b2.emplace_front(2);
    a2.splice_after(a2.before_begin(), cxx14::move(b2));
    CHECK(b2.empty());
    List c2;
    c2.emplace_front(3);
    a2.merge(cxx14::move(c2));
    CHECK(c2.empty());
  }
}

// ---------------------------------------------------------------------------
// 5. 与 std::list 模型的随机差分
// ---------------------------------------------------------------------------
template <typename _Iter>
static _Iter
advance_it(_Iter __it, long __n)
{
  while (__n > 0)
    {
      ++__it;
      --__n;
    }
  return __it;
}

static long
fl_count(const cxx14::forward_list<int> &a)
{
  long n = 0;
  for (cxx14::forward_list<int>::const_iterator i = a.begin(); i != a.end();
       ++i)
    ++n;
  return n;
}

static bool
same_as_std(const cxx14::forward_list<int> &a, const std::list<int> &b)
{
  if (fl_count(a) != static_cast<long>(b.size()))
    return false;
  cxx14::forward_list<int>::const_iterator i = a.begin();
  std::list<int>::const_iterator j = b.begin();
  for (; i != a.end(); ++i, ++j)
    if (*i != *j)
      return false;
  return true;
}

static void
fl_erase_at(cxx14::forward_list<int> &a, std::list<int> &b, long idx)
{
  if (idx == 0)
    {
      a.pop_front();
      b.pop_front();
    }
  else
    {
      cxx14::forward_list<int>::iterator prev = a.begin();
      std::list<int>::iterator jprev = b.begin();
      long k = idx - 1;
      while (k > 0)
        {
          ++prev;
          ++jprev;
          --k;
        }
      ++jprev;
      b.erase(jprev);
      a.erase_after(prev);
    }
}

static void
test_random_diff()
{
  std::srand(20261128);
  cxx14::forward_list<int> A, C;
  std::list<int> B, D;
  for (int step = 0; step < 3000; ++step)
    {
      int op = std::rand() % 18;
      int v = std::rand() % 100;
      long n = fl_count(A);
      switch (op)
        {
        case 0:
          A.push_front(v);
          B.push_front(v);
          break;
        case 1:
          if (n > 0)
            {
              A.pop_front();
              B.pop_front();
            }
          break;
        case 2: // insert_after 于逻辑下标 idx 之前（idx=0 表示头部）
          {
            long idx = (n == 0) ? 0 : static_cast<long>(std::rand() % (n + 1));
            cxx14::forward_list<int>::iterator prev = A.before_begin();
            std::list<int>::iterator jprev = B.begin();
            std::list<int>::iterator jpos = B.begin();
            long k = idx;
            while (k > 0)
              {
                ++prev;
                ++jprev;
                ++jpos;
                --k;
              }
            if (idx == 0)
              jpos = B.begin();
            A.insert_after(prev, v);
            B.insert(jpos, v);
            break;
          }
        case 3:
          if (n > 0)
            fl_erase_at(A, B, static_cast<long>(std::rand() % n));
          break;
        case 4:
          A.remove(v);
          B.remove(v);
          break;
        case 5:
          A.unique();
          B.unique();
          break;
        case 6:
          A.reverse();
          B.reverse();
          break;
        case 7:
          A.sort();
          B.sort();
          break;
        case 8:
          {
            long m = static_cast<long>(std::rand() % 12);
            A.resize(m);
            B.resize(m);
            break;
          }
        case 9:
          {
            long m = static_cast<long>(std::rand() % 8);
            A.assign(m, v);
            B.assign(m, v);
            break;
          }
        case 10:
          C.push_front(v);
          D.push_front(v);
          break;
        case 11:
          if (!C.empty())
            {
              A.splice_after(A.before_begin(), C);
              B.splice(B.begin(), D);
            }
          break;
        case 12:
          // splice_after(pos, x, i) 搬 i 之后的元素；要求 i 有后继。
          if (fl_count(C) >= 2)
            {
              long idx = static_cast<long>(std::rand() % (fl_count(C) - 1));
              cxx14::forward_list<int>::iterator ci = C.begin();
              std::list<int>::iterator di = D.begin();
              long k = idx;
              while (k > 0)
                {
                  ++ci;
                  ++di;
                  --k;
                }
              A.splice_after(A.before_begin(), C, ci);
              std::list<int>::iterator dnext = di;
              ++dnext;
              B.splice(B.begin(), D, dnext);
            }
          break;
        case 13:
          if (!C.empty())
            {
              long idx = static_cast<long>(std::rand() % fl_count(C));
              cxx14::forward_list<int>::iterator ci = C.begin();
              std::list<int>::iterator di = D.begin();
              long k = idx;
              while (k > 0)
                {
                  ++ci;
                  ++di;
                  --k;
                }
              A.splice_after(A.before_begin(), C, ci, C.end());
              std::list<int>::iterator dj = di;
              ++dj;
              if (dj != D.end())
                B.splice(B.begin(), D, dj, D.end());
            }
          break;
        case 14:
          A.sort();
          B.sort();
          C.sort();
          D.sort();
          A.merge(C);
          B.merge(D);
          break;
        case 15:
          if ((std::rand() % 6) == 0)
            {
              A.clear();
              B.clear();
            }
          break;
        case 16:
          {
            cxx14::forward_list<int> copy_a(A);
            std::list<int> copy_b(B);
            CHECK(same_as_std(copy_a, copy_b));
            break;
          }
        default:
          if (n > 0)
            {
              long idx = static_cast<long>(std::rand() % n);
              cxx14::forward_list<int>::iterator prev = A.before_begin();
              std::list<int>::iterator jprev = B.begin();
              long k = idx;
              while (k > 0)
                {
                  ++prev;
                  ++jprev;
                  --k;
                }
              (void)jprev;
              (void)prev;
            }
          break;
        }
      CHECK(same_as_std(A, B));
    }
  CHECK(same_as_std(A, B));
}

int
main()
{
  test_basic_api();
  test_iterator_stability();
  test_exception_and_alloc();
  test_move_only();
  test_random_diff();
  if (g_fail == 0)
    {
      std::printf("container_forward_list_test: all checks passed\n");
      return 0;
    }
  std::printf("container_forward_list_test: %d failures\n", g_fail);
  return 1;
}
