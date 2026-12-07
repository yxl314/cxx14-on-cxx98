// ===========================================================================
// sequence_internal_edges_test.cpp —— 序列容器契约边界补全（Phase 1 收尾）
//
// 目的：把 deque/vector 公开头里**真实可达**的分块边界/异常回滚/分派分支
// 系统性跑满（不是凑数：每条对应标准/实现承诺的行为）：
//   * deque：节点末尾/开头的 0~8 元 emplace（aux 构造路径）、tag 移动插入、
//     fill/range insert 的 front/back/中间分派、map 扩容（前/后两向）、
//     resize(n,v) 缩小、deque(n) 逐节点默认构造、shrink_to_fit 辅助、
//     构造/插入/扩容各阶段**异常回滚**（强保证）；
//   * vector：8 元 emplace 扩容、拷贝赋值三段、forward/input assign 分派、
//     fill-insert 两侧与扩容回滚、push_back(tag) 扩容回滚两臂；
//   * forward_list：erase_after 区间、resize(n,v) 缩小。
//
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

// 逐节点默认构造/拷贝计数类型：非平凡析构与拷贝，确保 gcov 行不被优化掉。
struct Counted
{
  static int live;
  static long copies;
  static long defs;
  static long throw_at; // >=0：下一次拷贝/默认构造抛出
  static void reset() { throw_at = -1; }
  static void arm(long n) { throw_at = n; }
  static void maybe_throw()
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
  }
  int v;
  Counted() : v(0) { maybe_throw(); ++live; ++defs; }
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
  Counted(const Counted& o) : v(o.v) { maybe_throw(); ++live; ++copies; }
  Counted(const cxx14::tag<Counted>& o) : v(o.get().v) { maybe_throw(); ++live; o.get().v = -1; }
  Counted& operator=(const Counted& o) { v = o.v; ++copies; return *this; }
  Counted& operator=(const cxx14::tag<Counted>& o) { v = o.get().v; o.get().v = -1; return *this; }
  ~Counted() { --live; }
};
int Counted::live = 0;
long Counted::copies = 0;
long Counted::defs = 0;
long Counted::throw_at = -1;

// 分配器：第 n 次 allocate 抛出（用于 map/node 分配失败回滚）。
// 注意：deque 的 map 分配用 rebind 后的指针分配器、节点分配用 rebind 后的
// 节点分配器，静态成员会分属不同类型；故计数放全局变量。
long g_alloc_throw_at = -1;
/* P1-C：超大分配注入（>reject_above 元素即抛 bad_alloc），用于在 sanitizer 下
   覆盖「超 max_size 由 allocator 先失败」路径，替代不可实现的真实巨分配。 */
bool g_alloc_reject_big = false;
enum { g_alloc_reject_above = 1 << 16 };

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
  static void reset() { g_alloc_throw_at = -1; g_alloc_reject_big = false; }
  static void arm(long n) { g_alloc_throw_at = n; }
  static void arm_big(bool __b) { g_alloc_reject_big = __b; }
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
    if (g_alloc_reject_big && n > size_type(g_alloc_reject_above))
      throw std::bad_alloc();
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

// forward 迭代器（cxx14 tag，元素类型可配置）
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

// input 迭代器（cxx14 tag）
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

const long block_size = 512L / (long)sizeof(Counted); // deque 节点元素数

// 8 元构造可抛出的类型（局部类不能有 static 成员，提到命名空间作用域）。
struct ThrowCtor8
{
  static long throw_at;
  int v;
  ThrowCtor8() : v(0) { }
  ThrowCtor8(int, int, int, int, int, int, int, int)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    v = 1;
  }
  ThrowCtor8(const ThrowCtor8& o) : v(o.v) { }
  ThrowCtor8(const cxx14::tag<ThrowCtor8>& o) : v(o.get().v) { }
};
long ThrowCtor8::throw_at = -1;

} // namespace

