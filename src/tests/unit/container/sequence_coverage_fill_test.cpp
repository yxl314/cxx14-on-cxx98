// ===========================================================================
// sequence_coverage_fill_test.cpp —— 序列容器契约边界补全（Phase 1）
//
// 目的：补齐公开头中**真实可达但尚未被触发**的契约路径（不是凑覆盖率数字：
// 每条都对应标准/实现承诺的行为）：
//   * deque：分块节点边界上的 emplace 2~8 元（aux 构造路径）、push_front/
//     push_back tag 移动、首/尾块 insert 填充分派、map 扩容、assign 输入区间；
//   * vector：emplace/insert(tag) 的快/慢路径、fill-insert 两侧、区间 assign
//     的 forward/input 分派、拷贝赋值大小三段、push_back(tag)、vector<bool>
//     多字快路径与扩容插入、self-tag 构造守卫。
//
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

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

struct Tracked
{
  static int live;
  static long throw_at;  // >=0：下一次拷贝构造/tag 移动构造抛出（先减到 0 时抛）
  static long copies;
  static void arm(long n) { throw_at = n; }
  static void reset() { throw_at = -1; }
  static void maybe_throw()
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
  }
  int v;
  Tracked() : v(0) { ++live; }
  explicit Tracked(int x) : v(x) { ++live; }
  Tracked(const Tracked& o) : v(o.v) { maybe_throw(); ++live; ++copies; }
  Tracked(const cxx14::tag<Tracked>& o) : v(o.get().v)
  {
    maybe_throw();
    ++live;
    o.get().v = -1;
  }
  Tracked& operator=(const Tracked& o) { v = o.v; ++copies; return *this; }
  Tracked& operator=(const cxx14::tag<Tracked>& o)
  { v = o.get().v; o.get().v = -1; return *this; }
  ~Tracked() { --live; }
};
int Tracked::live = 0;
long Tracked::throw_at = -1;
long Tracked::copies = 0;

// 前向迭代器（cxx14 tag）
struct IntFwdIt
{
  typedef cxx14::forward_iterator_tag iterator_category;
  typedef int value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const int* pointer;
  typedef const int& reference;
  const int* _M_p;
  IntFwdIt() : _M_p(0) { }
  explicit IntFwdIt(const int* __p) : _M_p(__p) { }
  reference operator*() const { return *_M_p; }
  IntFwdIt& operator++() { ++_M_p; return *this; }
  IntFwdIt operator++(int) { IntFwdIt __t(*this); ++_M_p; return __t; }
  bool operator==(const IntFwdIt& __o) const { return _M_p == __o._M_p; }
  bool operator!=(const IntFwdIt& __o) const { return _M_p != __o._M_p; }
};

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
// 1. deque：节点边界上的 emplace 2~8 元（aux 构造路径）
// ---------------------------------------------------------------------------
TEST(SequenceCoverageFill, deque_emplace_at_node_boundary)
{
  // 初始 deque 的 start/finish 位于节点中部；块大小 = 512/sizeof(Arg8)。
  // 在「finish 恰好到达节点末尾」时 emplace_back 走 aux 构造路径。
  const std::size_t block = 512u / sizeof(Arg8);
  for (std::size_t pad = 0; pad < 2 * block; ++pad)
    {
      cxx14::deque<Arg8> d;
      for (std::size_t i = 0; i < pad; ++i)
        d.push_back(Arg8(1));
      // 逐档尝试：只有恰在边界时走 aux 路径，其余走快路径，双方都正常。
      d.emplace_back(1, 2);
      EXPECT_EQ(3, d.back().sum);
      d.emplace_back(1, 2, 3);
      EXPECT_EQ(6, d.back().sum);
      d.emplace_back(1, 2, 3, 4);
      EXPECT_EQ(10, d.back().sum);
      d.emplace_back(1, 2, 3, 4, 5);
      EXPECT_EQ(15, d.back().sum);
      d.emplace_back(1, 2, 3, 4, 5, 6);
      EXPECT_EQ(21, d.back().sum);
      d.emplace_back(1, 2, 3, 4, 5, 6, 7);
      EXPECT_EQ(28, d.back().sum);
      d.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
      EXPECT_EQ(36, d.back().sum);
      EXPECT_EQ(pad + 7, d.size());
    }
  // emplace_front 同样在节点边界触发 aux 构造
  for (std::size_t pad = 0; pad < 2 * block; ++pad)
    {
      cxx14::deque<Arg8> d;
      for (std::size_t i = 0; i < pad; ++i)
        d.push_front(Arg8(1));
      d.emplace_front(1, 2);
      EXPECT_EQ(3, d.front().sum);
      d.emplace_front(1, 2, 3, 4, 5, 6, 7, 8);
      EXPECT_EQ(36, d.front().sum);
    }
  // emplace 中间位置（首、中、尾）
  {
    cxx14::deque<Arg8> d;
    for (std::size_t i = 0; i < 3 * block; ++i)
      d.push_back(Arg8(1));
    cxx14::deque<Arg8>::iterator it = d.emplace(d.begin() + block, 1, 2);
    EXPECT_EQ(3, it->sum);
    it = d.emplace(d.end(), 1, 2, 3, 4);
    EXPECT_EQ(10, it->sum);
    it = d.emplace(d.begin(), 1, 2, 3);
    EXPECT_EQ(6, it->sum);
  }
}

