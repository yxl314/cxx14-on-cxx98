// bitset 契约：set 只有 set() / set(size_t, bool) 两种形态；三参数必须拒绝。
#include <cxx14/bitset/bitset.hpp>

// NEG-EXPECT: no matching|no match|too many arguments
int main()
{
	cxx14::bitset<8> b;
	b.set(1, true, false); // NEG-LINE: set 没有三参形态
	return 0;
}
