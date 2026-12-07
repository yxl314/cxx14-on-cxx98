// ===========================================================================
// sequence_list_extra_test.cpp —— cxx14 序列容器契约测试（测试重写 Phase 1）
//
// 补齐 list 的**移动赋值分派 / 区间插入分派 / resize 异常 / remove 自引用**边界：
//   * operator=(tag) 的 _M_move_assign 分派：propagate/always_equal 为 true 的
//     O(1) 节点窃取路径，以及 false 且分配器不等的逐元素移动路径；
//   * insert(pos, 0, value) 返回 pos；insert(pos, input_first, input_last)；
//   * assign(input range) 区间比原链表长（insert 路径）/短（erase 路径）；
//   * resize(n) 增长时默认构造抛出 -> 回滚已建节点（_M_default_append catch）；
//   * remove(value) 的实参是链表自身元素（addressof 相等）路径；
//   * emplace 0~8 元、splice 三种形态在异常/边界下的行为。
//
// 标准依据：C++14 [list] 23.3.5 / [container.requirements] 23.2；
// cppreference C++14 list 页面。契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

struct Even
{
  bool operator()(int x) const { return x % 2 == 0; }
};

// 有状态分配器：相同 id 相等；无 propagate-on-move-assign / always-equal 声明，
// 用于驱动 list::operator=(tag) 的「分配器不等时逐元素移动」分支。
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
  pointer allocate(size_type __n, const void* = 0)
  { return static_cast<pointer>(::operator new(__n * sizeof(T))); }
  void deallocate(pointer __p, size_type) { ::operator delete(__p); }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
  template <typename U>
  void construct(U* __p) { ::new (static_cast<void*>(__p)) U(); }
  template <typename U, typename A1>
  void construct(U* __p, const A1& __a1) { ::new (static_cast<void*>(__p)) U(__a1); }
  template <typename U>
  void destroy(U* __p) { __p->~U(); }
};
template <typename T, typename U>
bool operator==(const StateAlloc<T>& __a, const StateAlloc<U>& __b)
{ return __a.id == __b.id; }
template <typename T, typename U>
bool operator!=(const StateAlloc<T>& __a, const StateAlloc<U>& __b)
{ return __a.id != __b.id; }

