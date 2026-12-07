/* B 类边界（文档第 4 条/入口 ⑦）：volatile 左值经 move() 返回 volatile T&
 * （no-op），无法绑定到 tag 移动构造/拷贝构造的 const T& 形参，消费端拒绝。
 * 与 C++11 消费 volatile 右值的失败面一致。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|cannot bind|no viable conversion|discards qualifiers|no matching constructor

struct VolType
{
	int v;
	explicit VolType(int x) : v(x) {}
	VolType(const VolType &o) : v(o.v) {}
	VolType(const cxx14::tag<VolType> &o) : v(o.get().v) { o.get().v = -1; }
};

int main()
{
	VolType x(1);
	volatile VolType &vx = x;
	VolType y(cxx14::move(vx)); // NEG-LINE: volatile 结果不能被正常消费
	return y.v;
}
