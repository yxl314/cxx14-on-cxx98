// ===========================================================================
// neg_carrier_copyinit_from_ptr.cpp —— 载体 rvalue<T> 不能从裸指针隐式得到
//
// 规格来源：cxx14::rvalue 的 T* 构造是 explicit（接管堆对象是显式动作，
// 避免 "rvalue<B> r = new B;" 这类顺手的隐式转换）。
// 正确写法：cxx14::rvalue<B> r(new B);   // 直接初始化
// ===========================================================================
// NEG-EXPECT: conversion from .*B\*|no viable conversion|cannot convert .*B\*

#include <cxx14/move/move.hpp>

struct B
{
	int x;
	B() : x(0) { }
};

int main()
{
	cxx14::rvalue<B> r = new B(); // NEG-LINE: 载体必须直接初始化
	(void)r;
	return 0;
}
