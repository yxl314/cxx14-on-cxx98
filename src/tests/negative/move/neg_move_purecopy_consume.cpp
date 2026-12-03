/* B 类边界（文档第 4 条）：纯拷贝类型（无 tag 移动构造）没有消费 tag 的入口，
 * `T d(cxx14::move(x))` 编译失败而不会静默拷贝 —— 这类类型请直接传左值。
 * 负向锁定“不静默降级”的语义。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|no viable conversion|cannot convert|no matching constructor

struct PureCopy
{
	int v;
	explicit PureCopy(int x) : v(x) {}
	PureCopy(const PureCopy &o) : v(o.v) {}
};

int main()
{
	PureCopy x(1);
	PureCopy y(cxx14::move(x)); // NEG-LINE: 纯拷贝类型无 tag 消费入口（不会静默拷贝）
	return y.v;
}
