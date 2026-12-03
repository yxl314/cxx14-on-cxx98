// ===========================================================================
// neg_traits_make_signed_bool.cpp —— make_signed<bool> 必须无 type
//
// 规格来源：C++14 [meta.trans.sign]：make_signed/make_unsigned 的 T 必须是
// 整型（C++11 起含枚举）但**不含 bool**；make_signed<bool>::type 必须是
// 编译错误。本库的整型表不含 bool，主模板没有 type，故实例化 ::type 失败。
// ===========================================================================
// NEG-EXPECT: does not name a type

#include <cxx14/type_traits/type_traits.hpp>

struct must_not_make_signed_bool
{
	typedef cxx14::make_signed<bool>::type type; // NEG-LINE: bool 不是 make_signed 的合法输入
};

int main()
{
	return 0;
}
