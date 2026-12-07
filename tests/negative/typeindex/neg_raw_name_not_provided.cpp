/* 负向用例：type_index 不提供 raw_name()（C 类：GCC type_info 扩展，非公开面）
 *
 * 契约：C++14 标准接口是 name()；raw_name() 是 libstdc++ 的 type_info 扩展，
 * 不是 type_index 成员，cxx14 不转售实现私有扩展。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

// NEG-EXPECT: no member named .raw_name.|has no member named .raw_name.
void ti_neg_raw_name()
{
	const char *raw = cxx14::type_index(typeid(int)).raw_name();  // NEG-LINE: raw_name 非公开接口
	(void)raw;
}
