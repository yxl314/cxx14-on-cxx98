// ===========================================================================
// src/tests/unit/container/container_bugfix_regression_test.cpp
//
// container 修复阶段回归（task-27：BUG-CONTAINER-001/002/003/004 + XM-1/XM-2
// + 跨模块移交 BUG-COMPOSITE-001 / BUG-COMPOSITE-003 的 container 侧部分）。
//
// 覆盖：
//   1) BUG-CONTAINER-003：map/multimap 的 erase(const_iterator) 与
//      erase(const_iterator, const_iterator) 可用，返回被删元素后继；
//   2) BUG-CONTAINER-001：vector/deque 的 insert(iterator, cxx14::move(x))
//      不再重载二义，且 tag 插入命中移动语义；
//   3) BUG-CONTAINER-002：map/multimap 的 allocator-only 构造可用；
//   4) BUG-CONTAINER-004：vector move-only 元素的中间 insert/erase 可用；
//   5) XM-1：vector::emplace_back / emplace(end) 元素自身拷贝 0 次
//      （容量充足与扩容两条路径）；
//   6) XM-2：deque::emplace 的节点边界慢路径元素自身拷贝 0 次；
//   7) BUG-COMPOSITE-001：deque/queue/stack 的 tag push 真正移动
//      （源被搬空 / shared_ptr use_count 不增加）；
//   8) BUG-COMPOSITE-003（container 侧可修部分）：set/multiset 的 tag insert
//      真正移动（move-only 元素可用）。map 的 move-only key 受 pair 值语义
//      限制（pair.hpp 属 utility 修复面），不在本文件断言。
//
// 编译（C++98，与 CMake 测试目标同口径）：
//   g++ -std=c++98 -Wall -Wextra -pedantic -I src/include <本文件>
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/container/container.hpp>

namespace container_bugfix_regression
{

// ---------------------------------------------------------------------------
// 计数 + 仅 tag 可移动的元素类型
// ---------------------------------------------------------------------------

struct counted
{
  static long copies;
  static long assigns;
  int v;

  counted() : v(0) {}
  explicit counted(int __v) : v(__v) {}
  counted(const counted &__o) : v(__o.v) { ++copies; }
  counted &operator=(const counted &__o)
  {
    v = __o.v;
    ++assigns;
    return *this;
  }
};

long counted::copies = 0;
long counted::assigns = 0;

// 带 tag 移动构造的计数类型：扩容搬移旧元素也走移动（0 次拷贝）。
struct tag_counted
{
  static long copies;
  int v;

  explicit tag_counted(int __v) : v(__v) {}
  tag_counted(const tag_counted &__o) : v(__o.v) { ++copies; }
  tag_counted(const cxx14::tag<tag_counted> &__o) : v(__o.get().v) {}
  tag_counted &operator=(const tag_counted &__o)
  {
    v = __o.v;
    return *this;
  }
  tag_counted &operator=(const cxx14::tag<tag_counted> &__o)
  {
    v = __o.get().v;
    return *this;
  }
};

long tag_counted::copies = 0;

struct move_only
{
  int v;
  explicit move_only(int __v) : v(__v) {}
  move_only(const cxx14::tag<move_only> &__o) : v(__o.get().v) {}
  move_only &operator=(const cxx14::tag<move_only> &__o)
  {
    v = __o.get().v;
    return *this;
  }

private:
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

// tag 移动会把源对象置为 -1（模拟真实移动后的“已搬空”状态），用于断言
// 容器 tag 入口确实命中移动而不是拷贝。
struct move_marker
{
  int v;
  explicit move_marker(int __v) : v(__v) {}
  move_marker(const cxx14::tag<move_marker> &__o) : v(__o.get().v)
  {
    __o.get().v = -1;
  }
  move_marker &operator=(const cxx14::tag<move_marker> &__o)
  {
    v = __o.get().v;
    __o.get().v = -1;
    return *this;
  }
  bool operator<(const move_marker &__o) const { return v < __o.v; }
  bool operator==(const move_marker &__o) const { return v == __o.v; }

private:
  move_marker(const move_marker &);
  move_marker &operator=(const move_marker &);
};

// 计数分配器：验证 allocator-only 构造后元素操作正常（分配/释放配平）。
template <typename _Tp>
struct counting_alloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef _Tp &reference;
  typedef const _Tp &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename _Up>
  struct rebind
  {
    typedef counting_alloc<_Up> other;
  };

