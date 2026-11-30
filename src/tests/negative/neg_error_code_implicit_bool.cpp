// C++14 [syserr.errcode.errc]：errc 是 error_condition 枚举，不是
// error_code 枚举；`error_code ec = errc::x;` 必须编译失败（GCC 6.4 原文的
// error_code 只有 is_error_code_enum 参与的重载，errc 只特化
// is_error_condition_enum）。
#include <cxx14/error/error.hpp>

// NEG-EXPECT: no matching|no viable|cannot convert|conversion from|requested
int main()
{
	cxx14::error_code ec = cxx14::errc::invalid_argument; // NEG-LINE
	return ec.value();
}
