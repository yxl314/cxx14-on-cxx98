/* ===========================================================================
 * 容器适配器契约测试（[container.adaptors] 23.6）：
 * queue / stack / priority_queue。
 *
 * 黑盒：只 include <cxx14/container/container.hpp>。覆盖契约：
 *   - queue：push/pop/front/back/size/empty/emplace/swap、底层容器可替换
 *     （deque/list）、六个比较运算符（C++14 定义）
 *   - stack：push/pop/top/size/empty/emplace/swap、底层容器可替换
 *     （deque/vector/list）、六个比较运算符
 *   - priority_queue：堆性质（push 后 top 最大、pop 序列单调不增）、
 *     Compare 定制（greater → 小顶堆）、区间构造、容器可替换（deque/vector）、
 *     emplace 0~8 元、swap；
 *   - **priority_queue 不提供任何比较运算符**（C++14 无，负向见
 *     tests/negative/container/neg_adapter_priority_queue_compare.cpp）
 *   - oracle 双标准差分
 * =========================================================================== */
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <functional>
#include <queue>

#include "adapter_contract_cases.hpp"

namespace
{

// C++98 SFINAE 检测：类型是否有 operator==（用于断言 priority_queue 不提供）。
template <typename T>
struct has_equal_operator
{
  template <typename U>
  static char test(char (*)[(int)sizeof(U() == U())]);
  template <typename U>
  static char (&test(...))[2];
  static const bool value = sizeof(test<T>(0)) == 1;
};

// C++98：类模板静态数据成员的类外定义（EXPECT_* 按引用取用时需要）
template <typename T>
const bool has_equal_operator<T>::value;

template <typename PQ>
int pq_heap_extract_sum(PQ pq) // 值拷贝后逐个弹出
{
  if (pq.empty())
    return -1;
  int prev = pq.top();
  int sum = 0;
  while (!pq.empty())
  {
    int cur = pq.top();
    if (cur > prev)
      return -1000; // 堆性质被破坏
    prev = cur;
    sum += cur;
    pq.pop();
  }
  return sum;
}

} // namespace

// ---------------------------------------------------------------------------
// queue：基本操作 + 底层容器可替换
// ---------------------------------------------------------------------------
TEST(AdapterContract, QueueBasics)
{
  cxx14::queue<int> q;
  EXPECT_TRUE(q.empty());
  EXPECT_EQ(q.size(), 0u);
  q.push(1);
  q.push(2);
  q.push(3);
  EXPECT_EQ(q.size(), 3u);
  EXPECT_EQ(q.front(), 1);
  EXPECT_EQ(q.back(), 3);
  q.pop();
  EXPECT_EQ(q.front(), 2);
  EXPECT_EQ(q.size(), 2u);
  q.front() = 20;
  EXPECT_EQ(q.front(), 20);
  cxx14::queue<int> r;
  r.push(7);
  r.push(8);
  q.swap(r);
  EXPECT_EQ(q.size(), 2u);
  EXPECT_EQ(q.front(), 7);
  EXPECT_EQ(r.size(), 2u);
  EXPECT_EQ(r.front(), 20);

  // 底层容器可替换：list 提供 front/back/push_back/pop_front
  typedef cxx14::queue<int, cxx14::list<int> > LQ;
  LQ lq;
  lq.push(4);
  lq.push(5);
  EXPECT_EQ(lq.front(), 4);
  EXPECT_EQ(lq.back(), 5);
  lq.pop();
  EXPECT_EQ(lq.front(), 5);
  // 从底层容器构造
  cxx14::list<int> seq;
  seq.push_back(9);
  seq.push_back(8);
  LQ lq2(seq);
  EXPECT_EQ(lq2.size(), 2u);
  EXPECT_EQ(lq2.front(), 9);
  // emplace
  cxx14::queue<int> e;
  e.emplace(11);
  e.emplace(12);
  EXPECT_EQ(e.front(), 11);
  EXPECT_EQ(e.size(), 2u);
}

