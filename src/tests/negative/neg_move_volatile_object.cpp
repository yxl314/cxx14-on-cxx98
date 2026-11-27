// ===========================================================================
// neg_move_volatile_object.cpp —— volatile 左值的 move 结果不能被消费（no-op
// 引用，无法绑定到移动入口，也无法走普通拷贝）
//
// 规格来源（C++14 std::move + 参考项目《移动语义》7.2）：
//   * C++14 `std::move(volatile T&)` 返回 `volatile T&&`，是合法表达式；但它
//     绑不到 `T&&` 形参，也通常无法拷贝（volatile 源不能绑定到 `const T&`），
//     拒绝发生在消费端。
//   * 本库对齐该语义：`cxx14::move(volatile T&)` 返回 `volatile T&`（no-op），
//     move 调用本身合法；把该结果传给移动入口形参 `const cxx14::tag<T>&`
//     必须编译失败——volatile 对象的内容不允许被搬走。
// ===========================================================================
// NEG-EXPECT: invalid initialization of reference|no matching function|no viable conversion|cannot bind|qualifiers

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
	volatile Buffer& vb = b;
	sink(cxx14::move(vb)); // NEG-LINE: volatile 的 move 结果不能当移动入口实参
	return 0;
}
