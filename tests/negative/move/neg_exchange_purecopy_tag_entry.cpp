/* B 类边界（文档存疑 6 的负向锁定）：纯拷贝类型不能用 exchange 的 tag 入口
 * （`exchange(a, cxx14::move(b))`）—— 该入口要求 T 有 tag 移动赋值；纯拷贝
 * 类型请用 `exchange(a, b)` 拷贝入口。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|no viable conversion|cannot convert|no viable overloaded

struct PureCopy2
{
	int v;
	explicit PureCopy2(int x) : v(x) {}
	PureCopy2(const PureCopy2 &o) : v(o.v) {}
	PureCopy2 &operator=(const PureCopy2 &o)
	{
		v = o.v;
		return *this;
	}
};

int main()
{
	PureCopy2 a(1);
	PureCopy2 b(2);
	cxx14::rvalue<PureCopy2> old = cxx14::exchange(a, cxx14::move(b)); // NEG-LINE: tag 入口要求 tag 移动赋值
	(void)old;
	return 0;
}
