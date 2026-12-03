// ===========================================================================
// src/tests/unit/container/container_composite_residual_test.cpp
//
// 复合验证残留（task-100：R1 + R3）回归用例。
//
// 背景：feat/bugfix-container 已修 6 条 container 缺陷并合入；复合复跑
// （reports/composite_reverify.md）发现两条 move-only 路径未覆盖：
//   R1【P2】`deque::erase(iterator)` / 区间 erase 的剩余元素搬移仍是拷贝
//          赋值 → `deque<unique_ptr>` 的 erase 硬错。
//   R3【P2】move-only mapped value 的 map 路径：`map::operator[]` 缺省值
//          插入 `value_type(__k, mapped_type())` 经 pair 拷贝构造硬错。
//
// 本文件覆盖（全部在该 task 的 container 写作用域内可修部分）：
//   1) deque move-only 元素的 erase：中间 / 首 / 尾 / 区间，值顺序正确；
//   2) deque<shared_ptr> erase 后 use_count 不泄漏、不悬空（shared ownership
//      语义与 std 一致：被 erase 元素的引用计数减一，其余元素计数正常）；
//   3) map<int, unique_ptr<int>> 的 operator[] 缺省值插入 + tag 移动赋值；
//   4) map<int, 计数可移动类型> 的 operator[]/emplace 元素自身 0 次拷贝；
//   5) map<move-only key, move-only value> 的 tag-key operator[] 组合；
//   6) map<int,int> 常规用法不回归（insert/operator[]/erase/遍历）。
//
// 注：`map::insert(cxx14::make_pair(k, cxx14::move(v)))` 的残余硬错在
// detail/container/pair.hpp 的 `__pair_implicitly_convertible_from` 探针
// （utility 写作用域，非 container 侧可修），本文件不固化该用例；修复移交
// 见 reports/fix-composite-residual-container.md。
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/container/container.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace container_composite_residual
{

// 仅 tag 可移动 / 可赋值的元素类型（拷贝构造与拷贝赋值私有）。
struct move_only
{
  int v;

  move_only() : v(0) {}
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

// 计数可移动型（tag 构造/赋值计 move，拷贝计 copies）：用于断言“元素自身
// 0 次拷贝”。
struct tracked
{
  static long copies;
  static long moves;
  int v;

  tracked() : v(0) {}
  explicit tracked(int __v) : v(__v) {}
  tracked(const tracked &__o) : v(__o.v) { ++copies; }
  tracked(const cxx14::tag<tracked> &__o) : v(__o.get().v) { ++moves; }
  tracked &operator=(const tracked &__o)
  {
    v = __o.v;
    ++copies;
    return *this;
  }
  tracked &operator=(const cxx14::tag<tracked> &__o)
  {
    v = __o.get().v;
    ++moves;
    return *this;
  }
};

long tracked::copies = 0;
long tracked::moves = 0;

// map<move-only key> 的比较器（C++98 不允许局部类型作模板实参，故置于命名空间域）。
struct tag_less
{
  bool operator()(const move_only &__a, const move_only &__b) const
  {
    return __a.v < __b.v;
  }
};

template <typename _Tp>
void expect_values(const cxx14::deque<_Tp> &, const int *, std::size_t);

} // namespace container_composite_residual

// ---------------------------------------------------------------------------
// R1：deque<move-only> 的 erase（中间 / 首 / 尾 / 区间）
// ---------------------------------------------------------------------------
TEST(ContainerCompositeResidual, deque_erase_move_only)
{
  using container_composite_residual::move_only;

  cxx14::deque<move_only> d;
  for (int i = 0; i < 5; ++i)
    {
      move_only __m(i);
      d.push_back(cxx14::move(__m));
    }
  EXPECT_EQ(5u, d.size());

  // erase 中间：剩余元素按序搬移（index 2 删除）
  cxx14::deque<move_only>::iterator __it = d.erase(d.begin() + 2);
  EXPECT_EQ(4u, d.size());
  EXPECT_EQ(3, __it->v);
  {
    const int __exp[] = {0, 1, 3, 4};
    for (int i = 0; i < 4; ++i)
      EXPECT_EQ(__exp[i], d[static_cast<std::size_t>(i)].v);
  }

  // erase 首（走前半搬移分支）
  __it = d.erase(d.begin());
  EXPECT_EQ(3u, d.size());
  EXPECT_EQ(1, __it->v);
  EXPECT_EQ(1, d[0].v);
  EXPECT_EQ(3, d[1].v);
  EXPECT_EQ(4, d[2].v);

  // erase 尾（走后半搬移分支：__next == end()）
  __it = d.erase(d.end() - 1);
  EXPECT_EQ(2u, d.size());
  EXPECT_TRUE(__it == d.end());
  EXPECT_EQ(1, d[0].v);
  EXPECT_EQ(3, d[1].v);

  // 区间 erase：再补元素后删中间两个
  for (int i = 5; i < 9; ++i)
    {
      move_only __m(i);
      d.push_back(cxx14::move(__m));
    }
  // d = {1,3,5,6,7,8}
  __it = d.erase(d.begin() + 1, d.begin() + 3);
  EXPECT_EQ(4u, d.size());
  EXPECT_EQ(6, __it->v);
  {
    const int __exp[] = {1, 6, 7, 8};
    for (int i = 0; i < 4; ++i)
      EXPECT_EQ(__exp[i], d[static_cast<std::size_t>(i)].v);
  }

  // 全区间 erase（clear 快路径，move-only 可用）
  d.erase(d.begin(), d.end());
  EXPECT_TRUE(d.empty());
}

// ---------------------------------------------------------------------------
// R1：deque<shared_ptr> erase 的引用计数语义
// ---------------------------------------------------------------------------
TEST(ContainerCompositeResidual, deque_erase_shared_ptr_use_count)
{
  cxx14::shared_ptr<int> __a = cxx14::make_shared<int>(1);
  cxx14::shared_ptr<int> __b = cxx14::make_shared<int>(2);
  cxx14::shared_ptr<int> __c = cxx14::make_shared<int>(3);

  cxx14::deque<cxx14::shared_ptr<int> > d;
  d.push_back(__a);
  d.push_back(__b);
  d.push_back(__c);
  EXPECT_EQ(2, d[0].use_count()); // __a + 元素
  EXPECT_EQ(2, d[1].use_count());
  EXPECT_EQ(2, d[2].use_count());

  // 删除中间元素：只有 __b 这份外部引用剩余
  d.erase(d.begin() + 1);
  EXPECT_EQ(2u, d.size());
  EXPECT_EQ(2, __a.use_count());
  EXPECT_EQ(1, __b.use_count());
  EXPECT_EQ(2, __c.use_count());
  EXPECT_EQ(2, d[0].use_count()); // __a + d[0]
  EXPECT_EQ(2, d[1].use_count()); // __c + d[1]

  // 释放外部引用后，元素成为唯一持有者
  __a.reset();
  __b.reset();
  __c.reset();
  EXPECT_EQ(1, d[0].use_count());
  EXPECT_EQ(1, d[1].use_count());
  EXPECT_EQ(1, *d[0]);
  EXPECT_EQ(3, *d[1]);

  // 首 erase 后计数仍正确（原 d = {a, c}，__a.__c 已 reset）
  cxx14::shared_ptr<int> __x = cxx14::make_shared<int>(9);
  d.push_back(__x);
  EXPECT_EQ(3u, d.size());
  d.erase(d.begin()); // 删除 a 元素（唯一持有者 -> 释放）
  EXPECT_EQ(2u, d.size());
  EXPECT_EQ(3, *d[0]);   // 原 c 元素
  EXPECT_EQ(1, d[0].use_count());
  EXPECT_EQ(2, d[1].use_count()); // __x + d[1]
  __x.reset();
  EXPECT_EQ(1, d[1].use_count());
  EXPECT_EQ(9, *d[1]);
}

// ---------------------------------------------------------------------------
// R3：map<int, unique_ptr<int>> 的 operator[] 缺省值插入 + tag 赋值
// ---------------------------------------------------------------------------
TEST(ContainerCompositeResidual, map_operator_subscript_move_only_mapped)
{
  cxx14::map<int, cxx14::unique_ptr<int> > m;

  cxx14::unique_ptr<int> __p(new int(5));
  m[1] = cxx14::move(__p);
  EXPECT_TRUE(!__p);
  EXPECT_EQ(1u, m.size());
  EXPECT_TRUE(m[1].get() != 0);
  EXPECT_EQ(5, *m[1]);

  // 已存在键：不插入、不覆盖
  EXPECT_EQ(5, *m[1]);
  EXPECT_EQ(1u, m.size());

  // 缺省值插入（unique_ptr 默认构造，move-only mapped value 可用）
  cxx14::unique_ptr<int> &__slot = m[2];
  EXPECT_TRUE(__slot.get() == 0);
  EXPECT_EQ(2u, m.size());
  EXPECT_TRUE(m.find(1) != m.end());
  EXPECT_TRUE(m.find(2) != m.end());

  // 再次赋值
  cxx14::unique_ptr<int> __q(new int(7));
  m[2] = cxx14::move(__q);
  EXPECT_TRUE(!__q);
  EXPECT_EQ(7, *m[2]);

  // insert(cxx14::make_pair(k, cxx14::move(v)))：R3 的 insert 转发路径
  // （pair.hpp 的 tag 隐式可转换探测由本任务代改，见报告）
  {
    cxx14::unique_ptr<int> __r(new int(11));
    cxx14::pair<cxx14::map<int, cxx14::unique_ptr<int> >::iterator, bool> __res =
      m.insert(cxx14::make_pair(4, cxx14::move(__r)));
    EXPECT_TRUE(__res.second);
    EXPECT_TRUE(!__r);
    EXPECT_EQ(11, *m[4]);
  }
  // erase move-only mapped value 元素（m = {1,2,4}，删 1 后剩 {2,4}）
  EXPECT_EQ(1u, m.erase(1));
  EXPECT_EQ(2u, m.size());
  EXPECT_EQ(7, *m.begin()->second);   // key 2
  EXPECT_EQ(11, *m[4]);
}

// ---------------------------------------------------------------------------
// R3：map 的 mapped value 元素自身 0 次拷贝（operator[]/emplace）
// ---------------------------------------------------------------------------
TEST(ContainerCompositeResidual, map_mapped_value_zero_copy)
{
  using container_composite_residual::tracked;

  cxx14::map<int, tracked> m;

  // emplace(move(v))：节点内就地 move 构造，0 次拷贝
  {
    tracked __t(3);
    tracked::copies = 0;
    tracked::moves = 0;
    m.emplace(1, cxx14::move(__t));
    EXPECT_EQ(0, tracked::copies);
    EXPECT_EQ(1, tracked::moves);
  }

  // operator[] 缺省值插入：默认构造 + tag 搬移，0 次拷贝
  {
    tracked::copies = 0;
    m[2];
    EXPECT_EQ(0, tracked::copies);
  }

  // operator[] = move(v)：tag 赋值，0 次拷贝
  {
    tracked __t(9);
    tracked::copies = 0;
    m[3] = cxx14::move(__t);
    EXPECT_EQ(0, tracked::copies);
    EXPECT_EQ(9, m[3].v);
  }

  EXPECT_EQ(3u, m.size());
}

// ---------------------------------------------------------------------------
// R3：map<move-only key, move-only value> 的 tag-key operator[]
// ---------------------------------------------------------------------------
TEST(ContainerCompositeResidual, map_tag_key_and_move_only_value)
{
  typedef cxx14::map<container_composite_residual::move_only,
                     container_composite_residual::move_only,
                     container_composite_residual::tag_less>
    __map_t;

  __map_t m;
  container_composite_residual::move_only __k(1);
  container_composite_residual::move_only __v(10);
  m[cxx14::move(__k)] = cxx14::move(__v);
  EXPECT_EQ(1u, m.size());
  EXPECT_EQ(10, m.begin()->second.v);

  // 已存在键：不插入（tag 实参不消耗）
  m[cxx14::move(__k)] = cxx14::move(__v);
  EXPECT_EQ(1u, m.size());
  EXPECT_EQ(10, m.begin()->second.v);
}

// ---------------------------------------------------------------------------
// R3：multimap<int, unique_ptr<int>> 的 insert(make_pair) 转发路径
// ---------------------------------------------------------------------------
TEST(ContainerCompositeResidual, multimap_insert_move_only_mapped)
{
  cxx14::multimap<int, cxx14::unique_ptr<int> > mm;
  cxx14::unique_ptr<int> __p(new int(1));
  cxx14::multimap<int, cxx14::unique_ptr<int> >::iterator __it =
    mm.insert(cxx14::make_pair(1, cxx14::move(__p)));
  EXPECT_TRUE(!__p);
  EXPECT_TRUE(__it != mm.end());
  EXPECT_EQ(1, *__it->second);
  EXPECT_EQ(1u, mm.size());

  // 重复键（multimap 允许）
  cxx14::unique_ptr<int> __q(new int(2));
  mm.insert(cxx14::make_pair(1, cxx14::move(__q)));
  EXPECT_TRUE(!__q);
  EXPECT_EQ(2u, mm.size());
}

// ---------------------------------------------------------------------------
// R3 回归：map<int,int> 常规用法不受影响
// ---------------------------------------------------------------------------
TEST(ContainerCompositeResidual, map_int_int_regression)
{
  cxx14::map<int, int> m;

  m[1] = 10;
  EXPECT_EQ(1u, m.size());
  EXPECT_EQ(10, m[1]);

  // 常规自增用法（C++14 中经 mapped_type& 转发，C++98 同理）
  ++m[1];
  m[1]++;
  EXPECT_EQ(12, m[1]);
  int &__ref = m[6];
  __ref = 60;
  EXPECT_EQ(60, m[6]);
  EXPECT_EQ(2u, m.size());

  m.insert(cxx14::make_pair(2, 20));
  EXPECT_EQ(3u, m.size()); // 1, 6, 2
  EXPECT_EQ(20, m[2]);

  m.insert(cxx14::pair<int, int>(3, 30));
  EXPECT_EQ(4u, m.size()); // 1, 6, 2, 3

  // 已存在键 insert 不覆盖
  m.insert(cxx14::make_pair(1, 99));
  EXPECT_EQ(12, m[1]);

  EXPECT_EQ(1u, m.count(2));
  EXPECT_EQ(1u, m.erase(2));
  EXPECT_EQ(3u, m.size()); // 1, 6, 3

  int __sum = 0;
  for (cxx14::map<int, int>::const_iterator __i = m.cbegin(); __i != m.cend();
       ++__i)
    __sum += __i->second;
  EXPECT_EQ(102, __sum); // 12 + 60 + 30

  m.clear();
  EXPECT_TRUE(m.empty());
}
