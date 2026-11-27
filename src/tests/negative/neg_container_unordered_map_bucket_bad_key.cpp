// unordered_map::bucket() 只接受 key_type，错误类型必须编译失败。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching (member )?function|invalid conversion
int main()
{
	cxx14::unordered_map<int, int> m;
	(void)m.bucket("bad"); // NEG-LINE: 键类型不匹配
	return 0;
}
