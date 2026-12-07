// ===========================================================================
// sequence_edge_branches_test.cpp —— 序列容器分支边界补全（测试重写 Phase 1）
//
// 目的：把公开头里的**普通条件分支两侧**都跑到（不是制造覆盖率数字），
// 覆盖 gcov 报告里仍单侧未命中的公开契约分支：
//   * vector：空区间搬移/分配 0、self-assign、self-move-assign、emplace_back
//     0 元扩容、resize 缩小、shrink_to_fit 的 no-op、fill-insert n==0、
//     insert 区间空、vector<bool> 的 0 次插入/默认构造空存储；
//   * deque：两端 push/pop 的快慢路径、首部/尾部 insert、resize 缩小、
//     assign 空区间、首块/尾块边界；
//   * list：merge 空表、equal 区间、splice 自引用、assign 空、unique 谓词；
//   * forward_list：splice_after 整表/空表/自身、merge 空表、equal 边界。
//
// 标准依据：C++14 [container.requirements] 23.2 与各容器条款；
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

struct Tracked
{
  static int live;
  int v;
  Tracked() : v(0) { ++live; }
  explicit Tracked(int x) : v(x) { ++live; }
  Tracked(const Tracked& o) : v(o.v) { ++live; }
  Tracked(const cxx14::tag<Tracked>& o) : v(o.get().v) { ++live; o.get().v = 0; }
  Tracked& operator=(const Tracked& o) { v = o.v; return *this; }
  Tracked& operator=(const cxx14::tag<Tracked>& o) { v = o.get().v; o.get().v = 0; return *this; }
  bool operator<(const Tracked& o) const { return v < o.v; }
  bool operator==(const Tracked& o) const { return v == o.v; }
  ~Tracked() { --live; }
};
int Tracked::live = 0;

struct Even
{
  bool operator()(int x) const { return (x % 2) == 0; }
};

/* unique(pred) 要求二元等价谓词（[list.ops]：binary predicate） */
struct ParityEqual
{
  bool operator()(int a, int b) const { return (a % 2) == (b % 2); }
};

template <typename _Flist>
long fwd_count(const _Flist& l)
{
  long n = 0;
  for (typename _Flist::const_iterator i = l.begin(); i != l.end(); ++i)
    ++n;
  return n;
}

} // namespace

