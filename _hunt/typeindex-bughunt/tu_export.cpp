// typeindex 跨 TU 导出（标准/优化档由编译命令决定；TI_TU 前缀避免符号冲突）
#include "tu_shared_types.hpp"
#include <cxx14/typeindex/typeindex.hpp>
#include <cstddef>

#ifndef TI_TU
# define TI_TU tu
#endif
#define TI_CAT_(a, b) a##_##b
#define TI_CAT(a, b) TI_CAT_(a, b)
#define TI_FN(name) TI_CAT(TI_TU, name)

namespace { struct hidden_local { int v; }; }

#if defined(TI_EXPORT_VIS)
# define TI_VIS __attribute__((visibility("default")))
#else
# define TI_VIS
#endif

extern "C" {

TI_VIS const std::type_info *TI_FN(ti_alpha)() { return &typeid(ti_hunt::alpha); }
TI_VIS const std::type_info *TI_FN(ti_beta)() { return &typeid(ti_hunt::beta); }
TI_VIS const std::type_info *TI_FN(ti_box3)() { return &typeid(ti_hunt::box3); }
TI_VIS const std::type_info *TI_FN(ti_box6)() { return &typeid(ti_hunt::box6); }
TI_VIS const std::type_info *TI_FN(ti_color)() { return &typeid(ti_hunt::color); }
TI_VIS const std::type_info *TI_FN(ti_number)() { return &typeid(ti_hunt::number); }
TI_VIS const std::type_info *TI_FN(ti_inner)() { return &typeid(ti_hunt::outer::inner); }
TI_VIS const std::type_info *TI_FN(ti_longname)() { return &typeid(ti_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789); }
TI_VIS const std::type_info *TI_FN(ti_hidden)() { return &typeid(hidden_local); }

TI_VIS std::size_t TI_FN(hash_alpha)() { return cxx14::type_index(typeid(ti_hunt::alpha)).hash_code(); }
TI_VIS std::size_t TI_FN(hash_box6)() { return cxx14::type_index(typeid(ti_hunt::box6)).hash_code(); }
TI_VIS std::size_t TI_FN(hash_longname)() { return cxx14::type_index(typeid(ti_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789)).hash_code(); }
TI_VIS const char *TI_FN(name_alpha)() { return cxx14::type_index(typeid(ti_hunt::alpha)).name(); }

TI_VIS int TI_FN(host_eq)(const std::type_info *a, const std::type_info *b) { return (*a == *b) ? 1 : 0; }

} // extern "C"
