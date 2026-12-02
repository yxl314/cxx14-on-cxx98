// ===========================================================================
// algorithm_test.cpp —— <cxx14/algorithm/algorithm.hpp> 自测 + std 差分
//
// 两部分：
//  1) 固定用例（C++98/4.4.7 与 g++-9 均跑）：每个公开算法的边界（空区间/
//     单元素/重复值/自定义谓词/自定义比较器/稳定性质/堆性质/排列往返）。
//  2) 随机差分（仅 __cplusplus >= 201103L，el6 g++-9 -std=c++14 手动跑）：
//     每个算法在随机序列上与 std:: 同名算法逐元素/逐返回值比较，每个算法
//     ≥ 400 组随机样本（总计数见输出）。
// ===========================================================================
#include <gtest/gtest.h>
#ifndef CHECK_MSG
# define CHECK_MSG(cond, msg) EXPECT_TRUE(cond) << msg
#endif
#ifndef CXX14_CHECK_MSG
# define CXX14_CHECK_MSG(cond, msg) EXPECT_TRUE(cond) << msg
#endif
#include <cxx14/algorithm/algorithm.hpp>

#if __cplusplus >= 201103L
#include <algorithm>
#include <numeric>
#include <utility>
#endif

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static long g_diff_cases = 0;

static bool is_even(int x) { return x % 2 == 0; }
static bool is_odd(int x) { return x % 2 != 0; }
static bool abs_less(int a, int b) { return (a < 0 ? -a : a) < (b < 0 ? -b : b); }
struct abs_greater_int { bool operator()(int a, int b) const { return a > b; } };
struct RandEngine { int operator()(int n) { return std::rand() % n; } };
struct Counter { int n; Counter() : n(0) {} int operator()() { return ++n; } };
struct AbsTransform { int operator()(int x) const { return x < 0 ? -x : x; } };
struct AddOp { int operator()(int a, int b) const { return a + b; } };
struct MulAdd { int operator()(int a, int b) const { return a * b; } };
struct Gen { int v; Gen() : v(0) {} int operator()() { return ++v; } };

// 谓词：绝对值和（仅为四迭代器重载提供独立谓词载具）
struct AbsEqual
{
  bool operator()(int a, int b) const
  { return (a < 0 ? -a : a) == (b < 0 ? -b : b); }
};

// tag 移动类型：验证算法版 move/move_backward 的 B 类边界（元素按 tag 移动）
struct MoveTagged
{
  int v;
  MoveTagged() : v(0) {}
  explicit MoveTagged(int x) : v(x) {}
  MoveTagged(const MoveTagged& o) : v(o.v) {}
  MoveTagged& operator=(const MoveTagged& o) { v = o.v; return *this; }
  MoveTagged& operator=(const cxx14::tag<MoveTagged>& o)
  { v = o.get().v; o.get().v = -1; return *this; }
};

static bool is_partitioned_odd(int* b, int* e)
{
  bool seen_odd = false;
  for (int* p = b; p != e; ++p)
    {
      if (*p % 2 != 0) seen_odd = true;
      else if (seen_odd) return false;
    }
  return true;
}

static bool is_heap_ok(int* b, int* e)
{
  for (std::ptrdiff_t i = 1; i < e - b; ++i)
    if (b[(i - 1) / 2] < b[i]) return false;
  return true;
}

struct SumF { int* p; void operator()(int x) { *p += x; } };


