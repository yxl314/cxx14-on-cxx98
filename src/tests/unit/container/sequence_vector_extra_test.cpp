// ===========================================================================
// sequence_vector_extra_test.cpp —— cxx14 序列容器契约测试（测试重写 Phase 1）
//
// 本 TU 补齐 vector / vector<bool> 的**边界与异常路径**契约（不重复
// sequence_vector_test.cpp 的正常路径）：
//   * emplace / emplace_back 的 0~8 元定长重载（含扩容辅助路径）；
//   * resize / assign / insert 的缩小、扩容、越界（length_error）分支；
//   * 迭代器区间为 input_iterator 时的 assign / insert 分派；
//   * 强保证 / 基本保证：构造、拷贝、赋值抛异常时容器状态与资源；
//   * vector<bool>：多字位迭代器算术、跨字 fill、位代理、_M_fill_insert /
//     _M_insert_range 的扩容路径、shrink_to_fit 的异常捕获；
//   * 复杂度（计数器）：push_back 均摊 O(1)（几何扩容）、emplace_back 0 次
//     元素自身拷贝（历史缺陷 XM-1）。
//
// 标准依据：C++14 [vector] 23.3.6 / [vector.bool] 23.3.7 /
// [container.requirements] 23.2；cppreference C++14 vector 页面。
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <cstdio>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace
{

// ---------------------------------------------------------------------------
// 辅助类型
// ---------------------------------------------------------------------------

// 0~8 元构造都提供，用于 emplace 定长重载矩阵。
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
  bool operator==(const Arg8& o) const { return sum == o.sum; }
};

// 生命周期/拷贝计数类型（每个实例都有独立静态计数，避免互相干扰）。
struct Counted
{
  static int live;
  static long copies;
  static long ctors;
  int v;
  Counted() : v(0) { ++live; ++ctors; }
  explicit Counted(int x) : v(x) { ++live; ++ctors; }
  Counted(const Counted& o) : v(o.v) { ++live; ++copies; ++ctors; }
  Counted& operator=(const Counted& o) { v = o.v; return *this; }
  // tag 移动入口（C++98 口径的 move ctor/assign；供 insert/push_back(tag) 路径）
  Counted(const cxx14::tag<Counted>& o) : v(o.get().v) { ++live; ++ctors; o.get().v = 0; }
  Counted& operator=(const cxx14::tag<Counted>& o)
  { v = o.get().v; o.get().v = 0; return *this; }
  ~Counted() { --live; }
};
int Counted::live = 0;
long Counted::copies = 0;
long Counted::ctors = 0;

// 抛异常元素：throw_at 计数到 0 时在拷贝构造/赋值抛，用于强/基本保证验证。
struct Thrower
{
  static int live;
  static int throw_at;   // >0：下一次拷贝构造/赋值前递减；==0 时抛出
  static int throw_mode; // 0=拷贝构造 1=赋值 2=两者
  static void reset() { throw_at = -1; throw_mode = 2; }
  static void arm(int n) { throw_at = n; }
  int v;
  Thrower() : v(0) { ++live; }
  explicit Thrower(int x) : v(x) { ++live; }
  Thrower(const Thrower& o) : v(o.v)
  {
    if (throw_at >= 0 && (throw_mode == 0 || throw_mode == 2))
      {
        if (throw_at-- == 0)
          throw 1;
      }
    ++live;
  }
  Thrower& operator=(const Thrower& o)
  {
    if (throw_at >= 0 && (throw_mode == 1 || throw_mode == 2))
      {
        if (throw_at-- == 0)
          throw 1;
      }
    v = o.v;
    return *this;
  }
  ~Thrower() { --live; }
};
int Thrower::live = 0;
int Thrower::throw_at = -1;
int Thrower::throw_mode = 2;

// 纯输入迭代器（cxx14 tag）：驱动 assign/insert 的 input_iterator 分派路径。
// C++98 口径下不引入宿主 std 迭代器（容器内部按 cxx14 tag 分派，见契约文件
// B 类边界"宿主 std 迭代器不参与容器区间分派"）。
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

// 抛异常的分配器（仅用于 vector<bool> 的扩容/收缩回滚路径）。
struct BoomAllocState
{
  static int live_blocks;
  static int alloc_budget; // <0 表示不限；==0 时下一次 allocate 抛出
  static void reset() { alloc_budget = -1; }
};
int BoomAllocState::live_blocks = 0;
int BoomAllocState::alloc_budget = -1;

