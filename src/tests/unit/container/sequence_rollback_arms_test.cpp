// ===========================================================================
// sequence_rollback_arms_test.cpp —— 序列容器异常回滚臂**定点**覆盖（收尾）
//
// 每条用例对应一个已知未覆盖的回滚/边界臂（按 lead 清单）：
//   * deque：_M_range_insert_aux 前/中/后三臂、_M_fill_insert 前/中/后、
//     _M_reallocate_map 两向 copy/copy_backward、_M_fill_initialize、
//     _M_default_append 回滚、_M_shrink_to_fit 辅助、__advance(input)；
//   * list：_M_create_node 回滚、不等分配器拷贝赋值（erase 路径）、
//     unique() 空表/无重复、赋值搬移回滚；
//   * forward_list：_M_create_node 回滚、不等分配器 tag 移动赋值、splice_after
//     防御性 return（末元素/自身）；
//   * vector：shrink_to_fit 的 no-op 返回、self 拷贝赋值、resize 增长回滚、
//     emplace 4 元临时对象路径。
//
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <new>

namespace
{

struct Counted
{
  static int live;
  static long throw_at; // >=0：下一次拷贝/默认构造抛出
  static long assign_at; // >=0：下一次拷贝赋值抛出
  static void reset()
  {
    throw_at = -1;
    assign_at = -1;
  }
  static void arm(long n) { throw_at = n; }
  static void arm_assign(long n) { assign_at = n; }
  static void maybe_throw()
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
  }
  static void maybe_throw_assign()
  {
    if (assign_at >= 0 && assign_at-- == 0)
      throw 2;
  }
  int v;
  Counted() : v(0) { maybe_throw(); ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(int a, int b) : v(a + b) { ++live; }
  Counted(int a, int b, int c) : v(a + b + c) { ++live; }
  Counted(int a, int b, int c, int d) : v(a + b + c + d) { ++live; }
  Counted(int a, int b, int c, int d, int e) : v(a + b + c + d + e) { ++live; }
  Counted(int a, int b, int c, int d, int e, int f) : v(a + b + c + d + e + f) { ++live; }
  Counted(int a, int b, int c, int d, int e, int f, int g)
  : v(a + b + c + d + e + f + g) { ++live; }
  Counted(int a, int b, int c, int d, int e, int f, int g, int h)
  : v(a + b + c + d + e + f + g + h) { ++live; }
  Counted(const Counted& o) : v(o.v) { maybe_throw(); ++live; }
  Counted(const cxx14::tag<Counted>& o) : v(o.get().v) { maybe_throw(); ++live; o.get().v = -1; }
  Counted& operator=(const Counted& o) { maybe_throw_assign(); v = o.v; return *this; }
  Counted& operator=(const cxx14::tag<Counted>& o)
  { maybe_throw_assign(); v = o.get().v; o.get().v = -1; return *this; }
  bool operator==(const Counted& o) const { return v == o.v; }
  ~Counted() { --live; }
};
int Counted::live = 0;
long Counted::throw_at = -1;
long Counted::assign_at = -1;

// 有状态分配器（相等性按 id；无 propagate/always_equal 声明）
template <typename T>
struct StateAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  template <typename U>
  struct rebind
  {
    typedef StateAlloc<U> other;
  };
  int id;
  explicit StateAlloc(int __id = 0) throw() : id(__id) { }
  template <typename U>
  StateAlloc(const StateAlloc<U>& __o) throw() : id(__o.id) { }
  pointer allocate(size_type n, const void* = 0)
  { return static_cast<pointer>(::operator new(n * sizeof(T))); }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
  template <typename U>
  void construct(U* p) { ::new (static_cast<void*>(p)) U(); }
  template <typename U, typename A1>
  void construct(U* p, const A1& a1) { ::new (static_cast<void*>(p)) U(a1); }
  template <typename U>
  void destroy(U* p) { p->~U(); }
};
template <typename T, typename U>
bool operator==(const StateAlloc<T>& a, const StateAlloc<U>& b) { return a.id == b.id; }
template <typename T, typename U>
bool operator!=(const StateAlloc<T>& a, const StateAlloc<U>& b) { return a.id != b.id; }

