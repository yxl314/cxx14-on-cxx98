// ===========================================================================
// sequence_forward_list_extra_test.cpp —— cxx14 序列容器契约测试（Phase 1）
//
// 补齐 forward_list 的**单链表专属边界**：
//   * splice_after 三种形态：整表（pos, other）、单元素、区间；含 other 为空、
//     区间到表尾（_M_transfer_after 的 __end == 0 分支）；
//   * insert_after(pos, n, val) 的 n==0 返回 pos、n>0 返回末元素迭代器；
//   * insert_after(pos, input_first, input_last) 的空/非空区间分派；
//   * assign(input range) 的 insert_after / erase_after 两条分派；
//   * insert_after(pos, n) 默认插入在元素构造抛出时的回滚（catch 分支）；
//   * resize 增长/缩小、remove/remove_if 自引用（addressof 相等）路径；
//   * before_begin/cbefore_begin、front、pop_front、无 size() 的标准口径。
//
// 标准依据：C++14 [forwardlist] 23.3.4 / [container.requirements] 23.2；
// cppreference C++14 forward_list 页面。
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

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

struct Even
{
  bool operator()(int x) const { return x % 2 == 0; }
};

// 默认构造抛出的类型（forward_list::insert_after(pos, n) 的回滚路径）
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

template <typename _Tp, typename _Alloc>
long fl_size(const cxx14::forward_list<_Tp, _Alloc>& l)
{
  long n = 0;
  for (typename cxx14::forward_list<_Tp, _Alloc>::const_iterator it = l.begin();
       it != l.end(); ++it)
    ++n;
  return n;
}

} // namespace

// ---------------------------------------------------------------------------
// 1. splice_after 三种形态（含整表 / 空表 / 到表尾）
// ---------------------------------------------------------------------------
TEST(SequenceForwardListExtra, splice_after_variants)
{
  // 整表拼接：splice_after(pos, other)
  {
    int a[3] = {1, 2, 3};
    int b[2] = {4, 5};
    cxx14::forward_list<int> x(a, a + 3), y(b, b + 2);
    x.splice_after(x.before_begin(), y); // C++14: 返回 void
    EXPECT_TRUE(y.empty());
    EXPECT_EQ(5L, fl_size(x));
    EXPECT_EQ(4, x.front());
    // 空表拼接：无变化
    cxx14::forward_list<int> empty;
    x.splice_after(x.before_begin(), empty);
    EXPECT_EQ(5L, fl_size(x));
  }
  // 单元素 splice_after(pos, other, i)：i 的后继被转移
  {
    int a[3] = {1, 2, 3};
    int b[2] = {7, 8};
    cxx14::forward_list<int> x(a, a + 3), y(b, b + 2);
    cxx14::forward_list<int>::iterator yi = y.begin();
    x.splice_after(x.before_begin(), y, yi); // 转移 y.begin() 的后继（8）
    EXPECT_EQ(4L, fl_size(x));
    EXPECT_EQ(8, x.front());
    EXPECT_EQ(1L, fl_size(y));
    EXPECT_EQ(7, y.front());
  }
  // 区间 splice_after(pos, other, first, last)：可跨到表尾（__end == 0 分支）
  {
    int a[3] = {1, 2, 3};
    int b[4] = {10, 11, 12, 13};
    cxx14::forward_list<int> x(a, a + 3), y(b, b + 4);
    cxx14::forward_list<int>::iterator yf = y.begin();
    cxx14::forward_list<int>::iterator yl = y.end();
    x.splice_after(x.before_begin(), y, yf, yl); // 转移 (yf, yl) 区间 = 11,12,13
    EXPECT_TRUE(y.empty() == false);
    EXPECT_EQ(6L, fl_size(x));
    EXPECT_EQ(11, x.front());
    EXPECT_EQ(1L, fl_size(y));
    EXPECT_EQ(10, y.front());
  }
  // 区间为空：first == last（转移空区间，返回 pos）
  {
    int a[2] = {1, 2};
    cxx14::forward_list<int> x(a, a + 2), y(a, a + 2);
    EXPECT_EQ(2L, fl_size(x));
    x.splice_after(x.before_begin(), y, y.before_begin(), y.begin());
    EXPECT_EQ(2L, fl_size(x));
    EXPECT_EQ(2L, fl_size(y));
  }
}

// ---------------------------------------------------------------------------
// 2. insert_after / emplace_after 分派边界
// ---------------------------------------------------------------------------
TEST(SequenceForwardListExtra, insert_after_dispatch)
{
  int a[2] = {1, 2};
  cxx14::forward_list<int> l(a, a + 2);

  // insert_after(pos, n, val)：n == 0 返回 pos；n > 0 返回末元素迭代器
  cxx14::forward_list<int>::iterator it = l.insert_after(l.before_begin(), 0u, 9);
  EXPECT_TRUE(it == l.before_begin());
  EXPECT_EQ(2L, fl_size(l));
  it = l.insert_after(l.begin(), 2u, 8);
  EXPECT_EQ(4L, fl_size(l));
  EXPECT_EQ(8, *(++l.begin()));
  EXPECT_EQ(8, *it);

  // insert_after(pos, input_first, input_last)：非空区间（临时表 splice 路径）
  {
    int b[3] = {5, 6, 7};
    it = l.insert_after(l.before_begin(), IntInputIt(b), IntInputIt(b + 3));
    EXPECT_EQ(7L, fl_size(l));
    EXPECT_EQ(5, l.front());
    EXPECT_EQ(7, *it);
  }
  // 空区间：返回 pos，无变化
  {
    int b[1] = {0};
    cxx14::forward_list<int>::iterator before = l.before_begin();
    it = l.insert_after(l.before_begin(), IntInputIt(b), IntInputIt(b));
    EXPECT_TRUE(it == before);
    EXPECT_EQ(7L, fl_size(l));
  }
  // emplace_after 0~2 元 / emplace_front
  {
    cxx14::forward_list<int> e;
    e.emplace_front(1);
    e.emplace_after(e.before_begin(), 0);
    EXPECT_EQ(0, e.front());
    e.emplace_after(e.begin(), 2);
    EXPECT_EQ(3L, fl_size(e));
  }
}

