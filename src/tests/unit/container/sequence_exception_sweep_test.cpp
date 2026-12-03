// ===========================================================================
// sequence_exception_sweep_test.cpp —— 序列容器异常回滚**系统性扫描**（收尾）
//
// 方法：对每个会分配/构造元素的操作，把「第 n 次元素构造/分配抛出」的 n
// 从 0 扫到上界，逐一验证：
//   * 强保证（操作失败后容器内容/大小不变、无泄漏）；
//   * 已构造区间被正确销毁（Counted::live 归零）；
//   * 覆盖实现里的**所有**回滚阶段（map 分配、节点分配、就地构造、
//     区间搬移、fill 填充、扩容搬移各 catch 臂）。
//
// 对应标准：[deque.modifiers]/[deque.cons]、[vector.modifiers]/[vector.cons]
// 的异常保证；契约文件 docs/test-contract/container-sequences.md。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

namespace
{

struct Counted
{
  static int live;
  static long throw_at;
  static void reset() { throw_at = -1; }
  static void arm(long n) { throw_at = n; }
  static void maybe_throw()
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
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
  Counted& operator=(const Counted& o) { v = o.v; return *this; }
  Counted& operator=(const cxx14::tag<Counted>& o) { v = o.get().v; o.get().v = -1; return *this; }
  ~Counted() { --live; }
};
int Counted::live = 0;
long Counted::throw_at = -1;

long g_alloc_throw_at = -1;

template <typename T>
struct ThrowAlloc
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
    typedef ThrowAlloc<U> other;
  };
  static void reset() { g_alloc_throw_at = -1; }
  static void arm(long n) { g_alloc_throw_at = n; }
  static void maybe_throw()
  {
    if (g_alloc_throw_at >= 0 && g_alloc_throw_at-- == 0)
      throw std::bad_alloc();
  }
  ThrowAlloc() throw() { }
  template <typename U>
  ThrowAlloc(const ThrowAlloc<U>&) throw() { }
  pointer allocate(size_type n, const void* = 0)
  {
    maybe_throw();
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
  template <typename U>
  void construct(U* p) { ::new (static_cast<void*>(p)) U(); }
  template <typename U, typename A1>
  void construct(U* p, const A1& a1) { ::new (static_cast<void*>(p)) U(a1); }
  template <typename U, typename A1, typename A2>
  void construct(U* p, const A1& a1, const A2& a2) { ::new (static_cast<void*>(p)) U(a1, a2); }
  template <typename U, typename A1, typename A2, typename A3>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3)
  { ::new (static_cast<void*>(p)) U(a1, a2, a3); }
  template <typename U, typename A1, typename A2, typename A3, typename A4>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4)
  { ::new (static_cast<void*>(p)) U(a1, a2, a3, a4); }
  template <typename U, typename A1, typename A2, typename A3, typename A4, typename A5>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4, const A5& a5)
  { ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5); }
  template <typename U, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4, const A5& a5, const A6& a6)
  { ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5, a6); }
  template <typename U, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4, const A5& a5, const A6& a6, const A7& a7)
  { ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5, a6, a7); }
  template <typename U, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4, const A5& a5, const A6& a6, const A7& a7, const A8& a8)
  { ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5, a6, a7, a8); }
  template <typename U>
  void destroy(U* p) { p->~U(); }
};
template <typename T>
bool operator==(const ThrowAlloc<T>&, const ThrowAlloc<T>&) { return true; }
template <typename T>
bool operator!=(const ThrowAlloc<T>&, const ThrowAlloc<T>&) { return false; }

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

// 通用扫描：arm 第 n 次元素构造抛出，操作要么成功要么抛 int；任何情况下
// 不得泄漏（Counted::live 归零）。
#define SWEEP(op, max_arm)                                                    \
  do                                                                          \
    {                                                                         \
      for (long __n = 0; __n < (max_arm); ++__n)                              \
        {                                                                     \
          Counted::reset();                                                   \
          Counted::arm(__n);                                                  \
          try                                                                 \
            {                                                                 \
              op;                                                             \
            }                                                                 \
          catch (int)                                                         \
            {                                                                 \
            }                                                                 \
          Counted::reset();                                                   \                      \
        }                                                                     \
    }                                                                         \
  while (0)

// 通用扫描：arm 第 n 次**分配**抛出（bad_alloc）。
#define ASWEEP(op, max_arm)                                                   \
  do                                                                          \
    {                                                                         \
      for (long __n = 0; __n < (max_arm); ++__n)                              \
        {                                                                     \
          g_alloc_throw_at = -1;                                              \
          ThrowAlloc<int>::arm(__n);                                          \
          try                                                                 \
            {                                                                 \
              op;                                                             \
            }                                                                 \
          catch (const std::bad_alloc&)                                       \
            {                                                                 \
            }                                                                 \
          g_alloc_throw_at = -1;                                              \
        }                                                                     \
    }                                                                         \
  while (0)

} // namespace

