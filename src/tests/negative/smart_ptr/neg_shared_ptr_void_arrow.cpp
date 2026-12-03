// ===========================================================================
// neg_shared_ptr_void_arrow.cpp —— shared_ptr<void> 不能通过 operator-> 取成员
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//   element_type* operator->() const noexcept;
// element_type 为 void 时不存在可间接访问的成员。
// ===========================================================================
// NEG-EXPECT: not a pointer-to-object|member reference base type|is not a structure or union
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { int m; };
int main()
{
	cxx14::shared_ptr<void> p;
	return p->m; // NEG-LINE: void* 不能用于成员访问
}
