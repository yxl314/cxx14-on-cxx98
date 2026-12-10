/* A 类约束：tag<T> 的构造函数是 explicit —— 普通左值不会隐式变成 tag 标记，
 * 移动必须由 cxx14::move() 发起。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no match for|cannot convert|no viable conversion|invalid initialization|explicit|conversion from

struct ImplicitType
{
	int v;
	explicit ImplicitType(int x) : v(x) {}
	ImplicitType(const cxx14::tag<ImplicitType> &o) : v(o.get().v) {}
};

int main()
{
	ImplicitType x(1);
	cxx14::tag<ImplicitType> t = x; // NEG-LINE: tag 构造 explicit，普通左值不能隐式转换
	(void)t;
	return 0;
}
