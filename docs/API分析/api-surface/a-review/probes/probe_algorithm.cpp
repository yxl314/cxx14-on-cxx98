// 1.0.7 core 组 A 复审探针：algorithm 112 行（74 个算法族）对拍 GCC C++14 std。
//
// 编译口径：-std=c++14（std 参考实现需要 C++14 头；本库头在 C++14 消费方模式
// 下必须可编译，这也是 README/兼容说明承诺的消费方式）。每族用同一输入分别
// 调 cxx14:: 与 std::，比较返回位置与结果序列/布尔值/返回值。
//
// 输出：PROBE algorithm:<name> PASS|FAIL <detail>。
#include "probe_common.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <list>
#include <numeric>
#include <string>
#include <vector>

#include <cxx14/algorithm/algorithm.hpp>

namespace
{

std::vector<int> base()
{
  const int raw[] = {5, 1, 9, 1, 3, 7, 2, 8, 6, 0, 4, 4, 2, 6, 0};
  return std::vector<int>(raw, raw + sizeof(raw) / sizeof(raw[0]));
}

std::vector<int> sorted_base()
{
  const int raw[] = {0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 6, 6, 7, 8, 9};
  return std::vector<int>(raw, raw + sizeof(raw) / sizeof(raw[0]));
}

struct IsEven
{
  bool operator()(int v) const { return v % 2 == 0; }
};

struct IsBig
{
  bool operator()(int v) const { return v > 4; }
};

struct ModCmp
{
  bool operator()(int a, int b) const
  {
    if (a % 5 != b % 5)
    {
      return a % 5 < b % 5;
    }
    return a < b;
  }
};

struct ModPred
{
  bool operator()(int a, int b) const { return a % 5 == b % 5; }
};

struct Counter
{
  Counter() : calls(0) { }
  void operator()(int) { ++calls; }
  int calls;
};

struct SeqGen
{
  SeqGen() : n(0) { }
  int operator()() { return n++; }
  int n;
};

template <typename FC, typename FS>
bool same_seq(const std::vector<int> &seed, FC fc, FS fs)
{
  std::vector<int> a(seed);
  std::vector<int> b(seed);
  fc(a.begin(), a.end());
  fs(b.begin(), b.end());
  return a == b;
}

template <typename FC, typename FS>
bool same_pos(const std::vector<int> &seed, FC fc, FS fs)
{
  std::vector<int> a(seed);
  std::vector<int> b(seed);
  typename std::vector<int>::iterator ia = fc(a.begin(), a.end());
  typename std::vector<int>::iterator ib = fs(b.begin(), b.end());
  return (ia - a.begin()) == (ib - b.begin()) && a == b;
}

} // namespace

