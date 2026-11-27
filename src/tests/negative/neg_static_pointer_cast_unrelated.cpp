// ===========================================================================
// neg_static_pointer_cast_unrelated.cpp —— static_pointer_cast 要求指针类型
// 之间存在合法的 static_cast（有继承/void 关系），无关类型必须拒绝
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//   static_pointer_cast(const shared_ptr<_Tp>&) 内部执行
//   static_cast<element_type*>(r.get())
// ===========================================================================
// NEG-EXPECT: invalid static_cast|invalid 'static_cast'|not related by inheritance
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { int a; };
struct B { int b; };
int main()
{
	cxx14::shared_ptr<A> ap;
	cxx14::shared_ptr<B> bp = cxx14::static_pointer_cast<B>(ap); // NEG-LINE
	return 0;
}
