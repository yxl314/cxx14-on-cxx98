// C++14 [time.point.cons] 20.11.6.1：time_point 的 duration 构造是 explicit。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: conversion from .* to non-scalar|no matching function|cannot convert|no viable conversion
int main()
{
	cxx14::chrono::system_clock::time_point tp =
	    cxx14::chrono::seconds(1); // NEG-LINE
	(void)tp;
	return 0;
}
