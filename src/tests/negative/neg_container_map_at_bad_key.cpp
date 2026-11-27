// map::at 只接受 key_type；错误键类型必须编译失败（不隐式转换到其它类型）。
#include <cxx14/container/container.hpp>

// NEG-EXPECT: no matching (member )?function|invalid conversion
int main()
{
	cxx14::map<int, int> m;
	(void)m.at("not-an-int"); // NEG-LINE: 键类型不匹配
	return 0;
}
