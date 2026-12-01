// ===========================================================================
// neg_variadic_unified_ten_args.cpp —— CXX14_TYPELIST(...) 计数入口上限 8（10 元）
//
// 规格来源（docs/cxx14兼容说明.md §5.4 上限 8 的边界 + detail/variadic_pp.hpp）：
//   * 统一入口按实参个数分派到 CXX14_TYPELIST_1..8；
//   * 9~16 个实参命中显式错误宏（占位类型 CXX14_TYPELIST_ARITY_ERROR__...），
//     诊断稳定包含 CXX14_TYPELIST_ARITY，必须编译失败；
//   * 不提供“超过 8 元自动截断/丢弃尾部”的假实现。
// 现有 neg_typelist_unified_nine_args 覆盖 9 元；本用例覆盖 10 元（第 10 个
// 实参同样不得被静默接受）。
// ===========================================================================
// NEG-EXPECT: CXX14_TYPELIST_ARITY

#include <cxx14/variadic/variadic.hpp>

typedef CXX14_TYPELIST(int, int, int, int, int, int, int, int, int, int)
	ten_args; // NEG-LINE: 超出 8 元上限

int main()
{
	return static_cast<int>(cxx14::tuple_size<ten_args>::value);
}
