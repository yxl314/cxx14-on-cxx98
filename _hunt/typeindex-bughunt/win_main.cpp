// MSVC 主 TU：跨 TU 相等/hash/name/序 + 容器键 + std::type_index 不变量对照
#include "tu_shared_types.hpp"
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>
#include <typeindex>
#include <typeinfo>
#include <cstdio>
#include <cstring>
#include <cstddef>

static int g_fails = 0, g_checks = 0;
static void ck(bool ok, int line) { ++g_checks; if (!ok) { ++g_fails; std::printf("FAIL %d\n", line); } }
#define CK(x) ck((x), __LINE__)

extern "C" {
const std::type_info* wt_ti_alpha(); const std::type_info* wt_ti_beta();
const std::type_info* wt_ti_box6(); const std::type_info* wt_ti_longname();
std::size_t wt_hash_alpha(); std::size_t wt_hash_box6();
const char* wt_name_alpha(); int wt_host_eq(const std::type_info*, const std::type_info*);
}

int main()
{
  const cxx14::type_index la(typeid(ti_hunt::alpha));
  const cxx14::type_index lb(typeid(ti_hunt::beta));
  const cxx14::type_index l6(typeid(ti_hunt::box6));
  const cxx14::type_index ll(typeid(ti_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789));
  const cxx14::type_index wa(*wt_ti_alpha());
  const cxx14::type_index wb(*wt_ti_beta());
  const cxx14::type_index w6(*wt_ti_box6());
  const cxx14::type_index wl(*wt_ti_longname());

  CK(wa == la); CK(wb == lb); CK(w6 == l6); CK(wl == ll);
  CK(wa.hash_code() == la.hash_code());
  CK(w6.hash_code() == l6.hash_code());
  CK(wl.hash_code() == ll.hash_code());
  CK(wa.hash_code() == wt_hash_alpha());
  CK(w6.hash_code() == wt_hash_box6());
  CK(std::strcmp(wa.name(), la.name()) == 0);
  CK(std::strcmp(wt_name_alpha(), la.name()) == 0);
  CK(!(wa < la) && !(la < wa));
  CK((wa < wb) == (la < lb));
  CK(wt_host_eq(wt_ti_alpha(), &typeid(ti_hunt::alpha)) == 1);

  cxx14::unordered_map<cxx14::type_index, int> um;
  um[wa] = 1; um[wb] = 2; um[la] = 3;
  CK((int)um.size() == 2 && um[la] == 3 && um[lb] == 2);
  cxx14::set<cxx14::type_index> s;
  s.insert(wa); s.insert(wb); s.insert(la); s.insert(lb);
  CK((int)s.size() == 2);

  // 与 host std::type_index 的不变量对照（hash 数值不同是 B2 已知边界）
  std::type_index sa(typeid(ti_hunt::alpha));
  std::type_index sb(typeid(ti_hunt::beta));
  std::type_index swa(*wt_ti_alpha());
  CK(sa == swa);
  CK((sa == sb) == (la == lb));
  CK((sa < sb) == (la < lb));
  CK(std::strcmp(sa.name(), la.name()) == 0);
  CK(sa.hash_code() == swa.hash_code());
  std::printf("INFO msvc std_hash_alpha=%llu cxx14_hash_alpha=%llu (B2 numeric differs allowed)\n",
              (unsigned long long)sa.hash_code(), (unsigned long long)la.hash_code());
  std::printf("INFO sizeof_type_index cxx14=%d std=%d ptr=%d\n",
              (int)sizeof(cxx14::type_index), (int)sizeof(std::type_index), (int)sizeof(void*));
  std::printf("SUMMARY win_typeindex checks=%d failures=%d\n", g_checks, g_fails);
  return g_fails ? 1 : 0;
}
