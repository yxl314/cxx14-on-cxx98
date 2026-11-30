// bitset 契约：const bitset 的 operator[] 返回 bool（无写代理），赋值必须拒绝。
#include <cxx14/bitset/bitset.hpp>

// NEG-EXPECT: lvalue required|discards qualifiers|no matching
int main()
{
	const cxx14::bitset<8> b;
	b[0] = true; // NEG-LINE: const bitset 不可写
	return 0;
}