// ---------------------------------------------------------------------------
// stack：基本操作 + 底层容器可替换
// ---------------------------------------------------------------------------
TEST(AdapterContract, StackBasics)
{
  cxx14::stack<int> s;
  EXPECT_TRUE(s.empty());
  s.push(1);
  s.push(2);
  s.push(3);
  EXPECT_EQ(s.size(), 3u);
  EXPECT_EQ(s.top(), 3);
  s.pop();
  EXPECT_EQ(s.top(), 2);
  s.top() = 20;
  EXPECT_EQ(s.top(), 20);

  // vector / deque / list 都可作为底层容器
  cxx14::stack<int, cxx14::vector<int> > vs;
  vs.push(1);
  vs.push(2);
  EXPECT_EQ(vs.top(), 2);
  EXPECT_EQ(vs.size(), 2u);
  cxx14::stack<int, cxx14::deque<int> > ds;
  ds.push(5);
  EXPECT_EQ(ds.top(), 5);
  cxx14::stack<int, cxx14::list<int> > ls;
  ls.push(6);
  ls.push(7);
  EXPECT_EQ(ls.top(), 7);
  EXPECT_EQ(ls.size(), 2u);
  // 从底层容器构造
  cxx14::vector<int> seed;
  seed.push_back(9);
  seed.push_back(8);
  cxx14::stack<int, cxx14::vector<int> > vs2(seed);
  EXPECT_EQ(vs2.size(), 2u);
  EXPECT_EQ(vs2.top(), 8);
  // emplace / swap
  cxx14::stack<int> a, b;
  a.emplace(11);
  b.emplace(12);
  a.swap(b);
  EXPECT_EQ(a.top(), 12);
  EXPECT_EQ(b.top(), 11);
}

// ---------------------------------------------------------------------------
// queue / stack 比较运算符（C++14 六个）
// ---------------------------------------------------------------------------
TEST(AdapterContract, QueueStackComparisons)
{
  cxx14::queue<int> q1, q2, q3;
  q1.push(1);
  q2.push(1);
  q3.push(2);
  EXPECT_TRUE(q1 == q2);
  EXPECT_FALSE(q1 != q2);
  EXPECT_TRUE(q1 < q3);
  EXPECT_FALSE(q3 < q1);
  EXPECT_TRUE(q3 > q1);
  EXPECT_TRUE(q1 <= q2);
  EXPECT_TRUE(q1 >= q2);
  EXPECT_TRUE(q1 != q3);

  cxx14::stack<int> s1, s2, s3;
  s1.push(1);
  s2.push(1);
  s3.push(2);
  EXPECT_TRUE(s1 == s2);
  EXPECT_FALSE(s1 != s2);
  EXPECT_TRUE(s1 < s3);
  EXPECT_TRUE(s3 > s1);
  EXPECT_TRUE(s1 <= s2);
  EXPECT_TRUE(s1 >= s2);
  EXPECT_TRUE(s1 != s3);
}

// ---------------------------------------------------------------------------
// priority_queue：堆性质 + 定制比较器 + 区间构造
// ---------------------------------------------------------------------------
TEST(AdapterContract, PriorityQueueHeapProperty)
{
  cxx14::priority_queue<int> pq;
  EXPECT_TRUE(pq.empty());
  int vals[7] = { 3, 1, 4, 1, 5, 9, 2 };
  for (int i = 0; i < 7; ++i)
    pq.push(vals[i]);
  EXPECT_EQ(pq.size(), 7u);
  EXPECT_EQ(pq.top(), 9);

  // 弹出序列单调不增
  int prev = pq.top();
  pq.pop();
  while (!pq.empty())
  {
    int cur = pq.top();
    EXPECT_TRUE(cur <= prev);
    prev = cur;
    pq.pop();
  }

  // 大量随机插入后堆性质保持（固定伪随机序列）
  cxx14::priority_queue<int> big;
  unsigned seed = 12345u;
  for (int i = 0; i < 500; ++i)
  {
    seed = seed * 1103515245u + 12345u;
    big.push((int)((seed >> 16) % 1000));
  }
  int prev2 = big.top();
  bool ok = true;
  while (!big.empty())
  {
    int cur = big.top();
    if (cur > prev2)
      ok = false;
    prev2 = cur;
    big.pop();
  }
  EXPECT_TRUE(ok);

  // greater → 小顶堆
  cxx14::greater<int> gcmp;
  cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > minq(gcmp);
  for (int i = 0; i < 7; ++i)
    minq.push(vals[i]);
  EXPECT_EQ(minq.top(), 1);
  int last = minq.top();
  minq.pop();
  while (!minq.empty())
  {
    EXPECT_TRUE(minq.top() >= last);
    last = minq.top();
    minq.pop();
  }

  // 区间构造
  cxx14::priority_queue<int> rq(vals, vals + 7);
  EXPECT_EQ(rq.size(), 7u);
  EXPECT_EQ(rq.top(), 9);
  // 区间 + 比较器
  cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > rq2(
      vals, vals + 7, cxx14::greater<int>());
  EXPECT_EQ(rq2.top(), 1);
  // 底层容器可替换：deque
  cxx14::priority_queue<int, cxx14::deque<int> > dq;
  dq.push(1);
  dq.push(3);
  dq.push(2);
  EXPECT_EQ(dq.top(), 3);
  // 从容器构造
  cxx14::vector<int> seedv;
  seedv.push_back(1);
  seedv.push_back(4);
  seedv.push_back(2);
  cxx14::priority_queue<int> cq(cxx14::priority_queue<int>::value_compare(),
                                seedv);
  EXPECT_EQ(cq.top(), 4);
  // emplace / swap / tag 移动
  cxx14::priority_queue<int> e1, e2;
  e1.emplace(5);
  e2.emplace(6);
  e1.swap(e2);
  EXPECT_EQ(e1.top(), 6);
  EXPECT_EQ(e2.top(), 5);
  cxx14::priority_queue<int> moved((cxx14::tag<cxx14::priority_queue<int> >(e1)));
  EXPECT_EQ(moved.size(), 1u);
  EXPECT_EQ(moved.top(), 6);
}

