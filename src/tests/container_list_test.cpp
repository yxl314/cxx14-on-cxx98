// ===========================================================================
// container_list_test.cpp —— cxx14::list 回归测试（task-25）
//
// 覆盖：
//   1. 公开接口逐项断言（构造族/赋值/插入删除/emplace 0~8/tag 移动入口/
//      splice 三种形式（含自拼接）/remove/remove_if/unique/merge/sort/
//      reverse/resize/swap/比较运算/迭代器类别）；
//   2. 迭代器稳定性：除被删元素外，插入/splice/sort/merge/reverse 后保存的
//      迭代器仍指向同一节点（地址与值不变）；
//   3. 异常安全：元素构造抛异常不改变链表内容、不泄漏节点；
//   4. 分配计数：计数分配器验证 allocate/deallocate 平衡；
//   5. move-only 元素类型（tag 构造 + emplace）配合 splice/sort/merge 等；
//   6. 随机操作序列与 std::list 差分对照（可观察行为逐项一致）。
//
// 断言：CHECK（失败打印文件:行）。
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
// 计数分配器（验证节点分配/释放平衡）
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

struct ThrowDefault
{
  static int live;
  static int throw_countdown;
  int v;
  ThrowDefault() : v(0)
  {
    if (throw_countdown > 0 && --throw_countdown == 0)
      throw 7;
    ++live;
  }
  ~ThrowDefault() { --live; }
};

int ThrowDefault::live = 0;
int ThrowDefault::throw_countdown = 0;

// move-only 元素：私有拷贝，tag 构造 + 多参构造（emplace 0~8）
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

struct MoveOnlyEven
{
  bool
  operator()(const MoveOnly &__a) const
  {
    return __a.v % 2 == 0;
  }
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

// C++14 口径验证：只可默认构造、不可拷贝的类型（list(n)/resize(n) 只要求
// DefaultInsertable，不得退化为“拷贝 value_type() 临时对象”的 C++98 语义）。
struct DefaultOnly
{
  int v;
  DefaultOnly() : v(7) {}
  ~DefaultOnly() {}

private:
  DefaultOnly(const DefaultOnly &);
  DefaultOnly &operator=(const DefaultOnly &);
};

// 有状态分配器（非 empty => is_always_equal=false），用于验证 C++14 口径下
// “分配器不等时逐元素移动/赋值”的 _M_move_assign(false_type) 路径。
template <typename _Tp>
struct StatefulAlloc
{
  typedef _Tp value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  int id;

  template <typename _Up>
  struct rebind
  {
    typedef StatefulAlloc<_Up> other;
  };

  StatefulAlloc(int __id = 0) : id(__id) {}
  template <typename _Up>
  StatefulAlloc(const StatefulAlloc<_Up> &__x) : id(__x.id)
  {
  }

  pointer
  allocate(size_type __n)
  {
    ++g_alloc_count;
    return static_cast<pointer>(std::malloc(__n * sizeof(_Tp)));
  }
  void
  deallocate(pointer __p, size_type)
  {
    ++g_dealloc_count;
    std::free(__p);
  }
  size_type
  max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(_Tp);
  }
};

template <typename _T>
bool
operator==(const StatefulAlloc<_T> &__a, const StatefulAlloc<_T> &__b)
{
  return __a.id == __b.id;
}

template <typename _T>
bool
operator!=(const StatefulAlloc<_T> &__a, const StatefulAlloc<_T> &__b)
{
  return __a.id != __b.id;
}

