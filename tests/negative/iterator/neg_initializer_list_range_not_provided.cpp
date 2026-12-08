/* C 类（C++11 [iterator.range] initializer_list 重载）：C++98 无 initializer_list
 * 语法/类型，本库不提供 → 负向锁定该组 range access 重载确实不存在
 * （与伞头 neg_initializer_list_not_provided 同一结论，此处聚焦 iterator 模块）。 */
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: initializer_list|has not been declared|is not a member

int main()
{
	cxx14::initializer_list<int> init; /* NEG-LINE: C++98 无 initializer_list 类型 */
	return (int)cxx14::begin(init);
}
