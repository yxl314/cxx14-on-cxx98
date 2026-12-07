/* typeindex -fno-rtti 回归 · RTTI 生产 TU #2（与 #1 同类型、不同翻译单元） */
#include "typeindex_nortti_types.hpp"

#include <typeinfo>

extern "C" const std::type_info *ti_nortti_ti_alpha_b()
{
	return &typeid(ti_nortti_hunt::alpha);
}

extern "C" const std::type_info *ti_nortti_ti_beta_b()
{
	return &typeid(ti_nortti_hunt::beta);
}

extern "C" const std::type_info *ti_nortti_ti_box3_b()
{
	return &typeid(ti_nortti_hunt::box3);
}

extern "C" int ti_nortti_host_eq(const std::type_info *__a,
                                 const std::type_info *__b)
{
	return (*__a == *__b) ? 1 : 0;
}
