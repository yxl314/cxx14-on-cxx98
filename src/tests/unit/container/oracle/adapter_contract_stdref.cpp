/* ===========================================================================
 * 容器适配器 oracle 双标准差分 —— std:: 参考侧（C++14 编译）。
 * =========================================================================== */
#include <deque>
#include <functional>
#include <list>
#include <queue>
#include <stack>
#include <vector>

#include "adapter_contract_cases.hpp"

namespace
{

int c_q_top_after_pop()
{
  std::queue<int> q;
  q.push(1);
  q.push(2);
  q.push(3);
  q.pop();
  return q.front() * 10 + q.back();
}
int c_q_size()
{
  std::queue<int> q;
  for (int i = 0; i < 9; ++i)
    q.push(i);
  return (int)q.size();
}
int c_q_empty_after_pops()
{
  std::queue<int> q;
  for (int i = 0; i < 5; ++i)
    q.push(i);
  for (int i = 0; i < 5; ++i)
    q.pop();
  return q.empty() ? 1 : 0;
}
int c_q_pop_order()
{
  std::queue<int> q;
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
  std::queue<int> a, b;
  a.push(1);
  a.push(2);
  b.push(1);
  b.push(2);
  return (a == b) ? 1 : 0;
}
int c_q_cmp_lt()
{
  std::queue<int> a, b;
  a.push(1);
  b.push(2);
  return (a < b) ? 1 : 0;
}
int c_s_top_after_pop()
{
  std::stack<int> s;
  s.push(1);
  s.push(2);
  s.push(3);
  s.pop();
  return s.top();
}
int c_s_size()
{
  std::stack<int> s;
  for (int i = 0; i < 7; ++i)
    s.push(i);
  return (int)s.size();
}
int c_s_pop_order()
{
  std::stack<int> s;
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
  std::stack<int> a, b;
  a.push(1);
  a.push(2);
  b.push(2);
  b.push(1);
  return (a == b) ? 1 : 0;
}
int c_s_cmp_gt()
{
  std::stack<int> a, b;
  a.push(2);
  b.push(1);
  return (a > b) ? 1 : 0;
}
int c_pq_top()
{
  std::priority_queue<int> pq;
  int vals[5] = { 3, 1, 4, 1, 5 };
  for (int i = 0; i < 5; ++i)
    pq.push(vals[i]);
  return pq.top();
}
int c_pq_size()
{
  std::priority_queue<int> pq;
  for (int i = 0; i < 6; ++i)
    pq.push(i);
  return (int)pq.size();
}
int c_pq_pop_sequence()
{
  std::priority_queue<int> pq;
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
  std::priority_queue<int> pq(vals, vals + 4);
  return pq.top();
}
int c_pq_min_heap_top()
{
  std::greater<int> g;
  std::priority_queue<int, std::vector<int>, std::greater<int> > pq(g);
  int vals[4] = { 6, 2, 9, 4 };
  for (int i = 0; i < 4; ++i)
    pq.push(vals[i]);
  return pq.top();
}
int c_pq_heap_extract_sum()
{
  std::priority_queue<int> pq;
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
  std::priority_queue<int> pq;
  pq.emplace(5);
  pq.emplace(8);
  pq.emplace(3);
  return pq.top();
}
int c_pq_empty()
{
  std::priority_queue<int> pq;
  return pq.empty() ? 1 : 0;
}
int c_pq_swap_top()
{
  std::priority_queue<int> a, b;
  a.push(1);
  b.push(2);
  a.swap(b);
  return a.top() * 10 + b.top();
}
int c_q_list_backing()
{
  std::queue<int, std::list<int> > q;
  q.push(4);
  q.push(5);
  q.pop();
  return q.front();
}
int c_s_vector_backing()
{
  std::stack<int, std::vector<int> > s;
  s.push(1);
  s.push(2);
  return s.top();
}
int c_pq_deque_backing()
{
  std::priority_queue<int, std::deque<int> > pq;
  pq.push(1);
  pq.push(3);
  pq.push(2);
  return pq.top();
}

#define TT_ADAPTER_STD_CASE(name) { #name, c_##name() },
static const TT_ADAPTER_CASE tt_cases[] = {
    TT_ADAPTER_STD_CASE(q_top_after_pop)
    TT_ADAPTER_STD_CASE(q_size)
    TT_ADAPTER_STD_CASE(q_empty_after_pops)
    TT_ADAPTER_STD_CASE(q_pop_order)
    TT_ADAPTER_STD_CASE(q_cmp_eq)
    TT_ADAPTER_STD_CASE(q_cmp_lt)
    TT_ADAPTER_STD_CASE(s_top_after_pop)
    TT_ADAPTER_STD_CASE(s_size)
    TT_ADAPTER_STD_CASE(s_pop_order)
    TT_ADAPTER_STD_CASE(s_cmp_eq)
    TT_ADAPTER_STD_CASE(s_cmp_gt)
    TT_ADAPTER_STD_CASE(pq_top)
    TT_ADAPTER_STD_CASE(pq_size)
    TT_ADAPTER_STD_CASE(pq_pop_sequence)
    TT_ADAPTER_STD_CASE(pq_range_top)
    TT_ADAPTER_STD_CASE(pq_min_heap_top)
    TT_ADAPTER_STD_CASE(pq_heap_extract_sum)
    TT_ADAPTER_STD_CASE(pq_emplace_top)
    TT_ADAPTER_STD_CASE(pq_empty)
    TT_ADAPTER_STD_CASE(pq_swap_top)
    TT_ADAPTER_STD_CASE(q_list_backing)
    TT_ADAPTER_STD_CASE(s_vector_backing)
    TT_ADAPTER_STD_CASE(pq_deque_backing)
};
#undef TT_ADAPTER_STD_CASE

const int tt_count = (int)(sizeof(tt_cases) / sizeof(tt_cases[0]));

} // namespace

extern "C" const TT_ADAPTER_CASE *tt_adapter_std_cases(void)
{
  return tt_cases;
}

extern "C" int tt_adapter_std_count(void)
{
  return tt_count;
}