// ---------------------------------------------------------------------------
// priority_queue 比较运算符：不提供（C++14 无）；std::priority_queue 同
// ---------------------------------------------------------------------------
TEST(AdapterContract, PriorityQueueNoComparisons)
{
  EXPECT_FALSE(has_equal_operator<cxx14::priority_queue<int> >::value);
  EXPECT_FALSE(has_equal_operator<std::priority_queue<int> >::value);
  // 对照：queue/stack 有 ==（检测器自检）
  EXPECT_TRUE(has_equal_operator<cxx14::queue<int> >::value);
  EXPECT_TRUE(has_equal_operator<cxx14::stack<int> >::value);
  // 非成员 swap 是 C++14 公开面的一部分
  cxx14::priority_queue<int> a, b;
  a.push(1);
  b.push(2);
  cxx14::swap(a, b);
  EXPECT_EQ(a.top(), 2);
  EXPECT_EQ(b.top(), 1);
}

// ---------------------------------------------------------------------------
// oracle 双标准差分：适配器语义（cxx14 C++98 侧）
// ---------------------------------------------------------------------------
namespace
{

int c_q_top_after_pop()
{
  cxx14::queue<int> q;
  q.push(1);
  q.push(2);
  q.push(3);
  q.pop();
  return q.front() * 10 + q.back();
}
int c_q_size()
{
  cxx14::queue<int> q;
  for (int i = 0; i < 9; ++i)
    q.push(i);
  return (int)q.size();
}
int c_q_empty_after_pops()
{
  cxx14::queue<int> q;
  for (int i = 0; i < 5; ++i)
    q.push(i);
  for (int i = 0; i < 5; ++i)
    q.pop();
  return q.empty() ? 1 : 0;
}
int c_q_pop_order()
{
  cxx14::queue<int> q;
  for (int i = 1; i <= 5; ++i)
    q.push(i);
  int v = 0;
  for (int i = 0; i < 5; ++i)
  {
    v = v * 10 + q.front();
    q.pop();
  }
  return v;
}
int c_q_cmp_eq()
{
  cxx14::queue<int> a, b;
  a.push(1);
  a.push(2);
  b.push(1);
  b.push(2);
  return (a == b) ? 1 : 0;
}
int c_q_cmp_lt()
{
  cxx14::queue<int> a, b;
  a.push(1);
  b.push(2);
  return (a < b) ? 1 : 0;
}
int c_s_top_after_pop()
{
  cxx14::stack<int> s;
  s.push(1);
  s.push(2);
  s.push(3);
  s.pop();
  return s.top();
}
int c_s_size()
{
  cxx14::stack<int> s;
  for (int i = 0; i < 7; ++i)
    s.push(i);
  return (int)s.size();
}
int c_s_pop_order()
{
  cxx14::stack<int> s;
  for (int i = 1; i <= 5; ++i)
    s.push(i);
  int v = 0;
  for (int i = 0; i < 5; ++i)
  {
    v = v * 10 + s.top();
    s.pop();
  }
  return v;
}
int c_s_cmp_eq()
{
  cxx14::stack<int> a, b;
  a.push(1);
  a.push(2);
  b.push(2);
  b.push(1);
  return (a == b) ? 1 : 0;
}
int c_s_cmp_gt()
{
  cxx14::stack<int> a, b;
  a.push(2);
  b.push(1);
  return (a > b) ? 1 : 0;
}
int c_pq_top()
{
  cxx14::priority_queue<int> pq;
  int vals[5] = { 3, 1, 4, 1, 5 };
  for (int i = 0; i < 5; ++i)
    pq.push(vals[i]);
  return pq.top();
}
int c_pq_size()
{
  cxx14::priority_queue<int> pq;
  for (int i = 0; i < 6; ++i)
    pq.push(i);
  return (int)pq.size();
}
int c_pq_pop_sequence()
{
  cxx14::priority_queue<int> pq;
  int vals[6] = { 2, 9, 4, 7, 1, 8 };
  for (int i = 0; i < 6; ++i)
    pq.push(vals[i]);
  int v = 0;
  while (!pq.empty())
  {
    v = v * 10 + pq.top();
    pq.pop();
  }
  return v;
}
int c_pq_range_top()
{
  int vals[4] = { 6, 2, 9, 4 };
  cxx14::priority_queue<int> pq(vals, vals + 4);
  return pq.top();
}
int c_pq_min_heap_top()
{
  cxx14::greater<int> g;
  cxx14::priority_queue<int, cxx14::vector<int>, cxx14::greater<int> > pq(g);
  int vals[4] = { 6, 2, 9, 4 };
  for (int i = 0; i < 4; ++i)
    pq.push(vals[i]);
  return pq.top();
}
int c_pq_heap_extract_sum()
{
  cxx14::priority_queue<int> pq;
  int vals[6] = { 2, 9, 4, 7, 1, 8 };
  for (int i = 0; i < 6; ++i)
    pq.push(vals[i]);
  int s = 0;
  while (!pq.empty())
  {
    s += pq.top();
    pq.pop();
  }
  return s;
}
int c_pq_emplace_top()
{
  cxx14::priority_queue<int> pq;
  pq.emplace(5);
  pq.emplace(8);
  pq.emplace(3);
  return pq.top();
}
int c_pq_empty()
{
  cxx14::priority_queue<int> pq;
  return pq.empty() ? 1 : 0;
}
int c_pq_swap_top()
{
  cxx14::priority_queue<int> a, b;
  a.push(1);
  b.push(2);
  a.swap(b);
  return a.top() * 10 + b.top();
}
int c_q_list_backing()
{
  cxx14::queue<int, cxx14::list<int> > q;
  q.push(4);
  q.push(5);
  q.pop();
  return q.front();
}
int c_s_vector_backing()
{
  cxx14::stack<int, cxx14::vector<int> > s;
  s.push(1);
  s.push(2);
  return s.top();
}
int c_pq_deque_backing()
{
  cxx14::priority_queue<int, cxx14::deque<int> > pq;
  pq.push(1);
  pq.push(3);
  pq.push(2);
  return pq.top();
}

#define TT_ADAPTER_LOCAL_CASE(name) { #name, c_##name() },
static const TT_ADAPTER_CASE tt_local_cases[] = {
    TT_ADAPTER_LOCAL_CASE(q_top_after_pop)
    TT_ADAPTER_LOCAL_CASE(q_size)
    TT_ADAPTER_LOCAL_CASE(q_empty_after_pops)
    TT_ADAPTER_LOCAL_CASE(q_pop_order)
    TT_ADAPTER_LOCAL_CASE(q_cmp_eq)
    TT_ADAPTER_LOCAL_CASE(q_cmp_lt)
    TT_ADAPTER_LOCAL_CASE(s_top_after_pop)
    TT_ADAPTER_LOCAL_CASE(s_size)
    TT_ADAPTER_LOCAL_CASE(s_pop_order)
    TT_ADAPTER_LOCAL_CASE(s_cmp_eq)
    TT_ADAPTER_LOCAL_CASE(s_cmp_gt)
    TT_ADAPTER_LOCAL_CASE(pq_top)
    TT_ADAPTER_LOCAL_CASE(pq_size)
    TT_ADAPTER_LOCAL_CASE(pq_pop_sequence)
    TT_ADAPTER_LOCAL_CASE(pq_range_top)
    TT_ADAPTER_LOCAL_CASE(pq_min_heap_top)
    TT_ADAPTER_LOCAL_CASE(pq_heap_extract_sum)
    TT_ADAPTER_LOCAL_CASE(pq_emplace_top)
    TT_ADAPTER_LOCAL_CASE(pq_empty)
    TT_ADAPTER_LOCAL_CASE(pq_swap_top)
    TT_ADAPTER_LOCAL_CASE(q_list_backing)
    TT_ADAPTER_LOCAL_CASE(s_vector_backing)
    TT_ADAPTER_LOCAL_CASE(pq_deque_backing)
};
#undef TT_ADAPTER_LOCAL_CASE

const int tt_local_count =
    (int)(sizeof(tt_local_cases) / sizeof(tt_local_cases[0]));

} // namespace

/* 双标准差分：cxx14（C++98 编译）与 std（C++14 编译参考库）逐项一致。 */
TEST(AdapterContract, OracleCasesMatchStd)
{
  const TT_ADAPTER_CASE *std_cases = tt_adapter_std_cases();
  const int std_count = tt_adapter_std_count();
  ASSERT_EQ(tt_local_count, std_count);
  for (int i = 0; i < std_count; ++i)
  {
    EXPECT_STREQ(tt_local_cases[i].name, std_cases[i].name) << "case #" << i;
    EXPECT_EQ(tt_local_cases[i].value, std_cases[i].value)
        << tt_local_cases[i].name;
  }
}
