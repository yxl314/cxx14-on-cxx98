/* ===========================================================================
 * 关联/无序容器 move-only 键契约（BUG-COMPOSITE-003 回归，C++14 语义）：
 * map / multimap / set / multiset / unordered_map / unordered_multimap
 * 以 cxx14::unique_ptr<int> 为键（只可移动）。
 *
 * C++14 惯用法在 C++98 载体下的写法（见 docs/cxx14兼容说明.md）：
 *   - emplace(cxx14::move(k), v)             —— tag 载体转发，节点内就地构造
 *   - insert(::std::make_pair(cxx14::move(k), v)) —— 互操作 pair 入口
 *   - m[cxx14::move(k)] = v                  —— operator[](tag<key_type>)
 *   - unordered_map::emplace(cxx14::move(k), v)
 * 黑盒：只 include 伞头 <cxx14/cxx14.hpp>（move-only 键需要 smart_ptr/move/
 * utility 的公开面）。
 * =========================================================================== */
#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <utility>

namespace
{

// unordered 容器的自定义哈希/相等（标准 hash<unique_ptr> 的口径：按指针值）。
struct ptr_hash
{
  std::size_t operator()(const cxx14::unique_ptr<int> &p) const
  {
    return (std::size_t)p.get();
  }
};

struct ptr_eq
{
  bool operator()(const cxx14::unique_ptr<int> &a,
                  const cxx14::unique_ptr<int> &b) const
  {
    return a.get() == b.get();
  }
};

} // namespace

// ---------------------------------------------------------------------------
// map：emplace(move(k), v) / insert(std::make_pair) / operator[](move(k))
// ---------------------------------------------------------------------------
TEST(AssocMoveOnly, MapKeyEmplace)
{
  typedef cxx14::map<cxx14::unique_ptr<int>, int> M;
  M m;
  cxx14::unique_ptr<int> k(new int(1));
  int *raw = k.get();
  cxx14::pair<M::iterator, bool> r = m.emplace(cxx14::move(k), 10);
  EXPECT_TRUE(r.second);
  EXPECT_EQ(m.size(), 1u);
  EXPECT_TRUE(k.get() == 0); // 键已移动
  ASSERT_EQ(r.first->second, 10);
  EXPECT_EQ(r.first->first.get(), raw);
}

TEST(AssocMoveOnly, MapKeyInsertStdPair)
{
  typedef cxx14::map<cxx14::unique_ptr<int>, int> M;
  M m;
  cxx14::unique_ptr<int> k(new int(2));
  int *raw = k.get();
  ::std::pair<cxx14::tag<cxx14::unique_ptr<int> >, int> p =
      ::std::make_pair(cxx14::move(k), 20);
  m.insert(p); // 互操作入口：insert(const std::pair<_U1,_U2>&)
  EXPECT_EQ(m.size(), 1u);
  ASSERT_TRUE(k.get() == 0);
  M::iterator it = m.begin();
  EXPECT_EQ(it->first.get(), raw);
  EXPECT_EQ(it->second, 20);
}

TEST(AssocMoveOnly, MapKeySubscript)
{
  typedef cxx14::map<cxx14::unique_ptr<int>, int> M;
  M m;
  cxx14::unique_ptr<int> k(new int(3));
  int *raw = k.get();
  m[cxx14::move(k)] = 30;
  EXPECT_EQ(m.size(), 1u);
  EXPECT_TRUE(k.get() == 0);
  ASSERT_EQ(m.begin()->second, 30);
  EXPECT_EQ(m.begin()->first.get(), raw);
}

TEST(AssocMoveOnly, MapKeySubscriptBranches)
{
  typedef cxx14::map<cxx14::unique_ptr<int>, int> M;
  M m;
  // 尾部插入（lower_bound == end()）
  cxx14::unique_ptr<int> k1(new int(10));
  m[cxx14::move(k1)] = 1;
  // 头部插入（lower_bound 非 end 且 key_comp 为真）
  cxx14::unique_ptr<int> k0(new int(5));
  m[cxx14::move(k0)] = 2;
  // 已存在键：unique_ptr 键按指针值比较，用同地址的持有者查重
  cxx14::unique_ptr<int> k5(new int(5));
  int *raw5 = k5.get();
  m[cxx14::move(k5)] = 3; // 头部插入（raw5）
  cxx14::unique_ptr<int> probe(raw5); // 同一地址，查重命中
  m[cxx14::move(probe)] = 999;
  EXPECT_EQ(m.size(), 3u);          // 10、raw5、5 三个不同地址
  EXPECT_TRUE(probe.get() == raw5); // 查重命中不消耗实参（try_emplace 语义）
  for (M::iterator it = m.begin(); it != m.end(); ++it)
  {
    if (it->first.get() == raw5)
      {
        EXPECT_EQ(it->second, 999); // operator[] 返回旧元素可写引用，赋值覆盖
      }
  }
  (void)probe.release(); // 查重命中未转移所有权，避免析构误删容器键
}

