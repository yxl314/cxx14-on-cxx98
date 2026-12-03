// ===========================================================================
// neg_move_swap_refmember.cpp —— 含引用成员的类型 swap 必须编译期拒绝
//
// 规格：C++98/11 中，含引用成员的类**隐式拷贝赋值**是 ill-formed（引用不能
// 被重新绑定）；本库对“无 tag 移动入口”的类型走三次拷贝交换，实例化到
// a = b 时必须编译失败——不能静默交换被引用值，也不能退化成按位交换。
// （与 C++14 std::swap 用 is_move_assignable/is_swappable 拒绝同类类型一致。）
// ===========================================================================
// NEG-EXPECT: reference member|implicit copy assignment|default assignment operator

#include <cxx14/move/move.hpp>

// 出错行标记（NEG-LINE）标在类定义处：Clang/GCC 把“引用成员使隐式拷贝赋值
// ill-formed”的诊断定位到类定义（触发点是下面 swap 调用实例化到 a = b 的地方），
// 三端一致；本注释不写成标记格式，避免被扫描成第二个标记。
struct RefMember
{ // NEG-LINE: 诊断定位（类定义）
	int& r;
	explicit RefMember(int& x) : r(x) { }
};

int main()
{
	int x = 1;
	int y = 2;
	RefMember a(x);
	RefMember b(y);
	cxx14::swap(a, b); // 触发：实例化拷贝三交换的 a = b 时报错（位置在类定义）
	return 0;
}