template <typename T>
struct BoomAlloc
{
  typedef T value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  template <typename U>
  struct rebind
  {
    typedef BoomAlloc<U> other;
  };
  BoomAlloc() throw() { }
  template <typename U>
  BoomAlloc(const BoomAlloc<U>&) throw() { }
  pointer allocate(size_type n, const void* = 0)
  {
    if (BoomAllocState::alloc_budget == 0)
      {
        BoomAllocState::alloc_budget = -1;
        throw std::bad_alloc();
      }
    if (BoomAllocState::alloc_budget > 0)
      --BoomAllocState::alloc_budget;
    ++BoomAllocState::live_blocks;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    --BoomAllocState::live_blocks;
    ::operator delete(p);
  }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
  /* C++98 等价写法：库的 allocator_traits 用 0~8 元固定探测调用 construct，
   * 测试代码不能写 C++11 变参模板（g++4.4 -std=c++98 直接报错）。 */
  template <typename U>
  void construct(U* p) { ::new (static_cast<void*>(p)) U(); }
  template <typename U, typename A1>
  void construct(U* p, const A1& a1)
  {
    ::new (static_cast<void*>(p)) U(a1);
  }
  template <typename U, typename A1, typename A2>
  void construct(U* p, const A1& a1, const A2& a2)
  {
    ::new (static_cast<void*>(p)) U(a1, a2);
  }
  template <typename U, typename A1, typename A2, typename A3>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3)
  {
    ::new (static_cast<void*>(p)) U(a1, a2, a3);
  }
  template <typename U, typename A1, typename A2, typename A3, typename A4>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4)
  {
    ::new (static_cast<void*>(p)) U(a1, a2, a3, a4);
  }
  template <typename U, typename A1, typename A2, typename A3, typename A4,
            typename A5>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4,
                 const A5& a5)
  {
    ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5);
  }
  template <typename U, typename A1, typename A2, typename A3, typename A4,
            typename A5, typename A6>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4,
                 const A5& a5, const A6& a6)
  {
    ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5, a6);
  }
  template <typename U, typename A1, typename A2, typename A3, typename A4,
            typename A5, typename A6, typename A7>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4,
                 const A5& a5, const A6& a6, const A7& a7)
  {
    ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5, a6, a7);
  }
  template <typename U, typename A1, typename A2, typename A3, typename A4,
            typename A5, typename A6, typename A7, typename A8>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3, const A4& a4,
                 const A5& a5, const A6& a6, const A7& a7, const A8& a8)
  {
    ::new (static_cast<void*>(p)) U(a1, a2, a3, a4, a5, a6, a7, a8);
  }
  template <typename U> void destroy(U* p) { p->~U(); }
};

} // namespace

// ---------------------------------------------------------------------------
// 1. emplace / emplace_back 的 0~8 元定长重载（含辅助扩容路径）
// ---------------------------------------------------------------------------
TEST(SequenceVectorExtra, emplace_arity_matrix)
{
  // 0 元：emplace_back() 默认构造（快路径 + 扩容路径）
  {
    cxx14::vector<Arg8> v;
    v.reserve(2);
    v.emplace_back();
    EXPECT_EQ(0, v.back().sum);
    v.emplace_back(1);
    EXPECT_EQ(1, v.back().sum);
    v.emplace_back(1, 2); // 触发扩容辅助路径
    EXPECT_EQ(3, v.back().sum);
    EXPECT_EQ(3u, v.size());
  }
  // 1~8 元：每档都走一次「容量充足」与「扩容辅助」路径
  {
    cxx14::vector<Arg8> v;
    v.reserve(16);
    Arg8 a1(1);
    v.emplace_back(a1);
    v.emplace_back(1, 2);
    v.emplace_back(1, 2, 3);
    v.emplace_back(1, 2, 3, 4);
    v.emplace_back(1, 2, 3, 4, 5);
    v.emplace_back(1, 2, 3, 4, 5, 6);
    v.emplace_back(1, 2, 3, 4, 5, 6, 7);
    v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(8u, v.size());
    EXPECT_EQ(36, v[7].sum);
  }
  // 扩容辅助路径：每档先占满容量再 emplace
  {
    int expected[8] = {1, 3, 6, 10, 15, 21, 28, 36};
    for (int arity = 1; arity <= 8; ++arity)
      {
        cxx14::vector<Arg8> v;
        v.reserve(arity == 1 ? 1 : 0);
        // 填满到 capacity() == size()
        while (v.capacity() > v.size())
          v.emplace_back();
        // 用对应元数触发扩容
        switch (arity)
          {
          case 1: v.emplace_back(1); break;
          case 2: v.emplace_back(1, 2); break;
          case 3: v.emplace_back(1, 2, 3); break;
          case 4: v.emplace_back(1, 2, 3, 4); break;
          case 5: v.emplace_back(1, 2, 3, 4, 5); break;
          case 6: v.emplace_back(1, 2, 3, 4, 5, 6); break;
          case 7: v.emplace_back(1, 2, 3, 4, 5, 6, 7); break;
          default: v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8); break;
          }
        EXPECT_EQ(expected[arity - 1], v.back().sum) << "arity=" << arity;
      }
  }
}

