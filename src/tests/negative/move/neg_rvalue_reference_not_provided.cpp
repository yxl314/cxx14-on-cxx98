/* C 类（本库移动载体契约）：rvalue<T&> 显式不提供 —— 持有式载体要求对象类型
 * （T& 无法在载体内部就地对齐存储），引用用 tag<T&> 表达，见 tag 契约。
 * 负向证明 cxx14::rvalue<int&> 真的不存在（实例化即编译失败）。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|invalid|cannot bind|reference

int main()
{
	int x = 1;
	cxx14::rvalue<int &> bad(x); // NEG-LINE: rvalue<T&> 不提供（载体要求对象类型）
	return bad.empty() ? 0 : 1;
}
