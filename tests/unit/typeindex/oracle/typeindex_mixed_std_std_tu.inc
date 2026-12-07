/* typeindex 混合标准回归 · C++14 第二 TU（与主 TU 的 C++98 混链） */
#include "typeindex_mixed_std_types.hpp"

#include <cxx14/typeindex/typeindex.hpp>

#include <cstddef>
#include <typeinfo>

extern "C" const std::type_info *ti_mixed_std_ti_alpha()
{
	return &typeid(ti_mixed_std_hunt::alpha);
}

extern "C" const std::type_info *ti_mixed_std_ti_beta()
{
	return &typeid(ti_mixed_std_hunt::beta);
}

extern "C" std::size_t ti_mixed_std_hash_alpha()
{
	return cxx14::type_index(typeid(ti_mixed_std_hunt::alpha)).hash_code();
}

extern "C" std::size_t ti_mixed_std_hash_box4()
{
	return cxx14::type_index(typeid(ti_mixed_std_hunt::box4)).hash_code();
}

extern "C" std::size_t ti_mixed_std_hash_longname()
{
	return cxx14::type_index(
		typeid(ti_mixed_std_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789)).hash_code();
}

extern "C" const char *ti_mixed_std_name_alpha()
{
	return cxx14::type_index(typeid(ti_mixed_std_hunt::alpha)).name();
}

extern "C" long ti_mixed_std_std_version()
{
#if defined(_MSVC_LANG)
	return static_cast<long>(_MSVC_LANG);
#else
	return static_cast<long>(__cplusplus);
#endif
}