// ---------------------------------------------------------------------------
// 1. 公开接口逐项断言
// ---------------------------------------------------------------------------
static void
test_basic_api()
{
  typedef cxx14::list<int> List;
  List a;
  CHECK(a.empty());
  CHECK(a.size() == 0);
  CHECK(a.begin() == a.end());

  a.push_back(1);
  a.push_back(2);
  a.push_front(0);
  CHECK(a.size() == 3);
  CHECK(a.front() == 0);
  CHECK(a.back() == 2);

  // insert / emplace 0~8
  List::iterator it = a.begin();
  ++it;
  a.insert(it, 10);
  a.emplace(it, 11);
  a.emplace_back(12);
  a.emplace_front(-1);
  CHECK(a.size() == 7);
  CHECK(a.front() == -1);
  CHECK(a.back() == 12);

  // erase / pop
  a.erase(a.begin());
  a.pop_front();
  a.pop_back();
  CHECK(!a.empty());

  // resize
  List r;
  r.resize(3);
  CHECK(r.size() == 3);
  r.resize(5, 9);
  CHECK(r.size() == 5 && r.back() == 9);
  r.resize(2);
  CHECK(r.size() == 2);

  // assign
  List s;
  s.assign(4, 7);
  CHECK(s.size() == 4 && s.front() == 7);
  std::vector<int> v;
  v.push_back(1);
  v.push_back(2);
  v.push_back(3);
  s.assign(v.begin(), v.end());
  CHECK(s.size() == 3 && s.front() == 1 && s.back() == 3);

  // copy / tag move / assignment
  List c(s);
  CHECK(c == s);
  List mv(cxx14::move(c));
  CHECK(c.empty());
  CHECK(mv == s);
  c = cxx14::move(mv);
  CHECK(mv.empty());
  CHECK(c == s);
  c = s;
  CHECK(c == s);

  // 双向迭代 / reverse_iterator
  int n = 0;
  for (List::const_iterator i = c.begin(); i != c.end(); ++i)
    ++n;
  CHECK(n == 3);
  n = 0;
  for (List::reverse_iterator i = c.rbegin(); i != c.rend(); ++i)
    ++n;
  CHECK(n == 3);
  CHECK(*c.rbegin() == c.back());

  // remove / remove_if / unique
  List q;
  q.push_back(1);
  q.push_back(2);
  q.push_back(2);
  q.push_back(3);
  q.push_back(2);
  q.remove(2);
  CHECK(q.size() == 2);
  List u;
  u.push_back(1);
  u.push_back(1);
  u.push_back(2);
  u.push_back(2);
  u.push_back(3);
  u.unique();
  CHECK(u.size() == 3);
  u.remove_if(Even());
  CHECK(u.size() == 2 && u.front() == 1 && u.back() == 3);

  // sort / reverse / merge
  List so;
  int vals[] = { 5, 1, 4, 2, 3 };
  for (int i = 0; i < 5; ++i)
    so.push_back(vals[i]);
  so.sort();
  n = 1;
  for (List::const_iterator i = so.begin(); i != so.end(); ++i)
    CHECK(*i == n++);
  so.sort(Greater());
  CHECK(*so.begin() == 5 && *so.rbegin() == 1);
  so.reverse();
  CHECK(*so.begin() == 1);

  List l1, l2;
  l1.push_back(1);
  l1.push_back(3);
  l2.push_back(2);
  l2.push_back(4);
  l1.merge(l2);
  CHECK(l2.empty() && l1.size() == 4);
  List m1, m2;
  m1.push_back(4);
  m1.push_back(2);
  m2.push_back(3);
  m2.push_back(1);
  m1.merge(cxx14::move(m2), Greater());
  CHECK(m2.empty());

  // splice 整表 / 单元素 / 区间 + tag 入口 + 自拼接
  List sp;
  sp.push_back(10);
  sp.push_back(20);
  List src;
  src.push_back(30);
  src.push_back(40);
  sp.splice(sp.end(), src);
  CHECK(src.empty() && sp.size() == 4);
  List src2;
  src2.push_back(50);
  List::iterator si = src2.begin();
  sp.splice(sp.begin(), src2, si);
  CHECK(src2.empty() && sp.front() == 50);
  List src3;
  src3.push_back(60);
  src3.push_back(70);
  src3.push_back(80);
  List::iterator f = src3.begin();
  ++f;
  sp.splice(sp.begin(), src3, f, src3.end());
  CHECK(src3.size() == 1 && sp.size() == 7);
  List src4;
  src4.push_back(90);
  src4.push_back(91);
  sp.splice(sp.begin(), cxx14::move(src4));
  CHECK(src4.empty());
  // 自拼接（整表 / 单元素 / 区间，自身）
  std::size_t before = sp.size();
  sp.splice(sp.end(), sp);
  sp.splice(sp.begin(), sp, sp.begin());
  List::iterator sf = sp.begin();
  ++sf;
  if (sf != sp.end())
    sp.splice(sp.begin(), sp, sf, sp.end());
  CHECK(sp.size() == before);

  // 比较运算与 swap
  List cmp1, cmp2;
  cmp1.push_back(1);
  cmp1.push_back(2);
  cmp2.push_back(1);
  cmp2.push_back(3);
  CHECK(cmp1 != cmp2);
  CHECK(cmp1 < cmp2);
  CHECK(cmp2 > cmp1);
  CHECK(cmp1 <= cmp2);
  CHECK(cmp2 >= cmp1);
  cmp1.swap(cmp2);
  cxx14::swap(cmp1, cmp2);
  CHECK(cmp1.size() == 2);

  // tag 版 insert/push
  List tm;
  MoveOnly mo(1);
  // 用 MoveOnly 专测（int 版 tag 不适用）
  (void)tm;
}

