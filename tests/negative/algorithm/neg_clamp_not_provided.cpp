/* C 类（C++17 新增）：clamp 超出 C++14 <algorithm> 目标范围，本库不提供。
 * 证明 cxx14::clamp 名字不存在（不是"提供了但语义错误"）。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: is not a member of|no member named

int main()
{
	int v = cxx14::clamp(5, 1, 3); // NEG-LINE: clamp 为 C++17 名字，未提供
	return v;
}
