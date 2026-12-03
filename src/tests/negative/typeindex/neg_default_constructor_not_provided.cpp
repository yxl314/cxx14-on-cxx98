/* 负向用例：type_index 不提供默认构造（C 类：标准 [type.index] 无默认构造）
 *
 * 契约：type_index 只能由 `const std::type_info&` 构造；默认构造必须被拒绝，
 * 否则会出现"没有目标类型的空 type_index"这种标准里不存在的状态。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/typeindex/typeindex.hpp>

// NEG-EXPECT: no matching function for call|cannot be default-constructed|no default constructor|no matching constructor
void ti_neg_default_ctor()
{
	cxx14::type_index ti;  // NEG-LINE: 标准 type_index 无默认构造
	(void)ti;
}
