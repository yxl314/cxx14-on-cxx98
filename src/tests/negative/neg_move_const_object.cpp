// ===========================================================================
// neg_move_const_object.cpp —— const 左值的 move 结果不能直接作为移动入口
// 实参（拒绝发生在消费端，而不是 move 调用点）
//
// 规格来源（C++14 std::move + 参考项目《移动语义》6.3/7.2）：
//   * C++14 `std::move(const T&)` 返回 `const T&&`，它是合法表达式，可以绑定
//     到 const 引用、也可以被拷贝构造消费；对 move-only 类型则在消费端失败。
//   * 本库对齐该语义：`cxx14::move(const T&)` 返回 `const T&`（降级入口），
//     move 调用本身不再报错；但 `const T&` 不能绑定到移动入口的形参
//     `const cxx14::tag<T>&`，所以下面这一行必须在**消费点**编译失败——
//     不允许把 const 对象当成可窃取来源静默传进移动构造。
//   * move-only 的 const 对象在拷贝路径上同样失败，见
//     neg_move_const_moveonly_consume.cpp。
// ===========================================================================
// NEG-EXPECT: invalid initialization of reference|no matching function for call to .sink|no viable conversion|cannot bind

#include <cxx14/move/move.hpp>

struct Buffer
{
	int handle;
};

void sink(const cxx14::tag<Buffer>&);

int main()
{
	Buffer b;
	b.handle = 1;
	const Buffer& cb = b;
	sink(cxx14::move(cb)); // NEG-LINE: const 的 move 结果不能当移动入口实参
	return 0;
}
