// ===========================================================================
// sequence_boundary_sweep_test.cpp —— 分块边界 + 回滚阶段的**全偏移扫描**
//
// 与 sequence_exception_sweep_test 相同思想，但把「第 n 次构造/分配抛出」的
// 扫描范围扩大到**跨越分块节点边界**（n 覆盖 0..3×block），从而命中
// deque 的 `_M_push_back_aux` / `_M_push_back_aux_ctor` / `_M_reallocate_map`
// 等仅在节点边界才进入的辅助函数内部的异常回滚臂；同时补齐 vector 的
// 8 元 emplace 扩容、拷贝赋值 else 分支、fill/range insert 扩容回滚。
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
  static long outstanding;  // B-001：当前未释放的分配块数（每轮扫描须归零）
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
    ++outstanding;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type) { --outstanding; ::operator delete(p); }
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
long ThrowAlloc<T>::outstanding = 0;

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

const long BLOCK = 512L / (long)sizeof(Counted);
const long SWEEP_MAX = 3 * BLOCK + 8;

// 构造计数抛出的「操作」包装（C++98 无 lambda）
// B-001 扩展（Wave-2 D2）：逐轮校验异常注入后的强保证不变量。
// 旧实现 helper 内 0 断言，仅靠 TEST 末尾一次 live==0，无法定位抛出行、也
// 无法发现“跨轮次累积/抵消”的构造-析构失衡。每轮记录进入时 live 基线，fn
// 内局部容器在成功/异常展开后都必须完全析构 → live 必须回到基线。
template <typename _Fn>
void run_ctor_sweep(_Fn __fn, long __max_arm)
{
  for (long __n = 0; __n < __max_arm; ++__n)
    {
      const int __live_before = Counted::live;
      Counted::reset();
      try
        {
          __fn(__n);
        }
      catch (int)
        {
        }
      Counted::reset();
      EXPECT_EQ(__live_before, Counted::live)
          << "ctor-throw arm n=" << __n << "（异常回滚后元素未配对析构/泄漏）";
    }
}

// B-001 扩展（Wave-2 D2）：分配失败注入轮逐轮校验“分配合计=释放合计”。
// 旧实现 helper 内 0 断言：异常回滚漏 deallocate 只能依赖最终内存检查；
// 这里用 outstanding 计数器在每一轮后立即断言归零（强保证的分配器侧不变量）。
template <typename _Fn>
void run_alloc_sweep(_Fn __fn, long __max_arm)
{
  for (long __n = 0; __n < __max_arm; ++__n)
    {
      g_alloc_throw_at = -1;
      ThrowAlloc<int>::outstanding = 0;
      ThrowAlloc<int>::arm(__n);
      try
        {
          __fn(__n);
        }
      catch (const std::bad_alloc&)
        {
        }
      g_alloc_throw_at = -1;
      EXPECT_EQ(0L, ThrowAlloc<int>::outstanding)
          << "alloc-throw arm n=" << __n << "（异常回滚后分配块未全部释放）";
    }
}

