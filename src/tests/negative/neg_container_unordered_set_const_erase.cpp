// C++14 [unord.req]：const 容器不能作为修改操作的 this（erase 非 const）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: discards qualifiers|no matching
int main()
{
	cxx14::unordered_set<int> u;
	u.insert(1);
	const cxx14::unordered_set<int>& cu = u;
	cu.erase(cu.begin()); // NEG-LINE: const 容器不能 erase
	return 0;
}