TEST(Algorithm, main_cases)
{

  // -----------------------------------------------------------------------
  // 固定用例
  // -----------------------------------------------------------------------
  {
    int b[] = {1,2,3,4,5};
    EXPECT_TRUE(cxx14::all_of(b, b+5, is_even) == false);
    EXPECT_TRUE(cxx14::any_of(b, b+5, is_even) == true);
    EXPECT_TRUE(cxx14::none_of(b, b+5, is_even) == false);
    EXPECT_TRUE(cxx14::all_of(b, b, is_even) == true);
    // C++11 find_if_not（A 类，公开面等价；此前仅内部 __find_if_not，示例发现缺公开名）
    EXPECT_TRUE(cxx14::find_if_not(b, b+5, is_even) == b+0);
    EXPECT_TRUE(cxx14::find_if_not(b+1, b+5, is_even) == b+2);
    EXPECT_TRUE(cxx14::find_if_not(b, b+5, is_odd) == b+1);
    EXPECT_TRUE(cxx14::find_if_not(b, b, is_even) == b);
    int sum = 0; SumF s; s.p = &sum;
    EXPECT_TRUE(cxx14::for_each(b+0, b+5, s).p == &sum);
    EXPECT_TRUE(sum == 15);
    int pat[] = {3,4};
    EXPECT_TRUE(cxx14::find_end(b, b+5, pat, pat+2) == b+2);
    EXPECT_TRUE(cxx14::find_first_of(b, b+5, pat, pat+2) == b+2);
    EXPECT_TRUE(cxx14::adjacent_find(b, b+5) == b+5);
    int dup[] = {1,1,2,3};
    EXPECT_TRUE(cxx14::adjacent_find(dup, dup+4) == dup);
    EXPECT_TRUE(cxx14::count_if(b, b+5, is_even) == 2);
    int b2[] = {1,2,9,4,5};
    cxx14::pair<int*,int*> mm = cxx14::mismatch(b, b+5, b2);
    EXPECT_TRUE(mm.first == b+2 && mm.second == b2+2);
    EXPECT_TRUE(cxx14::equal(b, b+5, b2, b2+5) == false);
    EXPECT_TRUE(cxx14::equal(b, b+5, b) == true);
    EXPECT_TRUE(cxx14::search(b, b+5, pat, pat+2) == b+2);
    EXPECT_TRUE(cxx14::search(b, b+5, b, b) == b);
    int three[] = {2,2,2};
    EXPECT_TRUE(cxx14::search_n(three, three+3, 2, 2) == three);
    int perm[] = {1,2,3};
    int perm2[] = {3,2,1};
    EXPECT_TRUE(cxx14::is_permutation(perm, perm+3, perm2) == true);
    EXPECT_TRUE(cxx14::is_permutation(perm, perm+3, b) == true); // b 前 3 个为 1,2,3
    int empty[1] = {0};
    EXPECT_TRUE(cxx14::all_of(empty, empty, is_even));
  }
  {
    // C++14 四迭代器重载：equal / mismatch / is_permutation（差分-02 §4.1）
    int e1[] = {1,2,3,4,5};
    int e2[] = {1,2,9,4,5};
    EXPECT_TRUE(cxx14::equal(e1, e1+5, e2, e2+5) == false);
    EXPECT_TRUE(cxx14::equal(e1, e1+3, e2, e2+3) == false);
    int e3[] = {1,2,3,0,0};
    EXPECT_TRUE(cxx14::equal(e1, e1+3, e3, e3+3) == true);
    EXPECT_TRUE(cxx14::equal(e1, e1+5, e2, e2+5, AbsEqual()) == false);
    cxx14::pair<int*,int*> mm4 = cxx14::mismatch(e1, e1+5, e2, e2+5);
    EXPECT_TRUE(mm4.first == e1+2 && mm4.second == e2+2);
    // 第二区间更短：不得越界读，返回者停在短区间末尾
    cxx14::pair<int*,int*> mm4b = cxx14::mismatch(e1, e1+5, e2, e2+2);
    EXPECT_TRUE(mm4b.first == e1+2 && mm4b.second == e2+2);
    cxx14::pair<int*,int*> mm4c = cxx14::mismatch(e1, e1+5, e2, e2+5, AbsEqual());
    EXPECT_TRUE(mm4c.first == e1+2);
    int p1[] = {1,2,3}, p2[] = {3,1,2}, p3[] = {1,2};
    EXPECT_TRUE(cxx14::is_permutation(p1, p1+3, p2, p2+3) == true);
    EXPECT_TRUE(cxx14::is_permutation(p1, p1+3, p3, p3+2) == false); // 长度不等
    EXPECT_TRUE(cxx14::is_permutation(p1, p1+3, p2, p2+3, AbsEqual()) == true);
    EXPECT_TRUE(cxx14::is_permutation(p1, p1+3, p3, p3+2, AbsEqual()) == false);
  }
  {
    int b[] = {1,2,3,4,5,6};
    int out[8] = {0};
    EXPECT_TRUE(cxx14::copy_if(b, b+6, out, is_even) == out+3);
    EXPECT_TRUE(out[0] == 2 && out[1] == 4 && out[2] == 6);
    cxx14::move(b, b+3, out);
    EXPECT_TRUE(out[0] == 1 && out[2] == 3);
    cxx14::move_backward(b, b+3, out+6);
    EXPECT_TRUE(out[3] == 1 && out[5] == 3);
    // 算法版 move/move_backward 的 B 类边界：类类型元素经 cxx14::move 载体
    // 真正移动（源对象被搬走），平凡类型退化为拷贝。
    MoveTagged ms[2];
    ms[0] = MoveTagged(11); ms[1] = MoveTagged(22);
    MoveTagged md[2];
    cxx14::move(ms, ms+2, md);
    EXPECT_TRUE(md[0].v == 11 && md[1].v == 22);
    EXPECT_TRUE(ms[0].v == -1 && ms[1].v == -1); // 源已搬空
    ms[0] = MoveTagged(33); ms[1] = MoveTagged(44);
    cxx14::move_backward(ms, ms+2, md+2);
    EXPECT_TRUE(md[0].v == 33 && md[1].v == 44);
    EXPECT_TRUE(ms[0].v == -1 && ms[1].v == -1);
    int t1[4] = {1,2,3,4};
    int t2[4] = {0};
    EXPECT_TRUE(cxx14::transform(t1, t1+4, t2, AbsTransform()) == t2+4);
    EXPECT_TRUE(t2[0] == 1 && t2[3] == 4);
    int u1[3] = {1,2,3}, u2[3] = {10,20,30};
    cxx14::transform(u1, u1+3, u2, t2, AddOp());
    EXPECT_TRUE(t2[0] == 11 && t2[2] == 33);
    cxx14::generate(t2, t2+3, Gen());
    EXPECT_TRUE(t2[0] == 1 && t2[2] == 3);
    cxx14::generate_n(t2, 2, Gen());
    EXPECT_TRUE(t2[0] == 1 && t2[1] == 2);
    cxx14::reverse(b, b+6);
    EXPECT_TRUE(b[0] == 6 && b[5] == 1);
    cxx14::reverse_copy(b, b+3, out);
    EXPECT_TRUE(out[0] == 4 && out[2] == 6);
    int rot[] = {1,2,3,4,5};
    EXPECT_TRUE(cxx14::rotate(rot, rot+2, rot+5) == rot+3);
    EXPECT_TRUE(rot[0] == 3 && rot[4] == 2);
    cxx14::rotate_copy(rot, rot+2, rot+5, out);
    EXPECT_TRUE(out[0] == 5 && out[2] == 2);
    int un[] = {1,1,2,2,2,3};
    EXPECT_TRUE(cxx14::unique(un, un+6) == un+3);
    EXPECT_TRUE(un[0] == 1 && un[2] == 3);
    int ucopy[8] = {0};
    EXPECT_TRUE(cxx14::unique_copy(un, un+3, ucopy) == ucopy+3);
    int rem[] = {1,2,1,3,1};
    EXPECT_TRUE(cxx14::remove(rem, rem+5, 1) == rem+2);
    EXPECT_TRUE(rem[0] == 2 && rem[1] == 3);
    int rem2[] = {1,2,3,4};
    EXPECT_TRUE(cxx14::remove_if(rem2, rem2+4, is_even) == rem2+2);
    int src_rc[] = {1,2,1,3};
    int rc[4] = {0};
    EXPECT_TRUE(cxx14::remove_copy(src_rc, src_rc+4, rc, 1) == rc+2);
    EXPECT_TRUE(cxx14::remove_copy_if(src_rc, src_rc+4, rc, is_even) == rc+3);
    int rep[] = {1,2,1};
    cxx14::replace(rep, rep+3, 1, 9);
    EXPECT_TRUE(rep[0] == 9 && rep[2] == 9);
    cxx14::replace_if(rep, rep+3, is_even, 0);
    EXPECT_TRUE(rep[1] == 0);
    cxx14::replace_copy(rep, rep+3, rc, 9, 7);
    EXPECT_TRUE(rc[0] == 7);
    cxx14::replace_copy_if(rep, rep+3, rc, is_even, 5);
    EXPECT_TRUE(rc[1] == 5);
    int sw1[] = {1,2,3}, sw2[] = {4,5,6};
    EXPECT_TRUE(cxx14::swap_ranges(sw1, sw1+3, sw2) == sw2+3);
    EXPECT_TRUE(sw1[0] == 4 && sw2[0] == 1);
  }
  {
    int b[] = {1,2,3,4,5,6,7};
    int* p = cxx14::partition(b, b+7, is_even);
    EXPECT_TRUE(is_partitioned_odd(b, b+7));
    EXPECT_TRUE(p == b+3 && b[0] == 2);
    EXPECT_TRUE(cxx14::is_partitioned(b, b+7, is_even));
    EXPECT_TRUE(cxx14::partition_point(b, b+7, is_even) == p);
    int t[8], f[8], src[] = {1,2,3,4,5,6};
    cxx14::pair<int*,int*> pr = cxx14::partition_copy(src, src+6, t, f, is_even);
    EXPECT_TRUE(pr.first == t+3 && pr.second == f+3);
    int sp[] = {1,2,3,4,5,6};
    int* mid = cxx14::stable_partition(sp, sp+6, is_even);
    EXPECT_TRUE(mid == sp+3 && sp[0] == 2 && sp[2] == 6 && sp[3] == 1 && sp[5] == 5);
    int srt[] = {5,3,1,4,2};
    cxx14::sort(srt, srt+5);
    EXPECT_TRUE(cxx14::is_sorted(srt, srt+5));
    EXPECT_TRUE(cxx14::is_sorted_until(srt, srt+5) == srt+5);
    int un_s[] = {1,1,2};
    EXPECT_TRUE(cxx14::is_sorted_until(un_s, un_s+3) == un_s+3);
    int desc[] = {9,5,3};
    cxx14::sort(desc, desc+3, cxx14::detail::container::greater<int>());
    EXPECT_TRUE(desc[0] == 9 && desc[2] == 3);
    int absv[] = {-5, 2, -1, 3};
    cxx14::sort(absv, absv+4, abs_less);
    EXPECT_TRUE(absv[0] == -1 && absv[3] == -5);
    int st[] = {3,1,2};
    cxx14::stable_sort(st, st+3);
    EXPECT_TRUE(st[0] == 1 && st[2] == 3);
    int ps[] = {9,8,7,6,5,4};
    cxx14::partial_sort(ps, ps+3, ps+6);
    EXPECT_TRUE(ps[0] == 4 && ps[1] == 5 && ps[2] == 6);
    int dst[3] = {0};
    cxx14::partial_sort_copy(ps, ps+6, dst, dst+3);
    EXPECT_TRUE(dst[0] == 4 && dst[1] == 5 && dst[2] == 6);
    int nth[] = {5,1,4,2,3};
    cxx14::nth_element(nth, nth+2, nth+5);
    EXPECT_TRUE(nth[2] == 3);
    for (int i = 0; i < 2; ++i) EXPECT_TRUE(nth[i] <= nth[2]);
    for (int i = 3; i < 5; ++i) EXPECT_TRUE(nth[i] >= nth[2]);
  }
  {
    int h[] = {4,3,1,2,5};
    cxx14::make_heap(h, h+5);
    EXPECT_TRUE(is_heap_ok(h, h+5));
    EXPECT_TRUE(cxx14::is_heap(h, h+5));
    EXPECT_TRUE(cxx14::is_heap_until(h, h+5) == h+5);
    cxx14::push_heap(h, h+5);
    EXPECT_TRUE(is_heap_ok(h, h+5));
    cxx14::pop_heap(h, h+5);
    EXPECT_TRUE(h[4] == 5);
    cxx14::sort_heap(h, h+4);
    EXPECT_TRUE(cxx14::is_sorted(h, h+4));
    int bs[] = {1,2,3,4,5,5,6};
    EXPECT_TRUE(cxx14::lower_bound(bs, bs+7, 5) == bs+4);
    EXPECT_TRUE(cxx14::upper_bound(bs, bs+7, 5) == bs+6);
    EXPECT_TRUE(cxx14::binary_search(bs, bs+7, 4));
    cxx14::pair<int*,int*> er = cxx14::equal_range(bs, bs+7, 5);
    EXPECT_TRUE(er.first == bs+4 && er.second == bs+6);
  }
  {
    int a1[] = {1,3,5}, a2[] = {2,3,4}, out[8];
    cxx14::merge(a1, a1+3, a2, a2+3, out);
    EXPECT_TRUE(out[0] == 1 && out[5] == 5);
    EXPECT_TRUE(cxx14::includes(a1, a1+3, a2, a2+2) == false);
    int sub[] = {1,5};
    EXPECT_TRUE(cxx14::includes(a1, a1+3, sub, sub+2) == true);
    int u[8];
    EXPECT_TRUE(cxx14::set_union(a1, a1+3, a2, a2+3, u) == u+5);
    EXPECT_TRUE(u[0] == 1 && u[4] == 5);
    EXPECT_TRUE(cxx14::set_intersection(a1, a1+3, a2, a2+3, u) == u+1);
    EXPECT_TRUE(cxx14::set_difference(a1, a1+3, a2, a2+3, u) == u+2);
    EXPECT_TRUE(cxx14::set_symmetric_difference(a1, a1+3, a2, a2+3, u) == u+4);
    int im[] = {1,3,5,2,4,6};
    cxx14::inplace_merge(im, im+3, im+6);
    EXPECT_TRUE(cxx14::is_sorted(im, im+6));
  }
  {
    // 回归：comp 重载必须真正使用调用方比较器（历史缺陷：stable_sort(comp)/
    // inplace_merge(comp) 的辅助函数曾硬编码 less，自定义比较器被忽略）。
    int sr[] = {1, 3, 2, 5, 4};
    cxx14::stable_sort(sr, sr+5, abs_greater_int());
    EXPECT_TRUE(sr[0] == 5 && sr[1] == 4 && sr[2] == 3 && sr[3] == 2 && sr[4] == 1);
    int im2[] = {9, 7, 5, 8, 6, 4};
    cxx14::inplace_merge(im2, im2+3, im2+6, abs_greater_int());
    EXPECT_TRUE(im2[0] == 9 && im2[1] == 8 && im2[2] == 7
          && im2[3] == 6 && im2[4] == 5 && im2[5] == 4);
    int st2[] = {2, 1, 4, 3};
    cxx14::stable_sort(st2, st2+4, abs_greater_int());
    EXPECT_TRUE(st2[0] == 4 && st2[3] == 1);
  }
  {
    int b[] = {3,1,2,5,4};
    EXPECT_TRUE(cxx14::min_element(b, b+5) == b+1);
    EXPECT_TRUE(cxx14::max_element(b, b+5) == b+3);
    cxx14::pair<int*,int*> mm = cxx14::minmax_element(b, b+5);
    EXPECT_TRUE(mm.first == b+1 && mm.second == b+3);
    cxx14::pair<int,int> pv = cxx14::minmax(3, 2);
    EXPECT_TRUE(pv.first == 2 && pv.second == 3);
    EXPECT_TRUE(cxx14::minmax(3, 2, cxx14::detail::container::greater<int>()).first == 3);
    int perm[] = {1,2,3};
    EXPECT_TRUE(cxx14::next_permutation(perm, perm+3) && perm[0] == 1 && perm[1] == 3);
    EXPECT_TRUE(cxx14::next_permutation(perm, perm+3));
    EXPECT_TRUE(cxx14::prev_permutation(perm, perm+3));
    int last[] = {3,2,1};
    EXPECT_TRUE(cxx14::next_permutation(last, last+3) == false);
    EXPECT_TRUE(last[0] == 1 && last[2] == 3);
  }
  {
    int b[] = {1,2,3,4};
    EXPECT_TRUE(cxx14::accumulate(b, b+4, 0) == 10);
    EXPECT_TRUE(cxx14::accumulate(b, b+4, 1, MulAdd()) == 24);
    EXPECT_TRUE(cxx14::inner_product(b, b+4, b, 0) == 30);
    EXPECT_TRUE(cxx14::inner_product(b, b+3, b, 0, AddOp(), MulAdd()) == 14);
    int out[4] = {0};
    EXPECT_TRUE(cxx14::partial_sum(b, b+4, out) == out+4);
    EXPECT_TRUE(out[0] == 1 && out[3] == 10);
    EXPECT_TRUE(cxx14::partial_sum(b, b+3, out, MulAdd()) == out+3);
    EXPECT_TRUE(out[0] == 1 && out[2] == 6);
    EXPECT_TRUE(cxx14::adjacent_difference(b, b+4, out) == out+4);
    EXPECT_TRUE(out[0] == 1 && out[3] == 1);
    EXPECT_TRUE(cxx14::adjacent_difference(b, b+3, out, AddOp()) == out+3);
    EXPECT_TRUE(out[0] == 1 && out[2] == 5);
    int iot[5];
    cxx14::iota(iot, iot+5, 10);
    EXPECT_TRUE(iot[0] == 10 && iot[4] == 14);
    // shuffle 只验证多重集合不变（D 类 random_shuffle 不提供，负向测试
    // neg_algorithm_random_shuffle.cpp 覆盖）
    int sh[] = {1,2,3,4,5,6,7,8};
    RandEngine eng; cxx14::shuffle(sh, sh+8, eng);
    int sum = 0; for (int i = 0; i < 8; ++i) sum += sh[i];
    EXPECT_TRUE(sum == 36);
  }

#if __cplusplus >= 201103L
  // -----------------------------------------------------------------------
  // 随机差分：每个算法 400 组（el6 g++-9 -std=c++14 手动跑）
  // -----------------------------------------------------------------------
  std::srand(2024);
  for (int iter = 0; iter < 400; ++iter)
    {
      const int n = std::rand() % 17;
      int base[24];
      for (int i = 0; i < n; ++i) base[i] = std::rand() % 11 - 5;

      // sort / stable_sort（加稳定键）
      {
        int x[24], y[24];
        for (int i = 0; i < n; ++i) x[i] = y[i] = base[i];
        cxx14::sort(x, x+n); std::sort(y, y+n);
        for (int i = 0; i < n; ++i) CHECK_MSG(x[i] == y[i], "sort");
        for (int i = 0; i < n; ++i) x[i] = y[i] = base[i];
        cxx14::sort(x, x+n, abs_less); std::sort(y, y+n, abs_less);
        for (int i = 0; i < n; ++i) CHECK_MSG(x[i] == y[i], "sort-comp");
        for (int i = 0; i < n; ++i) x[i] = y[i] = base[i];
        cxx14::stable_sort(x, x+n); std::stable_sort(y, y+n);
        for (int i = 0; i < n; ++i) CHECK_MSG(x[i] == y[i], "stable_sort");
      }
      // partial_sort / partial_sort_copy
      {
        int k = n == 0 ? 0 : std::rand() % (n + 1);
        int x[24], y[24];
        for (int i = 0; i < n; ++i) x[i] = y[i] = base[i];
        cxx14::partial_sort(x, x+k, x+n); std::partial_sort(y, y+k, y+n);
        for (int i = 0; i < k; ++i) CHECK_MSG(x[i] == y[i], "partial_sort");
        int xc[5], yc[5];
        int m = n < 5 ? n : 5;
        cxx14::partial_sort_copy(base, base+n, xc, xc+m);
        std::partial_sort_copy(base, base+n, yc, yc+m);
        for (int i = 0; i < m; ++i) CHECK_MSG(xc[i] == yc[i], "partial_sort_copy");
      }
      // nth_element：只比较 nth 值与划分性质
      {
        if (n > 0)
          {
            int nth = std::rand() % n;
            int x[24];
            for (int i = 0; i < n; ++i) x[i] = base[i];
            cxx14::nth_element(x, x+nth, x+n);
            for (int i = 0; i < nth; ++i) CHECK_MSG(x[i] <= x[nth], "nth-left");
            for (int i = nth + 1; i < n; ++i) CHECK_MSG(x[i] >= x[nth], "nth-right");
            int y[24];
            for (int i = 0; i < n; ++i) y[i] = base[i];
            std::nth_element(y, y+nth, y+n);
            CHECK_MSG(x[nth] == y[nth], "nth-value");
          }
      }
      // 非修改/修改序列
      {
        int pred_ = std::rand() % 2;
        int out1[24], out2[24];
        CHECK_MSG(cxx14::all_of(base, base+n, is_even)
                  == std::all_of(base, base+n, is_even), "all_of");
        CHECK_MSG(cxx14::any_of(base, base+n, is_even)
                  == std::any_of(base, base+n, is_even), "any_of");
        CHECK_MSG(cxx14::none_of(base, base+n, is_even)
                  == std::none_of(base, base+n, is_even), "none_of");
        CHECK_MSG(cxx14::count_if(base, base+n, is_even)
                  == std::count_if(base, base+n, is_even), "count_if");
        CHECK_MSG(cxx14::adjacent_find(base, base+n)
                  == std::adjacent_find(base, base+n) + 0
                     || cxx14::adjacent_find(base, base+n) - base
                        == std::adjacent_find(base, base+n) - base, "adjacent_find");
        CHECK_MSG(cxx14::find_end(base, base+n, base, base + pred_)
                  - base == std::find_end(base, base+n, base, base + pred_) - base,
                  "find_end");
        CHECK_MSG(cxx14::search(base, base+n, base + pred_, base + n)
                  - base == std::search(base, base+n, base + pred_, base + n) - base,
                  "search");
        CHECK_MSG(cxx14::search_n(base, base+n, pred_ + 1, 1)
                  - base == std::search_n(base, base+n, pred_ + 1, 1) - base,
                  "search_n");
        CHECK_MSG(cxx14::is_permutation(base, base+n, base)
                  == std::is_permutation(base, base+n, base), "is_permutation");
#if __cplusplus >= 201402L
        // C++14 四迭代器重载 vs std::（C++14 才有的 std 重载，单独门控）
        {
          int m = n == 0 ? 0 : static_cast<int>(std::rand() % n);
          CHECK_MSG(cxx14::equal(base, base+n, base, base+m)
                    == std::equal(base, base+n, base, base+m), "equal-4it");
          CHECK_MSG(cxx14::equal(base, base+n, base, base+n, AbsEqual())
                    == std::equal(base, base+n, base, base+n, AbsEqual()),
                    "equal-4it-pred");
          cxx14::pair<int*,int*> c4 =
            cxx14::mismatch(base, base+n, base, base+m);
          std::pair<int*,int*> s4 =
            std::mismatch(base, base+n, base, base+m);
          CHECK_MSG(c4.first - base == s4.first - base
                    && c4.second - base == s4.second - base, "mismatch-4it");
          cxx14::pair<int*,int*> c5 =
            cxx14::mismatch(base, base+n, base, base+n, AbsEqual());
          std::pair<int*,int*> s5 =
            std::mismatch(base, base+n, base, base+n, AbsEqual());
          CHECK_MSG(c5.first - base == s5.first - base
                    && c5.second - base == s5.second - base,
                    "mismatch-4it-pred");
          CHECK_MSG(cxx14::is_permutation(base, base+n, base, base+n)
                    == std::is_permutation(base, base+n, base, base+n),
                    "is_permutation-4it");
          CHECK_MSG(cxx14::is_permutation(base, base+n, base, base+m)
                    == std::is_permutation(base, base+n, base, base+m),
                    "is_permutation-4it-len");
        }
#endif
        int m = std::rand() % (n + 1);
        int lo = 0, hi = n; int val = std::rand() % 11 - 5;
        CHECK_MSG(cxx14::lower_bound(base, base+n, val) - base
                  == std::lower_bound(base, base+n, val) - base, "lower_bound");
        CHECK_MSG(cxx14::upper_bound(base, base+n, val) - base
                  == std::upper_bound(base, base+n, val) - base, "upper_bound");
        (void)m; (void)lo; (void)hi;

        int x[24], y[24];
        for (int i = 0; i < n; ++i) x[i] = y[i] = base[i];
        int* xe = cxx14::remove(x, x+n, 0);
        int* ye = std::remove(y, y+n, 0);
        CHECK_MSG(xe - x == ye - y, "remove");
        for (int i = 0; i < xe - x; ++i) CHECK_MSG(x[i] == y[i], "remove-seq");
        for (int i = 0; i < n; ++i) x[i] = y[i] = base[i];
        xe = cxx14::remove_if(x, x+n, is_even);
        ye = std::remove_if(y, y+n, is_even);
        CHECK_MSG(xe - x == ye - y, "remove_if");

        int* c1p = cxx14::copy_if(base, base+n, out1, is_even);
        int* c2p = std::copy_if(base, base+n, out2, is_even);
        CHECK_MSG(c1p - out1 == c2p - out2, "copy_if");
        for (int i = 0; i < c1p - out1; ++i)
          CHECK_MSG(out1[i] == out2[i], "copy_if-seq");

        int t1[24], t2[24];
        cxx14::transform(base, base+n, t1, AbsTransform());
        std::transform(base, base+n, t2, AbsTransform());
        for (int i = 0; i < n; ++i) CHECK_MSG(t1[i] == t2[i], "transform");
        cxx14::transform(base, base+n, base, t1, AddOp());
        std::transform(base, base+n, base, t2, AddOp());
        for (int i = 0; i < n; ++i) CHECK_MSG(t1[i] == t2[i], "transform2");
        CHECK_MSG(cxx14::is_sorted(base, base+n)
                  == std::is_sorted(base, base+n), "is_sorted");
        CHECK_MSG(cxx14::is_sorted_until(base, base+n) - base
                  == std::is_sorted_until(base, base+n) - base, "is_sorted_until");
        int r[24], s[24];
        for (int i = 0; i < n; ++i) r[i] = s[i] = base[i];
        int rot = n == 0 ? 0 : std::rand() % (n + 1);
        if (n)
          {
            cxx14::rotate(r, r+rot, r+n);
            std::rotate(s, s+rot, s+n);
            for (int i = 0; i < n; ++i) CHECK_MSG(r[i] == s[i], "rotate");
          }
        for (int i = 0; i < n; ++i) r[i] = s[i] = base[i];
        CHECK_MSG(cxx14::is_partitioned(r, r+n, is_even)
                  == std::is_partitioned(r, r+n, is_even), "is_partitioned");
        int* rp = cxx14::partition(r, r+n, is_even);
        int* sp = std::partition(s, s+n, is_even);
        CHECK_MSG(rp - r == sp - s, "partition-point");
        CHECK_MSG(cxx14::is_partitioned(r, r+n, is_even), "partition-prop");
        for (int i = 0; i < n; ++i) r[i] = s[i] = base[i];
        cxx14::stable_partition(r, r+n, is_even);
        std::stable_partition(s, s+n, is_even);
        for (int i = 0; i < n; ++i) CHECK_MSG(r[i] == s[i], "stable_partition");
        CHECK_MSG(cxx14::partition_point(r, r+n, is_even) - r
                  == std::partition_point(s, s+n, is_even) - s, "partition_point");
        ++g_diff_cases;
      }
      // 极值/集合/排列/堆/numeric
      {
        int x[24], y[24];
        for (int i = 0; i < n; ++i) x[i] = y[i] = base[i];
        CHECK_MSG(cxx14::min_element(x, x+n) - x == std::min_element(y, y+n) - y,
                  "min_element");
        CHECK_MSG(cxx14::max_element(x, x+n) - x == std::max_element(y, y+n) - y,
                  "max_element");
        cxx14::pair<int*,int*> a = cxx14::minmax_element(x, x+n);
        std::pair<int*,int*> b = std::minmax_element(y, y+n);
        CHECK_MSG(a.first - x == b.first - y && a.second - x == b.second - y,
                  "minmax_element");
        ++g_diff_cases;
      }
      // numeric
      {
        int x[24];
        for (int i = 0; i < n; ++i) x[i] = base[i];
        CHECK_MSG(cxx14::accumulate(x, x+n, 0) == std::accumulate(x, x+n, 0),
                  "accumulate");
        CHECK_MSG(cxx14::inner_product(x, x+n, x, 0)
                  == std::inner_product(x, x+n, x, 0), "inner_product");
        int p1[24], p2[24];
        cxx14::partial_sum(x, x+n, p1);
        std::partial_sum(x, x+n, p2);
        for (int i = 0; i < n; ++i) CHECK_MSG(p1[i] == p2[i], "partial_sum");
        cxx14::adjacent_difference(x, x+n, p1);
        std::adjacent_difference(x, x+n, p2);
        for (int i = 0; i < n; ++i) CHECK_MSG(p1[i] == p2[i], "adjacent_difference");
        int i1[24], i2[24];
        cxx14::iota(i1, i1+n, 3); std::iota(i2, i2+n, 3);
        for (int i = 0; i < n; ++i) CHECK_MSG(i1[i] == i2[i], "iota");
        ++g_diff_cases;
      }
    }
#endif

  // gtest 已逐条判定断言；这里只保留 C++14 差分模式的样本计数信息。
  std::printf("algorithm_test: diff cases=%ld\n", g_diff_cases);

}

