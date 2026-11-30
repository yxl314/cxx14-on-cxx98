// C++14 [time.duration.cons]：精度有损的 duration 转换必须显式 duration_cast，
// 隐式转换构造被 enable_if 约束禁用（GCC 6.4 原文 ratio_divide<From,To>::den
// == 1 约束）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: conversion from .* to non-scalar type|no matching function
int main()
{
	cxx14::chrono::seconds s = cxx14::chrono::milliseconds(1500); // NEG-LINE
	(void)s;
	return 0;
}