TEST(AssocMoveOnly, MapKeySubscriptNonTagKey)
{
  // key 类型无 tag 就地构造入口（int）时 tag 载体退回拷贝形态
  cxx14::map<int, int> m;
  int k = 7;
  m[cxx14::move(k)] = 70;
  EXPECT_EQ(m.size(), 1u);
  EXPECT_EQ(m.begin()->second, 70);
}

TEST(AssocMoveOnly, MultimapKeyEmplace)
{
  typedef cxx14::multimap<cxx14::unique_ptr<int>, int> MM;
  MM mm;
  cxx14::unique_ptr<int> k1(new int(4));
  cxx14::unique_ptr<int> k2(new int(5));
  mm.emplace(cxx14::move(k1), 40);
  mm.emplace(cxx14::move(k2), 50);
  EXPECT_EQ(mm.size(), 2u);
  EXPECT_TRUE(k1.get() == 0 && k2.get() == 0);
}

// ---------------------------------------------------------------------------
// set / multiset：emplace(move(k)) 与 insert(tag<value_type>)
// ---------------------------------------------------------------------------
TEST(AssocMoveOnly, SetKeyEmplace)
{
  typedef cxx14::set<cxx14::unique_ptr<int> > S;
  S s;
  cxx14::unique_ptr<int> k(new int(6));
  s.emplace(cxx14::move(k));
  EXPECT_EQ(s.size(), 1u);
  EXPECT_EQ(*s.begin()->get(), 6);
}

TEST(AssocMoveOnly, MultisetKeyEmplace)
{
  typedef cxx14::multiset<cxx14::unique_ptr<int> > MS;
  MS ms;
  cxx14::unique_ptr<int> a(new int(8));
  cxx14::unique_ptr<int> b(new int(8));
  ms.emplace(cxx14::move(a));
  ms.emplace(cxx14::move(b));
  EXPECT_EQ(ms.size(), 2u);
}

// ---------------------------------------------------------------------------
// unordered_map：emplace(move(k), v)（BUG-COMPOSITE-003 主场景）
// ---------------------------------------------------------------------------
TEST(AssocMoveOnly, UnorderedMapKeyEmplace)
{
  typedef cxx14::unordered_map<cxx14::unique_ptr<int>, int, ptr_hash, ptr_eq> M;
  M m;
  cxx14::unique_ptr<int> k(new int(9));
  int *raw = k.get();
  cxx14::pair<M::iterator, bool> r = m.emplace(cxx14::move(k), 90);
  EXPECT_TRUE(r.second);
  EXPECT_EQ(m.size(), 1u);
  EXPECT_TRUE(k.get() == 0);
  // 异构查找不可用（无透明哈希）：遍历验证键值
  M::iterator it = m.begin();
  ASSERT_TRUE(it != m.end());
  EXPECT_EQ(it->first.get(), raw);
  EXPECT_EQ(it->second, 90);
}

TEST(AssocMoveOnly, UnorderedMultimapKeyEmplace)
{
  typedef cxx14::unordered_multimap<cxx14::unique_ptr<int>, int, ptr_hash,
                                    ptr_eq>
      MM;
  MM mm;
  cxx14::unique_ptr<int> a(new int(11));
  cxx14::unique_ptr<int> b(new int(12));
  mm.emplace(cxx14::move(a), 110);
  mm.emplace(cxx14::move(b), 120);
  EXPECT_EQ(mm.size(), 2u);
}

// ---------------------------------------------------------------------------
// mapped_type 为 move-only（值侧 tag 构造）
// ---------------------------------------------------------------------------
TEST(AssocMoveOnly, MappedTypeMove)
{
  typedef cxx14::map<int, cxx14::unique_ptr<int> > M;
  M m;
  cxx14::unique_ptr<int> v(new int(31));
  m.emplace(1, cxx14::move(v));
  EXPECT_EQ(m.size(), 1u);
  EXPECT_TRUE(v.get() == 0);
  EXPECT_EQ(*m.find(1)->second.get(), 31);
}