template <typename T>
struct FwdIt
{
  typedef cxx14::forward_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const T* pointer;
  typedef const T& reference;
  const T* _M_p;
  FwdIt() : _M_p(0) { }
  explicit FwdIt(const T* __p) : _M_p(__p) { }
  reference operator*() const { return *_M_p; }
  FwdIt& operator++() { ++_M_p; return *this; }
  FwdIt operator++(int) { FwdIt __t(*this); ++_M_p; return __t; }
  bool operator==(const FwdIt& __o) const { return _M_p == __o._M_p; }
  bool operator!=(const FwdIt& __o) const { return _M_p != __o._M_p; }
};

template <typename T>
struct InputIt
{
  typedef cxx14::input_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const T* pointer;
  typedef const T& reference;
  const T* _M_p;
  InputIt() : _M_p(0) { }
  explicit InputIt(const T* __p) : _M_p(__p) { }
  reference operator*() const { return *_M_p; }
  InputIt& operator++() { ++_M_p; return *this; }
  InputIt operator++(int) { InputIt __t(*this); ++_M_p; return __t; }
  bool operator==(const InputIt& __o) const { return _M_p == __o._M_p; }
  bool operator!=(const InputIt& __o) const { return _M_p != __o._M_p; }
};

const long BLOCK = 512L / (long)sizeof(Counted);

} // namespace

