/* typeindex -fno-rtti 回归 · RTTI 生产 TU #1（默认 RTTI 编译） */
#include "typeindex_nortti_types.hpp"

#include <typeinfo>

extern "C" const std::type_info *ti_nortti_ti_alpha_a()
{
	return &typeid(ti_nortti_hunt::alpha);
}

extern "C" const std::type_info *ti_nortti_ti_beta_a()
{
	return &typeid(ti_nortti_hunt::beta);
}

extern "C" const std::type_info *ti_nortti_ti_box3_a()
{
	return &typeid(ti_nortti_hunt::box3);
}
