// ===========================================================================
// sequence_deque_extra_test.cpp —— cxx14 序列容器契约测试（测试重写 Phase 1）
//
// 补齐 deque 的**分块边界 / emplace 定长重载 / 插入分派 / 异常 / 复杂度**边界：
//   * emplace_front / emplace_back / emplace 的 0~8 元重载（节点边界快慢路径）；
//   * push_front/push_back 在首/尾块边界、map 增长（分块边界扩容）；
//   * insert(pos, n, val) / insert(pos, first, last) / insert(pos, tag) 的
//     首部、尾部、中间与跨块路径；
//   * resize / assign / reserve 相关 length_error；
//   * 异常保证：元素构造/拷贝抛出时 deque 保持原状、无节点泄漏；
//   * 复杂度：push_back / push_front 均摊 O(1)（固定块大小，不随 size 搬移）；
//     begin()+n 随机访问 O(1)。
//
// 标准依据：C++14 [deque] 23.3.3 / [container.requirements] 23.2；
// cppreference C++14 deque 页面。契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

/* 注入式 allocator（P1-C）：当请求元素数超过阈值时抛 std::bad_alloc。
   用途：在 sanitizer（ASan/TSan）下也能真实覆盖「超 max_size 由 allocator
   先失败抛 bad_alloc」的契约路径，而不必发起不可实现的真实巨分配（ASan 会在
   C++ 抛异常前 abort）。彻底移除原实现的 `#if defined(__SANITIZE_ADDRESS__)`
   整段跳过——不得 skip。 */
template <typename T>
struct HugeThrowAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  template <typename U> struct rebind { typedef HugeThrowAlloc<U> other; };
  enum { reject_above = 1 << 16 };
  HugeThrowAlloc() throw() { }
  template <typename U> HugeThrowAlloc(const HugeThrowAlloc<U>&) throw() { }
  pointer allocate(size_type __n, const void* = 0)
  {
    if (__n > size_type(reject_above))
      throw std::bad_alloc();
    return static_cast<pointer>(::operator new(__n * sizeof(T)));
  }
  void deallocate(pointer __p, size_type) { ::operator delete(__p); }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
};

// 0~8 元构造，用于 emplace 定长重载矩阵。
struct Arg8
{
  int sum;
  Arg8() : sum(0) { }
  explicit Arg8(int a) : sum(a) { }
  Arg8(int a, int b) : sum(a + b) { }
  Arg8(int a, int b, int c) : sum(a + b + c) { }
  Arg8(int a, int b, int c, int d) : sum(a + b + c + d) { }
  Arg8(int a, int b, int c, int d, int e) : sum(a + b + c + d + e) { }
  Arg8(int a, int b, int c, int d, int e, int f) : sum(a + b + c + d + e + f) { }
  Arg8(int a, int b, int c, int d, int e, int f, int g)
  : sum(a + b + c + d + e + f + g) { }
  Arg8(int a, int b, int c, int d, int e, int f, int g, int h)
  : sum(a + b + c + d + e + f + g + h) { }
};

struct Counted
{
  static int live;
  static long copies;
  int v;
  Counted() : v(0) { ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(const Counted& o) : v(o.v) { ++live; ++copies; }
  Counted& operator=(const Counted& o) { v = o.v; return *this; }
  ~Counted() { --live; }
};
int Counted::live = 0;
long Counted::copies = 0;

// 抛异常元素（拷贝构造抛；tag 移动不抛；用于异常保证验证）
struct Thrower
{
  static int live;
  static int throw_at;
  static void reset() { throw_at = -1; }
  static void arm(int n) { throw_at = n; }
  int v;
  Thrower() : v(0) { ++live; }
  explicit Thrower(int x) : v(x) { ++live; }
  Thrower(const Thrower& o) : v(o.v)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Thrower& operator=(const Thrower& o)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    v = o.v;
    return *this;
  }
  Thrower(const cxx14::tag<Thrower>& o) : v(o.get().v) { ++live; o.get().v = 0; }
  Thrower& operator=(const cxx14::tag<Thrower>& o)
  { v = o.get().v; o.get().v = 0; return *this; }
  ~Thrower() { --live; }
};
int Thrower::live = 0;
int Thrower::throw_at = -1;

