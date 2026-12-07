// RTTI 开启的 TU：导出 type_info* / hash / name（供 -fno-rtti TU 使用）
#include "tu_shared_types.hpp"
#include <cxx14/typeindex/typeindex.hpp>
#include <cstddef>
extern "C" {
const std::type_info* rtti_ti_alpha() { return &typeid(ti_hunt::alpha); }
const std::type_info* rtti_ti_beta()  { return &typeid(ti_hunt::beta); }
const std::type_info* rtti_ti_int()   { return &typeid(int); }
std::size_t rtti_hash_alpha() { return cxx14::type_index(typeid(ti_hunt::alpha)).hash_code(); }
const char* rtti_name_alpha() { return cxx14::type_index(typeid(ti_hunt::alpha)).name(); }
}
