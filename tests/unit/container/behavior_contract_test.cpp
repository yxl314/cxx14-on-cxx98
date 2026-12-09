/* ===========================================================================
 * container 行为级契约测试（v8.3.1，真实项目 findings.md A2/B2/B4/B5/B7 的高风险面）。
 *
 * 断言重点（不是签名/编译面，而是可观察行为）：
 *   - insert/erase 返回值语义（C++11 起：指向首个插入元素 / 被删元素之后）；
 *   - 关联容器 insert 不覆盖已有键、equal_range 有序边界；
 *   - 扩容不动已存元素、reserve 后指针稳定（无重分配）；
 *   - tag 移动构造/赋值后源容器为空且元素完整转移；
 *   - 异常安全：抛异常后 size/元素/live 计数不变（强保证），析构无泄漏。
 * =========================================================================== */

#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <stdexcept>
#include <string>

namespace
{

struct Counted
{
  int v;
  static int live;
  static int copies;
  static int throw_after;
  Counted() : v(0) { ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(const Counted& o) : v(o.v)
  {
    if (throw_after > 0 && copies >= throw_after)
      throw std::bad_alloc();
    ++copies;
    ++live;
  }
  Counted& operator=(const Counted& o) { v = o.v; return *this; }
  ~Counted() { --live; }
  bool operator<(const Counted& o) const { return v < o.v; }
  static void reset(int after) { live = 0; copies = 0; throw_after = after; }
};
int Counted::live = 0;
int Counted::copies = 0;
int Counted::throw_after = 0;

} // namespace

TEST(ContainerBehaviorContract, VectorInsertEraseReturnValues)
{
  cxx14::vector<int> v;
  v.push_back(1);
  v.push_back(3);
  cxx14::vector<int>::iterator ins = v.insert(v.begin() + 1, 2);
  EXPECT_EQ(2, *ins);
  EXPECT_EQ(1, (int)(ins - v.begin()));

  cxx14::vector<int>::iterator fill_ins = v.insert(v.begin() + 1, 2, 9);
  EXPECT_EQ(9, *fill_ins);
  EXPECT_EQ(1, (int)(fill_ins - v.begin()));
  EXPECT_EQ(5, (int)v.size());

  int extra[2] = {7, 8};
  cxx14::vector<int>::iterator range_ins = v.insert(v.end(), extra, extra + 2);
  EXPECT_EQ(7, *range_ins);
  EXPECT_EQ(5, (int)(range_ins - v.begin()));
  EXPECT_EQ(7, (int)v.size());

  // 当前 v = [1,9,9,2,3,7,8]
  cxx14::vector<int>::iterator er = v.erase(v.begin());
  EXPECT_EQ(9, *er); // 返回被删元素之后的迭代器
  cxx14::vector<int>::iterator er2 = v.erase(v.begin(), v.begin() + 2);
  EXPECT_EQ(0, (int)(er2 - v.begin()));
  EXPECT_EQ(2, *er2);
  EXPECT_EQ(4, (int)v.size());
}

TEST(ContainerBehaviorContract, VectorGrowthAndPointerStability)
{
  cxx14::vector<int> v;
  v.reserve(8);
  const int* data_before = v.empty() ? 0 : &v[0];
  v.push_back(1);
  v.push_back(2);
  const int* data_after = &v[0];
  EXPECT_TRUE(data_after != 0);
  (void)data_before;
  EXPECT_TRUE(v.capacity() >= v.size());
  EXPECT_TRUE(v.capacity() >= 8);

  // 未超容量时追加不得重分配（指针稳定是 C++ 标准对 vector 的保证）
  const int* stable = &v[0];
  v.push_back(3);
  EXPECT_TRUE(&v[0] == stable);

  // 移动构造：元素完整转移、源容器为空
  cxx14::vector<std::string> s;
  s.push_back(std::string("a"));
  s.push_back(std::string("b"));
  cxx14::vector<std::string> moved(cxx14::move(s));
  EXPECT_EQ(2, (int)moved.size());
  EXPECT_EQ(std::string("b"), moved[1]);
  EXPECT_TRUE(s.empty()); // B 边界：源容器被搬空（C++98 载体语义）

  // tag 移动赋值
  cxx14::vector<std::string> target;
  target = cxx14::move(moved);
  EXPECT_EQ(2, (int)target.size());
  EXPECT_TRUE(moved.empty());
}

TEST(ContainerBehaviorContract, AssociativeInsertAndEqualRange)
{
  cxx14::map<int, int> m;
  cxx14::pair<cxx14::map<int, int>::iterator, bool> r1 =
      m.insert(cxx14::make_pair(2, 20));
  EXPECT_TRUE(r1.second);
  cxx14::pair<cxx14::map<int, int>::iterator, bool> r2 =
      m.insert(cxx14::make_pair(2, 99));
  EXPECT_FALSE(r2.second);
  EXPECT_EQ(20, r2.first->second); // 已存在键不被覆盖

  std::size_t erased = m.erase(2);
  EXPECT_EQ(1u, erased);
  EXPECT_EQ(0u, m.erase(2));

  cxx14::multimap<int, int> mm;
  mm.insert(cxx14::make_pair(1, 10));
  mm.insert(cxx14::make_pair(1, 11));
  mm.insert(cxx14::make_pair(1, 12));
  cxx14::pair<cxx14::multimap<int, int>::iterator,
              cxx14::multimap<int, int>::iterator> range = mm.equal_range(1);
  EXPECT_EQ(3, (int)cxx14::distance(range.first, range.second));
  int sum = 0;
  cxx14::multimap<int, int>::iterator it = range.first;
  for (; it != range.second; ++it)
    sum += it->second;
  EXPECT_EQ(33, sum); // 有序范围覆盖全部等键元素
}

TEST(ContainerBehaviorContract, ListSpliceAndEraseReturn)
{
  cxx14::list<int> a;
  a.push_back(1);
  a.push_back(2);
  cxx14::list<int> b;
  b.push_back(3);
  a.splice(a.end(), b);
  EXPECT_EQ(3, (int)a.size());
  EXPECT_TRUE(b.empty());
  cxx14::list<int>::iterator it = a.begin();
  ++it;
  cxx14::list<int>::iterator next = a.erase(it);
  EXPECT_EQ(3, *next);
  EXPECT_EQ(2, (int)a.size());
}

TEST(ContainerBehaviorContract, ExceptionSafetyStrongGuarantee)
{
  Counted::reset(0);
  {
    cxx14::vector<Counted> v;
    v.push_back(Counted(1));
    v.push_back(Counted(2));
    const std::size_t size_before = v.size();
    const int live_before = Counted::live;
    Counted extra(3);
    Counted::throw_after = Counted::copies; // 下一次拷贝（扩容搬迁）抛
    bool threw = false;
    try
    {
      v.push_back(extra);
    }
    catch (const std::bad_alloc&)
    {
      threw = true;
    }
    Counted::throw_after = 0;
    EXPECT_TRUE(threw);
    EXPECT_EQ(size_before, v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(2, v[1].v);
    EXPECT_EQ(live_before + 1, Counted::live); // 仅 extra 存活，无泄漏
    EXPECT_TRUE(v.capacity() >= v.size());
  }
  EXPECT_EQ(0, Counted::live);

  // clear 后析构不泄漏
  Counted::reset(0);
  {
    cxx14::list<Counted> l;
    l.push_back(Counted(1));
    l.push_back(Counted(2));
    EXPECT_EQ(2, Counted::live);
    l.clear();
    EXPECT_EQ(0, Counted::live);
  }
  EXPECT_EQ(0, Counted::live);
}
