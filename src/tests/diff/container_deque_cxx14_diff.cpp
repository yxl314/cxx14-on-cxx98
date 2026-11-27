// ===========================================================================
// container_deque_cxx14_diff.cpp —— C++14 下 std::deque 与 cxx14::deque 的
// 可观察行为差分测试（手动运行；只编译不参与 C++98 门禁）。
//
// 目的：同一组操作分别在 std::deque 与 cxx14::deque 上执行，收集可观察量
// （元素、迭代器偏移、比较结果、emplace 构造结果等），逐项比较。
//
// 编译运行（el6，g++-9 支持 C++14）：
//   /usr/local/bin/g++-9 -std=c++14 -O2 -Wall -Wextra -pedantic -Werror
//     -I src/include src/tests/diff/container_deque_cxx14_diff.cpp -o /tmp/dq_diff
//   /tmp/dq_diff
//
// 不比较项：sizeof、分配次数、noexcept、删除器/移动后的源状态细节（C++98
// 改造版用拷贝代替元素移动，但可观察元素语义一致；tag 移动后源为空的语义
// 单独在各自场景内断言）。
// ===========================================================================
#include <cxx14/container/container.hpp>

#include <deque>
#include <vector>
#include <string>
#include <sstream>
#include <cstdio>
#include <cstddef>

typedef std::vector<long> Obs;

static void obs(Obs& o, long v) { o.push_back(v); }

struct Pair
{
  int a;
  int b;
  Pair() : a(0), b(0) {}
  Pair(int x) : a(x), b(0) {}
  Pair(int x, int y) : a(x), b(y) {}
};

