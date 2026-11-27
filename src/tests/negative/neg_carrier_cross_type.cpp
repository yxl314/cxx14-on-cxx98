// ===========================================================================
// neg_carrier_cross_type.cpp —— 载体不能跨类型转移（tag<Derived> 不能构造
// rvalue<Base>）
//
// 规格来源：cxx14::rvalue 的 tag 构造只接受同型 const tag<T>&；跨类型转移
// 必须先经显式转换拿到 Base 左值（cxx14::move(static_cast<Base&>(d))）。
// 多态上转的合法性由消费侧（unique_ptr/shared_ptr 的转换构造）负责，不在载体层。
// ===========================================================================
// NEG-EXPECT: cannot convert|no viable conversion|conversion from .*tag<D>|no matching function

#include <cxx14/move/move.hpp>

struct B
{
	virtual ~B() { }
	int x;
};

struct D : B
{
	D() { x = 1; }
};

int main()
{
	D d;
	cxx14::rvalue<B> r = cxx14::move(d); // NEG-LINE: 载体不做跨类型转移
	(void)r;
	return 0;
}