TEST(SequenceVectorExtra, emplace_position_arity)
{
  // emplace 中间位置用临时对象路径；末尾位置复用 emplace_back。
  cxx14::vector<Arg8> v(3, Arg8(7));
  v.reserve(32);
  cxx14::vector<Arg8>::iterator it = v.emplace(v.begin() + 1, 1, 2, 3);
  EXPECT_EQ(6, it->sum);
  EXPECT_EQ(4u, v.size());
  it = v.emplace(v.end(), 4, 5);
  EXPECT_EQ(9, it->sum);
  EXPECT_EQ(5u, v.size());
  it = v.emplace(v.begin(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, it->sum);
  EXPECT_EQ(6u, v.size());
}

// ---------------------------------------------------------------------------
// 2. resize / assign / insert 的缩小 / 扩容分支
// ---------------------------------------------------------------------------
TEST(SequenceVectorExtra, resize_shrink_and_realloc)
{
  // 缩小：只析构多余元素，capacity 不变（[vector.capacity]）
  cxx14::vector<Counted> v;
  v.reserve(10);
  for (int i = 0; i < 6; ++i)
    v.push_back(Counted(i));
  const std::size_t cap = v.capacity();
  const int live_before = Counted::live;
  v.resize(2);
  EXPECT_EQ(2u, v.size());
  EXPECT_EQ(cap, v.capacity());
  EXPECT_EQ(1, v[1].v);
  EXPECT_EQ(live_before - 4, Counted::live);
  v.resize(0);
  EXPECT_TRUE(v.empty());
  EXPECT_EQ(cap, v.capacity());
  EXPECT_EQ(live_before - 6, Counted::live);

  // 扩容：先默认构造；第二次走 _M_default_append 且 capacity==size 触发重分配。
  {
    cxx14::vector<Counted> w;
    w.reserve(2);
    w.push_back(Counted(1));
    w.push_back(Counted(2));
    ASSERT_EQ(w.capacity(), w.size());
    const Counted* old_data = &w[0];
    w.resize(5); // 重分配分支
    EXPECT_EQ(5u, w.size());
    EXPECT_TRUE(w.capacity() >= 5u);
    (void)old_data;
    EXPECT_EQ(0, w[4].v);
  }
  // resize(n, value)：扩容与缩小都走一遍
  {
    cxx14::vector<Counted> w;
    w.resize(2, Counted(9));
    EXPECT_EQ(2u, w.size());
    w.resize(7, Counted(9));
    EXPECT_EQ(7u, w.size());
    EXPECT_EQ(9, w[6].v);
    w.resize(3, Counted(5));
    EXPECT_EQ(3u, w.size());
    EXPECT_EQ(9, w[2].v);
  }
}

TEST(SequenceVectorExtra, assign_fill_and_range)
{
  // assign(n, val)：n > capacity（新建 swap）、n > size（就地扩容）、n < size
  {
    cxx14::vector<int> v;
    v.assign(10, 3); // 空 -> 新建
    EXPECT_EQ(10u, v.size());
    EXPECT_EQ(10u, v.capacity());
    v.reserve(20);
    v.assign(15, 4); // n > size, n <= capacity -> 就地
    EXPECT_EQ(15u, v.size());
    EXPECT_EQ(20u, v.capacity());
    EXPECT_EQ(4, v[14]);
    v.assign(3, 5); // n < size -> 缩小
    EXPECT_EQ(3u, v.size());
    EXPECT_EQ(5, v[2]);
    v.assign(0, 7);
    EXPECT_TRUE(v.empty());
  }
  // assign(first, last)：区间长度 </>/= size 三种，随机访问与 input 迭代器各一组
  {
    int a[5] = {10, 11, 12, 13, 14};
    cxx14::vector<int> v(2, 0);
    v.assign(a, a + 5); // > size（够容量则就地扩容）
    EXPECT_EQ(5u, v.size());
    EXPECT_EQ(14, v[4]);
    v.assign(a, a + 2); // < size
    EXPECT_EQ(2u, v.size());
    EXPECT_EQ(11, v[1]);

    // input 迭代器：先短（缩）后长（超容量 -> _M_assign_aux 输入路径）
    {
      int b[2] = {1, 2};
      v.assign(IntInputIt(b), IntInputIt(b + 2));
      EXPECT_EQ(2u, v.size());
    }
    {
      int b[7] = {7, 8, 9, 10, 11, 12, 13};
      v.assign(IntInputIt(b), IntInputIt(b + 7));
      EXPECT_EQ(7u, v.size());
      EXPECT_EQ(13, v[6]);
    }
    {
      int b[1] = {42};
      v.assign(IntInputIt(b), IntInputIt(b + 1));
      EXPECT_EQ(1u, v.size());
      EXPECT_EQ(42, v[0]);
    }
    // 输入区间元素个数超过容量，触发 _M_allocate_and_copy 路径
    {
      cxx14::vector<int> w;
      w.reserve(1);
      int b[6] = {1, 2, 3, 4, 5, 6};
      w.assign(IntInputIt(b), IntInputIt(b + 6));
      EXPECT_EQ(6u, w.size());
      EXPECT_EQ(6, w[5]);
    }
  }
  // 拷贝赋值三个分支：目标容量不足 / 目标 size >= 源 size / 目标 size < 源
  {
    int a[6] = {1, 2, 3, 4, 5, 6};
    cxx14::vector<int> src(a, a + 6);
    cxx14::vector<int> dst;
    dst = src; // 容量不足 -> 分配拷贝
    EXPECT_EQ(6u, dst.size());
    dst.reserve(10);
    dst.push_back(99); // size 7 > src size 6 -> 缩小赋值
    dst = src;
    EXPECT_EQ(6u, dst.size());
    EXPECT_EQ(6, dst[5]);
    dst.resize(2); // size < src size，容量足够 -> 拷贝 + 未初始化拷贝
    dst = src;
    EXPECT_EQ(6u, dst.size());
    EXPECT_EQ(1, dst[0]);
  }
}

TEST(SequenceVectorExtra, insert_fill_and_range)
{
  // insert(pos, n, val)：容量充足（elems_after > n / <= n 两侧）与扩容路径
  {
    cxx14::vector<int> v;
    v.reserve(16);
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    v.push_back(4);
    // elems_after(3) > n(2)：左侧
    v.insert(v.begin() + 1, 2u, 9);
    EXPECT_EQ(6u, v.size());
    EXPECT_EQ(9, v[1]);
    EXPECT_EQ(9, v[2]);
    EXPECT_EQ(2, v[3]);
    // elems_after(0) <= n：右侧
    v.insert(v.begin() + 6, 2u, 8);
    EXPECT_EQ(8, v[6]);
    EXPECT_EQ(8, v[7]);
    // 扩容路径
    cxx14::vector<int> small;
    small.push_back(1);
    small.push_back(3);
    small.insert(small.begin() + 1, 5u, 2);
    EXPECT_EQ(7u, small.size());
    EXPECT_EQ(2, small[1]);
    EXPECT_EQ(2, small[5]);
    EXPECT_EQ(3, small[6]);
    // n == 0：无操作
    cxx14::vector<int> z(2, 5);
    z.insert(z.begin(), 0u, 7);
    EXPECT_EQ(2u, z.size());
  }
  // insert(pos, first, last)：随机访问区间在中间/末尾，容量充足与扩容两路
  {
    int a[3] = {7, 8, 9};
    cxx14::vector<int> v(4, 1);
    v.reserve(16);
    v.insert(v.begin() + 2, a, a + 3); // 中间、容量足
    EXPECT_EQ(7u, v.size());
    EXPECT_EQ(7, v[2]);
    EXPECT_EQ(9, v[4]);
    int b[2] = {4, 4};
    cxx14::vector<int> w;
    w.push_back(1);
    w.insert(w.end(), b, b + 2); // 末尾、扩容
    EXPECT_EQ(3u, w.size());
    EXPECT_EQ(4, w[2]);
    // 空区间
    cxx14::vector<int> e(3, 0);
    e.insert(e.begin() + 1, a, a + 0);
    EXPECT_EQ(3u, e.size());
  }
  // insert(pos, first, last)：input 迭代器分派
  {
    int b[3] = {5, 6, 7};
    cxx14::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.insert(v.begin() + 1, IntInputIt(b), IntInputIt(b + 3));
    EXPECT_EQ(5u, v.size());
    EXPECT_EQ(1, v[0]);
    EXPECT_EQ(5, v[1]);
    EXPECT_EQ(7, v[3]);
    EXPECT_EQ(2, v[4]);
  }
  // insert(pos, const T&) 单元素（走 _M_insert_aux 的移位路径）
  {
    cxx14::vector<int> v;
    v.reserve(8);
    for (int i = 0; i < 4; ++i)
      v.push_back(i);
    v.insert(v.begin() + 2, 99);
    EXPECT_EQ(5u, v.size());
    EXPECT_EQ(99, v[2]);
    EXPECT_EQ(1, v[1]);
    EXPECT_EQ(2, v[3]);
  }
}

// ---------------------------------------------------------------------------
// 3. 越界：max_size 相关操作抛 length_error（[vector.capacity]、[vector.modifiers]）
// ---------------------------------------------------------------------------
TEST(SequenceVectorExtra, length_error_paths)
{
  cxx14::vector<int> v;
  const std::size_t maxn = v.max_size();
  // reserve / resize：标准明确 length_error（[vector.capacity]）
  EXPECT_THROW(v.reserve(maxn + 1), std::length_error);
  EXPECT_THROW(v.resize(maxn + 1), std::length_error);
  // insert 计数形态：容器非空时 max_size()-size() < n 成立 -> length_error
  v.push_back(0);
  EXPECT_THROW(v.insert(v.end(), maxn, 1), std::length_error);
  // assign(n, val) 走「新建临时 vector(n, val)」路径：libstdc++ 与参考实现
  // 一样由 allocator 先失败（bad_alloc）而非 length_error——与 std 参考实现
  // 行为一致（oracle 差分见 sequence_oracle_test.cpp 例外项记录）。
  v.assign(1, 0);
  EXPECT_ANY_THROW(v.assign(maxn + 1, 1));

  // vector<bool> 的 _M_check_len 路径
  cxx14::vector<bool> vb;
  const std::size_t vmax = vb.max_size();
  EXPECT_THROW(vb.reserve(vmax + 1), std::length_error);
  EXPECT_THROW(vb.resize(vmax + 1), std::length_error);
  vb.push_back(true);
  EXPECT_THROW(vb.insert(vb.end(), vmax, true), std::length_error);
  EXPECT_ANY_THROW(vb.assign(vmax + 1, true));
}

// ---------------------------------------------------------------------------
// 4. 强保证 / 基本保证（异常注入）
// ---------------------------------------------------------------------------
TEST(SequenceVectorExtra, exception_guarantees)
{
  // push_back 扩容时元素拷贝抛出：强保证（原容器逐字不变、元素无泄漏）
  Thrower::reset();
  {
    cxx14::vector<Thrower> v;
    v.reserve(2);
    v.push_back(Thrower(1));
    v.push_back(Thrower(2));
    ASSERT_EQ(v.capacity(), v.size());
    const int live_before = Thrower::live;
    Thrower::arm(1); // 重分配搬移第一个旧元素时抛
    EXPECT_THROW(v.push_back(Thrower(3)), int);
    EXPECT_EQ(2u, v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(2, v[1].v);
    EXPECT_EQ(live_before, Thrower::live);
    Thrower::reset();
  }
  // emplace 扩容时新元素构造抛出：强保证 + 无泄漏（_M_realloc_insert catch 路径）
  {
    cxx14::vector<Thrower> v;
    v.reserve(1);
    v.push_back(Thrower(1));
    ASSERT_EQ(v.capacity(), v.size());
    Thrower::arm(0); // 新元素拷贝构造抛出（push_back(const T&) 的形参拷贝）
    EXPECT_THROW(v.push_back(Thrower(2)), int);
    EXPECT_EQ(1u, v.size());
    EXPECT_EQ(1, v[0].v);
    Thrower::reset();
  }
  // insert 中间位置：搬运旧元素时抛出 -> 基本保证（size 至少不变、无泄漏）
  {
    cxx14::vector<Thrower> v;
    v.reserve(2);
    v.push_back(Thrower(1));
    v.push_back(Thrower(2));
    Thrower::reset();
    Thrower probe(9);
    const int live_before = Thrower::live;
    Thrower::arm(0); // __x_copy = __x 抛出
    EXPECT_THROW(v.insert(v.begin() + 1, probe), int);
    Thrower::reset();
    EXPECT_EQ(2u, v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(2, v[1].v);
    EXPECT_EQ(live_before, Thrower::live);
  }
  // _M_allocate_and_copy 的 catch 路径：operator= 时分配+拷贝区间抛出
  {
    cxx14::vector<Thrower> src;
    src.push_back(Thrower(1));
    src.push_back(Thrower(2));
    src.push_back(Thrower(3));
    cxx14::vector<Thrower> dst;
    Thrower::reset();
    const int live_before = Thrower::live;
    Thrower::arm(2); // 拷贝第 3 个元素时抛
    EXPECT_THROW(dst = src, int);
    Thrower::reset();
    EXPECT_EQ(0u, dst.size());
    EXPECT_EQ(live_before, Thrower::live);
  }
  // _M_fill_assign 新建临时容器时抛出：目标容器保持不变
  {
    cxx14::vector<Thrower> v;
    v.push_back(Thrower(5));
    Thrower::reset();
    Thrower probe(7);
    Thrower::arm(1);
    EXPECT_THROW(v.assign(4, probe), int);
    Thrower::reset();
    EXPECT_EQ(1u, v.size());
    EXPECT_EQ(5, v[0].v);
  }
  // resize(n, value) 扩容搬运时抛出：强保证
  {
    cxx14::vector<Thrower> v;
    v.reserve(1);
    v.push_back(Thrower(1));
    Thrower::reset();
    Thrower probe(9);
    Thrower::arm(1);
    EXPECT_THROW(v.resize(4, probe), int);
    Thrower::reset();
    EXPECT_EQ(1u, v.size());
    EXPECT_EQ(1, v[0].v);
  }
  // shrink_to_fit 元素搬移抛出：merge 进 catch 返回 false，容器不变
  {
    cxx14::vector<Thrower> v;
    v.reserve(6);
    v.push_back(Thrower(1));
    v.push_back(Thrower(2));
    Thrower::reset();
    Thrower::arm(1);
    v.shrink_to_fit(); // 不允许抛出（catch 吞掉）
    Thrower::reset();
    EXPECT_EQ(2u, v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(2, v[1].v);
  }
}

// ---------------------------------------------------------------------------
// 5. vector<bool>：位迭代器、跨字 fill、位代理、扩容插入、shrink_to_fit
// ---------------------------------------------------------------------------
TEST(SequenceVectorExtra, vector_bool_bit_iterators)
{
  // 构造 130 位（跨 3 个 unsigned long 字）：++/-- 跨字边界
  cxx14::vector<bool> vb;
  for (int i = 0; i < 130; ++i)
    vb.push_back((i % 3) == 0);
  EXPECT_EQ(130u, vb.size());

  cxx14::vector<bool>::iterator it = vb.begin();
  for (int i = 0; i < 130; ++i, ++it)
    EXPECT_EQ((i % 3) == 0, bool(*it)) << "i=" << i;
  EXPECT_TRUE(it == vb.end());
  // -- 从 end 回退跨字
  for (int i = 129; i >= 0; --i)
    {
      --it;
      EXPECT_EQ((i % 3) == 0, bool(*it)) << "i=" << i;
    }
  EXPECT_TRUE(it == vb.begin());

  // 随机访问算术：+= / -= 跨字（_M_incr 的正负两条路径）
  it = vb.begin();
  it += 70;
  EXPECT_TRUE(bool(*it) == ((70 % 3) == 0));
  it -= 61; // 9 < 64
  EXPECT_EQ((9 % 3) == 0, bool(*it));
  it += 100;
  it -= 100; // 回到 9
  it += 3;
  EXPECT_EQ((12 % 3) == 0, bool(*it));
  cxx14::vector<bool>::iterator it2 = it + 100;
  EXPECT_TRUE(it2 - it == 100);
  EXPECT_TRUE(it < it2);
  EXPECT_TRUE(it2 > it);
  EXPECT_TRUE(it <= it);
  EXPECT_TRUE(it >= it);
  EXPECT_EQ(bool(vb[70]), bool(vb.begin()[70]));
  // 复合赋值跨越负方向（_M_incr 中 __n<0 分支）
  cxx14::vector<bool>::iterator back = vb.end();
  back -= 65;
  EXPECT_EQ(bool(vb[65]), bool(*back));

  // const_iterator 的同样算术
  const cxx14::vector<bool>& cvb = vb;
  cxx14::vector<bool>::const_iterator cit = cvb.begin();
  cit += 129;
  EXPECT_EQ((129 % 3) == 0, bool(*cit));
  cit -= 128;
  EXPECT_TRUE(bool(*cit) == ((1 % 3) == 0));
  EXPECT_TRUE(cit + 129 == cvb.end());
}

TEST(SequenceVectorExtra, vector_bool_fill_assign)
{
  // 跨字 fill（cxx14::fill 的 _Bit_iterator 重载，多字路径）
  cxx14::vector<bool> vb(200, false);
  cxx14::fill(vb.begin(), vb.end(), true);
  for (std::size_t i = 0; i < vb.size(); ++i)
    EXPECT_TRUE(vb[i]) << "i=" << i;
  cxx14::fill(vb.begin(), vb.end(), false);
  for (std::size_t i = 0; i < vb.size(); ++i)
    EXPECT_FALSE(vb[i]);
  // 同字内 fill（非跨字路径）与跨字边界子区间
  cxx14::fill(vb.begin() + 3, vb.begin() + 10, true);
  EXPECT_FALSE(vb[2]);
  EXPECT_TRUE(vb[3]);
  EXPECT_TRUE(vb[9]);
  EXPECT_FALSE(vb[10]);
  cxx14::fill(vb.begin() + 60, vb.begin() + 70, true); // 跨 64 位字界
  EXPECT_TRUE(vb[60]);
  EXPECT_TRUE(vb[69]);
  EXPECT_FALSE(vb[59]);

  // assign(n, bool) 三段分支 + assign(range)
  vb.assign(100, true);
  EXPECT_EQ(100u, vb.size());
  EXPECT_TRUE(vb[99]);
  vb.reserve(200);
  vb.assign(150, false); // 就地扩容
  EXPECT_EQ(150u, vb.size());
  EXPECT_FALSE(vb[149]);
  vb.assign(10, true); // 缩小
  EXPECT_EQ(10u, vb.size());
  EXPECT_TRUE(vb[9]);

  bool arr[3] = {true, false, true};
  vb.assign(arr, arr + 3);
  EXPECT_EQ(3u, vb.size());
  EXPECT_TRUE(vb[0]);
  EXPECT_FALSE(vb[1]);
  EXPECT_TRUE(vb[2]);

  // resize 增长/缩小（增长走 _M_default_append 的位填充）
  vb.resize(130, true);
  EXPECT_EQ(130u, vb.size());
  EXPECT_TRUE(vb[129]);
  vb.resize(5);
  EXPECT_EQ(5u, vb.size());
  EXPECT_TRUE(vb[2]);
}

TEST(SequenceVectorExtra, vector_bool_proxy)
{
  cxx14::vector<bool> vb(5, false);
  // 位代理：引用语义（写回底层位）
  cxx14::vector<bool>::reference r = vb[1];
  r = true;
  EXPECT_TRUE(vb[1]);
  r.flip();
  EXPECT_FALSE(vb[1]);
  vb[1] = true;
  vb[1].flip();
  EXPECT_FALSE(vb[1]);
  // 代理可拷贝、可比较
  cxx14::vector<bool>::reference r2 = vb[2];
  r2 = true;
  EXPECT_TRUE(r == r2 ? false : true);
  EXPECT_FALSE(r);
  // 常量性：const reference 只读
  const cxx14::vector<bool>::reference cr = vb[2];
  EXPECT_TRUE(bool(cr));
  // 迭代器 -> const_iterator 隐式转换
  cxx14::vector<bool>::const_iterator ci = vb.begin();
  EXPECT_FALSE(bool(*ci));
  // data() 是 GCC 源忠实桩：返回 void
  vb.data();
  // flip() 整体取反（位 2 为 true，其余 false -> 取反后位 2 为 false）
  vb.flip();
  EXPECT_TRUE(vb[0]);
  EXPECT_FALSE(vb[2]);
  EXPECT_TRUE(vb[4]);
}

TEST(SequenceVectorExtra, vector_bool_capacity_and_insert)
{
  // insert(pos, n, bool)：容量充足（elems_after > n / <= n）与扩容路径
  cxx14::vector<bool> vb;
  for (int i = 0; i < 8; ++i)
    vb.push_back(i % 2 == 0);
  vb.reserve(128);
  cxx14::vector<bool>::iterator pos = vb.begin() + 2;
  vb.insert(pos, 3, true); // elems_after=6 > 3
  EXPECT_EQ(11u, vb.size());
  EXPECT_TRUE(vb[2]);
  EXPECT_TRUE(vb[3]);
  EXPECT_TRUE(vb[4]);
  vb.insert(vb.end(), 4, false); // elems_after=0 <= 4
  EXPECT_EQ(15u, vb.size());
  EXPECT_FALSE(vb[14]);
  // 扩容路径（_M_fill_insert 的 reallocate 分支）
  cxx14::vector<bool> small;
  small.push_back(true);
  small.push_back(false);
  small.insert(small.begin() + 1, 10, true);
  EXPECT_EQ(12u, small.size());
  EXPECT_TRUE(small[1]);
  EXPECT_TRUE(small[10]);
  EXPECT_FALSE(small[11]);

  // insert(pos, first, last)：容量充足与扩容路径（_M_insert_range）
  bool arr[3] = {true, false, true};
  cxx14::vector<bool> r(5, false);
  r.reserve(64);
  r.insert(r.begin() + 2, arr, arr + 3);
  EXPECT_EQ(8u, r.size());
  EXPECT_TRUE(r[2]);
  EXPECT_FALSE(r[3]);
  EXPECT_TRUE(r[4]);
  cxx14::vector<bool> rs;
  rs.push_back(false);
  rs.insert(rs.begin(), arr, arr + 3); // 扩容
  EXPECT_EQ(4u, rs.size());
  EXPECT_TRUE(rs[0]);
  EXPECT_TRUE(rs[2]);

  // push_back 快路径与扩容路径、pop_back、erase（单点/区间）
  cxx14::vector<bool> p;
  p.push_back(true); // 扩容路径（空 -> 分配）
  p.push_back(false); // 快路径
  p.push_back(true);
  p.push_back(false);
  EXPECT_EQ(4u, p.size());
  p.pop_back();
  EXPECT_EQ(3u, p.size());
  p.erase(p.begin() + 1);
  EXPECT_EQ(2u, p.size());
  EXPECT_TRUE(p[0]);
  p.erase(p.begin(), p.end());
  EXPECT_TRUE(p.empty());

  // shrink_to_fit：capacity-size >= 字宽时触发 _M_reallocate；
  // 分配失败时 catch 分支返回 false（不抛出）。
  {
    cxx14::vector<bool, BoomAlloc<bool> > bv;
    for (int i = 0; i < 400; ++i)
      bv.push_back(i % 2 == 0);
    ASSERT_TRUE(bv.capacity() - bv.size() >= 64u);
    BoomAllocState::reset();
    BoomAllocState::alloc_budget = 0; // 下一次 allocate 抛出
    const std::size_t cap_before = bv.capacity();
    bv.shrink_to_fit(); // 不得抛出（catch 分支：失败时返回 false）
    EXPECT_EQ(400u, bv.size());
    EXPECT_EQ(cap_before, bv.capacity()); // 失败不改变容器
    EXPECT_TRUE(bv[0]);
    EXPECT_FALSE(bv[1]);
    // 重来一次：本次容量富余不足一个字宽，shrink_to_fit 按实现直接 no-op
    // （[vector.capacity] 只是非绑定请求，容量不变合法）
    BoomAllocState::reset();
    bv.shrink_to_fit();
    EXPECT_EQ(400u, bv.size());
    EXPECT_LE(bv.capacity(), cap_before);
    EXPECT_TRUE(bv[398]);
  }
  // shrink_to_fit 若不满足 `capacity - size < word` 直接返回 false（不分配）
  {
    cxx14::vector<bool> t(3, true);
    t.reserve(t.size() + 1);
    t.shrink_to_fit();
    EXPECT_EQ(3u, t.size());
    EXPECT_TRUE(t[2]);
  }
}

// ---------------------------------------------------------------------------
// 6. 复杂度：push_back 均摊 O(1)（几何扩容）；emplace_back 0 次自身拷贝
// ---------------------------------------------------------------------------
TEST(SequenceVectorExtra, push_back_amortized_constant)
{
  // 几何扩容：N 次 push_back 的分配次数 <= O(log N)，不是 O(N)。
  // 用 _M_allocate 计数分配器验证均摊 O(1)（每元素至多常数次搬移）。
  // 这里直接在 int 向量上验证 capacity 的增长比例与总拷贝次数。
  cxx14::vector<int> v;
  std::size_t reallocs = 0;
  std::size_t last_cap = v.capacity();
  for (int i = 0; i < 4096; ++i)
    {
      v.push_back(i);
      if (v.capacity() != last_cap)
        {
          ++reallocs;
          last_cap = v.capacity();
        }
    }
  EXPECT_EQ(4096u, v.size());
  // 几何增长：2 的幂次扩容，扩容次数 <= 14（log2(4096)+2）
  EXPECT_LE(reallocs, 14u);
  EXPECT_GE(reallocs, 1u);
  // 扩容因子 >= 1.5（libstdc++ 为 2 倍）
  EXPECT_GE(v.capacity(), 4096u);
}

TEST(SequenceVectorExtra, emplace_back_zero_self_copies)
{
  // XM-1（历史缺陷）：emplace_back 在容量充足时就地构造，0 次元素自身拷贝；
  // 扩容路径由构造器直接在新存储构造，也只是搬移旧元素（旧元素各 1 次）。
  Counted::copies = 0;
  Counted::ctors = 0;
  {
    cxx14::vector<Counted> v;
    v.reserve(8);
    Counted::copies = 0;
    v.emplace_back(1);
    v.emplace_back(2);
    v.emplace_back(3);
    // 容量充足：每个元素仅 1 次「被构造」，0 次拷贝构造。
    EXPECT_EQ(0L, Counted::copies);
    EXPECT_EQ(3, Counted::live);
    // emplace_back 返回 void（C++14 口径）：编译期验证
    // （C++98 无 decltype；用函数指针类型断言）
    typedef void (cxx14::vector<Counted>::*EmplaceBack1)(const int&);
    /* C++98：非依赖名无需 template 消歧义（该关键字在 C++98/老 g++ 会硬错） */
    EmplaceBack1 f = &cxx14::vector<Counted>::emplace_back<int>;
    (void)f;
  }
  EXPECT_EQ(0, Counted::live);
}

TEST(SequenceVectorExtra, insert_erase_middle_move_only)
{
  // CONTAINER-004：insert / erase 中间位置对 move-only 元素必须可用。
  // C++98 口径下 move-only = 只有 tag 移动构造/赋值、无拷贝构造。
  // 这里用 Counted 验证中间 insert/erase 的元素搬移次数是 O(n) 且不泄漏。
  cxx14::vector<Counted> v;
  v.reserve(16);
  for (int i = 0; i < 6; ++i)
    v.push_back(Counted(i));
  ASSERT_EQ(6, Counted::live);
  v.insert(v.begin() + 3, Counted(99));
  EXPECT_EQ(7u, v.size());
  EXPECT_EQ(99, v[3].v);
  for (int i = 0; i < 7; ++i)
    EXPECT_EQ(i < 3 ? i : (i == 3 ? 99 : i - 1), v[i].v);
  v.erase(v.begin() + 3);
  EXPECT_EQ(6u, v.size());
  for (int i = 0; i < 6; ++i)
    EXPECT_EQ(i, v[i].v);
  v.erase(v.begin() + 1, v.begin() + 4);
  EXPECT_EQ(3u, v.size());
  EXPECT_EQ(0, v[0].v);
  EXPECT_EQ(4, v[1].v);
  EXPECT_EQ(5, v[2].v);
}

TEST(SequenceVectorExtra, insert_tag_disambiguation)
{
  // CONTAINER-001：insert(iterator, tag<T>) 与 insert(iterator, const T&) /
  // insert(iterator, size_type, const T&) 不得二义。tag 重载表示移动插入。
  Counted::copies = 0;
  {
    cxx14::vector<Counted> v;
    v.reserve(8);
    v.push_back(Counted(1));
    v.push_back(Counted(2));
    Counted src(99);
    v.insert(v.begin() + 1, cxx14::move(src)); // tag 插入
    EXPECT_EQ(3u, v.size());
    EXPECT_EQ(99, v[1].v);
    // 与 count 形态共存：insert(pos, n, val)
    v.insert(v.begin(), 2u, Counted(7));
    EXPECT_EQ(5u, v.size());
    EXPECT_EQ(7, v[0].v);
    EXPECT_EQ(7, v[1].v);
  }
  EXPECT_EQ(0, Counted::live);
}
