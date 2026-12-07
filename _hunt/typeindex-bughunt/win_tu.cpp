// MSVC 第二 TU：导出 type_info* / hash / name（跨 TU 一致性 + RTTI 名称差异）
#include "tu_shared_types.hpp"
#include <cxx14/typeindex/typeindex.hpp>
#include <typeinfo>
#include <cstddef>
extern "C" {
const std::type_info* wt_ti_alpha() { return &typeid(ti_hunt::alpha); }
const std::type_info* wt_ti_beta()  { return &typeid(ti_hunt::beta); }
const std::type_info* wt_ti_box6()  { return &typeid(ti_hunt::box6); }
const std::type_info* wt_ti_longname() { return &typeid(ti_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789); }
std::size_t wt_hash_alpha() { return cxx14::type_index(typeid(ti_hunt::alpha)).hash_code(); }
std::size_t wt_hash_box6()  { return cxx14::type_index(typeid(ti_hunt::box6)).hash_code(); }
const char* wt_name_alpha() { return cxx14::type_index(typeid(ti_hunt::alpha)).name(); }
int wt_host_eq(const std::type_info* a, const std::type_info* b) { return (*a == *b) ? 1 : 0; }
}
