// 跨 DSO 一致性：动态库导出的 type_info* 与主程序 typeid 比较/hash/容器键
#include "tu_shared_types.hpp"
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>
#include <typeinfo>
#include <cstdio>
#include <cstring>
#include <cstddef>
extern "C" {
const std::type_info* dso_ti_alpha(); const std::type_info* dso_ti_beta();
std::size_t dso_hash_alpha(); std::size_t dso_hash_box6();
const std::type_info* dso_ti_box6();
const char* dso_name_alpha();
int dso_host_eq(const std::type_info*, const std::type_info*);
}
int main()
{
  int fails = 0, checks = 0;
#define CK(x) do { ++checks; if (!(x)) { ++fails; std::printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
  const cxx14::type_index la(typeid(ti_hunt::alpha));
  const cxx14::type_index lb(typeid(ti_hunt::beta));
  const cxx14::type_index l6(typeid(ti_hunt::box6));
  const cxx14::type_index da(*dso_ti_alpha());
  const cxx14::type_index db(*dso_ti_beta());
  const cxx14::type_index d6(*dso_ti_box6());
  CK(da == la); CK(db == lb); CK(d6 == l6);
  CK(da.hash_code() == la.hash_code());
  CK(d6.hash_code() == l6.hash_code());
  CK(dso_hash_alpha() == la.hash_code());
  CK(dso_hash_box6() == l6.hash_code());
  CK(std::strcmp(dso_name_alpha(), la.name()) == 0);
  CK(dso_host_eq(dso_ti_alpha(), &typeid(ti_hunt::alpha)) == 1);
  cxx14::unordered_map<cxx14::type_index, int> um;
  um[da] = 1; um[la] = 2; um[db] = 3;
  CK((int)um.size() == 2 && um[la] == 2 && um[lb] == 3);
  std::printf("SUMMARY dso_main checks=%d failures=%d\n", checks, fails);
  return fails ? 1 : 0;
}
