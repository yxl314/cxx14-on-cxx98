/* B 类（[iterator.range] 24.7 边界）：容器泛型 begin/end/cbegin/cend/
 * rbegin/rend/crbegin/crend 的返回类型是 `typename _Container::iterator`
 * 等嵌套 typedef（C++98 无 decltype 推导）。仅提供成员函数、没有嵌套
 * typedef 的 range 不满足这些重载 —— 本库只承诺 C++98 单一语义；C++14
 * 编译器可编译本库（C++98 代码），但不提供成员调用推导。
 *
 * 本用例以 begin 为代表锁定该边界；cbegin/rbegin 等同族重载同型。 */
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no type named|no member named|has no member|is not a member|no matching function

struct MemberOnlyRange
{
	int data[2];
	int* begin() { return data; }
	int* end() { return data + 2; }
};

int main()
{
	MemberOnlyRange r;
	int* first = cxx14::begin(r); // NEG-LINE: 泛型 begin 要求嵌套 iterator typedef
	(void)first;
	return 0;
}