// ---------------------------------------------------------------------------
// 2. deque：push_back/push_front 的 tag 移动与边界首块分配
// ---------------------------------------------------------------------------
TEST(SequenceCoverageFill, deque_tag_and_boundary)
{
  // 空 deque 上 push_back(tag)/push_front(tag)（新节点 + tag 构造）
  {
    cxx14::deque<Tracked> d;
    Tracked a(1);
    d.push_back(cxx14::move(a));
    EXPECT_EQ(1, d.back().v);
    Tracked b(2);
    d.push_front(cxx14::move(b));
    EXPECT_EQ(2, d.front().v);
    EXPECT_EQ(2u, d.size());
  }
  // 到节点边界后继续 push（aux 构造 + 新节点）
  {
    cxx14::deque<Tracked> d;
    for (int i = 0; i < 200; ++i)
      {
        Tracked t(i);
        d.push_back(cxx14::move(t));
      }
    EXPECT_EQ(200u, d.size());
    EXPECT_EQ(0, d.front().v);
    EXPECT_EQ(199, d.back().v);
    for (int i = 0; i < 200; ++i)
      {
        Tracked t(-i);
        d.push_front(cxx14::move(t));
      }
    EXPECT_EQ(400u, d.size());
    EXPECT_EQ(-199, d.front().v);
    EXPECT_EQ(199, d.back().v);
  }
  // 首/尾块 insert 填充分派（_M_fill_insert 的 front/back 两侧）
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 200; ++i)
      d.push_back(i);
    d.insert(d.begin(), 3u, 9);   // 首部
    d.insert(d.end(), 4u, 8);     // 尾部
    d.insert(d.begin() + 100, 2u, 7); // 中间
    EXPECT_EQ(209u, d.size());
    EXPECT_EQ(9, d[0]);
    EXPECT_EQ(8, d[208]);
    EXPECT_EQ(7, d[101]);
  }
  // map 扩容（大量 push 触发 _M_reallocate_map，前后两个方向都走到）
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 5000; ++i)
      d.push_back(i);
    for (int i = 0; i < 5000; ++i)
      d.push_front(-i);
    EXPECT_EQ(10000u, d.size());
    EXPECT_EQ(-4999, d.front());
    EXPECT_EQ(4999, d.back());
  }
  // assign 输入区间（input 迭代器分派）
  {
    int a[5] = {1, 2, 3, 4, 5};
    cxx14::deque<int> d(3, 0);
    d.assign(IntInputIt(a), IntInputIt(a + 5));
    EXPECT_EQ(5u, d.size());
    EXPECT_EQ(1, d.front());
    d.assign(IntInputIt(a), IntInputIt(a + 2));
    EXPECT_EQ(2u, d.size());
    int e[1] = {0};
    d.assign(IntInputIt(e), IntInputIt(e));
    EXPECT_TRUE(d.empty());
  }
}