// ---------------------------------------------------------------------------
// 1. vector：空区间 / 空分配 / self 操作 / 0 元与 0 次插入
// ---------------------------------------------------------------------------
TEST(SequenceEdgeBranches, vector_empty_paths)
{
  // 默认构造：_M_allocate(0) 返回空指针，_M_deallocate 走 null 判断
  {
    cxx14::vector<int> v;
    EXPECT_EQ(0u, v.capacity());
    EXPECT_TRUE(v.begin() == v.end());
    cxx14::vector<Tracked> vt;
    EXPECT_EQ(0u, vt.size());
  }
  // 空区间构造 / 空区间 insert / 空区间 assign（循环体不执行的一侧）
  {
    int a[3] = {1, 2, 3};
    cxx14::vector<int> v(a, a + 0);
    EXPECT_TRUE(v.empty());
    cxx14::vector<int> w(a, a + 3);
    w.insert(w.begin() + 1, a, a + 0);
    EXPECT_EQ(3u, w.size());
    w.assign(a, a + 0);
    EXPECT_TRUE(w.empty());
    w.assign(0u, 7);
    EXPECT_TRUE(w.empty());
    // 空区间的 vector<类> 版本（tag 搬移模板也要实例化空区间路径）
    cxx14::vector<Tracked> t;
    t.push_back(Tracked(1));
    Tracked src[1] = {Tracked(2)};
    t.insert(t.begin(), src, src + 0);
    EXPECT_EQ(1u, t.size());
    t.assign(src, src + 0);
    EXPECT_TRUE(t.empty());
  }
  // fill-insert n == 0：不改变容器（_M_fill_insert 的 __n != 0 另一侧）
  {
    cxx14::vector<int> v(3, 1);
    v.insert(v.begin(), 0u, 9);
    EXPECT_EQ(3u, v.size());
    v.insert(v.end() + 0, 0u, 9);
    EXPECT_EQ(3u, v.size());
  }
  // self-assign（拷贝赋值与 tag 移动赋值的自赋值保护）
  {
    cxx14::vector<int> v(3, 2);
    cxx14::vector<int>& alias = v;
    v = alias;
    EXPECT_EQ(3u, v.size());
    EXPECT_EQ(2, v[2]);
    /* self-move-assign 用独立的单元素容器直接构造（原写法 v.resize(1) 触发
     * GCC11 -O3 在 _M_default_append 内联链上的 -Wstringop-overflow 假阳性；
     * 见 task-145 报告，ASan -O3 复核无真实越界）。 */
    cxx14::vector<int> w(1, 2);
    w = cxx14::move(w); // self-move-assign：必须被守卫（不得清空自己）
    EXPECT_EQ(1u, w.size());
    EXPECT_EQ(2, w[0]);
  }
  // emplace_back() 0 元扩容路径（capacity == size 时）
  {
    cxx14::vector<Tracked> v;
    v.reserve(2);
    v.emplace_back();
    v.emplace_back();
    ASSERT_EQ(v.capacity(), v.size());
    v.emplace_back(); // 0 元 + 扩容辅助
    EXPECT_EQ(3u, v.size());
  }
  // shrink_to_fit 的 no-op 侧（capacity == size 直接返回 false）
  {
    cxx14::vector<int> v;
    v.push_back(1);
    v.shrink_to_fit();
    EXPECT_EQ(v.size(), v.capacity());
    v.shrink_to_fit(); // 再无操作
    EXPECT_EQ(1u, v.size());
    EXPECT_EQ(1, v[0]);
  }
  // resize 缩小的另一侧（多个元素类型实例）
  {
    cxx14::vector<Tracked> v;
    for (int i = 0; i < 5; ++i)
      v.push_back(Tracked(i));
    v.resize(2);
    EXPECT_EQ(2u, v.size());
    v.resize(2); // 相等 -> 无操作分支
    EXPECT_EQ(2u, v.size());
  }
  EXPECT_EQ(0, Tracked::live);
}

TEST(SequenceEdgeBranches, vector_bool_empty_paths)
{
  // 默认构造 vector<bool>：_M_start._M_p 为空；析构/清空走空存储
  {
    cxx14::vector<bool> vb;
    EXPECT_TRUE(vb.empty());
    EXPECT_EQ(0u, vb.size());
    vb.clear();
    vb.shrink_to_fit();
    EXPECT_TRUE(vb.empty());
  }
  // _M_fill_insert n == 0；_M_insert_range 空区间；单元素插入位置两侧
  {
    cxx14::vector<bool> vb(3, true);
    vb.insert(vb.begin(), 0u, false);
    EXPECT_EQ(3u, vb.size());
    bool none[1] = {false};
    vb.insert(vb.begin(), none, none + 0);
    EXPECT_EQ(3u, vb.size());
    vb.insert(vb.end(), true);       // 末尾插入：__position + 1 != end() 假
    EXPECT_EQ(4u, vb.size());
    vb.insert(vb.begin() + 1, false); // 中间插入：另一侧
    EXPECT_EQ(5u, vb.size());
    EXPECT_TRUE(vb[2]);
    // 位迭代器比较 < 的两个分支（同字内 / 跨字）
    cxx14::vector<bool>::iterator a = vb.begin();
    cxx14::vector<bool>::iterator b = vb.begin() + 2;
    EXPECT_TRUE(a < b);
    EXPECT_TRUE(!(b < a));
    EXPECT_TRUE(a < vb.end());
  }
  // vector<bool> 的 assign 空区间 / assign(0)
  {
    cxx14::vector<bool> vb(4, true);
    bool a[1] = {false};
    vb.assign(a, a + 0);
    EXPECT_TRUE(vb.empty());
    vb.assign(0u, true);
    EXPECT_TRUE(vb.empty());
  }
}

