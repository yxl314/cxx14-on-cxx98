// ===========================================================================
// neg_algorithm_sort_wrong_predicate.cpp —— 比较器必须是二元谓词
//
// sort(first,last,comp) 要求 comp(*i,*j)->bool；把一元谓词当比较器传入时
// 调用点 comp(a,b) 找不到匹配 operator()，必须编译失败。
// ===========================================================================
// NEG-EXPECT: no match|too many arguments
#include <cxx14/algorithm/algorithm.hpp>
static bool is_even(int x) { return x % 2 == 0; }
int main()
{
	int a[3] = {3,1,2};
	cxx14::sort(a, a+3, is_even); // NEG-LINE: 一元谓词当二元比较器
	return 0;
}
