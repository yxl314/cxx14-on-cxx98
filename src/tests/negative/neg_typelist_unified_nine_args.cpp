// ===========================================================================
// neg_typelist_unified_nine_args.cpp —— CXX14_TYPELIST(...) 计数入口上限 8
//
// 规格来源：统一入口按实参个数分派到 CXX14_TYPELIST_1..8；9 个实参命中
// CXX14_TYPELIST_9 显式错误宏（占位类型 CXX14_TYPELIST_ARITY_ERROR__...），
// 必须编译失败（固定元数宏与 construct 的上限同为 8，三者边界一致）。
//
// 说明：早先这里只写“CXX14_TYPELIST_9 未定义”，负向正则 `not declared`
// 会被 GCC 后续的“nine_args was not declared”错误**误命中**（测试看似通过、
// 实际没锁住预期原因）。改为显式错误宏后，诊断稳定包含 ARITY 字样，
// GoogleTest 式弱正则误命中问题消除。
// ===========================================================================
// NEG-EXPECT: CXX14_TYPELIST_ARITY

#include <cxx14/variadic/variadic.hpp>

typedef CXX14_TYPELIST(int, int, int, int, int, int, int, int, int)
	nine_args; // NEG-LINE: 超出 8 元上限

int main()
{
	return static_cast<int>(cxx14::tuple_size<nine_args>::value);
}