// ---------------------------------------------------------------------------
// 2. 迭代器稳定性
// ---------------------------------------------------------------------------
static void
test_iterator_stability()
{
  typedef cxx14::list<int> List;
  List a;
  for (int i = 0; i < 10; ++i)
    a.push_back(i);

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

  // 在前/中/后插入、删除不相关节点
  a.insert(a.begin(), 100);
  a.erase(a.begin()); // 删除新插入节点（不在保存的迭代器集合中）
  a.push_back(200);
  a.push_front(300);

  for (int i = 0; i < cnt; ++i)
    {
      CHECK(&*its[i] == addrs[i]);
      CHECK(*its[i] == i);
    }

  // splice 不使迭代器失效
  List other;
  other.push_back(1000);
  other.push_back(1001);
  a.splice(a.end(), other);
  for (int i = 0; i < cnt; ++i)
    CHECK(&*its[i] == addrs[i]);

  // sort / merge / reverse 都是重连节点（值不变的迭代器仍有效）
  List b;
  b.push_back(3);
  b.push_back(1);
  b.push_back(2);
  List::iterator bi = b.begin();
  int *baddr = &*bi;
  int bval = *bi;
  b.sort();
  CHECK(&*bi == baddr);
  CHECK(*bi == bval);
  b.reverse();
  CHECK(&*bi == baddr);
  b.merge(other);
  CHECK(&*bi == baddr);

  // 被删元素之外：erase 后其余迭代器有效
  List d;
  for (int i = 0; i < 5; ++i)
    d.push_back(i);
  List::iterator first = d.begin();
  List::iterator second = first;
  ++second;
  List::iterator third = second;
  ++third;
  d.erase(second);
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
    typedef cxx14::list<int, CountingAlloc<int> > CList;
    CList l;
    for (int i = 0; i < 100; ++i)
      l.push_back(i);
    CHECK(g_alloc_count - g_dealloc_count == 100);
    l.clear();
    CHECK(g_alloc_count == g_dealloc_count);
    for (int i = 0; i < 10; ++i)
      l.push_front(i);
    CHECK(l.size() == 10);
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);
  CHECK(ThrowDefault::live == 0);

  // 元素拷贝构造抛异常：push_back 不改变链表、不泄漏
  ThrowCopy::live = 0;
  {
    typedef cxx14::list<ThrowCopy, CountingAlloc<ThrowCopy> > TList;
    TList t;
    t.push_back(ThrowCopy(1));
    t.push_back(ThrowCopy(2));
    long base_alloc = g_alloc_count;
    long base_free = g_dealloc_count;
    CHECK(ThrowCopy::live == 2);

    ThrowCopy::throw_countdown = 1;
    bool thrown = false;
    try
      {
        t.push_back(ThrowCopy(3));
      }
    catch (...)
      {
        thrown = true;
      }
    ThrowCopy::throw_countdown = 0;
    CHECK(thrown);
    CHECK(t.size() == 2);
    CHECK(g_alloc_count == base_alloc + 1);  // 先分配后构造失败
    CHECK(g_dealloc_count == base_free + 1); // 失败节点已归还
    CHECK(ThrowCopy::live == 2);
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);

  // 区间 insert 中途抛异常：原链表不变（临时表析构收尾）
  ThrowCopy::live = 0;
  {
    typedef cxx14::list<ThrowCopy, CountingAlloc<ThrowCopy> > TList;
    TList t;
    t.push_back(ThrowCopy(1));
    TList src;
    src.push_back(ThrowCopy(10));
    src.push_back(ThrowCopy(11));
    src.push_back(ThrowCopy(12));
    ThrowCopy::throw_countdown = 3; // 复制到第 3 个元素时抛
    bool thrown = false;
    try
      {
        t.insert(t.end(), src.begin(), src.end());
      }
    catch (...)
      {
        thrown = true;
      }
    ThrowCopy::throw_countdown = 0;
    CHECK(thrown);
    CHECK(t.size() == 1);
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);

  // resize 复制元素抛异常：抛出后链表大小不变、无泄漏
  ThrowCopy::live = 0;
  {
    typedef cxx14::list<ThrowCopy, CountingAlloc<ThrowCopy> > TList;
    TList d;
    d.push_back(ThrowCopy(1));
    std::size_t before = d.size();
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
    CHECK(d.size() == before);
  }
  CHECK(g_alloc_count == g_dealloc_count);
  CHECK(ThrowCopy::live == 0);
  (void)ThrowDefault::live;
}