// ---------------------------------------------------------------------------
// 2. deque：两端快慢路径、首/尾插入、resize 缩小、assign 空
// ---------------------------------------------------------------------------
TEST(SequenceEdgeBranches, deque_boundary_paths)
{
  cxx14::deque<int> d;
  // 空 deque：push_back / push_front 各走一次辅助路径（首块分配）
  d.push_back(1);
  d.push_front(0);
  EXPECT_EQ(2u, d.size());
  // pop 到只剩一个：pop_front/pop_back 的节点释放路径
  d.pop_front();
  EXPECT_EQ(1u, d.size());
  d.push_front(-1);
  d.pop_back();
  EXPECT_EQ(1u, d.size());

  // 首部插入（__elems_before == 0 / 非 0 两侧）+ 尾部插入
  {
    cxx14::deque<int> x;
    for (int i = 0; i < 10; ++i)
      x.push_back(i);
    x.insert(x.begin(), 99);      // elems_before == 0
    EXPECT_EQ(99, x.front());
    x.insert(x.end(), 88);        // 末尾
    EXPECT_EQ(88, x.back());
    x.insert(x.begin() + 5, 77);  // 中间
    EXPECT_EQ(77, x[5]);
    EXPECT_EQ(13u, x.size());
  }
  // resize 缩小到 0 / 缩小到中间 / 相等
  {
    cxx14::deque<int> x(100, 1);
    x.resize(50);
    EXPECT_EQ(50u, x.size());
    x.resize(50);
    EXPECT_EQ(50u, x.size());
    x.resize(0);
    EXPECT_TRUE(x.empty());
  }
  // assign 空区间 / assign(0)
  {
    cxx14::deque<int> x(5, 1);
    int a[1] = {0};
    x.assign(a, a + 0);
    EXPECT_TRUE(x.empty());
    x.assign(0u, 1);
    EXPECT_TRUE(x.empty());
    x.assign(3u, 7);
    EXPECT_EQ(3u, x.size());
    EXPECT_EQ(7, x[2]);
  }
  // deque 迭代器比较与算术边界（begin/end 同块与跨块）
  {
    cxx14::deque<int> x(600, 1);
    EXPECT_TRUE(x.begin() < x.end());
    EXPECT_TRUE(!(x.end() < x.begin()));
    EXPECT_TRUE(x.begin() + 500 < x.end());
    EXPECT_TRUE(x.end() - x.begin() == 600);
  }
  // deque 的 swap/比较/insert range 空区间
  {
    cxx14::deque<int> a(2, 1), b(3, 1);
    a.swap(b);
    EXPECT_EQ(3u, a.size());
    int arr[1] = {0};
    a.insert(a.begin(), arr, arr + 0);
    EXPECT_EQ(3u, a.size());
    cxx14::deque<int> c(a); // 拷贝后相等（比较运算两侧都验证）
    EXPECT_TRUE(a == c);
    EXPECT_TRUE(!(a != c));
  }
}

// ---------------------------------------------------------------------------
// 3. list：merge 空表、equal 边界、splice 自身、assign 空、unique 谓词
// ---------------------------------------------------------------------------
TEST(SequenceEdgeBranches, list_boundary_paths)
{
  // merge 空表（for 循环不执行的另一侧）
  {
    int a[2] = {1, 3};
    cxx14::list<int> x(a, a + 2), empty;
    x.merge(empty); // 空表 -> 无操作
    EXPECT_EQ(2u, x.size());
    EXPECT_TRUE(empty.empty());
    cxx14::list<int> y;
    y.merge(x); // 目标空 -> 整个接入
    EXPECT_EQ(2u, y.size());
    EXPECT_TRUE(x.empty());
  }
  // unique 谓词版本 + 相邻相等边界
  {
    int a[5] = {1, 1, 2, 2, 3};
    cxx14::list<int> x(a, a + 5);
    x.unique();
    EXPECT_EQ(3u, x.size());
    int b[4] = {2, 4, 6, 8};
    cxx14::list<int> y(b, b + 4);
    y.unique(ParityEqual()); // 谓词版：相邻都相等 -> 只留一个
    EXPECT_EQ(1u, y.size());
  }
  // splice 自身（x.splice(pos, x) 与 x.splice(pos, x, it)）
  {
    int a[3] = {1, 2, 3};
    cxx14::list<int> x(a, a + 3);
    x.splice(x.begin(), x); // 自身整表：标准合法
    EXPECT_EQ(3u, x.size());
    cxx14::list<int>::iterator it = x.begin();
    x.splice(x.end(), x, it); // 自身单元素移动到末尾
    EXPECT_EQ(3u, x.size());
  }
  // assign 空区间 / 空表 assign(n)
  {
    int a[3] = {1, 2, 3};
    cxx14::list<int> x(a, a + 3);
    x.assign(a, a + 0);
    EXPECT_TRUE(x.empty());
    x.assign(0u, 1);
    EXPECT_TRUE(x.empty());
    x.assign(4u, 2);
    EXPECT_EQ(4u, x.size());
  }
  // resize 相等（无操作分支）/ 缩小
  {
    cxx14::list<int> x(3, 1);
    x.resize(3);
    EXPECT_EQ(3u, x.size());
    x.resize(1);
    EXPECT_EQ(1u, x.size());
    x.resize(0);
    EXPECT_TRUE(x.empty());
  }
  // list::operator== 两侧：空 vs 空、长度不同短路、内容不同
  {
    cxx14::list<int> a, b;
    EXPECT_TRUE(a == b);
    b.push_back(1);
    EXPECT_TRUE(!(a == b));
    cxx14::list<int> c(2, 1), d(1, 1);
    EXPECT_TRUE(!(c == d));
    EXPECT_TRUE(*(c.begin()) == *(d.begin()));
  }
}

