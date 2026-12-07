// ===========================================================================
// _hunt/typeindex-bughunt/hunt_cross_tu.cpp —— 跨 TU / 混合标准 / 跨 DSO 一致性
//   主 TU 分别用 c++98 与 c++14 编译；链接同一组导出 TU（不同标准/优化档）。
// ===========================================================================
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include "tu_shared_types.hpp"

#include <typeinfo>
#include <cstddef>
#include <cstdio>
#include <cstring>

static int g_fails = 0;
static int g_checks = 0;
static void ck(bool ok, int line, const char* what)
{
  ++g_checks;
  if (!ok) { ++g_fails; std::printf("FAIL %d: %s\n", line, what); }
}
#define CK(x) ck((x), __LINE__, #x)

namespace { struct hidden_main { int v; }; }

extern "C" {
const std::type_info *tu98_ti_alpha(); const std::type_info *tu14_ti_alpha();
const std::type_info *tu98_ti_beta();  const std::type_info *tu14_ti_beta();
const std::type_info *tu98_ti_box3();  const std::type_info *tu14_ti_box3();
const std::type_info *tu98_ti_box6();  const std::type_info *tu14_ti_box6();
const std::type_info *tu98_ti_hidden(); const std::type_info *tu14_ti_hidden();
std::size_t tu98_hash_alpha(); std::size_t tu14_hash_alpha();
std::size_t tu98_hash_box6();  std::size_t tu14_hash_box6();
std::size_t tu98_hash_longname(); std::size_t tu14_hash_longname();
const char *tu98_name_alpha(); const char *tu14_name_alpha();
int tu98_host_eq(const std::type_info*, const std::type_info*);
int tu14_host_eq(const std::type_info*, const std::type_info*);
}

typedef cxx14::type_index TI;

int main()
{
  const TI local_alpha(typeid(ti_hunt::alpha));
  const TI local_beta(typeid(ti_hunt::beta));
  const TI local_box6(typeid(ti_hunt::box6));
  const TI local_long(typeid(ti_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789));
  const TI from98_alpha(*tu98_ti_alpha());
  const TI from14_alpha(*tu14_ti_alpha());

  // 1) 跨 TU 身份/name/序一致
  CK(from98_alpha == local_alpha);
  CK(from14_alpha == local_alpha);
  CK(from98_alpha == from14_alpha);
  CK(std::strcmp(from98_alpha.name(), local_alpha.name()) == 0);
  CK(std::strcmp(from14_alpha.name(), local_alpha.name()) == 0);
  CK(std::strcmp(tu98_name_alpha(), tu14_name_alpha()) == 0);
  CK(!(from98_alpha < from14_alpha) && !(from14_alpha < local_alpha));
  CK((from98_alpha < TI(*tu98_ti_beta())) == (local_alpha < local_beta));

  // 2) hash 跨 TU / 跨标准 / 跨优化档一致（TYPEINDEX-002 回归核心）
  cxx14::hash<TI> hasher;
  CK(from98_alpha.hash_code() == local_alpha.hash_code());
  CK(from14_alpha.hash_code() == local_alpha.hash_code());
  CK(from98_alpha.hash_code() == from14_alpha.hash_code());
  CK(hasher(from98_alpha) == hasher(from14_alpha));
  CK(tu98_hash_alpha() == local_alpha.hash_code());
  CK(tu14_hash_alpha() == local_alpha.hash_code());
  CK(tu98_hash_alpha() == tu14_hash_alpha());
  CK(tu98_hash_box6() == local_box6.hash_code());
  CK(tu14_hash_box6() == local_box6.hash_code());
  CK(tu98_hash_box6() == tu14_hash_box6());
  CK(tu98_hash_longname() == local_long.hash_code());
  CK(tu14_hash_longname() == local_long.hash_code());
  CK(tu98_hash_longname() == tu14_hash_longname());

  // 3) 无序/有序容器键跨 TU
  {
    cxx14::unordered_map<TI, int> um;
    um[from98_alpha] = 98;
    um[from14_alpha] = 14;
    CK((int)um.size() == 1);            // 同类型跨 TU 必须同键
    um[local_alpha] = 1;
    CK((int)um.size() == 1 && um[local_alpha] == 1);
    um[TI(*tu98_ti_beta())] = 2;
    CK((int)um.size() == 2 && um[local_beta] == 2);
    cxx14::unordered_set<TI> us;
    us.insert(from98_alpha); us.insert(from14_alpha); us.insert(local_alpha);
    CK((int)us.size() == 1);
    cxx14::set<TI> s;
    s.insert(from98_alpha); s.insert(from14_alpha); s.insert(local_alpha);
    CK((int)s.size() == 1);
    CK(s.count(local_alpha) == 1);
  }

  // 4) 内部链接类型身份：cxx14 判等必须与宿主 type_info::operator== 一致（B1 对拍）
  {
    const std::type_info* a98 = tu98_ti_hidden();
    const std::type_info* a14 = tu14_ti_hidden();
    const std::type_info* lc = &typeid(hidden_main);
    const int host98 = tu98_host_eq(a98, lc);
    const int host14 = tu14_host_eq(a14, lc);
    const int host_cross = tu98_host_eq(a98, a14);
    CK(host98 == host14);
    const int ours98 = (TI(*a98) == TI(*lc)) ? 1 : 0;
    const int ours14 = (TI(*a14) == TI(*lc)) ? 1 : 0;
    const int ours_cross = (TI(*a98) == TI(*a14)) ? 1 : 0;
    CK(ours98 == host98);
    CK(ours14 == host14);
    CK(ours_cross == host_cross);
    // hash 相等关系与 == 一致（== => 同 hash）
    if (ours98) CK(TI(*a98).hash_code() == TI(*lc).hash_code());
    if (ours_cross) CK(TI(*a98).hash_code() == TI(*a14).hash_code());
    std::printf("INFO hidden_identity host98=%d host14=%d host_cross=%d ours98=%d ours14=%d ours_cross=%d\n",
                host98, host14, host_cross, ours98, ours14, ours_cross);
  }

  // 5) 序：跨 TU before 与 type_index< 一致
  {
    const std::type_info* b98 = tu98_ti_beta();
    const std::type_info* a98 = tu98_ti_alpha();
    CK((TI(*a98) < TI(*b98)) == ((a98->before(*b98)) ? 1 : 0));
    CK((TI(*b98) < TI(*a98)) == ((b98->before(*a98)) ? 1 : 0));
  }

  std::printf("SUMMARY hunt_cross_tu checks=%d failures=%d\n", g_checks, g_fails);
  return g_fails ? 1 : 0;
}
