// 通过 cxx14::cref 绑定 const 对象后，调用修改对象内容的非 const 成员函数
// 必须因 const 正确性编译失败（GCC 原文语义：reference_wrapper<const T>
// 转发为 const T&，非 const 成员函数不可调用）。
#include <cxx14/functional/functional.hpp>

struct Counter
{
	int n;
	Counter() : n(0) { }
	void inc() { ++n; }
};

// NEG-EXPECT: discards qualifiers|passing .const|no match for call|cannot convert|invalid conversion|ambiguous
int main()
{
	const Counter c;
	cxx14::bind(&Counter::inc, cxx14::cref(c))(); // NEG-LINE: 通过 const 引用调用非 const 成员函数
	return 0;
}
