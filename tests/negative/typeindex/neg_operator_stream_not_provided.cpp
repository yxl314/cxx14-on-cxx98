/* 负向用例：type_index 不提供 operator<<（C 类：标准 [type.index] 未要求该接口）
 *
 * 契约：C++14 [type.index] 只规定构造/比较/hash_code/name；流输出运算符属于
 * 非标准扩展，cxx14 诚实地不提供（要输出请先取 name() 再 <<）。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/typeindex/typeindex.hpp>

#include <iostream>
#include <typeinfo>

// NEG-EXPECT: no match for .operator<<|no operator matches|cannot be used with|invalid operands
void ti_neg_operator_stream()
{
	std::cout << cxx14::type_index(typeid(int));  // NEG-LINE: 标准未要求 type_index 的流输出
}