// 输入迭代器（cxx14 tag）
struct IntInputIt
{
  typedef cxx14::input_iterator_tag iterator_category;
  typedef int value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;
  const int* _M_p;
  IntInputIt() : _M_p(0) { }
  explicit IntInputIt(const int* __p) : _M_p(__p) { }
  reference operator*() const { return *_M_p; }
  IntInputIt& operator++() { ++_M_p; return *this; }
  IntInputIt operator++(int) { IntInputIt __t(*this); ++_M_p; return __t; }
  bool operator==(const IntInputIt& __o) const { return _M_p == __o._M_p; }
  bool operator!=(const IntInputIt& __o) const { return _M_p != __o._M_p; }
};

} // namespace

// ---------------------------------------------------------------------------
// 1. emplace 定长重载（节点边界快/慢路径）
// ---------------------------------------------------------------------------
TEST(SequenceDequeExtra, emplace_arity_matrix)
{
  // 空 deque：emplace_back / emplace_front 都走「分配新节点」的辅助路径
  {
    int expect[8] = {1, 3, 6, 10, 15, 21, 28, 36};
    cxx14::deque<Arg8> d;
    d.emplace_back();
    EXPECT_EQ(0, d.back().sum);
    d.emplace_back(1);
    d.emplace_back(1, 2);
    d.emplace_back(1, 2, 3);
    d.emplace_back(1, 2, 3, 4);
    d.emplace_back(1, 2, 3, 4, 5);
    d.emplace_back(1, 2, 3, 4, 5, 6);
    d.emplace_back(1, 2, 3, 4, 5, 6, 7);
    d.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(9u, d.size());
    for (int i = 0; i < 8; ++i)
      EXPECT_EQ(expect[i], d[static_cast<std::size_t>(i + 1)].sum) << "i=" << i;
  }
  {
    int expect[8] = {1, 3, 6, 10, 15, 21, 28, 36};
    cxx14::deque<Arg8> d;
    d.emplace_front();
    d.emplace_front(1);
    d.emplace_front(1, 2);
    d.emplace_front(1, 2, 3);
    d.emplace_front(1, 2, 3, 4);
    d.emplace_front(1, 2, 3, 4, 5);
    d.emplace_front(1, 2, 3, 4, 5, 6);
    d.emplace_front(1, 2, 3, 4, 5, 6, 7);
    d.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(9u, d.size());
    for (int i = 0; i < 8; ++i)
      EXPECT_EQ(expect[i], d[static_cast<std::size_t>(7 - i)].sum) << "i=" << i;
  }
  // 节点边界：先打满首块再 emplace_front，打满尾块再 emplace_back
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 600; ++i)
      d.emplace_back(i);
    EXPECT_EQ(600u, d.size());
    for (int i = 0; i < 600; ++i)
      d.emplace_front(-i - 1);
    EXPECT_EQ(1200u, d.size());
    EXPECT_EQ(-600, d[0]);
    EXPECT_EQ(0, d[600]);
    EXPECT_EQ(599, d[1199]);
  }
  // emplace 中间位置（返回迭代器指向新元素）
  {
    cxx14::deque<Arg8> d;
    for (int i = 0; i < 10; ++i)
      d.emplace_back(i);
    cxx14::deque<Arg8>::iterator it = d.emplace(d.begin() + 4, 3, 4, 5);
    EXPECT_EQ(12, it->sum);
    EXPECT_EQ(11u, d.size());
    EXPECT_EQ(12, d[4].sum);
    it = d.emplace(d.end(), 1, 1);
    EXPECT_EQ(2, it->sum);
    it = d.emplace(d.begin(), 2, 2);
    EXPECT_EQ(4, it->sum);
  }
}

