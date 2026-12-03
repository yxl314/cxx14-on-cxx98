/* C 类（C++98 语言边界）：裸字面量/临时量不能作为 move 实参 —— C++98 的 T&
 * 无法绑定右值，本库不提供 move(T&&) 重载（B 类边界“移动必须显式”的负向面）。
 * std::move(42) 在 C++14 合法，本库明确拒绝；需要搬临时对象时用载体
 * rvalue<T> 或直接构造。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|cannot bind|invalid initialization

int main()
{
	return (int)cxx14::move(42); // NEG-LINE: 字面量不能作 move 实参（C++98 无右值引用）
}