// ---------------------------------------------------------------------------
// 1. deque：节点末尾/开头的 0~8 元 emplace（aux 构造全路径）
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, deque_emplace_boundary)
{
  // emplace_back 的 aux 条件：finish._M_cur == finish._M_last - 1。
  // 初始 deque 的 finish 位于节点中部，故 pad = block-1（首圈）、2*block-1。
  const long pads_back[2] = {block_size - 1, 2 * block_size - 1};
  for (long p = 0; p < 2; ++p)
    {
      const long pad = pads_back[p];
      {
        cxx14::deque<Counted> d;
        for (long i = 0; i < pad; ++i)
          d.push_back(Counted(1));
        d.emplace_back(); // 0 元
        EXPECT_EQ(0, d.back().v);
        EXPECT_EQ((std::size_t)(pad + 1), d.size());
      }
      {
        cxx14::deque<Counted> d;
        for (long i = 0; i < pad; ++i)
          d.push_back(Counted(1));
        d.emplace_back(1, 2); // 2 元
        EXPECT_EQ(3, d.back().v);
      }
      {
        cxx14::deque<Counted> d;
        for (long i = 0; i < pad; ++i)
          d.push_back(Counted(1));
        d.emplace_back(1, 2, 3); // 3 元
        EXPECT_EQ(6, d.back().v);
        d.emplace_back(1, 2, 3, 4);
        EXPECT_EQ(10, d.back().v);
        d.emplace_back(1, 2, 3, 4, 5);
        EXPECT_EQ(15, d.back().v);
        d.emplace_back(1, 2, 3, 4, 5, 6);
        EXPECT_EQ(21, d.back().v);
        d.emplace_back(1, 2, 3, 4, 5, 6, 7);
        EXPECT_EQ(28, d.back().v);
        d.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
        EXPECT_EQ(36, d.back().v);
      }
    }
  // emplace_front 的 aux 条件：start._M_cur == start._M_first -> pad = block、2*block
  const long pads_front[2] = {block_size, 2 * block_size};
  for (long p = 0; p < 2; ++p)
    {
      const long pad = pads_front[p];
      {
        cxx14::deque<Counted> d;
        for (long i = 0; i < pad; ++i)
          d.push_front(Counted(1));
        d.emplace_front(); // 0 元
        EXPECT_EQ(0, d.front().v);
      }
      {
        cxx14::deque<Counted> d;
        for (long i = 0; i < pad; ++i)
          d.push_front(Counted(1));
        d.emplace_front(1, 2, 3);
        EXPECT_EQ(6, d.front().v);
        d.emplace_front(1, 2, 3, 4);
        EXPECT_EQ(10, d.front().v);
        d.emplace_front(1, 2, 3, 4, 5);
        EXPECT_EQ(15, d.front().v);
        d.emplace_front(1, 2, 3, 4, 5, 6);
        EXPECT_EQ(21, d.front().v);
        d.emplace_front(1, 2, 3, 4, 5, 6, 7);
        EXPECT_EQ(28, d.front().v);
      }
    }
  // emplace(pos, ...) 的中间位置（临时对象 + _M_insert_aux_value）
  {
    cxx14::deque<Counted> d;
    d.push_back(Counted(1));
    d.push_back(Counted(2));
    d.push_back(Counted(3));
    cxx14::deque<Counted>::iterator it = d.emplace(d.begin() + 1, 4, 5);
    EXPECT_EQ(9, it->v);
    it = d.emplace(d.begin() + 1, 4, 5, 6);
    EXPECT_EQ(15, it->v);
    it = d.emplace(d.begin() + 1, 1, 2, 3, 4);
    EXPECT_EQ(10, it->v);
    it = d.emplace(d.begin() + 1, 1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(36, it->v);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 2. deque：tag 移动插入（__assign_arg/__assign_tag_impl）+ push_back(tag) 快路径
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, deque_tag_paths)
{
  {
    cxx14::deque<Counted> d;
    Counted a(1);
    d.push_back(cxx14::move(a)); // push_back(tag) 快路径
    EXPECT_EQ(1, d.back().v);
    Counted b(2);
    d.push_front(cxx14::move(b)); // push_front(tag) 快路径
    EXPECT_EQ(2, d.front().v);
    // insert(pos, tag) 中间：__move_a -> __assign_arg(tag) -> __assign_tag_impl
    Counted c(9);
    cxx14::deque<Counted>::iterator it = d.insert(d.begin() + 1, cxx14::move(c));
    EXPECT_EQ(9, it->v);
    EXPECT_EQ(3u, d.size());
    // 中间 erase 搬移（tag 赋值）
    d.erase(d.begin() + 1);
    EXPECT_EQ(2u, d.size());
    EXPECT_EQ(2, d.front().v);
    // 清空后再插入 tag（边界空容器）
    d.clear();
    Counted e(7);
    d.insert(d.begin(), cxx14::move(e));
    EXPECT_EQ(7, d.front().v);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 3. deque：fill/range insert 的 front/back/中间分派 + 扩容
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, deque_insert_dispatch)
{
  // 首部 fill 插入（map 扩容 + __uninitialized_move_fill）
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < block_size; ++i)
      d.push_back(Counted(1));
    Counted v(7);
    d.insert(d.begin(), 2 * block_size, v); // 首部大批量
    EXPECT_EQ((std::size_t)(3 * block_size), d.size());
    EXPECT_EQ(7, d.front().v);
  }
  // 尾部 fill 插入（非扩容分支 + 扩容分支）
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 4; ++i)
      d.push_back(Counted(1));
    Counted v(8);
    d.insert(d.end(), (std::size_t)(block_size), v); // 尾部
    EXPECT_EQ((std::size_t)(4 + block_size), d.size());
    EXPECT_EQ(8, d.back().v);
    d.insert(d.begin() + 2, 3u, v); // 中间
    EXPECT_EQ(8, d[2].v);
  }
  // 区间插入：forward 迭代器（逐节点 copy）
  {
    int a[(std::size_t)200];
    for (int i = 0; i < 200; ++i)
      a[i] = i;
    cxx14::deque<int> d;
    d.push_back(-1);
    d.insert(d.begin(), FwdIt<int>(a), FwdIt<int>(a + 200));
    EXPECT_EQ(201u, d.size());
    EXPECT_EQ(0, d[0]);
    EXPECT_EQ(199, d[199]);
    EXPECT_EQ(-1, d[200]);
    // 尾部区间插入（非扩容）
    cxx14::deque<int> e(3, 1);
    e.insert(e.end(), FwdIt<int>(a), FwdIt<int>(a + 5));
    EXPECT_EQ(8u, e.size());
    EXPECT_EQ(4, e[7]);
  }
  // 区间插入：input 迭代器（_M_range_insert input 分支）
  {
    int a[10];
    for (int i = 0; i < 10; ++i)
      a[i] = i * 2;
    cxx14::deque<int> d(2, 0);
    d.insert(d.begin() + 1, InputIt<int>(a), InputIt<int>(a + 10));
    EXPECT_EQ(12u, d.size());
    EXPECT_EQ(0, d[1]);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 4. deque：resize(n,v) 缩小 / deque(n) 逐节点默认构造 / shrink_to_fit 辅助
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, deque_resize_shrink_and_default_init)
{
  // resize(n, val) 缩小（_M_erase_at_end 值版本）
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < block_size + 10; ++i)
      d.push_back(Counted(1));
    Counted v(9);
    d.resize(3, v);
    EXPECT_EQ(3u, d.size());
    d.resize(3, v); // 相等
    EXPECT_EQ(3u, d.size());
    d.resize(0, v);
    EXPECT_TRUE(d.empty());
  }
  // deque(n)：逐节点默认构造（__uninitialized_default_a 循环）
  {
    Counted::reset();
    Counted::defs = 0;
    cxx14::deque<Counted> d((std::size_t)(block_size + 5));
    EXPECT_EQ((std::size_t)(block_size + 5), d.size());
    EXPECT_EQ((long)(block_size + 5), Counted::defs);
    EXPECT_EQ(0, d[0].v);
  }
  // shrink_to_fit：front 端有空洞且前后容量之和 >= block -> __shrink_to_fit_aux
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 3 * (int)block_size; ++i)
      d.push_back(i);
    for (int i = 0; i < (int)block_size; ++i)
      d.pop_front(); // start 前移 -> front_capacity > 0
    d.shrink_to_fit();
    EXPECT_EQ((std::size_t)(2 * block_size), d.size());
    EXPECT_EQ((int)block_size, d.front());
    // 无空洞时 no-op（返回 false 分支）
    d.shrink_to_fit();
    EXPECT_EQ((std::size_t)(2 * block_size), d.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 5. deque：map 扩容（前/后两向）+ reserve_map 长度异常
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, deque_map_reallocation)
{
  // 先大量 push_back 再大量 push_front：_M_reallocate_map 的 copy / copy_backward 两臂
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 5000; ++i)
      d.push_back(i);
    for (int i = 0; i < 5000; ++i)
      d.push_front(-i);
    EXPECT_EQ(10000u, d.size());
    EXPECT_EQ(-4999, d.front());
    EXPECT_EQ(4999, d.back());
    EXPECT_EQ(0, d[5000]);
  }
  // 超出 max_size：reserve_map_at_back/front 抛 length_error（或 allocator 先
  // 失败抛 bad_alloc）。P1-C：用「超阈值抛 bad_alloc」的注入式 allocator 覆盖
  // 该路径；删除原 `#if !defined(__SANITIZE_ADDRESS__)` 跳过，sanitizer/64/32
  // 位全平台同一条真实路径（不再发起不可实现真实巨分配）。
  {
    typedef cxx14::deque<int, ThrowAlloc<int> > huge_deque;
    huge_deque d(2, 1);
    ThrowAlloc<int>::arm_big(true);
    const std::size_t huge = d.max_size();
    bool threw = false;
    try
      {
        d.insert(d.begin(), huge, 1);
      }
    catch (const std::exception&) // 超 max_size：libstdc++ 抛 bad_alloc
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    EXPECT_EQ(2u, d.size());
    threw = false;
    try
      {
        d.insert(d.end(), huge, 1);
      }
    catch (const std::exception&)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    ThrowAlloc<int>::arm_big(false);
  }
}

