// MSVC /GR- TU：仅使用 RTTI TU 导出的 type_info*（不写 typeid）
#include <cxx14/typeindex/typeindex.hpp>
#include <typeinfo>
#include <cstdio>
#include <cstring>
#include <cstddef>
extern "C" {
const std::type_info* wt_ti_alpha(); const std::type_info* wt_ti_beta();
std::size_t wt_hash_alpha(); const char* wt_name_alpha();
}
int main()
{
  int fails = 0;
  cxx14::type_index a(*wt_ti_alpha());
  cxx14::type_index a2(*wt_ti_alpha());
  cxx14::type_index b(*wt_ti_beta());
  if (!(a == a2) || a == b) ++fails;
  if (a.hash_code() != a2.hash_code() || a.hash_code() != wt_hash_alpha()) ++fails;
  if (std::strcmp(a.name(), wt_name_alpha()) != 0) ++fails;
  std::printf("SUMMARY win_nortti failures=%d\n", fails);
  return fails ? 1 : 0;
}