#define GEN(NAME, DQ, MOVE)                                                  \
  static void NAME(Obs& out)                                                 \
  {                                                                         \
    /* 构造族 */                                                             \
    DQ<int> d0;                                                             \
    obs(out, (long)d0.size());                                              \
    obs(out, (long)d0.empty());                                             \
    DQ<int> d1(5, 7);                                                       \
    obs(out, (long)d1.size());                                              \
    obs(out, d1.front());                                                   \
    obs(out, d1.back());                                                    \
    DQ<int> d2(3);                                                          \
    obs(out, (long)d2.size());                                              \
    obs(out, d2[0] + d2[1] + d2[2]);                                        \
    int raw[6] = {1, 2, 3, 4, 5, 6};                                        \
    DQ<int> d3(raw, raw + 6);                                               \
    obs(out, (long)d3.size());                                              \
    obs(out, d3[0] + d3[5]);                                                \
    DQ<int> d4(d3);                                                         \
    obs(out, (long)(d4 == d3));                                             \
    /* assign / resize */                                                   \
    d4.assign(4, 9);                                                        \
    obs(out, (long)d4.size());                                              \
    obs(out, d4[3]);                                                        \
    d4.assign(raw, raw + 3);                                                \
    obs(out, (long)d4.size());                                              \
    obs(out, d4[2]);                                                        \
    d4.resize(10, 2);                                                       \
    obs(out, (long)d4.size());                                              \
    obs(out, d4[9]);                                                        \
    d4.resize(2);                                                           \
    obs(out, (long)d4.size());                                              \
    obs(out, d4[0] + d4[1]);                                                \
    /* push/pop/emplace */                                                  \
    DQ<int> p;                                                              \
    for (int i = 0; i < 300; ++i)                                           \
      {                                                                     \
        p.push_back(i);                                                     \
        p.push_front(-i);                                                   \
      }                                                                     \
    obs(out, (long)p.size());                                               \
    obs(out, p.front());                                                    \
    obs(out, p.back());                                                     \
    obs(out, p[0] + p[299] + p[300] + p[599]);                              \
    p.pop_front();                                                          \
    p.pop_back();                                                           \
    obs(out, (long)p.size());                                               \
    obs(out, p.front() + p.back());                                         \
    DQ<Pair> pe;                                                            \
    pe.emplace_back();                                                      \
    pe.emplace_back(1);                                                     \
    pe.emplace_back(1, 2);                                                  \
    pe.emplace_front(3);                                                    \
    pe.emplace(pe.begin() + 1, 4, 5);                                       \
    obs(out, (long)pe.size());                                              \
    obs(out, pe[0].a + pe[0].b);                                            \
    obs(out, pe[1].a + pe[1].b);                                            \
    obs(out, pe[2].a + pe[2].b);                                            \
    obs(out, pe[3].a + pe[3].b);                                            \
    obs(out, pe[4].a + pe[4].b);                                            \
    /* 插入/删除 */                                                         \
    DQ<int> ins(10, 1);                                                     \
    ins.insert(ins.begin(), 0);                                             \
    ins.insert(ins.end(), 2);                                               \
    ins.insert(ins.begin() + 3, 4, 5);                                      \
    ins.insert(ins.begin() + 2, raw, raw + 4);                              \
    obs(out, (long)ins.size());                                             \
    obs(out, ins.front());                                                  \
    obs(out, ins.back());                                                   \
    obs(out, ins[2] + ins[3] + ins[6] + ins[9]);                            \
    ins.erase(ins.begin());                                                 \
    ins.erase(ins.begin() + 2, ins.begin() + 6);                            \
    ins.erase(ins.end() - 2, ins.end());                                    \
    obs(out, (long)ins.size());                                             \
    obs(out, ins[0] + ins[1] + ins[ins.size() - 1]);                        \
    /* 迭代器算术 */                                                        \
    DQ<int> it;                                                             \
    for (int i = 0; i < 300; ++i)                                           \
      it.push_back(i);                                                      \
    obs(out, (long)(it.end() - it.begin()));                                \
    obs(out, (long)(*(it.begin() + 5)));                                    \
    obs(out, (long)(*(it.end() - 1)));                                      \
    obs(out, (long)(it.begin()[128]));                                      \
    obs(out, (long)((it.begin() + 150) - (it.begin() + 50)));               \
    obs(out, (long)(*(it.begin() + 200 - 50 + 7)));                         \
    long sum = 0;                                                           \
    for (DQ<int>::iterator q = it.begin(); q != it.end(); ++q)              \
      sum += *q;                                                            \
    obs(out, sum);                                                          \
    long rsum = 0;                                                          \
    for (DQ<int>::reverse_iterator q = it.rbegin(); q != it.rend(); ++q)    \
      rsum += *q;                                                           \
    obs(out, rsum);                                                         \
    obs(out, (long)(it.rend() - it.rbegin()));                              \
    obs(out, (long)(*(it.rbegin() + 10)));                                  \
    obs(out, (long)(it.rbegin()[5]));                                       \
    /* swap / 比较 */                                                       \
    DQ<int> s1(3, 1), s2(3, 2);                                             \
    s1.swap(s2);                                                            \
    obs(out, s1[0] + s2[0]);                                                \
    obs(out, (long)(s1 == s2));                                             \
    obs(out, (long)(s1 != s2));                                             \
    obs(out, (long)(s1 < s2));                                              \
    obs(out, (long)(s1 <= s2));                                             \
    obs(out, (long)(s2 > s1));                                              \
    obs(out, (long)(s2 >= s1));                                             \
    /* move 语义：可观察元素一致，源有效 */                                 \
    DQ<int> src(4, 8);                                                      \
    DQ<int> dst(MOVE(src));                                                 \
    obs(out, (long)dst.size());                                             \
    obs(out, dst[0] + dst[3]);                                              \
    obs(out, (long)(src.size() <= 4));                                      \
    /* 异常路径的元素计数：拷贝构造抛出的类型（仅收集正常路径） */          \
    obs(out, (long)it.max_size() > 0);                                      \
  }

GEN(std_scenarios, std::deque, std::move)
GEN(cxx_scenarios, cxx14::deque, cxx14::move)

int main()
{
  Obs a, b;
  std_scenarios(a);
  cxx_scenarios(b);
  std::printf("std observations = %d, cxx observations = %d\n",
              (int)a.size(), (int)b.size());
  if (a.size() != b.size())
    {
      std::printf("FAIL: observation count mismatch\n");
      return 1;
    }
  int diffs = 0;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (a[i] != b[i])
      {
        std::printf("DIFF #%d: std=%ld cxx=%ld\n", (int)i, a[i], b[i]);
        ++diffs;
      }
  std::printf("deque cxx14 diff: %s (%d diffs, %d observations)\n",
              diffs == 0 ? "identical" : "DIFFERENT", diffs, (int)a.size());
  return diffs == 0 ? 0 : 1;
}