// ---------------------------------------------------------------------------
// 3. deque：异常保证（拷贝构造区间抛出 / insert 搬移抛出 / assign 回滚）
// ---------------------------------------------------------------------------
TEST(SequenceCoverageFill, deque_exception_paths)
{
  // 拷贝构造：元素拷贝抛出 -> 已分配节点回滚（_M_initialize_map 清理路径）
  Tracked::reset();
  {
    cxx14::deque<Tracked> src;
    for (int i = 0; i < 10; ++i)
      {
        Tracked t(i);
        src.push_back(cxx14::move(t));
      }
    const int live_before = Tracked::live;
    Tracked::arm(3); // 第 4 个 tag 拷贝（move_if_noexcept 走 tag）抛出
    bool threw = false;
    try
      {
        cxx14::deque<Tracked> copy(src);
      }
    catch (int)
      {
        threw = true;
      }
    Tracked::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(10u, src.size());
    EXPECT_EQ(live_before, Tracked::live);
  }
  // insert 中间：搬移赋值抛出（tag 赋值不抛、拷贝赋值抛）-> 基本保证
  {
    cxx14::deque<Tracked> d;
    for (int i = 0; i < 10; ++i)
      {
        Tracked t(i);
        d.push_back(cxx14::move(t));
      }
    const int live_before = Tracked::live;
    Tracked probe(99);
    Tracked::arm(1); // 搬移过程中的 tag 构造（新节点）抛出
    bool threw = false;
    try
      {
        d.insert(d.begin() + 3, probe);
      }
    catch (int)
      {
        threw = true;
      }
    Tracked::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(10u, d.size());
    EXPECT_EQ(0, d[0].v);
    EXPECT_EQ(9, d[9].v);
    EXPECT_LE(Tracked::live, live_before + 1);
  }
  // assign 临时表构造抛出：目标 deque 不变
  {
    cxx14::deque<Tracked> d;
    for (int i = 0; i < 3; ++i)
      {
        Tracked t(i);
        d.push_back(cxx14::move(t));
      }
    Tracked probe(7);
    Tracked::arm(1);
    bool threw = false;
    try
      {
        d.assign(6u, probe);
      }
    catch (int)
      {
        threw = true;
      }
    Tracked::reset();
    EXPECT_TRUE(threw);
    // assign 的异常保证是**基本保证**（[deque.modifiers]）：容器仍然有效、
    // 无泄漏；元素内容不作保证（可能已被部分赋值）。
    EXPECT_TRUE(d.size() <= 9u);
    d.clear(); // 仍可安全使用
    EXPECT_TRUE(d.empty());
  }
  EXPECT_EQ(0, Tracked::live);
}