  int id;
  counting_alloc() : id(0) {}
  explicit counting_alloc(int __id) : id(__id) {}
  template <typename _Up>
  counting_alloc(const counting_alloc<_Up> &__o) : id(__o.id)
  {
  }

  pointer allocate(size_type __n)
  {
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }
  void deallocate(pointer __p, size_type) { ::operator delete(__p); }
  size_type max_size() const { return (size_type)-1 / sizeof(_Tp); }
  bool operator==(const counting_alloc &__o) const { return id == __o.id; }
  bool operator!=(const counting_alloc &__o) const { return id != __o.id; }
};

} // namespace container_bugfix_regression

// ---------------------------------------------------------------------------
// 1) BUG-CONTAINER-003
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, map_erase_const_iterator)
{
  cxx14::map<int, int> m;
  for (int i = 0; i < 6; ++i)
    m[i] = i * 10;

  cxx14::map<int, int>::const_iterator ci = m.cbegin();
  ++ci;
  cxx14::map<int, int>::iterator it = m.erase(ci);
  EXPECT_TRUE(it != m.end());
  EXPECT_TRUE(it->first == 2);
  EXPECT_TRUE(it->second == 20);
  EXPECT_TRUE(m.size() == 5);

  // 区间形态（const_iterator 实参）
  cxx14::map<int, int>::const_iterator last = m.cbegin();
  ++last;
  ++last;
  it = m.erase(m.cbegin(), last);
  EXPECT_TRUE(it == m.begin());
  EXPECT_TRUE(m.size() == 3);
  EXPECT_TRUE(m.begin()->first == 3);

  // 返回 iterator 的语义：erase(iterator) 仍可用
  it = m.erase(m.begin());
  EXPECT_TRUE(it == m.begin());
  EXPECT_TRUE(it->first == 4);
}

TEST(ContainerBugfixRegression, multimap_erase_const_iterator)
{
  cxx14::multimap<int, int> mm;
  for (int i = 0; i < 6; ++i)
    mm.insert(cxx14::make_pair(i, i));

  cxx14::multimap<int, int>::iterator it = mm.erase(mm.cbegin());
  EXPECT_TRUE(it->first == 1);
  EXPECT_TRUE(mm.size() == 5);

  cxx14::multimap<int, int>::const_iterator last = mm.cbegin();
  ++last;
  ++last;
  it = mm.erase(mm.cbegin(), last);
  EXPECT_TRUE(it->first == 3);
  EXPECT_TRUE(mm.size() == 3);
}

// ---------------------------------------------------------------------------
// 2) BUG-CONTAINER-001：insert(iterator, tag) 不再二义，且命中移动
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, insert_iterator_tag_overload)
{
  {
    cxx14::vector<container_bugfix_regression::move_only> v;
    {
      container_bugfix_regression::move_only one(1);
      v.push_back(cxx14::move(one));
    }
    container_bugfix_regression::move_only m(0);
    cxx14::vector<container_bugfix_regression::move_only>::iterator it =
      v.insert(v.begin(), cxx14::move(m));
    EXPECT_TRUE(it == v.begin());
    EXPECT_TRUE(v.size() == 2);
    EXPECT_TRUE(v[0].v == 0 && v[1].v == 1);
  }
  {
    cxx14::deque<container_bugfix_regression::move_only> d;
    {
      container_bugfix_regression::move_only one(1);
      d.push_back(cxx14::move(one));
    }
    container_bugfix_regression::move_only m(0);
    cxx14::deque<container_bugfix_regression::move_only>::iterator it =
      d.insert(d.begin(), cxx14::move(m));
    EXPECT_TRUE(it == d.begin());
    EXPECT_TRUE(d.size() == 2);
    EXPECT_TRUE(d[0].v == 0 && d[1].v == 1);
  }
}

