/* A 类约束：error_condition 与 error_code 是不同维度，标准不提供 condition→code
 * 隐式转换（[syserr] 只有 error_code↔error_condition 的比较，没有互转构造）。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_code ec = cxx14::make_error_condition(cxx14::errc::invalid_argument);  // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: conversion from|no matching constructor|cannot convert
