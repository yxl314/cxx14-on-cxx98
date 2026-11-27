// ===========================================================================
// neg_enable_shared_from_this_wrong_crtp.cpp —— enable_shared_from_this 的
// CRTP 参数必须是派生类自身，否则 shared_ptr<Derived> 构造时无法把
// Derived* 存进 weak_ptr<Base>（编译期必须拒绝）
//
// 规格来源：GCC 6.4 bits/shared_ptr.h 的 __enable_shared_from_this_helper
// 与 enable_shared_from_this<_Tp>::_M_weak_assign：_M_weak_this 是
// weak_ptr<_Tp>，传入的派生指针必须能转换为 _Tp*。
// ===========================================================================
// NEG-EXPECT: cannot convert|cannot initialize a parameter of type|no matching function
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct Other { };
class X : public cxx14::enable_shared_from_this<Other> { public: int v; };
int main()
{
	cxx14::shared_ptr<X> p(new X); // NEG-LINE: CRTP 参数写错（应为 X）
	return 0;
}