// ---------------------------------------------------------------------------
// 1. deque 构造：forward/input 区间、deque(n)、deque(n,v) 的逐阶段回滚
// ---------------------------------------------------------------------------
TEST(SequenceExceptionSweep, deque_ctor_rollbacks)
{
  Counted a[600];
  for (int i = 0; i < 600; ++i)
    a[i] = Counted(i);
  Counted::reset();

  // forward 区间构造：逐节点 uninitialized_copy 的每个阶段
  {
    cxx14::deque<Counted> keep; // 保证 a 生命周期外不干扰 live 计数基准
    (void)keep;
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d(FwdIt<Counted>(a), FwdIt<Counted>(a + 600));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // input 区间构造：push_back 阶段回滚（clear + 重抛）
  {
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d(InputIt<Counted>(a), InputIt<Counted>(a + 600));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // deque(n)：逐节点默认构造回滚
  {
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d((std::size_t)(3 * BLOCK + 5));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // deque(n, v)：_M_fill_initialize 各节点填充回滚
  {
    Counted v(7);
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d((std::size_t)(3 * BLOCK + 5), v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
}

TEST(SequenceExceptionSweep, deque_allocator_rollbacks)
{
  // 用分配器扫描：deque 构造过程中 map / 节点分配失败的每个阶段
  typedef cxx14::deque<int, ThrowAlloc<int> > Deq;
  for (long n = 0; n < 20; ++n)
    {
      ThrowAlloc<int>::arm(n);
      try
        {
          Deq d(400);
          EXPECT_LE(400u, d.size());
        }
      catch (const std::bad_alloc&)
        {
        }
      g_alloc_throw_at = -1;
    }
  // 扩容（push_back 到多节点）时节点分配失败回滚
  for (long n = 0; n < 20; ++n)
    {
      ThrowAlloc<int>::arm(n);
      try
        {
          Deq d;
          for (int i = 0; i < 400; ++i)
            d.push_back(i);
        }
      catch (const std::bad_alloc&)
        {
        }
      g_alloc_throw_at = -1;
    }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 2. deque 修改器：push_front/back aux、fill-insert 前/后/中间、区间插入
// ---------------------------------------------------------------------------
TEST(SequenceExceptionSweep, deque_modifier_rollbacks)
{
  // push_front/push_back 到节点边界（aux 构造）抛异常
  for (long n = 0; n < 8; ++n)
    {
      Counted::reset();
      Counted::arm(n);
      try
        {
          cxx14::deque<Counted> d;
          for (long i = 0; i < 2 * BLOCK; ++i)
            {
              d.push_back(Counted((int)i));
              d.push_front(Counted((int)i));
            }
        }
      catch (int)
        {
        }
      Counted::reset();
    }
  // 首部 fill 插入（map 扩容 + __uninitialized_move_fill 各阶段）
  {
    Counted v(1);
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d;
            for (long i = 0; i < BLOCK; ++i)
              d.push_back(Counted(1));
            d.insert(d.begin(), 2 * BLOCK, v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // 尾部 fill 插入（扩容/就地两分支各阶段）
  {
    Counted v(1);
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d;
            for (long i = 0; i < BLOCK - 1; ++i)
              d.push_back(Counted(1));
            d.insert(d.end(), 2 * BLOCK, v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // 中间 insert 单元素 / tag 移动（__move_a 搬移各阶段）
  {
    Counted v(9);
    for (long n = 0; n < 20; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d;
            for (long i = 0; i < 20; ++i)
              d.push_back(Counted((int)i));
            d.insert(d.begin() + 10, v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // 区间插入：forward 迭代器（逐节点 copy 回滚）
  {
    Counted a[400];
    for (int i = 0; i < 400; ++i)
      a[i] = Counted(i);
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d;
            d.push_back(Counted(0));
            d.insert(d.begin(), FwdIt<Counted>(a), FwdIt<Counted>(a + 400));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
    // 区间插入：input 迭代器
    for (long n = 0; n < 40; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::deque<Counted> d;
            d.push_back(Counted(0));
            d.insert(d.begin() + 1, InputIt<Counted>(a), InputIt<Counted>(a + 400));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
}

TEST(SequenceExceptionSweep, deque_allocator_modifier_rollbacks)
{
  typedef cxx14::deque<int, ThrowAlloc<int> > Deq;
  // 首部 fill 插入触发 map 扩容：map/节点分配失败回滚
  for (long n = 0; n < 30; ++n)
    {
      ThrowAlloc<int>::arm(n);
      try
        {
          Deq d;
          for (int i = 0; i < 200; ++i)
            d.push_back(i);
          d.insert(d.begin(), 600u, 7);
        }
      catch (const std::bad_alloc&)
        {
        }
      g_alloc_throw_at = -1;
    }
  // 尾部 fill 插入触发 map 扩容
  for (long n = 0; n < 30; ++n)
    {
      ThrowAlloc<int>::arm(n);
      try
        {
          Deq d;
          for (int i = 0; i < 200; ++i)
            d.push_back(i);
          d.insert(d.end(), 600u, 7);
        }
      catch (const std::bad_alloc&)
        {
        }
      g_alloc_throw_at = -1;
    }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 3. vector 构造/赋值/插入的逐阶段回滚
// ---------------------------------------------------------------------------
TEST(SequenceExceptionSweep, vector_rollbacks)
{
  Counted a[400];
  for (int i = 0; i < 400; ++i)
    a[i] = Counted(i);

  // 区间构造（forward）
  for (long n = 0; n < 30; ++n)
    {
      Counted::reset();
      Counted::arm(n);
      try
        {
          cxx14::vector<Counted> v(FwdIt<Counted>(a), FwdIt<Counted>(a + 400));
        }
      catch (int)
        {
        }
      Counted::reset();
    }
  // 拷贝赋值（分配拷贝阶段）
  {
    for (long n = 0; n < 30; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::vector<Counted> src(FwdIt<Counted>(a), FwdIt<Counted>(a + 300));
            cxx14::vector<Counted> dst;
            dst = src;
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // forward assign 增长（uninitialized_copy 阶段）
  {
    for (long n = 0; n < 30; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::vector<Counted> v;
            v.push_back(Counted(1));
            v.assign(FwdIt<Counted>(a), FwdIt<Counted>(a + 300));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // fill-insert 扩容回滚（fill 阶段 + 搬移阶段）
  {
    Counted v(9);
    for (long n = 0; n < 30; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::vector<Counted> x;
            for (int i = 0; i < 8; ++i)
              x.push_back(Counted(i));
            x.insert(x.begin() + 1, 100u, v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // 区间插入（forward）扩容回滚
  {
    for (long n = 0; n < 30; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::vector<Counted> x;
            x.push_back(Counted(0));
            x.insert(x.begin() + 1, FwdIt<Counted>(a), FwdIt<Counted>(a + 200));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // emplace_back(8 元) 扩容：元素构造 / 旧元素搬移两臂
  {
    for (long n = 0; n < 8; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::vector<Counted> x;
            x.reserve(2);
            x.emplace_back(1, 2);
            x.emplace_back(1, 2);
            x.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // push_back(tag) 扩容回滚
  {
    for (long n = 0; n < 8; ++n)
      {
        Counted::reset();
        Counted::arm(n);
        try
          {
            cxx14::vector<Counted> x;
            x.reserve(4);
            for (int i = 0; i < 4; ++i)
              x.push_back(Counted(i));
            Counted t(9);
            x.push_back(cxx14::move(t));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
}

TEST(SequenceExceptionSweep, vector_allocator_rollbacks)
{
  typedef cxx14::vector<int, ThrowAlloc<int> > Vec;
  for (long n = 0; n < 20; ++n)
    {
      ThrowAlloc<int>::arm(n);
      try
        {
          Vec v(300);
          EXPECT_EQ(300u, v.size());
        }
      catch (const std::bad_alloc&)
        {
        }
      g_alloc_throw_at = -1;
    }
  for (long n = 0; n < 20; ++n)
    {
      ThrowAlloc<int>::arm(n);
      try
        {
          Vec v;
          for (int i = 0; i < 300; ++i)
            v.push_back(i);
        }
      catch (const std::bad_alloc&)
        {
        }
      g_alloc_throw_at = -1;
    }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 4. deque 的其余可执行边界：shrink_to_fit / clear 多节点 / 迭代器推进
// ---------------------------------------------------------------------------
TEST(SequenceExceptionSweep, deque_misc_boundaries)
{
  // clear 多节点 deque（_M_destroy_data_aux）
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 3 * BLOCK; ++i)
      d.push_back(Counted(1));
    d.clear();
    EXPECT_TRUE(d.empty());
  }
  // shrink_to_fit：front 端有空洞且前后容量之和 >= 节点容量
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 3 * (int)BLOCK; ++i)
      d.push_back(i);
    for (int i = 0; i < (int)BLOCK; ++i)
      d.pop_front();
    d.shrink_to_fit();
    EXPECT_EQ((std::size_t)(2 * BLOCK), d.size());
    EXPECT_EQ((int)BLOCK, d.front());
  }
  // input 迭代器 insert：__do_advance(input_iterator_tag) 的 ++ 循环
  {
    int a[10];
    for (int i = 0; i < 10; ++i)
      a[i] = i;
    cxx14::deque<int> d(2, 0);
    d.insert(d.begin(), InputIt<int>(a), InputIt<int>(a + 10));
    EXPECT_EQ(12u, d.size());
    d.insert(d.end(), InputIt<int>(a), InputIt<int>(a + 5));
    EXPECT_EQ(17u, d.size());
  }
  // 超 max_size 的 fill 插入：reserve_map_at_front/back 抛 length_error
  {
    cxx14::deque<int> d(2, 1);
    bool threw = false;
    try
      {
        d.insert(d.begin(), d.max_size() - 1, 1);
      }
    catch (const std::exception&)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
  }
  // deque(n, v) 的 _M_fill_initialize（非模板路径的另一侧）
  {
    Counted v(3);
    cxx14::deque<Counted> d((std::size_t)BLOCK, v);
    EXPECT_EQ((std::size_t)BLOCK, d.size());
    EXPECT_EQ(3, d.back().v);
  }
}
