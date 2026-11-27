// ===========================================================================
// neg_unique_ptr_array_copyinit_from_raw.cpp —— unique_ptr<T[]> 的裸指针
// 构造是 explicit
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//   template<typename _Up, ...> explicit unique_ptr(_Up* __p) noexcept;
// copy-initialization 必须编译失败。
// ===========================================================================
// NEG-EXPECT: conversion from .*int\*|no viable conversion|cannot convert
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::unique_ptr<int[]> p = new int[3]; // NEG-LINE: explicit 构造拒绝 copy-init
	return 0;
}
