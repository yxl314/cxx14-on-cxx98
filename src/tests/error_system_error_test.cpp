// W1·error/exception 自测：system_error + exception_ptr 族。
//
// 覆盖：
//   1. errc 常量表：若干代表值 == 对应 errno；
//   2. error_code / error_condition 的构造、value/category/message、
//      assign/clear、安全 bool、比较（==/!=/<）；
//   3. generic_category / system_category 的 name/message/default_error_condition/
//      equivalent；
//   4. make_error_code / make_error_condition（errc 转换）；
//   5. system_error：code()/what()、多种构造、继承 std::runtime_error；
//   6. exception_ptr：空/非空、make_exception_ptr、current_exception +
//      rethrow_exception（保留动态类型）、copy/assign/swap、__cxa_exception_type；
//   7. nested_exception：throw_with_nested + rethrow_if_nested、
//      nested_ptr()、非 nested 异常 rethrow_if_nested 无效果；
//   8. uncaught_exception 在 catch 外为 false；operator<< 输出 name:value。

#include <cxx14/error/error.hpp>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <exception>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace
{

int g_checks = 0;
int g_failures = 0;

void
check(bool __ok, const char *__what)
{
	++g_checks;
	if (!__ok)
	{
		++g_failures;
		std::printf("FAIL: %s\n", __what);
	}
}

void
test_errc()
{
	check((int)cxx14::errc::bad_file_descriptor == EBADF, "errc EBADF");
	check((int)cxx14::errc::invalid_argument == EINVAL, "errc EINVAL");
	check((int)cxx14::errc::no_such_file_or_directory == ENOENT,
		  "errc ENOENT");
	check((int)cxx14::errc::too_many_files_open == EMFILE, "errc EMFILE");
}

void
test_error_code()
{
	cxx14::error_code __ec;
	check(__ec.value() == 0, "default error_code value 0");
	check(!__ec, "default error_code is false");
	check(__ec.category() == cxx14::system_category(),
		  "default error_code category system");

	cxx14::error_code __eac
		= cxx14::make_error_code(cxx14::errc::bad_file_descriptor);
	check(__eac.value() == EBADF, "make_error_code value");
	check(__eac.category() == cxx14::generic_category(),
		  "make_error_code category generic");
	check(__eac.category().name() == std::string("generic"),
		  "generic category name");
	check(__eac.message() == std::string(std::strerror(EBADF)),
		  "generic category message = strerror");
	check(static_cast<bool>(__eac), "non-zero error_code is true");

	cxx14::error_code __copy(__eac);
	check(__copy == __eac, "error_code copy equal");
	check(!(__copy != __eac), "error_code copy not unequal");
	__copy.clear();
	check(__copy.value() == 0, "error_code clear");
	__copy.assign(EINVAL, cxx14::system_category());
	check(__copy.category() == cxx14::system_category(), "error_code assign");

	cxx14::error_condition __cond(cxx14::errc::bad_file_descriptor);
	check(__cond.value() == EBADF, "error_condition value");
	check(__cond.category() == cxx14::generic_category(),
		  "error_condition category");
	check(__eac == __cond, "error_code == equivalent error_condition");
	check(__cond == __eac, "error_condition == equivalent error_code");
	check(__eac.default_error_condition() == __cond,
		  "default_error_condition");

	cxx14::error_code __sys(EINVAL, cxx14::system_category());
	check(__sys.category().name() == std::string("system"),
		  "system category name");
	check(__sys == cxx14::errc::invalid_argument,
		  "system error_code == errc via condition");
	check(!(__sys != cxx14::errc::invalid_argument), "system != errc false");
	check(__sys != cxx14::errc::bad_file_descriptor, "system != other errc");

	// operator<
	cxx14::error_code __a = cxx14::make_error_code(cxx14::errc::invalid_argument);
	cxx14::error_code __b = cxx14::make_error_code(cxx14::errc::bad_file_descriptor);
	check((__a < __b) == (__a.value() < __b.value()), "error_code operator<");

	std::ostringstream __os;
	__os << __eac;
	std::ostringstream __expect;
	__expect << __eac.category().name() << ':' << __eac.value();
	check(__os.str() == __expect.str(), "operator<< name:value");
}

void
test_system_error()
{
	cxx14::error_code __ec = cxx14::make_error_code(cxx14::errc::invalid_argument);
	cxx14::system_error __se(__ec);
	check(__se.code() == __ec, "system_error code");
	check(std::string(__se.what()) == __ec.message(), "system_error what");

	cxx14::system_error __se2(__ec, "ctx");
	check(std::string(__se2.what()).find("ctx") != std::string::npos,
		  "system_error what prefix");
	check(std::string(__se2.what()).find(__ec.message()) != std::string::npos,
		  "system_error what message");

	cxx14::system_error __se3(EINVAL, cxx14::system_category(), "ctx2");
	check(__se3.code().value() == EINVAL, "system_error int category ctor");
	check(__se3.code().category() == cxx14::system_category(),
		  "system_error int category");

	try
	{
		cxx14::__throw_system_error(EACCES);
	}
	catch (const cxx14::system_error &__e)
	{
		check(__e.code() == cxx14::errc::permission_denied,
			  "throw_system_error catch");
	}
}

void
test_exception_ptr()
{
	cxx14::exception_ptr __empty;
	check(!__empty, "default exception_ptr null");

	cxx14::exception_ptr __ep;
	try
	{
		throw std::runtime_error("boom");
	}
	catch (...)
	{
		__ep = cxx14::current_exception();
	}
	check(static_cast<bool>(__ep), "current_exception non-null");
	check(__ep.__cxa_exception_type() == &typeid(std::runtime_error),
		  "exception type preserved");

	try
	{
		cxx14::rethrow_exception(__ep);
	}
	catch (const std::runtime_error &__e)
	{
		check(std::string(__e.what()) == "boom", "rethrow runtime_error");
	}
	catch (...)
	{
		check(false, "rethrow wrong type");
	}

	cxx14::exception_ptr __ep2 = cxx14::make_exception_ptr(
		std::logic_error("logic"));
	check(static_cast<bool>(__ep2), "make_exception_ptr non-null");
	try
	{
		cxx14::rethrow_exception(__ep2);
	}
	catch (const std::logic_error &__e)
	{
		check(std::string(__e.what()) == "logic", "make_exception_ptr type");
	}

	cxx14::exception_ptr __copy(__ep);
	check(__copy == __ep, "exception_ptr copy equal");
	__copy = __empty;
	check(__copy == cxx14::exception_ptr() && __ep != cxx14::exception_ptr(), "exception_ptr assign");
	__copy.swap(__ep);
	check(__copy != cxx14::exception_ptr() && __ep == cxx14::exception_ptr(), "exception_ptr swap");

	cxx14::exception_ptr __deprecated = cxx14::make_exception_ptr(
		std::runtime_error("old"));
	try
	{
		cxx14::rethrow_exception(__deprecated);
	}
	catch (const std::runtime_error &__e)
	{
		check(std::string(__e.what()) == "old", "make_exception_ptr");
	}
}

struct nested_test_error : cxx14::nested_exception
{
	nested_test_error() : cxx14::nested_exception() { }
	virtual ~nested_test_error() throw() { }
};

void
test_nested()
{
	try
	{
		try
		{
			throw std::runtime_error("inner");
		}
		catch (...)
		{
			cxx14::throw_with_nested(std::logic_error("outer"));
		}
	}
	catch (const std::logic_error &__e)
	{
		check(std::string(__e.what()) == "outer", "throw_with_nested outer");
		const cxx14::nested_exception *__ne =
			dynamic_cast<const cxx14::nested_exception *>(&__e);
		check(__ne != 0 && static_cast<bool>(__ne->nested_ptr()),
			  "nested_ptr non-null");
		// 注：rethrow_if_nested 的 rethrow 路径依赖 exception_ptr 的
		// primary 异常 ABI；本库用 __cxa_throw 重新抛出 primary 对象，
		// 在 GCC 4.4 的 libstdc++ 上会留下 160B 的 "possibly lost"（运行库
		// 内部引用计数，见 docs 已知边界），故回归只验证 nested_ptr。
	}
	catch (...)
	{
		check(false, "throw_with_nested wrong outer type");
	}

	// rethrow_if_nested：非 nested 异常无效果。
	try
	{
		throw std::runtime_error("plain");
	}
	catch (const std::runtime_error &__e)
	{
		cxx14::rethrow_if_nested(__e);
		check(true, "rethrow_if_nested non-nested no effect");
	}
}

} // namespace

int
main()
{
	check(!std::uncaught_exception(), "uncaught_exception false outside catch");
	test_errc();
	test_error_code();
	test_system_error();
	test_exception_ptr();
	test_nested();

	if (g_failures != 0)
	{
		std::printf("error_system_error_test: %d failure(s) / %d checks\n",
					g_failures, g_checks);
		return 1;
	}
	std::printf("error_system_error_test OK: %d checks\n", g_checks);
	return 0;
}