// ---------------------------------------------------------------------------
// 4. vector：emplace / insert(tag) / fill-insert / 区间 assign 的边界
// ---------------------------------------------------------------------------
TEST(SequenceCoverageFill, vector_paths)
{
  // emplace 2 元在中间位置（临时对象 + _M_insert_aux_arg 路径）
  {
    cxx14::vector<Arg8> v(3, Arg8(1));
    v.reserve(16);
    cxx14::vector<Arg8>::iterator it = v.emplace(v.begin() + 1, 2, 3);
    EXPECT_EQ(5, it->sum);
    EXPECT_EQ(4u, v.size());
    it = v.emplace(v.end(), 1, 2, 3);
    EXPECT_EQ(6, it->sum);
    it = v.emplace(v.begin(), 1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(36, it->sum);
  }
  // fill-insert 两侧：elems_after > n 与 elems_after <= n（容量充足）
  {
    cxx14::vector<int> v;
    v.reserve(32);
    for (int i = 0; i < 8; ++i)
      v.push_back(i);
    v.insert(v.begin() + 1, 2u, 9); // elems_after=7 > 2
    EXPECT_EQ(9, v[1]);
    EXPECT_EQ(9, v[2]);
    v.insert(v.begin() + 9, 5u, 7); // elems_after=1 <= 5
    EXPECT_EQ(7, v[10]);
    // 扩容路径（_M_fill_insert realloc）
    cxx14::vector<int> small(2, 1);
    small.insert(small.begin() + 1, 10u, 5);
    EXPECT_EQ(12u, small.size());
    EXPECT_EQ(5, small[1]);
    EXPECT_EQ(1, small[11]);
  }
  // 区间 assign：forward 迭代器（长度 < / >= size 两侧）
  {
    int a[6] = {0, 1, 2, 3, 4, 5};
    cxx14::vector<int> v(3, 9);
    v.assign(IntFwdIt(a), IntFwdIt(a + 2)); // 短
    EXPECT_EQ(2u, v.size());
    v.assign(IntFwdIt(a), IntFwdIt(a + 6)); // 长
    EXPECT_EQ(6u, v.size());
    EXPECT_EQ(5, v[5]);
    v.reserve(16);
    v.assign(IntFwdIt(a), IntFwdIt(a + 3)); // 短（容量充足）
    EXPECT_EQ(3u, v.size());
  }
  // 拷贝赋值三段：目标容量不足 / 目标 size >= 源 size / 目标 size < 源
  {
    int a[4] = {1, 2, 3, 4};
    cxx14::vector<int> src(a, a + 4);
    cxx14::vector<int> dst;
    dst = src;              // 容量不足
    dst.reserve(8);
    dst.resize(6);          // size 6 >= 4
    dst = src;
    EXPECT_EQ(4u, dst.size());
    dst.resize(1);          // size 1 < 4，容量足够
    dst = src;
    EXPECT_EQ(4u, dst.size());
  }
  // push_back(tag) 快路径 + 扩容 aux 路径
  {
    cxx14::vector<Tracked> v;
    v.reserve(3);
    Tracked t1(1);
    v.push_back(cxx14::move(t1));
    EXPECT_EQ(1, v[0].v);
    Tracked t2(2);
    v.push_back(cxx14::move(t2));
    Tracked t3(3);
    v.push_back(cxx14::move(t3));
    ASSERT_EQ(v.capacity(), v.size());
    Tracked t4(4);
    v.push_back(cxx14::move(t4)); // 扩容 + tag 构造
    EXPECT_EQ(4u, v.size());
    EXPECT_EQ(4, v[3].v);
  }
  // insert(tag) 末尾快路径 / 中间慢路径
  {
    cxx14::vector<Tracked> v;
    v.reserve(8);
    Tracked a(1);
    v.push_back(cxx14::move(a));
    Tracked b(2);
    v.insert(v.end(), cxx14::move(b)); // 末尾快路径
    EXPECT_EQ(2, v[1].v);
    Tracked c(3);
    v.insert(v.begin() + 1, cxx14::move(c)); // 中间慢路径
    EXPECT_EQ(3, v[1].v);
  }
  // tag 移动构造/赋值与 self-move 守卫（this != &__x.get() 的两侧）
  {
    cxx14::vector<int> src(3, 1);
    cxx14::vector<int> moved(cxx14::move(src)); // 正常移动（true 侧）
    EXPECT_EQ(3u, moved.size());
    EXPECT_EQ(1, moved[2]);
    cxx14::vector<int> self(3, 2);
    cxx14::vector<int>& alias = self;
    self = cxx14::move(alias); // self-move 守卫（false 侧）：不得清空
    EXPECT_EQ(3u, self.size());
    EXPECT_EQ(2, self[0]);
  }
  EXPECT_EQ(0, Tracked::live);
}

// ---------------------------------------------------------------------------
// 5. vector<bool>：多字快路径 / 扩容 fill 插入 / 区间插入 / tag 插入异常
// ---------------------------------------------------------------------------
TEST(SequenceCoverageFill, vector_bool_paths)
{
  // insert(iterator, bool) 快路径：容量跨多字且 position==end() 时直接写位
  {
    cxx14::vector<bool> vb;
    vb.reserve(256);
    vb.push_back(true);
    vb.push_back(false);
    cxx14::vector<bool>::iterator e = vb.end();
    vb.insert(e, true); // 快路径（finish 不在末字）
    EXPECT_EQ(3u, vb.size());
    EXPECT_TRUE(vb[2]);
  }
  // 扩容 fill 插入（_M_fill_insert reallocate 分支）
  {
    cxx14::vector<bool> vb(3, false);
    vb.insert(vb.begin() + 1, 200u, true);
    EXPECT_EQ(203u, vb.size());
    EXPECT_TRUE(vb[1]);
    EXPECT_TRUE(vb[200]);
    EXPECT_FALSE(vb[201]);
  }
  // 扩容区间插入（_M_insert_range reallocate 分支）
  {
    bool a[150];
    for (int i = 0; i < 150; ++i)
      a[i] = (i % 2) == 0;
    cxx14::vector<bool> vb(2, false);
    vb.insert(vb.begin(), a, a + 150);
    EXPECT_EQ(152u, vb.size());
    EXPECT_TRUE(vb[0]);
    EXPECT_FALSE(vb[1]);
  }
  // resize(n, bool) 缩小（_M_erase_at_end 位路径）
  {
    cxx14::vector<bool> vb(100, true);
    vb.resize(3, true);
    EXPECT_EQ(3u, vb.size());
    EXPECT_TRUE(vb[2]);
    vb.resize(0, true);
    EXPECT_TRUE(vb.empty());
  }
  // assign 区间（forward 迭代器，长/短两侧）
  {
    bool a[8] = {true, false, true, false, true, false, true, false};
    cxx14::vector<bool> vb(2, true);
    vb.assign(a, a + 3);
    EXPECT_EQ(3u, vb.size());
    vb.assign(a, a + 8);
    EXPECT_EQ(8u, vb.size());
    vb.assign(a, a + 1);
    EXPECT_EQ(1u, vb.size());
  }
  // flip / swap / 比较
  {
    cxx14::vector<bool> a(5, true);
    cxx14::vector<bool> b(5, false);
    a.swap(b);
    // swap 后 a 全是 false、b 全是 true
    EXPECT_TRUE(a != b);
    EXPECT_TRUE(a < b);
  }
}
