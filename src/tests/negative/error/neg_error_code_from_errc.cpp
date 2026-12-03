/* A 类约束：errc 是 error_condition 枚举，is_error_code_enum<errc::_enum> 为 false；
 * error_code 的枚举模板构造必须被 enable_if 排除。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_code ec = cxx14::errc::invalid_argument;  // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: conversion from|no matching constructor|cannot convert