// ---- 操作包装 -------------------------------------------------------------
struct OpPushBackAux
{
  void operator()(long n) const
  {
    Counted::reset();
    Counted::arm(n);
    cxx14::deque<Counted> d;
    for (long i = 0; i < SWEEP_MAX; ++i)
      {
        d.push_back(Counted((int)i));
        ASSERT_EQ((std::size_t)(i + 1), d.size());
        ASSERT_EQ((int)i, d.back().v);
      }
  }
};
struct OpPushFrontAux
{
  void operator()(long n) const
  {
    Counted::reset();
    Counted::arm(n);
    cxx14::deque<Counted> d;
    for (long i = 0; i < SWEEP_MAX; ++i)
      {
        d.push_front(Counted((int)i));
        ASSERT_EQ((std::size_t)(i + 1), d.size());
        ASSERT_EQ((int)i, d.front().v);
      }
  }
};
struct OpEmplaceBackAux
{
  long arity;
  explicit OpEmplaceBackAux(long a) : arity(a) { }
  void operator()(long n) const
  {
    Counted::reset();
    Counted::arm(n);
    cxx14::deque<Counted> d;
    for (long i = 0; i < SWEEP_MAX; ++i)
      {
        switch (arity)
          {
          case 0: d.emplace_back(); break;
          case 1: d.emplace_back(1); break;
          case 2: d.emplace_back(1, 2); break;
          case 3: d.emplace_back(1, 2, 3); break;
          case 4: d.emplace_back(1, 2, 3, 4); break;
          case 5: d.emplace_back(1, 2, 3, 4, 5); break;
          case 6: d.emplace_back(1, 2, 3, 4, 5, 6); break;
          case 7: d.emplace_back(1, 2, 3, 4, 5, 6, 7); break;
          default: d.emplace_back(1, 2, 3, 4, 5, 6, 7, 8); break;
          }
      }
  }
};
struct OpEmplaceFrontAux
{
  long arity;
  explicit OpEmplaceFrontAux(long a) : arity(a) { }
  void operator()(long n) const
  {
    Counted::reset();
    Counted::arm(n);
    cxx14::deque<Counted> d;
    for (long i = 0; i < SWEEP_MAX; ++i)
      {
        switch (arity)
          {
          case 0: d.emplace_front(); break;
          case 1: d.emplace_front(1); break;
          case 2: d.emplace_front(1, 2); break;
          case 3: d.emplace_front(1, 2, 3); break;
          case 4: d.emplace_front(1, 2, 3, 4); break;
          case 5: d.emplace_front(1, 2, 3, 4, 5); break;
          case 6: d.emplace_front(1, 2, 3, 4, 5, 6); break;
          case 7: d.emplace_front(1, 2, 3, 4, 5, 6, 7); break;
          default: d.emplace_front(1, 2, 3, 4, 5, 6, 7, 8); break;
          }
      }
  }
};
struct OpEmplacePos
{
  long arity;
  bool at_begin;
  explicit OpEmplacePos(long a, bool b) : arity(a), at_begin(b) { }
  void operator()(long) const
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < BLOCK / 2; ++i)
      d.push_back(Counted((int)i));
    if (at_begin)
      {
        switch (arity)
          {
          case 3: d.emplace(d.begin(), 1, 2, 3); break;
          case 4: d.emplace(d.begin(), 1, 2, 3, 4); break;
          case 5: d.emplace(d.begin(), 1, 2, 3, 4, 5); break;
          case 6: d.emplace(d.begin(), 1, 2, 3, 4, 5, 6); break;
          case 7: d.emplace(d.begin(), 1, 2, 3, 4, 5, 6, 7); break;
          default: d.emplace(d.begin(), 1, 2, 3, 4, 5, 6, 7, 8); break;
          }
      }
    else
      {
        switch (arity)
          {
          case 3: d.emplace(d.end(), 1, 2, 3); break;
          case 4: d.emplace(d.end(), 1, 2, 3, 4); break;
          case 5: d.emplace(d.end(), 1, 2, 3, 4, 5); break;
          case 6: d.emplace(d.end(), 1, 2, 3, 4, 5, 6); break;
          case 7: d.emplace(d.end(), 1, 2, 3, 4, 5, 6, 7); break;
          default: d.emplace(d.end(), 1, 2, 3, 4, 5, 6, 7, 8); break;
          }
      }
  }
};
struct OpEmplaceMid
{
  long arity;
  long extra;
  OpEmplaceMid(long a, long e) : arity(a), extra(e) { }
  void operator()(long n) const
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 2 * BLOCK + extra; ++i)
      d.push_back(Counted((int)i));
    Counted::reset();
    Counted::arm(n);
    switch (arity)
      {
      case 3: d.emplace(d.begin() + BLOCK, 1, 2, 3); break;
      case 4: d.emplace(d.begin() + BLOCK, 1, 2, 3, 4); break;
      case 5: d.emplace(d.begin() + BLOCK, 1, 2, 3, 4, 5); break;
      case 6: d.emplace(d.begin() + BLOCK, 1, 2, 3, 4, 5, 6); break;
      case 7: d.emplace(d.begin() + BLOCK, 1, 2, 3, 4, 5, 6, 7); break;
      default: d.emplace(d.begin() + BLOCK, 1, 2, 3, 4, 5, 6, 7, 8); break;
      }
  }
};
struct OpPushTagAux
{
  void operator()(long n) const
  {
    Counted::reset();
    Counted::arm(n);
    cxx14::deque<Counted> d;
    for (long i = 0; i < BLOCK + 2; ++i)
      {
        Counted t((int)i);
        d.push_back(cxx14::move(t));
        ASSERT_EQ((std::size_t)(i + 1), d.size());
        ASSERT_EQ((int)i, d.back().v);
      }
  }
};
struct OpPushFrontTagAux
{
  void operator()(long n) const
  {
    Counted::reset();
    Counted::arm(n);
    cxx14::deque<Counted> d;
    for (long i = 0; i < BLOCK + 2; ++i)
      {
        Counted t((int)i);
        d.push_front(cxx14::move(t));
        ASSERT_EQ((std::size_t)(i + 1), d.size());
        ASSERT_EQ((int)i, d.front().v);
      }
  }
};
struct OpInsertTagRealloc
{
  void operator()(long n) const
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 4 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted t(7);
    Counted::reset();
    Counted::arm(n);
    d.insert(d.begin() + BLOCK, cxx14::move(t));
  }
};
struct OpFillInsertFrontBig
{
  void operator()(long n) const
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 4 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted v(1);
    Counted::reset();
    Counted::arm(n);
    d.insert(d.begin(), 8 * BLOCK, v); // 触发 map 扩容 + uninitialized_move_fill
  }
};
struct OpFillInsertBackBig
{
  void operator()(long n) const
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 4 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted v(1);
    Counted::reset();
    Counted::arm(n);
    d.insert(d.end(), 8 * BLOCK, v); // 触发 map 扩容 + uninitialized_fill_move
  }
};
struct OpRangeInsertFwdBig
{
  Counted* a;
  void operator()(long n) const
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 4 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted::reset();
    Counted::arm(n);
    d.insert(d.begin() + BLOCK / 2, FwdIt<Counted>(a), FwdIt<Counted>(a + 8 * BLOCK));
  }
};
struct OpRangeInsertFwdEnd
{
  Counted* a;
  void operator()(long n) const
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 4 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted::reset();
    Counted::arm(n);
    d.insert(d.end(), FwdIt<Counted>(a), FwdIt<Counted>(a + 8 * BLOCK));
  }
};
struct OpVecEmplace8End
{
  void operator()(long) const
  {
    cxx14::vector<Counted> v;
    v.reserve(3);
    v.emplace(v.end(), 1, 2);
    v.emplace(v.end(), 1, 2, 3);
    v.emplace(v.end(), 1, 2, 3, 4, 5, 6, 7, 8);
  }
};
struct OpVecFillInsertRealloc
{
  void operator()(long n) const
  {
    cxx14::vector<Counted> v;
    for (int i = 0; i < 4; ++i)
      v.push_back(Counted(i));
    Counted x(9);
    Counted::reset();
    Counted::arm(n);
    v.insert(v.begin() + 2, 200u, x);
  }
};
struct OpVecRangeInsertRealloc
{
  Counted* a;
  void operator()(long n) const
  {
    cxx14::vector<Counted> v;
    v.push_back(Counted(0));
    Counted::reset();
    Counted::arm(n);
    v.insert(v.begin() + 1, FwdIt<Counted>(a), FwdIt<Counted>(a + 200));
  }
};
struct OpDequePushBackAuxAlloc
{
  void operator()(long) const
  {
    cxx14::deque<int, ThrowAlloc<int> > d;
    for (int i = 0; i < 1000; ++i)
      d.push_back(i);
  }
};
struct OpDequeFillInsertFrontAlloc
{
  void operator()(long n) const
  {
    cxx14::deque<int, ThrowAlloc<int> > d;
    for (int i = 0; i < 500; ++i)
      d.push_back(i);
    g_alloc_throw_at = -1;
    ThrowAlloc<int>::arm(n);
    d.insert(d.begin(), 2000u, 7);
  }
};

} // namespace