// ---------------------------------------------------------------------------
// 3. assign(input range) 的两条分派（insert_after / erase_after）
// ---------------------------------------------------------------------------
TEST(SequenceForwardListExtra, assign_dispatch)
{
  int a[2] = {1, 2};
  cxx14::forward_list<int> l(a, a + 2);
  // 比原链表长 -> insert_after 分支
  int b[5] = {10, 11, 12, 13, 14};
  l.assign(IntInputIt(b), IntInputIt(b + 5));
  EXPECT_EQ(5L, fl_size(l));
  EXPECT_EQ(10, l.front());
  // 比原链表短 -> erase_after 分支
  int c[2] = {7, 8};
  l.assign(IntInputIt(c), IntInputIt(c + 2));
  EXPECT_EQ(2L, fl_size(l));
  EXPECT_EQ(7, l.front());
  // 空区间 -> 清空
  l.assign(IntInputIt(c), IntInputIt(c));
  EXPECT_TRUE(l.empty());
  // assign(n, val)
  l.assign(3u, 4);
  EXPECT_EQ(3L, fl_size(l));
  EXPECT_EQ(4, l.front());
}

// ---------------------------------------------------------------------------
// 4. resize 增长/缩小；insert_after(pos, n) 默认插入异常回滚
// ---------------------------------------------------------------------------
TEST(SequenceForwardListExtra, resize_and_default_insert)
{
  cxx14::forward_list<int> l;
  for (int i = 0; i < 5; ++i)
    l.push_front(4 - i);
  l.resize(3); // 缩小（erase_after 路径）
  EXPECT_EQ(3L, fl_size(l));
  EXPECT_EQ(0, l.front());
  l.resize(6); // 增长（默认插入 0）
  EXPECT_EQ(6L, fl_size(l));
  l.resize(0);
  EXPECT_TRUE(l.empty());

  // resize(n) 增长走 _M_default_insert_after：默认构造抛异常 -> 回滚已建节点
  ThrowDefault::reset();
  {
    cxx14::forward_list<ThrowDefault> f;
    f.push_front(ThrowDefault(1));
    ThrowDefault::reset();
    const int live_before = ThrowDefault::live;
    ThrowDefault::arm(1); // 第 2 个默认构造抛出（第 1 个已插入 -> catch 回滚）
    EXPECT_THROW(f.resize(5), int);
    ThrowDefault::reset();
    EXPECT_EQ(1L, fl_size(f));
    EXPECT_EQ(live_before, ThrowDefault::live);
  }
  EXPECT_EQ(0, ThrowDefault::live);
}

// ---------------------------------------------------------------------------
// 5. remove / remove_if 自引用（addressof 相等）路径
// ---------------------------------------------------------------------------
TEST(SequenceForwardListExtra, remove_self_reference)
{
  int a[4] = {1, 2, 3, 2};
  cxx14::forward_list<int> l(a, a + 4);
  const int& self = l.front();
  l.remove(self); // 实参是链表自身元素 -> __extra 延迟删除路径
  EXPECT_EQ(3L, fl_size(l));
  EXPECT_EQ(2, l.front());

  cxx14::forward_list<int> m(a, a + 4);
  m.remove_if(Even());
  EXPECT_EQ(2L, fl_size(m));
  EXPECT_EQ(1, m.front());
}

// ---------------------------------------------------------------------------
// 6. 标准基本面：before_begin / cbefore_begin / front / 迭代器类别
// ---------------------------------------------------------------------------
TEST(SequenceForwardListExtra, basic_surface)
{
  int a[3] = {1, 2, 3};
  cxx14::forward_list<int> l(a, a + 3);
  EXPECT_EQ(1, l.front());
  EXPECT_TRUE(l.cbefore_begin() == l.before_begin());
  EXPECT_TRUE(l.cbegin() == l.begin());
  EXPECT_TRUE(l.cend() == l.end());
  // pop_front
  l.pop_front();
  EXPECT_EQ(2, l.front());
  l.pop_front();
  l.pop_front();
  EXPECT_TRUE(l.empty());
  // 空表 front 不调用（UB），只验证 empty
  EXPECT_TRUE(l.empty());
  // 迭代器类别为前向（非双向：没有 -- 操作，用类型断言）
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<
                                 cxx14::forward_list<int>::iterator>::iterator_category,
                             cxx14::forward_iterator_tag>::value));
  // swap 成员/自由函数 + 比较运算
  cxx14::forward_list<int> x(a, a + 3), y;
  y.push_front(9);
  x.swap(y);
  EXPECT_EQ(9, x.front());
  EXPECT_EQ(3L, fl_size(y));
  cxx14::swap(x, y);
  EXPECT_EQ(1, x.front());
  EXPECT_TRUE(cxx14::forward_list<int>(a, a + 3) == cxx14::forward_list<int>(a, a + 3));
  EXPECT_TRUE(cxx14::forward_list<int>(a, a + 2) < cxx14::forward_list<int>(a, a + 3));
}