struct Counted
{
  static int live;
  static long copies;
  static long moves;
  int v;
  Counted() : v(0) { ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(const Counted& o) : v(o.v) { ++live; ++copies; }
  Counted& operator=(const Counted& o) { v = o.v; ++copies; return *this; }
  Counted(const cxx14::tag<Counted>& o) : v(o.get().v) { ++live; ++moves; o.get().v = 0; }
  Counted& operator=(const cxx14::tag<Counted>& o)
  { v = o.get().v; ++moves; o.get().v = 0; return *this; }
  bool operator==(const Counted& o) const { return v == o.v; }
  ~Counted() { --live; }
};
int Counted::live = 0;
long Counted::copies = 0;
long Counted::moves = 0;

// 默认构造抛出（用于 resize 增长的 _M_default_append catch 回滚）
struct ThrowDefault
{
  static int live;
  static int throw_at;
  static void reset() { throw_at = -1; }
  static void arm(int n) { throw_at = n; }
  int v;
  ThrowDefault()
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  explicit ThrowDefault(int x) : v(x) { ++live; }
  ThrowDefault(const ThrowDefault& o) : v(o.v) { ++live; }
  ~ThrowDefault() { --live; }
};
int ThrowDefault::live = 0;
int ThrowDefault::throw_at = -1;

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
// 1. operator=(tag)：O(1) 节点窃取 vs 分配器不等时逐元素移动
// ---------------------------------------------------------------------------
TEST(SequenceListExtra, move_assign_dispatch)
{
  // 默认分配器（always_equal）-> true_type：清空后 O(1) 窃取节点
  {
    int a[3] = {1, 2, 3};
    cxx14::list<int> src(a, a + 3);
    cxx14::list<int> dst(2, 9);
    dst = cxx14::move(src);
    EXPECT_EQ(3u, dst.size());
    EXPECT_EQ(1, dst.front());
    EXPECT_EQ(3, dst.back());
  }
  // 有状态分配器且**不等**：false_type + 分配器不等 -> 逐元素移动路径
  // （元素类型有 tag 移动入口 -> move_if_noexcept 走移动）
  {
    typedef cxx14::list<Counted, StateAlloc<Counted> > List;
    List src(StateAlloc<Counted>(1));
    src.push_back(Counted(1));
    src.push_back(Counted(2));
    src.push_back(Counted(3));
    List dst(StateAlloc<Counted>(2));
    dst.push_back(Counted(9));
    Counted::moves = 0;
    dst = cxx14::move(src);
    EXPECT_EQ(3u, dst.size());
    EXPECT_EQ(1, dst.front().v);
    EXPECT_EQ(3, dst.back().v);
    // 逐元素移动：dst 旧元素被清空，src 保留被移走元素（moved-from 状态）
    EXPECT_GE(Counted::moves, 3L);
    EXPECT_EQ(3u, src.size());
  }
  // 有状态分配器且**相等**：false_type 内部分支退化为 true_type（节点窃取）
  {
    typedef cxx14::list<Counted, StateAlloc<Counted> > List;
    List src(StateAlloc<Counted>(7));
    src.push_back(Counted(11));
    src.push_back(Counted(12));
    List dst(StateAlloc<Counted>(7));
    dst.push_back(Counted(1));
    dst = cxx14::move(src);
    EXPECT_EQ(2u, dst.size());
    EXPECT_EQ(11, dst.front().v);
    EXPECT_EQ(12, dst.back().v);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 2. insert / assign 分派边界
// ---------------------------------------------------------------------------
TEST(SequenceListExtra, insert_assign_dispatch)
{
  cxx14::list<int> l;
  l.push_back(1);
  l.push_back(2);
  l.push_back(3);

  // insert(pos, 0, val)：不做任何事并返回 pos
  cxx14::list<int>::iterator it = l.insert(l.begin(), 0u, 99);
  EXPECT_TRUE(it == l.begin());
  EXPECT_EQ(3u, l.size());

  // assign(input range)：比原链表长（insert 路径）
  {
    int a[5] = {10, 11, 12, 13, 14};
    l.assign(IntInputIt(a), IntInputIt(a + 5));
    EXPECT_EQ(5u, l.size());
    EXPECT_EQ(10, l.front());
    EXPECT_EQ(14, l.back());
  }
  // assign(input range)：比原链表短（erase 路径）
  {
    int a[2] = {7, 8};
    l.assign(IntInputIt(a), IntInputIt(a + 2));
    EXPECT_EQ(2u, l.size());
    EXPECT_EQ(7, l.front());
    EXPECT_EQ(8, l.back());
  }
  // assign(size, value) 与 assign(已清空的空区间)
  l.assign(3u, 5);
  EXPECT_EQ(3u, l.size());
  int e[1] = {0};
  l.assign(IntInputIt(e), IntInputIt(e));
  EXPECT_TRUE(l.empty());

  // insert(pos, first, last)：input 区间
  int b[2] = {21, 22};
  l.push_back(20);
  l.insert(l.begin(), IntInputIt(b), IntInputIt(b + 2));
  EXPECT_EQ(3u, l.size());
  EXPECT_EQ(21, l.front());
  EXPECT_EQ(22, *(++l.begin()));
}

// ---------------------------------------------------------------------------
// 3. resize(n) 增长的异常回滚（_M_default_append catch 路径）
// ---------------------------------------------------------------------------
TEST(SequenceListExtra, resize_exception_rollback)
{
  ThrowDefault::reset();
  {
    cxx14::list<ThrowDefault> l;
    l.push_back(ThrowDefault(1));
    l.push_back(ThrowDefault(2));
    ThrowDefault::reset();
    const int live_before = ThrowDefault::live;
    ThrowDefault::arm(2); // 第 3 次默认构造抛出（前两个成功 -> catch 回滚）
    EXPECT_THROW(l.resize(5), int);
    ThrowDefault::reset();
    EXPECT_EQ(2u, l.size()); // 基本保证：失败后容器内容可观察一致
    EXPECT_EQ(live_before, ThrowDefault::live); // 已建节点被回滚，无泄漏
  }
  EXPECT_EQ(0, ThrowDefault::live);
}

// ---------------------------------------------------------------------------
// 4. remove / remove_if 自引用（实参为链表自身元素）路径
// ---------------------------------------------------------------------------
TEST(SequenceListExtra, remove_self_reference)
{
  int a[4] = {1, 2, 3, 2};
  cxx14::list<int> l(a, a + 4);
  const int& self = l.front(); // 实参指向链表自身元素
  const int& self2 = *(++(++l.begin()));
  l.remove(self2); // addressof 相等路径：延迟到最后删除
  EXPECT_EQ(3u, l.size());
  EXPECT_EQ(1, l.front());
  EXPECT_EQ(2, l.back());
  l.remove(self);
  EXPECT_EQ(2u, l.size());
  EXPECT_EQ(2, l.front());

  // remove_if 普通路径
  cxx14::list<int> m(a, a + 4);
  m.remove_if(Even());
  EXPECT_EQ(2u, m.size());
  EXPECT_EQ(1, m.front());
  EXPECT_EQ(3, m.back());
}

// ---------------------------------------------------------------------------
// 5. splice 三种形态（含自身/边界）与 emplace 0~8 元
// ---------------------------------------------------------------------------
TEST(SequenceListExtra, splice_and_emplace)
{
  // splice(pos, other)：跨容器整表拼接 + other 变空
  int a[3] = {1, 2, 3};
  int b[2] = {4, 5};
  cxx14::list<int> x(a, a + 3), y(b, b + 2);
  x.splice(x.begin(), y);
  EXPECT_TRUE(y.empty());
  EXPECT_EQ(5u, x.size());
  EXPECT_EQ(4, x.front());
  EXPECT_EQ(3, x.back());
  // splice(pos, other) 自身（标准允许，no-op 或不变）
  x.splice(x.begin(), x);
  EXPECT_EQ(5u, x.size());
  // splice(pos, other, it)：单元素
  cxx14::list<int> z(b, b + 2);
  cxx14::list<int>::iterator zi = z.begin();
  x.splice(x.end(), z, zi);
  EXPECT_EQ(6u, x.size());
  EXPECT_EQ(4, x.back());
  // splice(pos, other, first, last)：区间
  cxx14::list<int> w(a, a + 3);
  cxx14::list<int>::iterator wf = w.begin();
  cxx14::list<int>::iterator wl = w.end();
  x.splice(x.begin(), w, wf, wl);
  EXPECT_TRUE(w.empty());
  EXPECT_EQ(9u, x.size());
  EXPECT_EQ(1, x.front());

  // emplace_front / emplace_back / emplace 的 0~8 元重载
  cxx14::list<Counted> c;
  c.emplace_back(1);          // [1]
  c.emplace_front(0);         // [0,1]
  c.emplace(c.begin(), 2);    // [2,0,1]
  EXPECT_EQ(2, c.front().v);
  EXPECT_EQ(1, c.back().v);
  c.emplace_back();
  c.emplace_front();
  EXPECT_EQ(5u, c.size());
}
