// ===========================================================================
// neg_move_nonmovable_swap.cpp —— 既不可移动（无 tag 入口）又不可拷贝的类型
// 不能 swap：必须在编译期拒绝（不能静默按位交换/泄漏资源）。
//
// 规格来源：C++14 `std::swap` 要求 is_move_constructible && is_move_assignable；
// 不满足时标准给出 static_assert 拒绝。本库的分派规则：无 tag 移动入口 ->
// 走“拷贝三交换”，该路径在私有拷贝构造处编译失败（C++98 无法可靠探测私有
// 拷贝，故让实例化错误来拒绝；负向用例固化“必须被拒绝”这一性质）。
// ===========================================================================
// NEG-EXPECT: within this context|private constructor
// 说明：GCC 4.4 把访问控制主错误报在私有声明处，库头内只留“within this
// context”；GCC≥4.6/Clang 把主错误报在库头（is private within this
// context / calling a private constructor）。同一份正则覆盖三端，且命中
// 位置必须落在库头（加固版 runner 的定位校验）。

#include <cxx14/move/move.hpp>

class NonMovable
{
public:
	NonMovable() : _M_p(new int(1)) { }
	~NonMovable() { delete _M_p; }

private:
	// 无 tag 移动入口；拷贝双入口私有 → swap 的三次拷贝交换无法实例化
	NonMovable(const NonMovable&);
	NonMovable& operator=(const NonMovable&);
	int* _M_p;
};

int main()
{
	NonMovable a;
	NonMovable b;
	cxx14::swap(a, b); // NEG-LINE: 不可移动不可拷贝 → 编译期拒绝
	return 0;
}
