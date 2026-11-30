// bitset 契约：test(位置) / to_ulong() 等是无参或单整型参数；多传参数必须拒绝。
#include <cxx14/bitset/bitset.hpp>

// NEG-EXPECT: no matching|no match|too many arguments
int main()
{
	cxx14::bitset<8> b;
	b.test(); // NEG-LINE: test 需要位置参数
	return 0;
}
