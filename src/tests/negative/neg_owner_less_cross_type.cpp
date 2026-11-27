// ===========================================================================
// neg_owner_less_cross_type.cpp —— owner_less<shared_ptr<T>> 只接受
// shared_ptr<T>，不接受其它元素类型的 shared_ptr（类型精确匹配）
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//   struct owner_less<shared_ptr<_Tp>> : _Sp_owner_less<shared_ptr<_Tp>, ...>
// _Sp_owner_less 的 operator() 形参是固定的 shared_ptr<_Tp>/weak_ptr<_Tp>；
// 跨类型应显式用 owner_less<void> 语义的模板版本（C++98 无，需先统一类型）。
// ===========================================================================
// NEG-EXPECT: ambiguous|no match for call|no matching function
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::owner_less<cxx14::shared_ptr<int> > cmp;
	cxx14::shared_ptr<int> a;
	cxx14::shared_ptr<double> b;
	return cmp(a, b) ? 1 : 0; // NEG-LINE: 跨元素类型不可比较
}