// ---------------------------------------------------------------------------
// 6. deque：构造/插入/扩容各阶段异常回滚（强保证）
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, deque_exception_rollbacks)
{
  // (a) 区间构造（forward）：逐节点 copy 阶段抛异常 -> 销毁已构造 + 重抛
  {
    Counted a[300];
    Counted::reset();
    Counted::arm(1);
    bool threw = false;
    try
      {
        cxx14::deque<Counted> d(FwdIt<Counted>(a), FwdIt<Counted>(a + 300));
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
  }
  // (b) 区间构造（input）：push_back 阶段抛异常 -> clear + 重抛
  {
    Counted a[300];
    Counted::reset();
    Counted::arm(2);
    bool threw = false;
    try
      {
        cxx14::deque<Counted> d(InputIt<Counted>(a), InputIt<Counted>(a + 300));
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
  }
  // (c) 分配器在 map 分配处抛 bad_alloc -> _M_deallocate_map 回滚
  {
    typedef cxx14::deque<Counted, ThrowAlloc<Counted> > Deq;
    ThrowAlloc<Counted>::reset();
    ThrowAlloc<Counted>::arm(0); // 第 1 次 allocate（map 本身）抛出
    bool threw = false;
    try
      {
        Deq d(100u);
      }
    catch (const std::bad_alloc&)
      {
        threw = true;
      }
    ThrowAlloc<Counted>::reset();
    EXPECT_TRUE(threw);
  }
  // (d) 分配器在节点分配处抛 bad_alloc -> _M_destroy_nodes 回滚
  {
    typedef cxx14::deque<Counted, ThrowAlloc<Counted> > Deq;
    ThrowAlloc<Counted>::reset();
    ThrowAlloc<Counted>::arm(1); // 第 2 次 allocate（map 之后的节点）抛出
    bool threw = false;
    try
      {
        Deq d(100u);
      }
    catch (const std::bad_alloc&)
      {
        threw = true;
      }
    ThrowAlloc<Counted>::reset();
    EXPECT_TRUE(threw);
  }
  // (e) 首部 fill 插入：搬移阶段抛异常 -> 销毁 + 重抛
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < block_size; ++i)
      d.push_back(Counted(1));
    Counted v(5);
    const std::size_t before = d.size();
    Counted::reset();
    Counted::arm(0);
    bool threw = false;
    try
      {
        d.insert(d.begin(), 2 * block_size, v);
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(before, d.size()); // 强保证：原容器不变
    EXPECT_EQ(1, d.front().v);
  }
  // (f) 尾部 fill 插入：扩容搬移抛异常 -> 回滚
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < block_size - 1; ++i)
      d.push_back(Counted(1));
    Counted v(6);
    const std::size_t before = d.size();
    Counted::reset();
    Counted::arm(1);
    bool threw = false;
    try
      {
        d.insert(d.end(), 2 * block_size, v);
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(before, d.size());
  }
  // (g) 中间 insert 单元素：搬移抛异常 -> 回滚
  {
    cxx14::deque<Counted> d;
    for (long i = 0; i < 10; ++i)
      d.push_back(Counted((int)i));
    Counted probe(9);
    Counted::reset();
    Counted::arm(1);
    bool threw = false;
    try
      {
        d.insert(d.begin() + 5, probe);
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(10u, d.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 7. deque：erase 边界 + at() const/非 const
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, deque_erase_and_at)
{
  cxx14::deque<int> d(10, 1);
  // 空区间 erase：__first == __last 直接返回
  cxx14::deque<int>::iterator it = d.erase(d.begin() + 3, d.begin() + 3);
  EXPECT_TRUE(it == d.begin() + 3);
  EXPECT_EQ(10u, d.size());
  // 全部 erase
  d.erase(d.begin(), d.end());
  EXPECT_TRUE(d.empty());
  // at() 的非 const / const 版本
  cxx14::deque<int> e(3, 5);
  EXPECT_EQ(5, e.at(0));
  const cxx14::deque<int>& ce = e;
  EXPECT_EQ(5, ce.at(2));
  bool threw = false;
  try
    {
      (void)ce.at(3);
    }
  catch (const std::out_of_range&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}

// ---------------------------------------------------------------------------
// 8. vector：8 元 emplace 扩容 + 拷贝赋值三段 + forward/input assign 分派
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, vector_emplace_assign_paths)
{
  // emplace_back(8 元) 扩容 aux 路径
  {
    cxx14::vector<Counted> v;
    v.reserve(2);
    v.emplace_back(1);
    v.emplace_back(2);
    ASSERT_EQ(v.capacity(), v.size());
    v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8); // 扩容 + 8 元构造
    EXPECT_EQ(36, v.back().v);
  }
  // emplace(pos 中间, 2~8 元)：临时 + _M_insert_aux_arg
  {
    cxx14::vector<Counted> v;
    v.reserve(32);
    v.push_back(Counted(1));
    v.push_back(Counted(2));
    v.push_back(Counted(3));
    cxx14::vector<Counted>::iterator it = v.emplace(v.begin() + 1, 4, 5);
    EXPECT_EQ(9, it->v);
    it = v.emplace(v.begin() + 1, 1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(36, it->v);
  }
  // 拷贝赋值三段（非平凡元素：destroy 尾部 / 就地扩容 / 分配拷贝）
  {
    cxx14::vector<Counted> src;
    src.push_back(Counted(1));
    src.push_back(Counted(2));
    src.push_back(Counted(3));
    src.push_back(Counted(4));
    cxx14::vector<Counted> dst;
    dst = src; // 分配拷贝（容量不足）
    EXPECT_EQ(4u, dst.size());
    dst.reserve(8);
    dst.resize(6);
    dst = src; // size >= xlen：destroy 尾部
    EXPECT_EQ(4u, dst.size());
    dst.resize(1);
    dst = src; // size < xlen：就地扩容（copy + uninitialized_copy）
    EXPECT_EQ(4u, dst.size());
    EXPECT_EQ(4, dst[3].v);
  }
  // assign(forward) 增长路径（copy + uninitialized_copy）
  {
    Counted a[6];
    for (int i = 0; i < 6; ++i)
      a[i] = Counted(i);
    cxx14::vector<Counted> v;
    v.reserve(16);
    v.push_back(Counted(9));
    v.assign(FwdIt<Counted>(a), FwdIt<Counted>(a + 6));
    EXPECT_EQ(6u, v.size());
    EXPECT_EQ(5, v[5].v);
    v.assign(FwdIt<Counted>(a), FwdIt<Counted>(a + 2)); // 缩短
    EXPECT_EQ(2u, v.size());
  }
  // assign(input) 增长路径（insert 尾插）
  {
    Counted a[5];
    for (int i = 0; i < 5; ++i)
      a[i] = Counted(i + 1);
    cxx14::vector<Counted> v(2, Counted(0));
    v.assign(InputIt<Counted>(a), InputIt<Counted>(a + 5));
    EXPECT_EQ(5u, v.size());
    EXPECT_EQ(5, v[4].v);
    v.assign(InputIt<Counted>(a), InputIt<Counted>(a + 1));
    EXPECT_EQ(1u, v.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 9. vector：fill-insert 两侧 + 扩容回滚 + push_back(tag) 扩容回滚两臂
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, vector_fill_insert_and_exceptions)
{
  // fill-insert：elems_after > n（向后搬移）与 <= n（前填充 + 搬移）
  {
    cxx14::vector<Counted> v;
    v.reserve(64);
    for (int i = 0; i < 8; ++i)
      v.push_back(Counted(i));
    Counted x(7);
    v.insert(v.begin() + 1, 2u, x); // elems_after 7 > 2
    EXPECT_EQ(10u, v.size());
    EXPECT_EQ(7, v[1].v);
    v.insert(v.begin() + 9, 5u, x); // elems_after 1 <= 5
    EXPECT_EQ(7, v[10].v);
  }
  // fill-insert 扩容回滚：构造填充元素时抛异常 -> 释放新缓冲 + 重抛
  {
    cxx14::vector<Counted> v;
    for (int i = 0; i < 4; ++i)
      v.push_back(Counted(i));
    Counted x(9);
    Counted::reset();
    Counted::arm(1);
    bool threw = false;
    try
      {
        v.insert(v.begin() + 1, 8u, x);
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(4u, v.size());
  }
  // emplace_back(8 元) 扩容回滚：元素构造抛（!__new_finish 臂）
  {
    ThrowCtor8::throw_at = 0;
    cxx14::vector<ThrowCtor8> v;
    bool threw = false;
    try
      {
        v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8); // 首次即抛
      }
    catch (int)
      {
        threw = true;
      }
    ThrowCtor8::throw_at = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(v.empty());
  }
  // push_back(tag) 扩容回滚：搬移旧元素抛（else 臂）
  {
    cxx14::vector<Counted> v;
    v.reserve(2);
    v.push_back(Counted(1));
    v.push_back(Counted(2));
    Counted x(3);
    Counted::reset();
    Counted::arm(1); // 搬移第 2 个旧元素时抛
    bool threw = false;
    try
      {
        v.push_back(cxx14::move(x));
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(2u, v.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 10. forward_list：erase_after 区间 + resize(n,v) 缩小
// ---------------------------------------------------------------------------
TEST(SequenceInternalEdges, forward_list_remaining_paths)
{
  int a[5] = {1, 2, 3, 4, 5};
  cxx14::forward_list<int> fl(a, a + 5);
  // erase_after(first, last)：删除 (first,last) 区间
  cxx14::forward_list<int>::iterator it = fl.erase_after(fl.begin(), fl.end());
  EXPECT_TRUE(it == fl.end());
  EXPECT_EQ(1, fl.front());
  long n = 0;
  for (cxx14::forward_list<int>::const_iterator i = fl.begin(); i != fl.end(); ++i)
    ++n;
  EXPECT_EQ(1L, n);
  // resize(n, v) 缩小（erase_after(__k, end()) 路径）
  int b[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  cxx14::forward_list<int> g(b, b + 8);
  g.resize(3, 99);
  n = 0;
  for (cxx14::forward_list<int>::const_iterator i = g.begin(); i != g.end(); ++i)
    ++n;
  EXPECT_EQ(3L, n);
  g.resize(5, 7); // 增长（insert_after(n,v)）
  n = 0;
  int last = 0;
  for (cxx14::forward_list<int>::const_iterator i = g.begin(); i != g.end(); ++i)
    {
      ++n;
      last = *i;
    }
  EXPECT_EQ(5L, n);
  EXPECT_EQ(0, *g.begin());
  EXPECT_EQ(7, last);
}