// ---------------------------------------------------------------------------
// 4. move-only 元素类型
// ---------------------------------------------------------------------------
static void
test_move_only()
{
  typedef cxx14::list<MoveOnly> List;
  List a;
  a.emplace_back();
  a.emplace_back(1);
  a.emplace_back(1, 2);
  a.emplace_back(1, 2, 3);
  a.emplace_back(1, 2, 3, 4);
  a.emplace_back(1, 2, 3, 4, 5);
  a.emplace_back(1, 2, 3, 4, 5, 6);
  a.emplace_back(1, 2, 3, 4, 5, 6, 7);
  a.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  CHECK(a.size() == 9);
  CHECK(a.back().v == 36);
  CHECK(a.front().v == -1);
  a.emplace_front(100);
  a.emplace(a.begin(), 200);
  CHECK(a.front().v == 200);

  MoveOnly m(300);
  a.push_back(cxx14::move(m));
  a.push_front(cxx14::tag<MoveOnly>(m));
  CHECK(a.back().v == 300);
  CHECK(a.front().v == 300);
  List::iterator it = a.begin();
  ++it;
  a.insert(it, cxx14::move(m));

  // tag move ctor / assign（O(1) 窃取）
  List b(cxx14::move(a));
  CHECK(a.empty());
  List c;
  c = cxx14::move(b);
  CHECK(b.empty());
  CHECK(!c.empty());

  // splice / merge / sort / reverse / unique / remove 均不动元素值（仅重连）
  List d;
  d.emplace_back(0);
  d.emplace_back(0);
  c.splice(c.end(), d);
  CHECK(d.empty());
  d.emplace_back(400);
  c.merge(cxx14::tag<List>(d));
  CHECK(d.empty());
  c.sort();
  c.unique();
  c.reverse();
  c.remove_if(MoveOnlyEven());
  c.remove(MoveOnly(-1));
  CHECK(!c.empty());

  // tag 版 push/insert
  List e;
  MoveOnly m2(7);
  e.push_back(cxx14::tag<MoveOnly>(m2));
  e.push_front(cxx14::tag<MoveOnly>(m2));
  List::iterator ei = e.begin();
  e.insert(ei, cxx14::tag<MoveOnly>(m2));
  CHECK(e.size() == 3);
}

