// ===========================================================================
// src/tests/integration/composite/cross/odr_common.hpp —— 多 TU ODR 探针的共享头
//
// 同一 inline 函数在 3 个 TU 中定义：内联函数定义一致（ODR 合规）、
// 函数内 static 局部变量在整个程序中共用一个实例（C++ 标准要求）。
// ===========================================================================
#ifndef CXX14_TESTS_CROSS_ODR_COMMON_HPP
#define CXX14_TESTS_CROSS_ODR_COMMON_HPP

#include <cxx14/cxx14.hpp>

inline int cross_odr_static_counter()
{
	static int s_counter = 0;
	return ++s_counter;
}

inline cxx14::shared_ptr<int> cross_odr_make_shared(int v)
{
	return cxx14::shared_ptr<int>(cxx14::make_shared<int>(v));
}

struct CrossOdrHolder
{
	explicit CrossOdrHolder(int v) : value(v), ptr(cross_odr_make_shared(v)) { }
	int value;
	cxx14::shared_ptr<int> ptr;
};

inline int cross_odr_holder_value(const CrossOdrHolder &h)
{
	return h.ptr ? *h.ptr : -1;
}

#endif // CXX14_TESTS_CROSS_ODR_COMMON_HPP
