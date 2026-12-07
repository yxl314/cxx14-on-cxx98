// ===========================================================================
// neg_generic_type_not_provided.cpp —— 泛型 atomic<T> 主模板只声明不定义
//
// C 类不提供（C++98 无法判定 trivially-copyable，泛化会破坏原子性保证）：
// 除 bool/整型/指针特化外，atomic<X> 是不完整类型，实例化必须编译失败。
// 标准条款：[atomics.types.generic] 的通用特化在本库 C 类不提供。
// ===========================================================================
// NEG-EXPECT: incomplete type|undefined template|invalid use of incomplete

#include <cxx14/atomic/atomic.hpp>

struct NotTrivial
{
	NotTrivial() { }
	NotTrivial(const NotTrivial &) { }
	int value;
};

int main()
{
	cxx14::atomic<NotTrivial> a; // NEG-LINE: 泛型 atomic<T> 未提供
	(void)a;
	return 0;
}
