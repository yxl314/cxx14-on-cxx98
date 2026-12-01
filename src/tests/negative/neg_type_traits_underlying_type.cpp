// ===========================================================================
// neg_type_traits_underlying_type.cpp —— B 边界：underlying_type 对非枚举必须无 type
//
// 规格来源：docs/cxx14模拟-01-类型萃取.md §2/§5——underlying_type 是 B 类
// （依赖 __underlying_type 内建）：枚举形态精确；**非枚举没有 type**（与
// std::underlying_type 一致）。无内建的老编译器（GCC 4.4）连枚举形态都不提供
// type（诚实失败）。本用例只固化“非枚举必须失败”。
// ===========================================================================
// NEG-EXPECT: not an enumeration|only enumeration types|no type named|does not name a type

#include <cxx14/type_traits/type_traits.hpp>

struct must_not_have_underlying_type
{
	// NEG-LINE: int 不是枚举，underlying_type 必须没有 type
	typedef cxx14::underlying_type<int>::type type;
};

int
main()
{
	return 0;
}
