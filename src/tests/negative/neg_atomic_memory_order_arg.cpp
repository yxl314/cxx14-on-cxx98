// 单一 seq_cst 政策（docs/cxx14差分-04-并发套件.md §6：弱序族不提供）的负向固化。
//
// 本库删除了 `memory_order` 枚举与全部 order 形参——所有原子操作只有默认
// 形态（seq_cst）。本用例证明「传 order 实参」必须编译失败：即使调用方自带
// 一个"看起来像 order"的实参（本地枚举值），也不存在可匹配的重载。
#include <cxx14/atomic/atomic.hpp>

// 本地枚举：模拟"调用方仍想传 order"的旧用法（cxx14 已无 memory_order 类型）
enum legacy_order
{
	legacy_relaxed,
	legacy_seq_cst
};

// NEG-EXPECT: no matching (member )?function|too many arguments
int main()
{
	cxx14::atomic<int> a(0);
	a.load(legacy_seq_cst); // NEG-LINE: load() 不接受 order 实参（T1 单序）
	return 0;
}
