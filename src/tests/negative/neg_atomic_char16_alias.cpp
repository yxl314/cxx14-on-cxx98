// C 类不提供：atomic_char16_t / atomic_char32_t
// （docs/cxx14差分-04-并发套件.md §6、docs/cxx14模拟-04-并发套件.md §3）。
//
// C++98 没有 char16_t/char32_t 类型，本库也不再用 __CHAR16_TYPE__ 宏伪造标准
// 类型名，故对应别名不存在（不是可用的 38 个别名之一）。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: atomic_char16_t|atomic_char32_t
int main()
{
	return (int)(sizeof(cxx14::atomic_char16_t) + sizeof(cxx14::atomic_char32_t)); // NEG-LINE: C 类别名不存在
}