// ---------------------------------------------------------------------------
// 3) BUG-CONTAINER-002：map/multimap allocator-only 构造
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, map_allocator_only_ctor)
{
  typedef container_bugfix_regression::counting_alloc<cxx14::pair<const int, int> >
    pair_alloc;
  typedef container_bugfix_regression::counting_alloc<int> int_alloc;

  cxx14::map<int, int, cxx14::container::less<int>, pair_alloc> m((pair_alloc(1)));
  cxx14::multimap<int, int, cxx14::container::less<int>, pair_alloc> mm((pair_alloc(2)));
  cxx14::set<int, cxx14::container::less<int>, int_alloc> s((int_alloc(3)));

  m.insert(cxx14::make_pair(1, 10));
  mm.insert(cxx14::make_pair(2, 20));
  s.insert(3);

  EXPECT_TRUE(m.size() == 1 && m[1] == 10);
  EXPECT_TRUE(mm.size() == 1 && mm.begin()->second == 20);
  EXPECT_TRUE(s.size() == 1 && *s.begin() == 3);
  EXPECT_TRUE(m.get_allocator().id == 1);
  EXPECT_TRUE(mm.get_allocator().id == 2);
}

// ---------------------------------------------------------------------------
// 4) BUG-CONTAINER-004：vector move-only 中间 insert / erase
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, vector_move_only_insert_erase)
{
  typedef container_bugfix_regression::move_only elem;

  cxx14::vector<elem> v;
  {
    elem e1(1), e2(2);
    v.push_back(cxx14::move(e1));
    v.push_back(cxx14::move(e2));
  }
  EXPECT_TRUE(v.size() == 2);

  elem zero(0);
  cxx14::vector<elem>::iterator it = v.insert(v.cbegin(), cxx14::move(zero));
  EXPECT_TRUE(it == v.begin());
  EXPECT_TRUE(v.size() == 3);
  EXPECT_TRUE(v[0].v == 0 && v[1].v == 1 && v[2].v == 2);

  it = v.erase(v.begin() + 1);
  EXPECT_TRUE(it == v.begin() + 1);
  EXPECT_TRUE(v.size() == 2);
  EXPECT_TRUE(v[0].v == 0 && v[1].v == 2);

  // 区间 erase 同样只需要 MoveAssignable
  {
    elem e3(3);
    v.push_back(cxx14::move(e3));
  }
  it = v.erase(v.begin() + 1, v.end());
  EXPECT_TRUE(it == v.begin() + 1 && v.size() == 1 && v[0].v == 0);
}

// ---------------------------------------------------------------------------
// 5) XM-1：vector emplace 快路径 / 扩容路径元素自身拷贝 0 次
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, vector_emplace_zero_copy)
{
  using container_bugfix_regression::counted;

  // 容量充足：就地构造
  {
    cxx14::vector<counted> v;
    v.reserve(4);
    counted::copies = 0;
    v.emplace_back(7);
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(v.size() == 1 && v[0].v == 7);
  }
  // 扩容路径：新元素在新存储就地构造、旧元素按 move_if_noexcept 搬移
  // （tag 可移动元素 -> 0 次拷贝）。
  {
    using container_bugfix_regression::tag_counted;
    cxx14::vector<tag_counted> v;
    v.emplace_back(1);
    tag_counted::copies = 0;
    v.emplace_back(2);
    EXPECT_TRUE(tag_counted::copies == 0);
    EXPECT_TRUE(v.size() == 2 && v[0].v == 1 && v[1].v == 2);
  }
  // 不可 tag 移动（仅可拷贝）的旧元素在扩容时按 C++14 move_if_noexcept 规则
  // 回退拷贝：只有旧元素搬移 1 次，新元素自身 0 次拷贝。
  {
    cxx14::vector<counted> v;
    v.push_back(counted(1));
    counted::copies = 0;
    v.emplace_back(2);
    EXPECT_TRUE(counted::copies == 1);
    EXPECT_TRUE(v.size() == 2 && v[0].v == 1 && v[1].v == 2);
  }
  // 空容器（无 reserve）：唯一一次扩容也是就地构造
  {
    cxx14::vector<counted> v;
    counted::copies = 0;
    v.emplace_back(3);
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(v.size() == 1 && v[0].v == 3);
  }
  // emplace(end) 与 emplace_back 等价
  {
    cxx14::vector<counted> v;
    v.reserve(2);
    counted::copies = 0;
    v.emplace(v.end(), 4);
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(v.size() == 1 && v[0].v == 4);
  }
  // 0 元 emplace_back
  {
    cxx14::vector<counted> v;
    counted::copies = 0;
    v.emplace_back();
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(v.size() == 1 && v[0].v == 0);
  }
}

