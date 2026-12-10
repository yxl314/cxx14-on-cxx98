// 规格来源：docs/cxx14差分-04-并发套件.md §1.7
// shared_ptr 的原子面只有非 explicit 版本（atomic_load/store/exchange、compare_exchange_weak/strong 等）；
// 全部 `*_explicit` 版本随 memory_order 类型一起不提供，任何调用都必须编译失败。
// NEG-EXPECT: is not a member|no member named|no matching function

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	cxx14::shared_ptr<int> q =
		cxx14::atomic_load_explicit(&p, 0); // NEG-LINE: *_explicit 面已删除
	(void)q;
	return 0;
}
