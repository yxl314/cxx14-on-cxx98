// -fno-rtti 编译的主 TU：不写 typeid，仅用 RTTI TU 导出的 type_info* 构造/比较/hash
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>
#include <typeinfo>
#include <cstdio>
#include <cstring>
#include <cstddef>

static int g_fails = 0, g_checks = 0;
static void ck(bool ok, int line, const char* what) { ++g_checks; if (!ok) { ++g_fails; std::printf("FAIL %d: %s\n", line, what); } }
#define CK(x) ck((x), __LINE__, #x)

extern "C" {
const std::type_info* rtti_ti_alpha();
const std::type_info* rtti_ti_beta();
const std::type_info* rtti_ti_int();
std::size_t rtti_hash_alpha();
const char* rtti_name_alpha();
}

int main()
{
  cxx14::type_index a(*rtti_ti_alpha());
  cxx14::type_index a2(*rtti_ti_alpha());
  cxx14::type_index b(*rtti_ti_beta());
  cxx14::type_index i(*rtti_ti_int());
  CK(a == a2 && !(a != a2));
  CK(a != b && a != i && b != i);
  CK(a.hash_code() == a2.hash_code());
  CK(a.hash_code() == rtti_hash_alpha());
  CK(std::strcmp(a.name(), rtti_name_alpha()) == 0);
  CK(cxx14::hash<cxx14::type_index>()(a) == a.hash_code());
  // 容器键（-fno-rtti 无碍）
  cxx14::unordered_map<cxx14::type_index, int> um;
  um[a] = 1; um[b] = 2; um[i] = 3;
  CK((int)um.size() == 3 && um[a] == 1 && um[b] == 2 && um[i] == 3);
  cxx14::set<cxx14::type_index> s;
  s.insert(a); s.insert(b); s.insert(i);
  CK((int)s.size() == 3);
  (void)a2;
  std::printf("SUMMARY fno_rtti_main checks=%d failures=%d\n", g_checks, g_fails);
  return g_fails ? 1 : 0;
}