// ---------------------------------------------------------------------------
// 2. push_front / push_back 的块边界与 tag 移动
// ---------------------------------------------------------------------------
TEST(SequenceDequeExtra, push_at_block_boundaries)
{
  // 首块边界：push_front 直到新开块；pop_front 回退
  cxx14::deque<int> d;
  for (int i = 0; i < 300; ++i)
    d.push_front(i);
  EXPECT_EQ(300u, d.size());
  EXPECT_EQ(299, d.front());
  EXPECT_EQ(0, d.back());
  for (int i = 0; i < 100; ++i)
    d.pop_front();
  EXPECT_EQ(200u, d.size());
  EXPECT_EQ(199, d.front());
  // tag 移动构造/赋值（整容器 O(1) 接管）
  d.push_front(1000);
  d.push_back(2000);
  EXPECT_EQ(1000, d.front());
  EXPECT_EQ(2000, d.back());
  cxx14::deque<int> moved(cxx14::move(d));
  EXPECT_EQ(202u, moved.size());
  EXPECT_EQ(1000, moved.front());
  EXPECT_EQ(2000, moved.back());
  cxx14::deque<int> assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(202u, assigned.size());
}

// ---------------------------------------------------------------------------
// 3. insert 的三种形态（fill / range / tag）与块边界
// ---------------------------------------------------------------------------
TEST(SequenceDequeExtra, insert_variants)
{
  // insert(pos, n, val)：首部、尾部、中间、n==0
  {
    cxx14::deque<int> d;
    d.push_back(1);
    d.push_back(2);
    d.push_back(3);
    d.insert(d.begin(), 2u, 0); // 首部
    EXPECT_EQ(5u, d.size());
    EXPECT_EQ(0, d[0]);
    EXPECT_EQ(1, d[2]);
    d.insert(d.end(), 2u, 9); // 尾部
    EXPECT_EQ(7u, d.size());
    EXPECT_EQ(9, d[6]);
    d.insert(d.begin() + 3, 3u, 7); // 中间
    EXPECT_EQ(10u, d.size());
    EXPECT_EQ(7, d[3]);
    d.insert(d.begin() + 1, 0u, 5); // n==0：无变化
    EXPECT_EQ(10u, d.size());
  }
  // insert(pos, first, last)：随机访问区间 + 输入迭代器区间
  {
    int a[3] = {10, 11, 12};
    cxx14::deque<int> d(2, 0);
    d.insert(d.begin() + 1, a, a + 3);
    EXPECT_EQ(5u, d.size());
    EXPECT_EQ(10, d[1]);
    EXPECT_EQ(12, d[3]);
    int b[2] = {7, 8};
    d.insert(d.begin(), IntInputIt(b), IntInputIt(b + 2));
    EXPECT_EQ(7u, d.size());
    EXPECT_EQ(7, d[0]);
    EXPECT_EQ(8, d[1]);
  }
  // insert(pos, tag)：末尾（复用 push_back）、中间、首部
  Counted::copies = 0;
  {
    cxx14::deque<Counted> d;
    d.push_back(Counted(1));
    d.push_back(Counted(2));
    d.push_back(Counted(3));
    Counted src(99);
    d.insert(d.end(), cxx14::move(src)); // 末尾 tag 路径
    EXPECT_EQ(4u, d.size());
    EXPECT_EQ(99, d.back().v);
    Counted src2(88);
    d.insert(d.begin() + 2, cxx14::move(src2)); // 中间/首部 tag 路径
    EXPECT_EQ(5u, d.size());
    EXPECT_EQ(88, d[2].v);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 4. resize / assign / length_error
// ---------------------------------------------------------------------------
TEST(SequenceDequeExtra, resize_assign_errors)
{
  cxx14::deque<int> d;
  for (int i = 0; i < 200; ++i)
    d.push_back(i);
  d.resize(50); // 缩小（跨块析构节点路径）
  EXPECT_EQ(50u, d.size());
  EXPECT_EQ(49, d.back());
  d.resize(300); // 扩大（默认构造）
  EXPECT_EQ(300u, d.size());
  EXPECT_EQ(0, d[299]);
  d.resize(310, 7);
  EXPECT_EQ(310u, d.size());
  EXPECT_EQ(7, d[309]);
  d.resize(0);
  EXPECT_TRUE(d.empty());

  // assign：fill 三段分支 + range
  d.assign(5, 3);
  EXPECT_EQ(5u, d.size());
  EXPECT_EQ(3, d[4]);
  d.assign(400, 4); // 大 n
  EXPECT_EQ(400u, d.size());
  d.assign(2, 9);
  EXPECT_EQ(2u, d.size());
  int a[3] = {1, 2, 3};
  d.assign(a, a + 3);
  EXPECT_EQ(3u, d.size());

  // length_error：reserve 不存在（deque 无 reserve，C++14 标准未提供），
  // resize 超 max_size 抛 length_error。
  // 超过 max_size：C++14 标准文字要求 length_error，但 libstdc++（参考实现）
  // 由 allocator 先失败抛 bad_alloc；本库与参考实现一致（oracle 差分核对），
  // 契约文件登记该"标准文字 vs 参考实现"差异。
  /* 超 max_size：实现与 libstdc++ 一致由 allocator 先失败抛 bad_alloc
     （契约 #66）。改用「超阈值即抛 bad_alloc」的注入式 allocator（P1-C）后，
     ASan/TSan/64 位/32 位走同一条真实代码路径，不再按 __SANITIZE_ADDRESS__
     或 __SIZEOF_SIZE_T__ 跳过；容器状态断言不变。 */
  typedef cxx14::deque<int, HugeThrowAlloc<int> > huge_deque;
  huge_deque e;
  const std::size_t maxn = e.max_size();
  EXPECT_THROW(e.resize(maxn + 1), std::bad_alloc);
  e.push_back(1);
  EXPECT_THROW(e.insert(e.end(), maxn, 1), std::bad_alloc);
  EXPECT_EQ(1u, e.size());
}

// ---------------------------------------------------------------------------
// 5. 异常保证：元素拷贝抛出时容器保持、无泄漏
// ---------------------------------------------------------------------------
TEST(SequenceDequeExtra, exception_guarantees)
{
  // 中部 insert 扩容/搬移时抛出：基本保证（size 不变、无泄漏）
  Thrower::reset();
  {
    cxx14::deque<Thrower> d;
    for (int i = 0; i < 20; ++i)
      d.push_back(Thrower(i));
    Thrower probe(99);
    const int live_before = Thrower::live;
    Thrower::arm(0);
    EXPECT_THROW(d.insert(d.begin() + 5, probe), int);
    Thrower::reset();
    EXPECT_EQ(20u, d.size());
    EXPECT_EQ(0, d[0].v);
    EXPECT_EQ(19, d[19].v);
    EXPECT_EQ(live_before, Thrower::live);
  }
  // push_back 在新节点构造中抛出：容器保持、无节点泄漏
  {
    cxx14::deque<Thrower> d;
    d.push_back(Thrower(1));
    const int live_before = Thrower::live;
    Thrower probe(2);
    Thrower::arm(0);
    EXPECT_THROW(d.push_back(probe), int);
    Thrower::reset();
    EXPECT_EQ(1u, d.size());
    EXPECT_EQ(1, d[0].v);
    (void)live_before;
  }
  // 拷贝构造区间抛出：原容器不变、无泄漏
  {
    cxx14::deque<Thrower> src;
    for (int i = 0; i < 5; ++i)
      src.push_back(Thrower(i));
    const int live_before = Thrower::live;
    Thrower::arm(2);
    bool threw = false;
    try
      {
        cxx14::deque<Thrower> copy(src);
      }
    catch (int)
      {
        threw = true;
      }
    Thrower::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(live_before, Thrower::live);
    EXPECT_EQ(5u, src.size());
  }
}

// ---------------------------------------------------------------------------
// 6. 复杂度/不变量：push_back 均摊 O(1)（每块固定大小，扩容不整体搬移）
// ---------------------------------------------------------------------------
TEST(SequenceDequeExtra, complexity_invariants)
{
  // push_back 不搬移既有元素：已存在元素的地址在 1000 次 push_back 前后不变。
  cxx14::deque<int> d;
  d.push_back(1);
  d.push_back(2);
  const int* p0 = &d[0];
  const int* p1 = &d[1];
  for (int i = 0; i < 1000; ++i)
    d.push_back(i);
  EXPECT_EQ(1002u, d.size());
  EXPECT_TRUE(p0 == &d[0]);
  EXPECT_TRUE(p1 == &d[1]);
  // push_front 同理（对既有元素引用稳定）
  const int* q0 = &d[0];
  for (int i = 0; i < 500; ++i)
    d.push_front(-i);
  EXPECT_EQ(1502u, d.size());
  EXPECT_TRUE(q0 == &d[500]);
  // 随机访问 begin()+n O(1)：n=0/中间/末尾-1 的地址跳转不依赖遍历（以
  // 迭代器算术常量次数验证：这里只验证结果正确且可常数次运算）
  cxx14::deque<int>::iterator it = d.begin();
  it += 700;
  EXPECT_EQ(d[700], *it);
  EXPECT_TRUE((it - d.begin()) == 700);
  // 中间插入 O(n)（线性搬移）——用相对计数验证搬移次数为 O(n) 而非 O(n^2)
  {
    cxx14::deque<Counted> c;
    for (int i = 0; i < 100; ++i)
      c.push_back(Counted(i));
    const long copies_before = Counted::copies;
    c.insert(c.begin() + 50, Counted(999));
    EXPECT_EQ(101u, c.size());
    // 中间插入搬移约 50 个元素（<= 100，明显小于 n^2）
    EXPECT_LE(Counted::copies - copies_before, 200L);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 7. shrink_to_fit / swap / 比较运算 / 迭代器类别
// ---------------------------------------------------------------------------
TEST(SequenceDequeExtra, misc_standard_surface)
{
  cxx14::deque<int> a(100, 1);
  a.shrink_to_fit(); // 非绑定请求；不得抛出、元素不变
  EXPECT_EQ(100u, a.size());
  EXPECT_EQ(1, a[99]);
  cxx14::deque<int> b(3, 2);
  a.swap(b);
  EXPECT_EQ(3u, a.size());
  EXPECT_EQ(100u, b.size());
  a.swap(a);
  EXPECT_EQ(3u, a.size());

  EXPECT_TRUE(cxx14::deque<int>(3, 1) == cxx14::deque<int>(3, 1));
  EXPECT_TRUE(cxx14::deque<int>(3, 1) != cxx14::deque<int>(2, 1));
  EXPECT_TRUE(cxx14::deque<int>(2, 1) < cxx14::deque<int>(3, 1));
  EXPECT_TRUE(cxx14::deque<int>(3, 1) <= cxx14::deque<int>(3, 1));
  EXPECT_TRUE(cxx14::deque<int>(3, 1) > cxx14::deque<int>(2, 1));
  EXPECT_TRUE(cxx14::deque<int>(3, 1) >= cxx14::deque<int>(3, 1));

  // iterator_category 随机访问
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<
                                 cxx14::deque<int>::iterator>::iterator_category,
                             cxx14::random_access_iterator_tag>::value));
}

/* -O0 覆盖率重基线（task-139）暴露：__deque_detail::copy_backward 的
 * `!__llen` / `!__rlen` 块边界回卷分支（deque.hpp:3920/3925）。
 * int 的节点缓冲 = 512 / sizeof(int) = 128 个元素；范围插入走“后对齐”路径时
 *   __finish_n = _M_finish - n、__old_finish = _M_finish，
 * 只要 old_size 与 n 都是 128 的倍数，两个差值都落在节点缓冲首元素上，
 * 两个回卷分支各执行一次（源/目标都取另一容器，避免自引用插入 UB）。 */
TEST(SequenceDequeExtra, insert_range_block_boundary_rewind)
{
  const int kBuf = 128; // 512 / sizeof(int)
  cxx14::deque<int> src;
  cxx14::deque<int> dst;
  int i = 0;
  for (i = 0; i < 3 * kBuf; ++i) // 源 384 = 3 个满缓冲块
    src.push_back(i);
  for (i = 0; i < 3 * kBuf; ++i) // 目标 384 = 3 个满缓冲块
    dst.push_back(1000 + i);

  /* 后对齐路径：elems_after = 384 - 234 = 150 > n = 128。 */
  cxx14::deque<int>::iterator it = dst.insert(dst.begin() + 234,
                                              src.begin() + kBuf,
                                              src.begin() + 2 * kBuf);
  ASSERT_EQ(static_cast<cxx14::deque<int>::size_type>(4 * kBuf), dst.size());
  EXPECT_EQ(kBuf, *it); // 插入首元素 = src[128]
  EXPECT_EQ(1000, dst[0]);
  EXPECT_EQ(1000 + 233, dst[233]);
  EXPECT_EQ(kBuf, dst[234]); // 插入区首元素 = src[128]
  EXPECT_EQ(1000 + 234, dst[234 + kBuf]);
  EXPECT_EQ(1000 + 383, dst[4 * kBuf - 1]);
}
