/* A 类约束：error_code→error_condition 无隐式转换（同 neg_error_condition_to_code）。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition cond = cxx14::make_error_code(cxx14::errc::invalid_argument);  // NEG-LINE
	return cond.value();
}
// NEG-EXPECT: conversion from|no matching constructor|cannot convert
