/* A 类约束：既没有 tag 移动入口、又不可拷贝的类型不能交换（拷贝三交换实例化
 * 需要可访问拷贝构造）。负向证明“两者都没有 -> 编译失败”的契约（不是运行时
 * 跳过）。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: is (private|protected)|within this context|no matching function|no match for|deleted|calling a private constructor

struct NoCopyNoMove
{
	int v;
	explicit NoCopyNoMove(int x) : v(x) {}

private:
	NoCopyNoMove(const NoCopyNoMove &);
	NoCopyNoMove &operator=(const NoCopyNoMove &);
};

int main()
{
	NoCopyNoMove a(1);
	NoCopyNoMove b(2);
	cxx14::swap(a, b); // NEG-LINE: 无可访问拷贝构造/无 tag 移动入口 -> 实例化失败
	return 0;
}
