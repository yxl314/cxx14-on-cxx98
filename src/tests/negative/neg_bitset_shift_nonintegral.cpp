// bitset 契约：移位量必须是整型（size_t）；字符串必须拒绝（不能隐式转换为整数）。
#include <cxx14/bitset/bitset.hpp>

// NEG-EXPECT: no match|no matching|cannot convert|invalid
int main()
{
	cxx14::bitset<8> b(1);
	const char* s = "1";
	b <<= s; // NEG-LINE: 指针不能转换为 size_t
	return 0;
}