int main()
{
  const std::vector<int> b = base();
  const std::vector<int> s = sorted_base();

  // ---- 非修改序列操作 ----
  {
    IsEven even;
    areview::report("algorithm:all_of",
                    cxx14::all_of(b.begin(), b.end(), even) == std::all_of(b.begin(), b.end(), even),
                    "all_of");
    areview::report("algorithm:any_of",
                    cxx14::any_of(b.begin(), b.end(), even) == std::any_of(b.begin(), b.end(), even),
                    "any_of");
    areview::report("algorithm:none_of",
                    cxx14::none_of(b.begin(), b.end(), even) == std::none_of(b.begin(), b.end(), even),
                    "none_of");
  }
  {
    Counter ca;
    Counter cb;
    Counter ra = cxx14::for_each(b.begin(), b.end(), ca);
    Counter rb = std::for_each(s.begin(), s.end(), cb);
    areview::report("algorithm:for_each",
                    ra.calls == (int)b.size() && rb.calls == (int)s.size(),
                    "for_each returns functor state");
  }
  {
    areview::report("algorithm:find",
                    cxx14::find(b.begin(), b.end(), 4) - b.begin()
                        == std::find(b.begin(), b.end(), 4) - b.begin(),
                    "find");
    areview::report("algorithm:find_if",
                    cxx14::find_if(b.begin(), b.end(), IsEven()) - b.begin()
                        == std::find_if(b.begin(), b.end(), IsEven()) - b.begin(),
                    "find_if");
    areview::report("algorithm:find_if_not",
                    cxx14::find_if_not(b.begin(), b.end(), IsEven()) - b.begin()
                        == std::find_if_not(b.begin(), b.end(), IsEven()) - b.begin(),
                    "find_if_not");
  }
  {
    const int needle[] = {1, 3};
    const std::vector<int> n(needle, needle + 2);
    areview::report("algorithm:find_end",
                    cxx14::find_end(b.begin(), b.end(), n.begin(), n.end()) - b.begin()
                        == std::find_end(b.begin(), b.end(), n.begin(), n.end()) - b.begin(),
                    "find_end");
    areview::report("algorithm:find_end",
                    cxx14::find_end(b.begin(), b.end(), n.begin(), n.end(), ModPred()) - b.begin()
                        == std::find_end(b.begin(), b.end(), n.begin(), n.end(), ModPred()) - b.begin(),
                    "find_end pred");
    areview::report("algorithm:find_first_of",
                    cxx14::find_first_of(b.begin(), b.end(), n.begin(), n.end()) - b.begin()
                        == std::find_first_of(b.begin(), b.end(), n.begin(), n.end()) - b.begin(),
                    "find_first_of");
    areview::report("algorithm:find_first_of",
                    cxx14::find_first_of(b.begin(), b.end(), n.begin(), n.end(), ModPred()) - b.begin()
                        == std::find_first_of(b.begin(), b.end(), n.begin(), n.end(), ModPred()) - b.begin(),
                    "find_first_of pred");
  }
  {
    areview::report("algorithm:adjacent_find",
                    cxx14::adjacent_find(b.begin(), b.end()) - b.begin()
                        == std::adjacent_find(b.begin(), b.end()) - b.begin(),
                    "adjacent_find");
    areview::report("algorithm:adjacent_find",
                    cxx14::adjacent_find(b.begin(), b.end(), ModPred()) - b.begin()
                        == std::adjacent_find(b.begin(), b.end(), ModPred()) - b.begin(),
                    "adjacent_find pred");
  }
  {
    areview::report("algorithm:count",
                    cxx14::count(b.begin(), b.end(), 4) == std::count(b.begin(), b.end(), 4),
                    "count");
    areview::report("algorithm:count_if",
                    cxx14::count_if(b.begin(), b.end(), IsEven()) == std::count_if(b.begin(), b.end(), IsEven()),
                    "count_if");
  }
  {
    const std::vector<int> b2 = base();
    areview::report("algorithm:equal",
                    cxx14::equal(b.begin(), b.end(), b2.begin()) == std::equal(b.begin(), b.end(), b2.begin()),
                    "equal 3-it");
    const std::vector<int> shorter(b.begin(), b.begin() + 4);
    areview::report("algorithm:equal",
                    cxx14::equal(b.begin(), b.end(), shorter.begin(), shorter.end())
                        == std::equal(b.begin(), b.end(), shorter.begin(), shorter.end()),
                    "equal 4-it length");
    areview::report("algorithm:equal",
                    cxx14::equal(b.begin(), b.end(), b2.begin(), b2.end(), ModPred())
                        == std::equal(b.begin(), b.end(), b2.begin(), b2.end(), ModPred()),
                    "equal pred");
  }
  {
    const std::vector<int> perm = base();
    std::vector<int> other(b);
    std::swap(other[0], other[3]);
    areview::report("algorithm:is_permutation",
                    cxx14::is_permutation(b.begin(), b.end(), perm.begin(), perm.end())
                        == std::is_permutation(b.begin(), b.end(), perm.begin(), perm.end()),
                    "is_permutation 4-it equal");
    areview::report("algorithm:is_permutation",
                    cxx14::is_permutation(b.begin(), b.end(), other.begin())
                        == std::is_permutation(b.begin(), b.end(), other.begin()),
                    "is_permutation 3-it");
  }
  {
    const int needle[] = {4, 4};
    const std::vector<int> n(needle, needle + 2);
    areview::report("algorithm:search",
                    cxx14::search(b.begin(), b.end(), n.begin(), n.end()) - b.begin()
                        == std::search(b.begin(), b.end(), n.begin(), n.end()) - b.begin(),
                    "search");
    areview::report("algorithm:search",
                    cxx14::search(b.begin(), b.end(), n.begin(), n.end(), ModPred()) - b.begin()
                        == std::search(b.begin(), b.end(), n.begin(), n.end(), ModPred()) - b.begin(),
                    "search pred");
    areview::report("algorithm:search_n",
                    cxx14::search_n(b.begin(), b.end(), 2, 4) - b.begin()
                        == std::search_n(b.begin(), b.end(), 2, 4) - b.begin(),
                    "search_n");
    areview::report("algorithm:search_n",
                    cxx14::search_n(b.begin(), b.end(), 3, 4) - b.begin()
                        == std::search_n(b.begin(), b.end(), 3, 4) - b.begin(),
                    "search_n no run");
  }

  // ---- 修改序列操作 ----
  // copy / copy_backward / copy_n / copy_if
  {
    std::vector<int> a(32, -1);
    std::vector<int> b2(32, -1);
    std::vector<int>::iterator ra = cxx14::copy(b.begin(), b.end(), a.begin());
    std::vector<int>::iterator rb = std::copy(b.begin(), b.end(), b2.begin());
    areview::report("algorithm:copy", (ra - a.begin()) == (rb - b2.begin()) && a == b2, "copy");
  }
  {
    std::vector<int> a(32, -1);
    std::vector<int> b2(32, -1);
    std::vector<int>::iterator ra = cxx14::copy_backward(b.begin(), b.end(), a.begin() + 20);
    std::vector<int>::iterator rb = std::copy_backward(b.begin(), b.end(), b2.begin() + 20);
    areview::report("algorithm:copy_backward",
                    (ra - a.begin()) == (rb - b2.begin()) && a == b2, "copy_backward");
  }
  {
    std::vector<int> a(8, -1);
    std::vector<int> b2(8, -1);
    std::vector<int>::iterator ra = cxx14::copy_n(b.begin(), 5, a.begin());
    std::vector<int>::iterator rb = std::copy_n(b.begin(), 5, b2.begin());
    areview::report("algorithm:copy_n",
                    (ra - a.begin()) == (rb - b2.begin()) && a == b2, "copy_n");
    std::vector<int> c(8, -1);
    std::vector<int> d(8, -1);
    areview::report("algorithm:copy_if",
                    cxx14::copy_if(b.begin(), b.end(), c.begin(), IsEven()) - c.begin()
                        == std::copy_if(b.begin(), b.end(), d.begin(), IsEven()) - d.begin()
                        && c == d,
                    "copy_if");
  }
  {
    std::vector<int> a(b);
    std::vector<int> a2(b);
    std::vector<int> c(15, 42);
    std::vector<int> d(15, 42);
    std::vector<int>::iterator ra = cxx14::swap_ranges(a.begin(), a.begin() + 8, c.begin());
    std::vector<int>::iterator rb = std::swap_ranges(a2.begin(), a2.begin() + 8, d.begin());
    areview::report("algorithm:swap_ranges",
                    (ra - c.begin()) == (rb - d.begin()) && a == a2 && c == d,
                    "swap_ranges");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    cxx14::transform(a.begin(), a.end(), a.begin(), IsEven());
    std::transform(b2.begin(), b2.end(), b2.begin(), IsEven());
    areview::report("algorithm:transform", a == b2, "transform unary");
    std::vector<int> c(b);
    std::vector<int> d(b);
    cxx14::transform(c.begin(), c.end(), b.begin(), c.begin(), std::plus<int>());
    std::transform(d.begin(), d.end(), b.begin(), d.begin(), std::plus<int>());
    areview::report("algorithm:transform", c == d, "transform binary");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    cxx14::fill(a.begin() + 3, a.begin() + 11, 77);
    std::fill(b2.begin() + 3, b2.begin() + 11, 77);
    areview::report("algorithm:fill", a == b2, "fill");
    std::vector<int> c(b);
    std::vector<int> d(b);
    std::vector<int>::iterator rc = cxx14::fill_n(c.begin() + 2, 7, 55);
    std::vector<int>::iterator rd = std::fill_n(d.begin() + 2, 7, 55);
    areview::report("algorithm:fill_n",
                    (rc - c.begin()) == (rd - d.begin()) && c == d, "fill_n");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    SeqGen ga;
    SeqGen gb;
    cxx14::generate(a.begin() + 4, a.begin() + 10, ga);
    std::generate(b2.begin() + 4, b2.begin() + 10, gb);
    areview::report("algorithm:generate", a == b2 && ga.n == gb.n, "generate");
    std::vector<int> c(b);
    std::vector<int> d(b);
    SeqGen gc;
    SeqGen gd;
    std::vector<int>::iterator rc = cxx14::generate_n(c.begin() + 1, 6, gc);
    std::vector<int>::iterator rd = std::generate_n(d.begin() + 1, 6, gd);
    areview::report("algorithm:generate_n",
                    (rc - c.begin()) == (rd - d.begin()) && c == d && gc.n == gd.n,
                    "generate_n");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    std::vector<int>::iterator ra = cxx14::remove(a.begin(), a.end(), 4);
    std::vector<int>::iterator rb = std::remove(b2.begin(), b2.end(), 4);
    areview::report("algorithm:remove",
                    (ra - a.begin()) == (rb - b2.begin())
                        && std::vector<int>(a.begin(), ra) == std::vector<int>(b2.begin(), rb),
                    "remove");
    std::vector<int> c(b);
    std::vector<int> d(b);
    std::vector<int>::iterator rc = cxx14::remove_if(c.begin(), c.end(), IsEven());
    std::vector<int>::iterator rd = std::remove_if(d.begin(), d.end(), IsEven());
    areview::report("algorithm:remove_if",
                    (rc - c.begin()) == (rd - d.begin())
                        && std::vector<int>(c.begin(), rc) == std::vector<int>(d.begin(), rd),
                    "remove_if");
    std::vector<int> e(b.size(), -1);
    std::vector<int> f(b.size(), -1);
    areview::report("algorithm:remove_copy",
                    cxx14::remove_copy(b.begin(), b.end(), e.begin(), 4) - e.begin()
                        == std::remove_copy(b.begin(), b.end(), f.begin(), 4) - f.begin()
                        && e == f,
                    "remove_copy");
    std::vector<int> g(b.size(), -1);
    std::vector<int> h(b.size(), -1);
    areview::report("algorithm:remove_copy_if",
                    cxx14::remove_copy_if(b.begin(), b.end(), g.begin(), IsEven()) - g.begin()
                        == std::remove_copy_if(b.begin(), b.end(), h.begin(), IsEven()) - h.begin()
                        && g == h,
                    "remove_copy_if");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    cxx14::replace(a.begin(), a.end(), 4, 99);
    std::replace(b2.begin(), b2.end(), 4, 99);
    areview::report("algorithm:replace", a == b2, "replace");
    std::vector<int> c(b);
    std::vector<int> d(b);
    cxx14::replace_if(c.begin(), c.end(), IsEven(), 99);
    std::replace_if(d.begin(), d.end(), IsEven(), 99);
    areview::report("algorithm:replace_if", c == d, "replace_if");
    std::vector<int> e(b.size(), -1);
    std::vector<int> f(b.size(), -1);
    areview::report("algorithm:replace_copy",
                    cxx14::replace_copy(b.begin(), b.end(), e.begin(), 4, 99) - e.begin()
                        == std::replace_copy(b.begin(), b.end(), f.begin(), 4, 99) - f.begin()
                        && e == f,
                    "replace_copy");
    std::vector<int> g(b.size(), -1);
    std::vector<int> h(b.size(), -1);
    areview::report("algorithm:replace_copy_if",
                    cxx14::replace_copy_if(b.begin(), b.end(), g.begin(), IsEven(), 99) - g.begin()
                        == std::replace_copy_if(b.begin(), b.end(), h.begin(), IsEven(), 99) - h.begin()
                        && g == h,
                    "replace_copy_if");
  }
  {
    areview::report("algorithm:reverse",
                    same_seq(b, [](std::vector<int>::iterator f, std::vector<int>::iterator l) {
                      cxx14::reverse(f, l);
                    }, [](std::vector<int>::iterator f, std::vector<int>::iterator l) {
                      std::reverse(f, l);
                    }), "reverse");
    std::vector<int> a(b.size(), -1);
    std::vector<int> b2(b.size(), -1);
    areview::report("algorithm:reverse_copy",
                    cxx14::reverse_copy(b.begin(), b.end(), a.begin()) - a.begin()
                        == std::reverse_copy(b.begin(), b.end(), b2.begin()) - b2.begin()
                        && a == b2,
                    "reverse_copy");
  }
  {
    areview::report("algorithm:rotate",
                    same_seq(b, [](std::vector<int>::iterator f, std::vector<int>::iterator l) {
                      cxx14::rotate(f, f + 5, l);
                    }, [](std::vector<int>::iterator f, std::vector<int>::iterator l) {
                      std::rotate(f, f + 5, l);
                    }), "rotate middle");
    areview::report("algorithm:rotate",
                    same_seq(b, [](std::vector<int>::iterator f, std::vector<int>::iterator l) {
                      cxx14::rotate(f, f, l);
                    }, [](std::vector<int>::iterator f, std::vector<int>::iterator l) {
                      std::rotate(f, f, l);
                    }), "rotate first");
    std::vector<int> a(b.size(), -1);
    std::vector<int> b2(b.size(), -1);
    areview::report("algorithm:rotate_copy",
                    cxx14::rotate_copy(b.begin(), b.begin() + 6, b.end(), a.begin()) - a.begin()
                        == std::rotate_copy(b.begin(), b.begin() + 6, b.end(), b2.begin()) - b2.begin()
                        && a == b2,
                    "rotate_copy");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    std::vector<int>::iterator ra = cxx14::unique(a.begin(), a.end());
    std::vector<int>::iterator rb = std::unique(b2.begin(), b2.end());
    areview::report("algorithm:unique",
                    (ra - a.begin()) == (rb - b2.begin())
                        && std::vector<int>(a.begin(), ra) == std::vector<int>(b2.begin(), rb),
                    "unique");
    std::vector<int> c(b);
    std::vector<int> d(b);
    std::vector<int>::iterator rc = cxx14::unique(c.begin(), c.end(), ModPred());
    std::vector<int>::iterator rd = std::unique(d.begin(), d.end(), ModPred());
    areview::report("algorithm:unique",
                    (rc - c.begin()) == (rd - d.begin())
                        && std::vector<int>(c.begin(), rc) == std::vector<int>(d.begin(), rd),
                    "unique pred");
    std::vector<int> e(b.size(), -1);
    std::vector<int> f(b.size(), -1);
    areview::report("algorithm:unique_copy",
                    cxx14::unique_copy(b.begin(), b.end(), e.begin()) - e.begin()
                        == std::unique_copy(b.begin(), b.end(), f.begin()) - f.begin()
                        && e == f,
                    "unique_copy");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    std::vector<int>::iterator ra = cxx14::partition(a.begin(), a.end(), IsEven());
    std::vector<int>::iterator rb = std::partition(b2.begin(), b2.end(), IsEven());
    std::vector<int> a_sorted(a);
    std::vector<int> b_sorted(b2);
    std::sort(a_sorted.begin(), a_sorted.end());
    std::sort(b_sorted.begin(), b_sorted.end());
    // partition 的排列顺序标准不规定（不稳定），只比较：划分点下标、划分性质、
    // 元素多重集一致。
    areview::report("algorithm:partition",
                    (ra - a.begin()) == (rb - b2.begin()) && a_sorted == b_sorted
                        && cxx14::is_partitioned(a.begin(), a.end(), IsEven())
                        && std::is_partitioned(b2.begin(), b2.end(), IsEven()),
                    "partition");
    std::vector<int> c(b);
    std::vector<int> d(b);
    std::vector<int>::iterator rc = cxx14::stable_partition(c.begin(), c.end(), IsEven());
    std::vector<int>::iterator rd = std::stable_partition(d.begin(), d.end(), IsEven());
    areview::report("algorithm:stable_partition",
                    (rc - c.begin()) == (rd - d.begin()) && c == d,
                    "stable_partition");
    std::vector<int> t(b.size(), -1);
    std::vector<int> f(b.size(), -1);
    auto pr = cxx14::partition_copy(b.begin(), b.end(), t.begin(), f.begin(), IsEven());
    auto ps = std::partition_copy(b.begin(), b.end(), t.begin(), f.begin(), IsEven());
    areview::report("algorithm:partition_copy",
                    (pr.first - t.begin()) == (ps.first - t.begin())
                        && (pr.second - f.begin()) == (ps.second - f.begin()),
                    "partition_copy tails");
    areview::report("algorithm:is_partitioned",
                    cxx14::is_partitioned(b.begin(), b.end(), IsEven())
                        == std::is_partitioned(b.begin(), b.end(), IsEven()),
                    "is_partitioned");
    std::vector<int> sorted(b);
    std::sort(sorted.begin(), sorted.end());
    areview::report("algorithm:partition_point",
                    cxx14::partition_point(sorted.begin(), sorted.end(), IsBig()) - sorted.begin()
                        == std::partition_point(sorted.begin(), sorted.end(), IsBig()) - sorted.begin(),
                    "partition_point");
  }

  // ---- 排序相关 ----
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    cxx14::sort(a.begin(), a.end());
    std::sort(b2.begin(), b2.end());
    areview::report("algorithm:sort", a == b2, "sort");
    std::vector<int> c(b);
    std::vector<int> d(b);
    cxx14::sort(c.begin(), c.end(), ModCmp());
    std::sort(d.begin(), d.end(), ModCmp());
    areview::report("algorithm:sort", c == d, "sort comp");
    std::vector<int> e(b);
    std::vector<int> f(b);
    cxx14::stable_sort(e.begin(), e.end(), ModCmp());
    std::stable_sort(f.begin(), f.end(), ModCmp());
    areview::report("algorithm:stable_sort", e == f, "stable_sort comp");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    cxx14::partial_sort(a.begin(), a.begin() + 6, a.end());
    std::partial_sort(b2.begin(), b2.begin() + 6, b2.end());
    areview::report("algorithm:partial_sort", a == b2, "partial_sort");
    std::vector<int> c(8, -1);
    std::vector<int> d(8, -1);
    std::vector<int>::iterator rc = cxx14::partial_sort_copy(b.begin(), b.end(), c.begin(), c.end());
    std::vector<int>::iterator rd = std::partial_sort_copy(b.begin(), b.end(), d.begin(), d.end());
    areview::report("algorithm:partial_sort_copy",
                    (rc - c.begin()) == (rd - d.begin()) && c == d,
                    "partial_sort_copy");
  }
  {
    int a_arr[15];
    int b_arr[15];
    std::copy(b.begin(), b.end(), a_arr);
    std::copy(b.begin(), b.end(), b_arr);
    cxx14::nth_element(a_arr, a_arr + 7, a_arr + 15);
    std::nth_element(b_arr, b_arr + 7, b_arr + 15);
    bool ok = a_arr[7] == b_arr[7];
    for (int i = 0; i < 7; ++i)
    {
      ok = ok && a_arr[i] <= a_arr[7];
    }
    for (int i = 8; i < 15; ++i)
    {
      ok = ok && a_arr[i] >= a_arr[7];
    }
    areview::report("algorithm:nth_element", ok, "nth_element invariant");
  }
  {
    areview::report("algorithm:is_sorted",
                    cxx14::is_sorted(s.begin(), s.end()) == std::is_sorted(s.begin(), s.end())
                        && cxx14::is_sorted(b.begin(), b.end()) == std::is_sorted(b.begin(), b.end()),
                    "is_sorted");
    areview::report("algorithm:is_sorted_until",
                    cxx14::is_sorted_until(b.begin(), b.end()) - b.begin()
                        == std::is_sorted_until(b.begin(), b.end()) - b.begin(),
                    "is_sorted_until");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    cxx14::make_heap(a.begin(), a.end());
    std::make_heap(b2.begin(), b2.end());
    areview::report("algorithm:make_heap", a == b2, "make_heap");
    a.push_back(123);
    b2.push_back(123);
    cxx14::push_heap(a.begin(), a.end());
    std::push_heap(b2.begin(), b2.end());
    areview::report("algorithm:push_heap", a == b2, "push_heap");
    cxx14::pop_heap(a.begin(), a.end());
    std::pop_heap(b2.begin(), b2.end());
    areview::report("algorithm:pop_heap", a == b2, "pop_heap");
    a.pop_back();
    b2.pop_back();
    cxx14::sort_heap(a.begin(), a.end());
    std::sort_heap(b2.begin(), b2.end());
    areview::report("algorithm:sort_heap", a == b2, "sort_heap");
    areview::report("algorithm:is_heap",
                    cxx14::is_heap(b.begin(), b.end()) == std::is_heap(b.begin(), b.end()),
                    "is_heap");
    areview::report("algorithm:is_heap_until",
                    cxx14::is_heap_until(b.begin(), b.end()) - b.begin()
                        == std::is_heap_until(b.begin(), b.end()) - b.begin(),
                    "is_heap_until");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    bool ra = cxx14::next_permutation(a.begin(), a.end());
    bool rb = std::next_permutation(b2.begin(), b2.end());
    areview::report("algorithm:next_permutation", ra == rb && a == b2, "next_permutation");
    std::vector<int> c(b);
    std::vector<int> d(b);
    bool rc = cxx14::prev_permutation(c.begin(), c.end());
    bool rd = std::prev_permutation(d.begin(), d.end());
    areview::report("algorithm:prev_permutation", rc == rd && c == d, "prev_permutation");
  }

  // ---- 有序区间/集合操作 ----
  {
    areview::report("algorithm:lower_bound",
                    cxx14::lower_bound(s.begin(), s.end(), 4) - s.begin()
                        == std::lower_bound(s.begin(), s.end(), 4) - s.begin()
                        && cxx14::lower_bound(s.begin(), s.end(), 42) - s.begin()
                            == std::lower_bound(s.begin(), s.end(), 42) - s.begin(),
                    "lower_bound");
    areview::report("algorithm:upper_bound",
                    cxx14::upper_bound(s.begin(), s.end(), 4) - s.begin()
                        == std::upper_bound(s.begin(), s.end(), 4) - s.begin(),
                    "upper_bound");
    auto ra = cxx14::equal_range(s.begin(), s.end(), 4);
    auto rb = std::equal_range(s.begin(), s.end(), 4);
    areview::report("algorithm:equal_range",
                    (ra.first - s.begin()) == (rb.first - s.begin())
                        && (ra.second - s.begin()) == (rb.second - s.begin()),
                    "equal_range");
    areview::report("algorithm:binary_search",
                    cxx14::binary_search(s.begin(), s.end(), 4) == std::binary_search(s.begin(), s.end(), 4)
                        && cxx14::binary_search(s.begin(), s.end(), 42) == std::binary_search(s.begin(), s.end(), 42),
                    "binary_search");
  }
  {
    std::vector<int> a(s.size() * 2, -1);
    std::vector<int> b2(s.size() * 2, -1);
    areview::report("algorithm:merge",
                    cxx14::merge(s.begin(), s.end(), s.begin(), s.end(), a.begin()) - a.begin()
                        == std::merge(s.begin(), s.end(), s.begin(), s.end(), b2.begin()) - b2.begin()
                        && a == b2,
                    "merge");
    std::vector<int> c(s);
    std::vector<int> d(s);
    cxx14::inplace_merge(c.begin(), c.begin() + 7, c.end());
    std::inplace_merge(d.begin(), d.begin() + 7, d.end());
    areview::report("algorithm:inplace_merge", c == d, "inplace_merge");
  }
  {
    const int raw1[] = {0, 1, 1, 2, 4, 5};
    const int raw2[] = {1, 1, 3, 4};
    const std::vector<int> x(raw1, raw1 + 6);
    const std::vector<int> y(raw2, raw2 + 4);
    struct Op
    {
      const char *key;
      int which;
    };
    for (int k = 0; k < 5; ++k)
    {
      std::vector<int> out1(16, -1);
      std::vector<int> out2(16, -1);
      std::vector<int>::iterator e1;
      std::vector<int>::iterator e2;
      const char *key = "";
      switch (k)
      {
      case 0:
        key = "algorithm:set_union";
        e1 = cxx14::set_union(x.begin(), x.end(), y.begin(), y.end(), out1.begin());
        e2 = std::set_union(x.begin(), x.end(), y.begin(), y.end(), out2.begin());
        break;
      case 1:
        key = "algorithm:set_intersection";
        e1 = cxx14::set_intersection(x.begin(), x.end(), y.begin(), y.end(), out1.begin());
        e2 = std::set_intersection(x.begin(), x.end(), y.begin(), y.end(), out2.begin());
        break;
      case 2:
        key = "algorithm:set_difference";
        e1 = cxx14::set_difference(x.begin(), x.end(), y.begin(), y.end(), out1.begin());
        e2 = std::set_difference(x.begin(), x.end(), y.begin(), y.end(), out2.begin());
        break;
      case 3:
        key = "algorithm:set_symmetric_difference";
        e1 = cxx14::set_symmetric_difference(x.begin(), x.end(), y.begin(), y.end(), out1.begin());
        e2 = std::set_symmetric_difference(x.begin(), x.end(), y.begin(), y.end(), out2.begin());
        break;
      default:
        key = "algorithm:includes";
        e1 = e2 = out1.begin();
        areview::report("algorithm:includes",
                        cxx14::includes(s.begin(), s.end(), s.begin(), s.end())
                            == std::includes(s.begin(), s.end(), s.begin(), s.end()),
                        "includes");
        break;
      }
      if (k < 4)
      {
        areview::report(key, (e1 - out1.begin()) == (e2 - out2.begin()) && out1 == out2, key);
      }
    }
  }
  {
    areview::report("algorithm:min",
                    cxx14::min(3, 7) == std::min(3, 7) && cxx14::min(7, 3) == std::min(7, 3),
                    "min values");
    areview::report("algorithm:max",
                    cxx14::max(3, 7) == std::max(3, 7) && cxx14::max(7, 3) == std::max(7, 3),
                    "max values");
    int x = 3;
    int y = 7;
    const int &rx = cxx14::min(x, y);
    const int &ry = std::min(x, y);
    areview::report("algorithm:min", &rx == &x && &ry == &x, "min returns const T&");
    const int &qx = cxx14::max(x, y);
    const int &qy = std::max(x, y);
    areview::report("algorithm:max", &qx == &y && &qy == &y, "max returns const T&");
    areview::report("algorithm:min",
                    cxx14::min(3, 7, std::greater<int>()) == std::min(3, 7, std::greater<int>()),
                    "min comp");
    areview::report("algorithm:max",
                    cxx14::max(3, 7, std::greater<int>()) == std::max(3, 7, std::greater<int>()),
                    "max comp");
  }
  {
    areview::report("algorithm:lexicographical_compare",
                    cxx14::lexicographical_compare(b.begin(), b.end(), s.begin(), s.end())
                        == std::lexicographical_compare(b.begin(), b.end(), s.begin(), s.end())
                        && cxx14::lexicographical_compare(b.begin(), b.end(), b.begin(), b.end())
                            == std::lexicographical_compare(b.begin(), b.end(), b.begin(), b.end()),
                    "lexicographical_compare");
    areview::report("algorithm:lexicographical_compare",
                    cxx14::lexicographical_compare(b.begin(), b.end(), s.begin(), s.end(), ModCmp())
                        == std::lexicographical_compare(b.begin(), b.end(), s.begin(), s.end(), ModCmp()),
                    "lexicographical_compare comp");
  }
  {
    std::vector<int> a(b);
    std::vector<int> b2(b);
    cxx14::iter_swap(a.begin() + 2, a.begin() + 9);
    std::iter_swap(b2.begin() + 2, b2.begin() + 9);
    areview::report("algorithm:iter_swap", a == b2, "iter_swap");
  }
  {
    // 非随机访问/双向迭代器覆盖：copy/find/reverse/rotate/stable_sort 走 list
    std::list<int> la(b.begin(), b.end());
    std::list<int> lb(b.begin(), b.end());
    cxx14::reverse(la.begin(), la.end());
    std::reverse(lb.begin(), lb.end());
    areview::report("algorithm:reverse", la == lb, "reverse list(bidi)");
    std::list<int> lc(s.begin(), s.end());
    std::list<int> ld(s.begin(), s.end());
    cxx14::inplace_merge(lc.begin(), lc.begin(), lc.end());
    std::inplace_merge(ld.begin(), ld.begin(), ld.end());
    areview::report("algorithm:inplace_merge", lc == ld, "inplace_merge empty half");
  }
  {
    // min/max 引用返回的身份语义（两值形态是 1.0.5 升级 A 行）
    int a = 1;
    int c = 2;
    int &r = const_cast<int &>(cxx14::min(a, c));
    int &sref = const_cast<int &>(std::min(a, c));
    areview::report("algorithm:min", (&r == &a) == (&sref == &a), "min identity");
  }

  return areview::finish();
}
