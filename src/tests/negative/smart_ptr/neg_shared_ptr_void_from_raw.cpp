// ===========================================================================
// neg_shared_ptr_void_from_raw.cpp —— 不能用「裸 void*」构造 shared_ptr<void>
//
// 规格来源：GCC 6.4 bits/shared_ptr_base.h:884-886（__shared_ptr(_Tp1*)）：
//   static_assert( !is_void<_Tp1>::value, "incomplete type" );
//   static_assert( sizeof(_Tp1) > 0, "incomplete type" );
// 即：裸指针构造要求 _Tp1 既不是 void 也不是不完整类型。shared_ptr<void>
// 只能来自转换/别名构造（例如 shared_ptr<int> → shared_ptr<void>），因为
// 控制块必须知道如何 delete 原对象；从 void* 构造无法恢复删除语义。
//
// 本移植早期版本丢失了这两条编译期约束，导致
//     cxx14::shared_ptr<void> p((void*)0);
// 被静默接受（并在运行期以 delete void* 的形式成为 UB）。
// ===========================================================================
// NEG-EXPECT: static_assertion<false>|incomplete type|no type named .type.|invalid use of incomplete
#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<void> p((void*)0); // NEG-LINE: void* 裸指针不能构造 shared_ptr
	(void)p;
	return 0;
}
