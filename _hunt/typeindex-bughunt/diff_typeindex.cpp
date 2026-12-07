// C++14 双标准差分：同一用例体分别用 cxx14:: 与 std:: 求值，逐字段比较。
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>
#include <typeindex>
#include <typeinfo>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <set>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <cstddef>

#include "tu_shared_types.hpp"

#define CT cxx14
#define FN run_cxx14
#define OBS ObsA
#define TIS tisA
#include "diff_body.inc"
#undef CT
#undef FN
#undef OBS
#undef TIS

#define CT std
#define FN run_std
#define OBS ObsB
#define TIS tisB
#include "diff_body.inc"
#undef CT
#undef FN
#undef OBS
#undef TIS

static int cmp_int(int a, int b, const char* name, int& fails)
{
  if (a != b) { ++fails; std::printf("DIFF %s: cxx14=%d std=%d\n", name, a, b); }
  return 0;
}
static int cmp_ull(unsigned long long a, unsigned long long b, const char* name, int& fails)
{
  if (a != b) { ++fails; std::printf("DIFF %s: cxx14=%llu std=%llu\n", name, a, b); }
  return 0;
}

int main()
{
  ObsA a;
  ObsB b;
  run_cxx14(a);
  run_std(b);
  int fails = 0;
  for (int i = 0; i < TI_N; ++i)
    for (int j = 0; j < TI_N; ++j)
    {
      char buf[48];
      std::sprintf(buf, "eq[%d][%d]", i, j); cmp_int(a.eq[i][j], b.eq[i][j], buf, fails);
      std::sprintf(buf, "lt[%d][%d]", i, j); cmp_int(a.lt[i][j], b.lt[i][j], buf, fails);
      std::sprintf(buf, "le[%d][%d]", i, j); cmp_int(a.le[i][j], b.le[i][j], buf, fails);
    }
  for (int i = 0; i < TI_N; ++i)
  {
    char buf[32];
    std::sprintf(buf, "rank[%d]", i); cmp_int(a.rank[i], b.rank[i], buf, fails);
    std::sprintf(buf, "order[%d]", i); cmp_int(a.order[i], b.order[i], buf, fails);
  }
  cmp_int(a.name_ok, b.name_ok, "name_ok", fails);
  cmp_int(a.name_ok, 1, "name_ok_self", fails);
  cmp_int(a.copy_ok, b.copy_ok, "copy_ok", fails);
  cmp_int(a.copy_ok, 1, "copy_ok_self", fails);
  cmp_int(a.hash_eq_violations, 0, "cxx14 hash_eq_violations", fails);
  cmp_int(b.hash_eq_violations, 0, "std hash_eq_violations", fails);
  cmp_int(a.functor_violations, 0, "cxx14 functor_violations", fails);
  cmp_int(b.functor_violations, 0, "std functor_violations", fails);
  cmp_int(a.unordered_failures, 0, "cxx14 unordered_failures", fails);
  cmp_int(b.unordered_failures, 0, "std unordered_failures", fails);
  cmp_int(a.set_failures, 0, "cxx14 set_failures", fails);
  cmp_int(b.set_failures, 0, "std set_failures", fails);
  cmp_int(a.sorted_failures, 0, "cxx14 sorted_failures", fails);
  cmp_int(b.sorted_failures, 0, "std sorted_failures", fails);
  cmp_int(a.sizeof_ti, b.sizeof_ti, "sizeof(type_index)", fails);
  std::printf("INFO distinct_hash_collisions cxx14=%d std=%d\n", a.distinct_hash_collisions, b.distinct_hash_collisions);
  // B2 已知边界：hash_code 具体数值不同（不比较数值作为失败项，只统计）
  int numeric_diffs = 0;
  for (int i = 0; i < TI_N; ++i) if (a.hash_vals[i] != b.hash_vals[i]) ++numeric_diffs;
  (void)cmp_ull;
  std::printf("INFO hash_numeric_diff_types=%d/%d (B2 已知边界，允许)\n", numeric_diffs, TI_N);
  std::printf("SUMMARY diff_typeindex failures=%d\n", fails);
  return fails ? 1 : 0;
}
