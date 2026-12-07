// C++14 [time.duration.cons] 20.11.5.1：有损（精度丢失）方向必须显式
// duration_cast；隐式转换构造被 enable_if 约束禁用。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: conversion from .* to non-scalar|no matching function|cannot convert|no viable conversion
int main()
{
	cxx14::chrono::seconds s = cxx14::chrono::milliseconds(1500); // NEG-LINE
	(void)s;
	return 0;
}
