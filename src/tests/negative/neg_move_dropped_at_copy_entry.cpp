// ===========================================================================
// neg_move_dropped_at_copy_entry.cpp —— 移动标记不能被静默降级成拷贝入口
//
// 规格来源（参考项目 Docs/移动语义.md 6.3 双入口分派）：
//   * tag<T> 的构造是 explicit，且 tag<T> 不提供到 T& / const T& 的隐式转换；
//   * 因此把 cxx14::move(x) 传给「只有拷贝入口」的函数必须编译失败，
//     而不是悄悄拷贝——移动意图丢失时要在编译期响亮暴露。
//   * 需要传拷贝入口时不要写 move()。
// ===========================================================================
// NEG-EXPECT: no matching function for call to 'consume|cannot convert .*tag<Buffer>|invalid initialization

#include <cxx14/move/move.hpp>

struct Buffer
{
	int handle;
	Buffer() : handle(0) { }
	Buffer(const Buffer& __o) : handle(__o.handle) { }
};

void consume(const Buffer&);

int main()
{
	Buffer b;
	consume(cxx14::move(b)); // NEG-LINE: tag 不会退回拷贝入口
	return 0;
}