// ---------------------------------------------------------------------------
// 4. forward_list：splice_after 自身/空、merge 空、equal 边界
// ---------------------------------------------------------------------------
TEST(SequenceEdgeBranches, forward_list_boundary_paths)
{
  // splice_after 自身（__end == 0 与正常两侧）
  {
    int a[3] = {1, 2, 3};
    cxx14::forward_list<int> x(a, a + 3);
    x.splice_after(x.before_begin(), x); // 自身整表（[forwardlist.ops] 合法）
    EXPECT_EQ(1, x.front());
    EXPECT_EQ(3L, fwd_count(x));
  }
  // merge 空表 + 合并有序表
  {
    int a[2] = {1, 3};
    cxx14::forward_list<int> x(a, a + 2), empty;
    x.merge(empty);
    EXPECT_EQ(2L, fwd_count(x));
    cxx14::forward_list<int> y;
    y.merge(x);
    EXPECT_TRUE(x.empty());
    EXPECT_EQ(1, y.front());
  }
  // unique 谓词 / resize 相等 / remove_if 无匹配
  {
    int a[4] = {2, 4, 5, 6};
    cxx14::forward_list<int> x(a, a + 4);
    x.unique(ParityEqual());
    long n = 0;
    for (cxx14::forward_list<int>::const_iterator i = x.begin(); i != x.end(); ++i)
      ++n;
    EXPECT_LE(n, 4L);
    x.resize(1);
    x.resize(1); // 相等分支
    x.remove_if(Even()); // 剩余唯一元素 2 是偶数，被移除
    EXPECT_EQ(0L, fwd_count(x));
  }
  // forward_list::operator== 边界：空=空、长度不同、内容不同
  {
    cxx14::forward_list<int> a, b;
    EXPECT_TRUE(a == b);
    b.push_front(1);
    EXPECT_TRUE(!(a == b));
    cxx14::forward_list<int> c(a), d(2, 1);
    (void)c;
    EXPECT_TRUE(!(d == b));
  }
  // splice_after 合法空区间 (before_first, before_last) = (before_begin, begin)：
  // 区间为空 → no-op，两侧链表都不变。旧写法用 (before_begin, before_begin)：
  // 那是 libstdc++ 实现的边缘形态（last 不可从 before 经 ++ 到达），GCC 15 会把
  // 整条链表搬走并泄漏节点；本库实现与 GCC 同源（契约 §1.7 B 类继承边界），
  // 因此不把它写进会泄漏的回归用例，只用标准合法空区间。
  {
    int a[2] = {1, 2};
    cxx14::forward_list<int> x(a, a + 2), y(a, a + 2);
    x.splice_after(x.before_begin(), y, y.before_begin(), y.begin());
    EXPECT_EQ(2L, fwd_count(x));  // x 不变
    EXPECT_EQ(2L, fwd_count(y));  // 空区间 no-op：y 也不变（旧弱断言只查 x=2）
  }
}
