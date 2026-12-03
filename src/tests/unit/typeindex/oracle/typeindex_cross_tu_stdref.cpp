/* ===========================================================================
 * typeindex 模块 · 跨 TU 测试的**第二 TU**（-std=c++14 编译，标准库实现侧）
 *
 * 本 TU 不使用 cxx14：它提供同一 ABI 下「另一个翻译单元」的类型身份与 std
 * 参考行为，让被测 TU 验证 cxx14::type_index 的跨 TU 契约（相等性/hash/name）
 * 以及内部链接类型的宿主 ABI 边界（B 类，动态对拍宿主的相等性结论）。
 * 黑盒铁律：不得 include 任何 <cxx14/...>（test_purity.py 检查）。
 * =========================================================================== */

#include <cstddef>
#include <cstring>
#include <typeindex>
#include <typeinfo>

#include "typeindex_shared_types.hpp"
#include "typeindex_cross_tu_exports.hpp"

namespace
{
/* 内部链接类型：跨 TU 身份由宿主 ABI 决定（B 类边界，不硬编码期望）。 */
struct hidden_tu2
{
	int value;
};
} // namespace

extern "C" {

const std::type_info *ti_ct_alpha_ti(void)
{
	return &typeid(ti_shared::alpha);
}

const std::type_info *ti_ct_beta_ti(void)
{
	return &typeid(ti_shared::beta);
}

const std::type_info *ti_ct_gamma_ti(void)
{
	return &typeid(ti_shared::gamma);
}

const std::type_info *ti_ct_int_ti(void)
{
	return &typeid(int);
}

const std::type_info *ti_ct_hidden_ti(void)
{
	return &typeid(hidden_tu2);
}

const std::type_info *ti_ct_local_class_ti(void)
{
	/* 函数局部类：类型只在函数内可见，type_info 有静态存储期。 */
	struct local_tu2
	{
		int value;
	};
	return &typeid(local_tu2);
}

const char *ti_ct_alpha_name(void)
{
	return typeid(ti_shared::alpha).name();
}

std::size_t ti_ct_std_hash_alpha(void)
{
	return std::hash<std::type_index>()(std::type_index(typeid(ti_shared::alpha)));
}

std::size_t ti_ct_std_typeinfo_hash_alpha(void)
{
	return typeid(ti_shared::alpha).hash_code();
}

int ti_ct_std_type_index_hash_matches(void)
{
	return (int)(std::type_index(typeid(ti_shared::alpha)).hash_code() ==
	             typeid(ti_shared::alpha).hash_code());
}

int ti_ct_std_name_matches_typeinfo(void)
{
	return (int)(std::strcmp(std::type_index(typeid(ti_shared::alpha)).name(),
	                         typeid(ti_shared::alpha).name()) == 0);
}

} /* extern "C" */