// ---------------------------------------------------------------------------
// 5. 与 std::list 的随机差分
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

static bool
same_as_std(const cxx14::list<int> &a, const std::list<int> &b)
{
  if (a.size() != b.size())
    return false;
  cxx14::list<int>::const_iterator i = a.begin();
  std::list<int>::const_iterator j = b.begin();
  for (; i != a.end(); ++i, ++j)
    if (*i != *j)
      return false;
  return true;
}

static void
test_random_diff()
{
  std::srand(20261127);
  cxx14::list<int> A, C;
  std::list<int> B, D;
  for (int step = 0; step < 3000; ++step)
    {
      int op = std::rand() % 20;
      int v = std::rand() % 100;
      switch (op)
        {
        case 0:
          A.push_back(v);
          B.push_back(v);
          break;
        case 1:
          A.push_front(v);
          B.push_front(v);
          break;
        case 2:
          if (!A.empty())
            {
              A.pop_back();
              B.pop_back();
            }
          break;
        case 3:
          if (!A.empty())
            {
              A.pop_front();
              B.pop_front();
            }
          break;
        case 4:
          {
            long idx = static_cast<long>(std::rand() % (A.size() + 1));
            A.insert(advance_it(A.begin(), idx), v);
            B.insert(advance_it(B.begin(), idx), v);
            break;
          }
        case 5:
          if (!A.empty())
            {
              long idx = static_cast<long>(std::rand() % A.size());
              A.erase(advance_it(A.begin(), idx));
              B.erase(advance_it(B.begin(), idx));
            }
          break;
        case 6:
          A.remove(v);
          B.remove(v);
          break;
        case 7:
          A.unique();
          B.unique();
          break;
        case 8:
          A.reverse();
          B.reverse();
          break;
        case 9:
          A.sort();
          B.sort();
          break;
        case 10:
          {
            long n = static_cast<long>(std::rand() % 12);
            A.resize(n);
            B.resize(n);
            break;
          }
        case 11:
          {
            long n = static_cast<long>(std::rand() % 8);
            A.resize(n, v);
            B.resize(n, v);
            break;
          }
        case 12:
          {
            long n = static_cast<long>(std::rand() % 8);
            A.assign(n, v);
            B.assign(n, v);
            break;
          }
        case 13:
          {
            C.push_back(v);
            D.push_back(v);
            break;
          }
        case 14:
          if (!C.empty())
            {
              A.splice(A.end(), C);
              B.splice(B.end(), D);
            }
          break;
        case 15:
          if (!C.empty())
            {
              long idx = static_cast<long>(std::rand() % C.size());
              cxx14::list<int>::iterator ci = advance_it(C.begin(), idx);
              std::list<int>::iterator di = advance_it(D.begin(), idx);
              A.splice(A.begin(), C, ci);
              B.splice(B.begin(), D, di);
            }
          break;
        case 16:
          if (!C.empty())
            {
              long idx = static_cast<long>(std::rand() % C.size());
              cxx14::list<int>::iterator ci = advance_it(C.begin(), idx);
              std::list<int>::iterator di = advance_it(D.begin(), idx);
              A.splice(A.end(), C, ci, C.end());
              B.splice(B.end(), D, di, D.end());
            }
          break;
        case 17:
          A.sort();
          B.sort();
          C.sort();
          D.sort();
          A.merge(C);
          B.merge(D);
          break;
        case 18:
          if (!A.empty() && !C.empty())
            {
              cxx14::list<int> ca(A);
              std::list<int> cb(B);
              A.swap(C);
              B.swap(D);
              CHECK(same_as_std(ca, cb));
            }
          break;
        default:
          if ((std::rand() % 8) == 0)
            {
              A.clear();
              B.clear();
            }
          break;
        }
      CHECK(same_as_std(A, B));
    }
  CHECK(same_as_std(A, B));
}