// ---------------------------------------------------------------------------
// 1. list：节点构造回滚 / 不等分配器拷贝赋值 / unique 边界 / 赋值搬移回滚
// ---------------------------------------------------------------------------
TEST(SequenceRollbackArms, list_arms)
{
  // _M_create_node 回滚：元素拷贝构造抛出 -> 释放节点、内存不泄漏
  {
    Counted v(1);
    for (long n = 0; n < 4; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::list<Counted> l;
            l.push_back(v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // 不等分配器拷贝赋值：逐元素拷贝 + erase 剩余（erase(__first1,__last1) 臂）
  {
    typedef cxx14::list<Counted, StateAlloc<Counted> > List;
    List a(StateAlloc<Counted>(1));
    a.push_back(Counted(1));
    a.push_back(Counted(2));
    a.push_back(Counted(3));
    List b(StateAlloc<Counted>(2));
    b.push_back(Counted(9));
    b = a; // 分配器不等 -> 逐元素 + erase
    EXPECT_EQ(3u, b.size());
    EXPECT_EQ(3, (int)b.back().v);
  }
  // unique()：空表直接 return；无相邻重复走 else 分支
  {
    cxx14::list<int> empty;
    empty.unique();
    EXPECT_TRUE(empty.empty());
    int a[4] = {1, 2, 3, 4};
    cxx14::list<int> l(a, a + 4);
    l.unique();
    EXPECT_EQ(4u, l.size());
    EXPECT_EQ(1, l.front());
    EXPECT_EQ(4, l.back());
    // 相邻重复
    int b[5] = {1, 1, 2, 3, 3};
    cxx14::list<int> m(b, b + 5);
    m.unique();
    EXPECT_EQ(3u, m.size());
  }
  // 赋值搬移回滚：拷贝赋值抛出 -> 尺寸/源尺寸回滚（__catch 臂）
  {
    int a[4] = {1, 2, 3, 4};
    cxx14::list<Counted> src(FwdIt<Counted>((const Counted*)0),
                             FwdIt<Counted>((const Counted*)0));
    (void)src;
    cxx14::list<Counted> x;
    for (int i = 0; i < 4; ++i)
      x.push_back(Counted(a[i]));
    cxx14::list<Counted> y;
    for (int i = 0; i < 2; ++i)
      y.push_back(Counted(9));
    Counted::reset();
    Counted::arm_assign(1);
    bool threw = false;
    try
      {
        y = x; // 逐元素拷贝赋值：第 2 次抛出
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(2u, y.size()); // 基本保证：容器有效
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 2. forward_list：节点构造回滚 / 不等分配器 tag 移动赋值 / splice_after 防御 return
// ---------------------------------------------------------------------------
TEST(SequenceRollbackArms, forward_list_arms)
{
  // _M_create_node 回滚
  {
    Counted v(1);
    for (long n = 0; n < 4; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::forward_list<Counted> fl;
            fl.push_front(v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // 不等分配器 tag 移动赋值：逐元素 insert_after + clear（else 分支）
  {
    typedef cxx14::forward_list<Counted, StateAlloc<Counted> > Flist;
    Flist a(StateAlloc<Counted>(1));
    a.push_front(Counted(2));
    a.push_front(Counted(1));
    Flist b(StateAlloc<Counted>(2));
    b = cxx14::move(a); // 分配器不等 -> 逐元素搬移
    long n = 0;
    for (Flist::const_iterator i = b.begin(); i != b.end(); ++i)
      ++n;
    EXPECT_EQ(2L, n);
  }
  // splice_after 防御 return：i 为末元素（++i==end） / pos==i
  {
    int a[3] = {1, 2, 3};
    cxx14::forward_list<int> x(a, a + 3), y(a, a + 3);
    cxx14::forward_list<int>::iterator last = x.begin();
    ++last;
    ++last; // 末元素
    x.splice_after(x.before_begin(), x, last); // __j._M_node == 0 -> return
    long n = 0;
    for (cxx14::forward_list<int>::const_iterator i = x.begin(); i != x.end(); ++i)
      ++n;
    EXPECT_EQ(3L, n);
    cxx14::forward_list<int>::iterator first = x.begin();
    x.splice_after(first, x, first); // __pos == __i -> return
    n = 0;
    for (cxx14::forward_list<int>::const_iterator i = x.begin(); i != x.end(); ++i)
      ++n;
    EXPECT_EQ(3L, n);
  }
  // 默认构造迭代器 _M_next()：_M_node==0 分支返回 end 形态
  {
    cxx14::forward_list<int>::iterator it;
    cxx14::forward_list<int>::iterator nx = it._M_next();
    EXPECT_TRUE(nx == cxx14::forward_list<int>::iterator());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 3. deque：_M_range_insert_aux / _M_fill_insert 三臂 + map 重分配两向
// ---------------------------------------------------------------------------
TEST(SequenceRollbackArms, deque_range_fill_arms)
{
  Counted a[16 * BLOCK];
  for (long i = 0; i < 16 * BLOCK; ++i)
    a[i] = Counted((int)i);
  const int live_base = Counted::live;

  // 中部 range insert（_M_insert_aux(__pos,first,last,n) 臂）
  for (long n = 0; n < 4; ++n)
    {
      Counted::reset();
      cxx14::deque<Counted> d;
      for (long i = 0; i < 2 * BLOCK; ++i)
        d.push_back(Counted((int)i));
      Counted::arm(n);
      try
        {
          d.insert(d.begin() + BLOCK, FwdIt<Counted>(a), FwdIt<Counted>(a + 16 * BLOCK));
        }
      catch (int)
        {
        }
      Counted::reset();
    }
  // 首部 range insert（front 臂 + 回滚）
  for (long n = 0; n < 4; ++n)
    {
      Counted::reset();
      cxx14::deque<Counted> d;
      for (long i = 0; i < 2 * BLOCK; ++i)
        d.push_back(Counted((int)i));
      Counted::arm(n);
      try
        {
          d.insert(d.begin(), FwdIt<Counted>(a), FwdIt<Counted>(a + 16 * BLOCK));
        }
      catch (int)
        {
        }
      Counted::reset();
    }
  // 尾部 range insert（back 臂 + 回滚）
  for (long n = 0; n < 4; ++n)
    {
      Counted::reset();
      cxx14::deque<Counted> d;
      for (long i = 0; i < 2 * BLOCK; ++i)
        d.push_back(Counted((int)i));
      Counted::arm(n);
      try
        {
          d.insert(d.end(), FwdIt<Counted>(a), FwdIt<Counted>(a + 16 * BLOCK));
        }
      catch (int)
        {
        }
      Counted::reset();
    }
  // 中间 fill insert 两臂（elems_before >= n / < n）
  {
    Counted v(7);
    Counted::reset();
    cxx14::deque<Counted> d;
    for (long i = 0; i < 8 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted::arm(1); // 第 1 次拷贝是 __x_copy，第 2 次进 try 后抛出
    try
      {
        d.insert(d.begin() + BLOCK, 4 * BLOCK, v); // elems_before < n
      }
    catch (int)
      {
      }
    Counted::reset();
    Counted::reset();
    cxx14::deque<Counted> e;
    for (long i = 0; i < 8 * BLOCK; ++i)
      e.push_back(Counted((int)i));
    Counted::arm(1);
    try
      {
        e.insert(e.begin() + 6 * BLOCK, 2, v); // elems_before >= n
      }
    catch (int)
      {
      }
    Counted::reset();
  }
  // map 重分配两向（copy / copy_backward）：先大量 push_back 再 push_front
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 12 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    for (long i = 0; i < 12 * BLOCK; ++i)
      d.push_front(Counted((int)i));
    EXPECT_EQ((std::size_t)(24 * BLOCK), d.size());
  }
  EXPECT_EQ(live_base, Counted::live);
}

// ---------------------------------------------------------------------------
// 4. deque：__advance(input) / _M_fill_initialize / default_append / shrink 辅助
// ---------------------------------------------------------------------------
TEST(SequenceRollbackArms, deque_misc_arms)
{
  // input 迭代器 range insert：__do_advance(input_iterator_tag) 的 ++ 循环
  {
    int a[10];
    for (int i = 0; i < 10; ++i)
      a[i] = i;
    cxx14::deque<int> d(4, 0);
    cxx14::deque<int>::iterator it = d.insert(d.begin() + 2, InputIt<int>(a), InputIt<int>(a + 10));
    EXPECT_EQ(14u, d.size());
    EXPECT_EQ(0, *it);
  }
  // deque(n, v)：_M_fill_initialize 的整节点 fill 循环
  {
    Counted v(3);
    cxx14::deque<Counted> d((std::size_t)(3 * BLOCK), v);
    EXPECT_EQ((std::size_t)(3 * BLOCK), d.size());
    EXPECT_EQ(3, d.back().v);
  }
  // deque(n)：_M_default_initialize 回滚
  {
    for (long n = 0; n < 4; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d((std::size_t)(3 * BLOCK + 1));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // resize 增长：_M_default_append 回滚（尾部逐节点默认构造抛出）
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 2 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    for (long n = 0; n < 4; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> e(d);
            e.resize(e.size() + 2 * BLOCK);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // shrink_to_fit：front 端有空洞且前后容量之和 >= 节点容量 -> _S_do_it
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 4 * (int)BLOCK; ++i)
      d.push_back(i);
    for (int i = 0; i < (int)BLOCK; ++i)
      d.pop_front();
    const std::size_t before = d.size();
    d.shrink_to_fit();
    EXPECT_EQ(before, d.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 5. vector：shrink_to_fit no-op / self 拷贝赋值 / resize 增长回滚 / emplace 4 元
// ---------------------------------------------------------------------------
TEST(SequenceRollbackArms, vector_arms)
{
  // __vector_shrink_to_fit 的 cap==size 直接 return false
  {
    cxx14::vector<int> v;
    v.push_back(1);
    if (v.capacity() == v.size())
      v.shrink_to_fit();
    EXPECT_EQ(1u, v.size());
  }
  // 拷贝赋值 self（&__x == this -> return *this）
  {
    cxx14::vector<int> v(3, 2);
    cxx14::vector<int>& alias = v;
    v = alias;
    EXPECT_EQ(3u, v.size());
    EXPECT_EQ(2, v[2]);
  }
  // resize 增长：默认构造抛出 -> _M_default_append 回滚
  {
    for (long n = 0; n < 3; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::vector<Counted> v;
            v.push_back(Counted(1));
            v.resize(8);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // emplace 4 元：中间位置临时对象 + _M_insert_aux_arg
  {
    cxx14::vector<Counted> v;
    v.reserve(8);
    v.push_back(Counted(1));
    v.push_back(Counted(2));
    v.emplace(v.begin() + 1, 1, 2, 3, 4);
    EXPECT_EQ(3u, v.size());
    EXPECT_EQ(10, v[1].v);
  }
  // resize 增长（非平凡默认构造）走 __uninitialized_default_n_a
  {
    cxx14::vector<Counted> v;
    v.push_back(Counted(1));
    v.resize(6);
    EXPECT_EQ(6u, v.size());
    EXPECT_EQ(0, v[5].v);
  }
  EXPECT_EQ(0, Counted::live);
}
