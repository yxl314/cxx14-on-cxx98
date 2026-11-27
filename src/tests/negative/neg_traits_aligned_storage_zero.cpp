// ===========================================================================
// neg_traits_aligned_storage_zero.cpp —— aligned_storage<0> 必须拒绝
//
// 规格来源：C++14 [meta.trans.other] aligned_storage：Len 必须大于 0。
// 本库用负数组尺寸在编译期拒绝（报错落在库头内），不允许静默产生零长数组
// （那是非标准扩展，会在 -pedantic 下变成告警或未定义布局）。
// ===========================================================================
// NEG-EXPECT: negative|size of array|array is negative

#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::aligned_storage<0>::type zero_storage; // NEG-LINE: Len 必须 > 0

int main()
{
	return 0;
}
