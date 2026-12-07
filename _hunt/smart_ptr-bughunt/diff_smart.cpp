// C++14 双标准差分：同体逻辑分别用 cxx14:: 与 std:: 跑，对比可观察结果。
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

struct Obs
{
  int use_counts[12];
  int deleter_calls;
  int make_shared_ctor;
  int weak_live_before;
  int weak_live_after;
  int weak_null_after;
  int alias_same_ptr;
  int alias_owner_same;
  int cast_static_ok;
  int cast_dynamic_ok;
  int cast_const_ok;
  int owner_less_self;
  int owner_less_diff;
  int cmp_eq;
  int uniq_release;
  int uniq_reset_delete;
  int uniq_array_delete;
  int atomic_load_ok;
  int atomic_store_ok;
  int atomic_exchange_ok;
  int atomic_cas_ok;
  int atomic_cas_false_update;
  int get_deleter_ok;
  int esft_ok;
  int shared_from_unique_ok;
};

static int g_deleter_calls = 0;
static int g_ctor_calls = 0;
static int g_arr_dtor = 0;

#define CT cxx14
#define FN run_cxx14
#include "diff_case_body.inc"
#undef CT
#undef FN

#define CT std
#define FN run_std
#include "diff_case_body.inc"
#undef CT
#undef FN

static void cmp_int(int a, int b, const char* name, int& fails)
{
  if (a != b) { ++fails; std::printf("DIFF %s: cxx14=%d std=%d\n", name, a, b); }
}

int main()
{
  Obs a, b;
  std::memset(&a, 0, sizeof(a));
  std::memset(&b, 0, sizeof(b));
  run_cxx14(a);
  run_std(b);
  int fails = 0;
  for (int i = 0; i < 12; ++i)
  {
    char buf[32];
    std::sprintf(buf, "use_counts[%d]", i);
    cmp_int(a.use_counts[i], b.use_counts[i], buf, fails);
  }
  cmp_int(a.deleter_calls, b.deleter_calls, "deleter_calls", fails);
  cmp_int(a.make_shared_ctor, b.make_shared_ctor, "make_shared_ctor", fails);
  cmp_int(a.weak_live_before, b.weak_live_before, "weak_live_before", fails);
  cmp_int(a.weak_live_after, b.weak_live_after, "weak_live_after", fails);
  cmp_int(a.weak_null_after, b.weak_null_after, "weak_null_after", fails);
  cmp_int(a.alias_same_ptr, b.alias_same_ptr, "alias_same_ptr", fails);
  cmp_int(a.alias_owner_same, b.alias_owner_same, "alias_owner_same", fails);
  cmp_int(a.cast_static_ok, b.cast_static_ok, "cast_static_ok", fails);
  cmp_int(a.cast_dynamic_ok, b.cast_dynamic_ok, "cast_dynamic_ok", fails);
  cmp_int(a.cast_const_ok, b.cast_const_ok, "cast_const_ok", fails);
  cmp_int(a.owner_less_self, b.owner_less_self, "owner_less_self", fails);
  cmp_int(a.owner_less_diff, b.owner_less_diff, "owner_less_diff", fails);
  cmp_int(a.cmp_eq, b.cmp_eq, "cmp_eq", fails);
  cmp_int(a.uniq_release, b.uniq_release, "uniq_release", fails);
  cmp_int(a.uniq_reset_delete, b.uniq_reset_delete, "uniq_reset_delete", fails);
  cmp_int(a.uniq_array_delete, b.uniq_array_delete, "uniq_array_delete", fails);
  cmp_int(a.atomic_load_ok, b.atomic_load_ok, "atomic_load_ok", fails);
  cmp_int(a.atomic_store_ok, b.atomic_store_ok, "atomic_store_ok", fails);
  cmp_int(a.atomic_exchange_ok, b.atomic_exchange_ok, "atomic_exchange_ok", fails);
  cmp_int(a.atomic_cas_ok, b.atomic_cas_ok, "atomic_cas_ok", fails);
  cmp_int(a.atomic_cas_false_update, b.atomic_cas_false_update, "atomic_cas_false_update", fails);
  cmp_int(a.get_deleter_ok, b.get_deleter_ok, "get_deleter_ok", fails);
  cmp_int(a.esft_ok, b.esft_ok, "esft_ok", fails);
  cmp_int(a.shared_from_unique_ok, b.shared_from_unique_ok, "shared_from_unique_ok", fails);
  std::printf("SUMMARY diff_smart failures=%d\n", fails);
  return fails == 0 ? 0 : 1;
}