// ---------------------------------------------------------------------------
// 1. deque 两端 aux 构造（0~8 元）× 全偏移扫描
// ---------------------------------------------------------------------------
TEST(SequenceBoundarySweep, deque_push_aux_sweep)
{
  run_ctor_sweep(OpPushBackAux(), SWEEP_MAX);
  run_ctor_sweep(OpPushFrontAux(), SWEEP_MAX);
  run_ctor_sweep(OpPushTagAux(), SWEEP_MAX);
  run_ctor_sweep(OpPushFrontTagAux(), SWEEP_MAX);
  EXPECT_EQ(0, Counted::live);
}

TEST(SequenceBoundarySweep, deque_emplace_aux_sweep)
{
  for (long arity = 0; arity <= 8; ++arity)
    {
      run_ctor_sweep(OpEmplaceBackAux(arity), SWEEP_MAX);
      run_ctor_sweep(OpEmplaceFrontAux(arity), SWEEP_MAX);
    }
  EXPECT_EQ(0, Counted::live);
}

TEST(SequenceBoundarySweep, deque_emplace_pos_sweep)
{
  for (long arity = 3; arity <= 8; ++arity)
    {
      run_ctor_sweep(OpEmplacePos(arity, true), SWEEP_MAX);
      run_ctor_sweep(OpEmplacePos(arity, false), SWEEP_MAX);
      // 中间位置：value_type __x(...) + _M_insert_aux_value（_M_insert_tag_impl）
      for (long pad = 0; pad < 3; ++pad)
        run_ctor_sweep(OpEmplaceMid(arity, pad), 4 * BLOCK);
    }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 2. deque 插入扩容（map 重分配）各阶段回滚
// ---------------------------------------------------------------------------
TEST(SequenceBoundarySweep, deque_insert_realloc_sweep)
{
  run_ctor_sweep(OpInsertTagRealloc(), SWEEP_MAX);
  run_ctor_sweep(OpFillInsertFrontBig(), SWEEP_MAX);
  run_ctor_sweep(OpFillInsertBackBig(), SWEEP_MAX);
  {
    Counted a[8 * BLOCK];
    OpRangeInsertFwdBig op;
    op.a = a;
    run_ctor_sweep(op, SWEEP_MAX);
    OpRangeInsertFwdEnd op2;
    op2.a = a;
    run_ctor_sweep(op2, SWEEP_MAX);
  }
  EXPECT_EQ(0, Counted::live);

  // 分配器失败：map 重分配的各阶段
  run_alloc_sweep(OpDequePushBackAuxAlloc(), 30);
  run_alloc_sweep(OpDequeFillInsertFrontAlloc(), 30);
}

// ---------------------------------------------------------------------------
// 3. vector 8 元 emplace / fill & range insert 扩容回滚
// ---------------------------------------------------------------------------
TEST(SequenceBoundarySweep, vector_realloc_sweep)
{
  run_ctor_sweep(OpVecEmplace8End(), SWEEP_MAX);
  run_ctor_sweep(OpVecFillInsertRealloc(), 300);
  {
    Counted a[200];
    OpVecRangeInsertRealloc op;
    op.a = a;
    run_ctor_sweep(op, 300);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 4. forward_list 区间 erase_after 的返回值形态
// ---------------------------------------------------------------------------
TEST(SequenceBoundarySweep, forward_list_erase_range)
{
  int a[5] = {1, 2, 3, 4, 5};
  cxx14::forward_list<int> fl(a, a + 5);
  cxx14::forward_list<int>::iterator it = fl.erase_after(fl.begin(), fl.end());
  EXPECT_TRUE(it == fl.end());
  EXPECT_EQ(1, fl.front());
  long n = 0;
  for (cxx14::forward_list<int>::const_iterator i = fl.begin(); i != fl.end(); ++i)
    ++n;
  EXPECT_EQ(1L, n);
}
