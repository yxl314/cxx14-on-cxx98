/* error 模块 oracle 参考侧（C++14 / std::）：exception_ptr + nested_exception。
 * 只 include 标准库头与该目录内用例表（禁止 include <cxx14/...>）。 */
#include <cstdio>
#include <cstring>
#include <exception>
#include <stdexcept>

#include "error_exception_ptr_cases.hpp"

namespace
{

struct StdCustomEx
{
	int v;
	explicit StdCustomEx(int x) : v(x) { }
};

int std_rethrow_value()
{
	int __r = -1;
	try
	{
		std::rethrow_exception(std::make_exception_ptr(42));
	}
	catch (int x)
	{
		__r = x;
	}
	return __r;   /* catch 内收口会让 MSVC /O2 判尾部 return 不可达(C4702) */
}

int std_rethrow_custom_value()
{
	int __r = -1;
	try
	{
		std::rethrow_exception(std::make_exception_ptr(StdCustomEx(17)));
	}
	catch (const StdCustomEx &e)
	{
		__r = e.v;
	}
	return __r;   /* 同上（C4702） */
}

int std_caught_current_equal()
{
	std::exception_ptr a;
	std::exception_ptr b;
	try { throw 7; }
	catch (...) { a = std::current_exception(); b = std::current_exception(); }
	return (a == b) ? 1 : 0;
}

int std_current_after_rethrow()
{
	std::exception_ptr p = std::make_exception_ptr(3);
	std::exception_ptr again;
	try { std::rethrow_exception(p); }
	catch (...) { again = std::current_exception(); }
	return (again != std::exception_ptr()) ? 1 : 0;
}

int std_nested_capture_nonnull()
{
	int __r = -1;
	try { throw std::runtime_error("inner"); }
	catch (...)
	{
		try { std::throw_with_nested(std::runtime_error("outer")); }
		catch (const std::nested_exception &ne)
		{
			__r = (ne.nested_ptr() != std::exception_ptr()) ? 1 : 0;
		}
	}
	return __r;   /* catch 内 return → 结果变量（MSVC /W4 C4702 不可达代码） */
}

int std_nested_rethrow_value()
{
	int __r = -1;
	try { throw 5; }
	catch (...)
	{
		try { std::throw_with_nested(5); }    /* 非类类型：std 原样抛出 int */
		catch (int v) { __r = v; }
		catch (...) { __r = -2; }
	}
	return __r;   /* 同上（C4702） */
}

} // namespace

#define ERR_EP_CASE(name, expr) { #name, (int)(expr) },
static const ERR_EP_CASE err_ep_cases[] = {
	ERR_EP_CASE(ep_default_null, (std::exception_ptr() == std::exception_ptr()) ? 1 : 0)
	ERR_EP_CASE(ep_default_bool_false, (int)(bool)std::exception_ptr())
	ERR_EP_CASE(ep_current_outside_null, (std::current_exception() == std::exception_ptr()) ? 1 : 0)
	ERR_EP_CASE(ep_make_nonnull, (std::make_exception_ptr(42) != std::exception_ptr()) ? 1 : 0)
	ERR_EP_CASE(ep_rethrow_value, std_rethrow_value())
	ERR_EP_CASE(ep_rethrow_custom_value, std_rethrow_custom_value())
	ERR_EP_CASE(ep_caught_current_equal, std_caught_current_equal())
	ERR_EP_CASE(ep_current_after_rethrow_nonnull, std_current_after_rethrow())
	ERR_EP_CASE(ep_nested_capture_nonnull, std_nested_capture_nonnull())
	ERR_EP_CASE(ep_nested_rethrow_value, std_nested_rethrow_value())
	ERR_EP_CASE(ep_make_copy_equal, []() -> int { std::exception_ptr p = std::make_exception_ptr(9); std::exception_ptr q(p); return (p == q) ? 1 : 0; }())
	ERR_EP_CASE(ep_distinct_ne, (std::make_exception_ptr(9) != std::make_exception_ptr(9)) ? 1 : 0)
	ERR_EP_CASE(ep_null_ne_nonnull, (std::make_exception_ptr(9) != std::exception_ptr()) ? 1 : 0)
};
#undef ERR_EP_CASE

extern "C" const ERR_EP_CASE *err_ep_std_cases(void)
{
	return err_ep_cases;
}

extern "C" int err_ep_std_count(void)
{
	return (int)(sizeof(err_ep_cases) / sizeof(err_ep_cases[0]));
}