// ---------------------------------------------------------------------------
// 7. C++14 口径接口：cbegin 族 / const_iterator 位置参数 / resize(n) 默认构造 /
//    分配器扩展构造 / 有状态分配器的移动语义（本轮 44 处 __cplusplus 分支
//    按 C++14 选中分支改造后的新增可观察面）。
// ---------------------------------------------------------------------------
static void
test_cxx14_interfaces()
{
  typedef cxx14::list<int> List;
  typedef List::const_iterator CIter;

  // cbegin/cend/crbegin/crend（C++14 新增；const/非 const 对象均可调用）
  List c;
  c.push_back(1);
  c.push_back(2);
  c.push_back(3);
  int sum = 0;
  for (CIter i = c.cbegin(); i != c.cend(); ++i)
    sum += *i;
  CHECK(sum == 6);
  const List &cc = c;
  int rsum = 0;
  for (List::const_reverse_iterator i = cc.crbegin(); i != cc.crend(); ++i)
    rsum += *i;
  CHECK(rsum == 6);
  CHECK(*cc.crbegin() == 3);
  CHECK(cc.cbegin() == c.begin());

  // insert(const_iterator, value)：返回指向新元素的 iterator
  CIter ci = c.cbegin();
  ++ci; // 指向 2
  List::iterator ret = c.insert(ci, 42);
  CHECK(ret != c.end() && *ret == 42);
  CHECK(c.size() == 4);
  CHECK(*ci == 2); // 插入不使 const_iterator 失效

  // insert(const_iterator, n, value)：返回首个插入元素的 iterator
  ret = c.insert(c.cbegin(), static_cast<List::size_type>(2), 9);
  CHECK(ret == c.begin() && *ret == 9);
  CHECK(c.size() == 6);

  // insert(const_iterator, first, last)：返回首个插入元素的 iterator
  int arr[2] = { 7, 8 };
  ret = c.insert(c.cend(), arr, arr + 2);
  CHECK(*ret == 7 && c.size() == 8 && *c.rbegin() == 8);

  // 空区间返回 position（此处为 end()）
  ret = c.insert(c.cend(), arr, arr);
  CHECK(ret == c.end());

  // 整数实参的 insert(pos, n, value) 仍走 n/value 语义（分派等价）
  List::size_type before = c.size();
  ret = c.insert(c.cbegin(), 3, 77);
  CHECK(*ret == 77 && c.size() == before + 3);

  // emplace(const_iterator, 0~8)：位置参数是 C++14 的 const_iterator
  {
    typedef cxx14::list<MoveOnly> MList;
    MList ml;
    MList::iterator mi = ml.emplace(ml.cbegin(), 3, 4);
    CHECK(mi == ml.begin() && mi->v == 7);
    ml.emplace(ml.cend()); // 0 元 -> MoveOnly()
    CHECK(ml.size() == 2 && ml.back().v == -1);
    MList::iterator mi2 = ml.emplace(ml.cend(), 1);
    CHECK(mi2->v == 1);
  }

  // erase(const_iterator)：返回下一个元素的 iterator
  List ec;
  for (int i = 0; i < 5; ++i)
    ec.push_back(i);
  CIter eci = ec.cbegin();
  ++eci;
  List::iterator enext = ec.erase(eci);
  CHECK(enext != ec.end() && *enext == 2);
  List::iterator eend = ec.erase(ec.cbegin(), ec.cend());
  CHECK(eend == ec.end() && ec.empty());

  // splice 三种形式：位置/迭代器均为 const_iterator
  List sp1, sp2;
  sp1.push_back(1);
  sp1.push_back(2);
  sp2.push_back(3);
  sp2.push_back(4);
  sp1.splice(sp1.cend(), sp2);
  CHECK(sp2.empty() && sp1.size() == 4);

  List sp3;
  sp3.push_back(5);
  sp3.push_back(6);
  sp1.splice(sp1.cbegin(), sp3, sp3.cbegin());
  CHECK(sp3.size() == 1 && sp1.front() == 5);

  List sp4;
  sp4.push_back(7);
  sp4.push_back(8);
  sp1.splice(sp1.cbegin(), sp4, sp4.cbegin(), sp4.cend());
  CHECK(sp4.empty() && sp1.size() == 7);

  // tag 版 splice 的 const_iterator 位置参数
  List sp5;
  sp5.push_back(9);
  sp1.splice(sp1.cbegin(), cxx14::tag<List>(sp5));
  CHECK(sp5.empty() && sp1.front() == 9);

  // list(n)/resize(n)：默认构造元素，不要求可拷贝（C++14 口径）
  {
    typedef cxx14::list<DefaultOnly> DList;
    DList dl(static_cast<DList::size_type>(3));
    CHECK(dl.size() == 3 && dl.front().v == 7);
    dl.resize(5);
    CHECK(dl.size() == 5 && dl.back().v == 7);
    dl.resize(2);
    CHECK(dl.size() == 2);
  }

  // 分配器扩展拷贝构造 list(const list&, alloc)
  {
    typedef cxx14::list<int, CountingAlloc<int> > CList;
    CList csrc;
    csrc.push_back(1);
    csrc.push_back(2);
    CList cdst(csrc, CountingAlloc<int>());
    CHECK(cdst.size() == 2 && cdst.front() == 1 && cdst.back() == 2);
  }

  // 分配器扩展移动构造 list(tag<list>, alloc)：分配器相等 -> O(1) 窃取
  {
    typedef cxx14::list<int, CountingAlloc<int> > CList;
    CList csrc;
    csrc.push_back(3);
    csrc.push_back(4);
    long alloc_before = g_alloc_count;
    CList cmv(cxx14::move(csrc), CountingAlloc<int>());
    CHECK(cmv.size() == 2 && csrc.empty());
    CHECK(cmv.front() == 3 && cmv.back() == 4);
    CHECK(g_alloc_count == alloc_before); // 未分配节点：节点窃取
  }

  // 分配器扩展移动构造 / 移动赋值：分配器不等 -> 逐元素移动（move_if_noexcept
  // 回退为拷贝）；源表保留元素（GCC C++14 语义：有效未指定状态，不清空）
  {
    typedef cxx14::list<int, StatefulAlloc<int> > SList;
    SList s1(StatefulAlloc<int>(1));
    s1.push_back(10);
    s1.push_back(20);
    SList s2(cxx14::move(s1), StatefulAlloc<int>(2));
    CHECK(s2.size() == 2 && s2.front() == 10 && s2.back() == 20);
    CHECK(s1.size() == 2); // 源表节点保留

    SList s3(StatefulAlloc<int>(3));
    s3.push_back(99);
    s3 = cxx14::move(s2); // 分配器 3 != 2：逐元素移动/赋值
    CHECK(s3.size() == 2 && s3.front() == 10 && s3.back() == 20);
    CHECK(s2.size() == 2);
    (void)g_dealloc_count;
  }
}

int
main()
{
  test_basic_api();
  test_iterator_stability();
  test_exception_and_alloc();
  test_move_only();
  test_random_diff();
  test_cxx14_interfaces();
  if (g_fail == 0)
    {
      std::printf("container_list_test: all checks passed\n");
      return 0;
    }
  std::printf("container_list_test: %d failures\n", g_fail);
  return 1;
}