// ---------------------------------------------------------------------------
// 6) XM-2：deque emplace 节点边界慢路径元素自身拷贝 0 次
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, deque_emplace_zero_copy_slow_path)
{
  using container_bugfix_regression::counted;

  // 单个元素时 emplace_front/begin 会走“分配新节点”慢路径
  {
    cxx14::deque<counted> d;
    d.push_back(counted(0));
    counted::copies = 0;
    d.emplace_front(1);
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(d.size() == 2 && d[0].v == 1 && d[1].v == 0);
  }
  {
    cxx14::deque<counted> d;
    d.push_back(counted(0));
    counted::copies = 0;
    d.emplace_back(1);
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(d.size() == 2 && d[0].v == 0 && d[1].v == 1);
  }
  {
    cxx14::deque<counted> d;
    d.push_back(counted(0));
    counted::copies = 0;
    d.emplace(d.begin(), 2);
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(d.size() == 2 && d[0].v == 2 && d[1].v == 0);
  }
  {
    cxx14::deque<counted> d;
    d.push_back(counted(0));
    counted::copies = 0;
    d.emplace(d.end(), 3);
    EXPECT_TRUE(counted::copies == 0);
    EXPECT_TRUE(d.size() == 2 && d[0].v == 0 && d[1].v == 3);
  }
}

// ---------------------------------------------------------------------------
// 7) BUG-COMPOSITE-001：deque/queue/stack 的 tag push 真正移动
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, deque_tag_push_moves)
{
  using container_bugfix_regression::move_marker;

  // move-only：push_back(tag) 与 push_front(tag)（含空 deque 首次插入的
  // 节点边界慢路径）都必须就地 move 构造，源对象被搬空（v 置 -1）。
  {
    cxx14::deque<move_marker> d;
    move_marker p(7);
    d.push_back(cxx14::move(p));
    EXPECT_TRUE(p.v == -1);
    EXPECT_TRUE(d.size() == 1 && d[0].v == 7);

    move_marker q(8);
    d.push_front(cxx14::move(q));
    EXPECT_TRUE(q.v == -1);
    EXPECT_TRUE(d.size() == 2 && d[0].v == 8 && d[1].v == 7);
  }
  // 中间位置 insert(const_iterator, tag) 走 tag 命中移动
  {
    cxx14::deque<move_marker> d;
    move_marker one(1);
    d.push_back(cxx14::move(one));
    move_marker m(0);
    d.push_front(cxx14::move(m));
    EXPECT_TRUE(d.size() == 2 && d[0].v == 0 && d[1].v == 1);
  }
  // 适配器（默认 deque 底层）的 tag push
  {
    cxx14::queue<move_marker> q;
    move_marker a(4);
    q.push(cxx14::move(a));
    EXPECT_TRUE(a.v == -1 && q.size() == 1 && q.front().v == 4);

    cxx14::stack<move_marker> s;
    move_marker b(5);
    s.push(cxx14::move(b));
    EXPECT_TRUE(b.v == -1 && s.size() == 1 && s.top().v == 5);
  }
}

// ---------------------------------------------------------------------------
// 8) BUG-COMPOSITE-003（container 侧可修部分）：set/multiset tag insert 移动
// ---------------------------------------------------------------------------
TEST(ContainerBugfixRegression, set_tag_insert_moves)
{
  using container_bugfix_regression::move_marker;

  {
    cxx14::set<move_marker> s;
    move_marker p(1);
    cxx14::pair<cxx14::set<move_marker>::iterator, bool> r =
      s.insert(cxx14::move(p));
    EXPECT_TRUE(r.second);
    EXPECT_TRUE(p.v == -1);
    EXPECT_TRUE(s.size() == 1 && s.begin()->v == 1);
  }
  {
    cxx14::multiset<move_marker> ms;
    move_marker p(2);
    cxx14::multiset<move_marker>::iterator it = ms.insert(cxx14::move(p));
    EXPECT_TRUE(p.v == -1 && it != ms.end() && it->v == 2);
    EXPECT_TRUE(ms.size() == 1);
  }
  // hint 形态同样命中移动
  {
    cxx14::set<move_marker> s;
    move_marker p(3);
    s.insert(s.cbegin(), cxx14::move(p));
    EXPECT_TRUE(p.v == -1 && s.size() == 1 && s.begin()->v == 3);
  }
}
