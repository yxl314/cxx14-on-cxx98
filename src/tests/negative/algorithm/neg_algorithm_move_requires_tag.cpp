/* B 类边界（docs/cxx14模拟-02-STL.md §3）：算法版 move 用 tag<T> 载体搬运元素，
 * 只支持实现了 tag 移动赋值的类类型；普通可拷贝类类型没有 tag 入口 → 诚实编译
 * 失败（标准 C++14 的 move 对任意类类型合法，本库文档化差异）。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: no matching function|no match for .operator=|no viable overloaded

struct PlainCopyable
{
	int v;
};

int main()
{
	PlainCopyable src[1];
	PlainCopyable dst[1];
	cxx14::move(src, src + 1, dst); // NEG-LINE: 无 tag 移动赋值的类类型不可 move
	return 0;
}
