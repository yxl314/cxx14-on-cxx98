// -*- C++ -*-
// ===========================================================================
// hunt_error_code_cxx98.cpp —— 老宿主（libstdc++ 4.4.7，无 C++11
// <system_error> 的 std::error_code/std::errc）上的 cxx14-only 语义自检。
//
// 预期值按 C++14 [syserr] 标准语义手工编码（无 std oracle）；用于验证
// gcc 4.4.7 / clang 3.4（-std=c++98）编译与运行语义，不替代现代宿主差分。
// ===========================================================================
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>

#include <cxx14/error/error.hpp>

static int g_checks = 0;
static int g_fail = 0;

static void
report(bool ok, const char* what, int line)
{
	++g_checks;
	if (!ok)
	{
		++g_fail;
		std::printf("FAIL %s:%d: %s\n", __FILE__, line, what);
	}
}
#define CHECK(cond) report((cond), #cond, __LINE__)
#define CHECK_EQ(a, b) \
	do { \
		long _a = (long)(a); \
		long _b = (long)(b); \
		++g_checks; \
		if (_a != _b) \
		{ \
			++g_fail; \
			std::printf("FAIL %s:%d: %s == %s (%ld != %ld)\n", \
			            __FILE__, __LINE__, #a, #b, _a, _b); \
		} \
	} while (0)

int
main()
{
	// errc 常量 = 宿主 errno 值。
	CHECK_EQ((int)cxx14::errc::no_such_file_or_directory, ENOENT);
	CHECK_EQ((int)cxx14::errc::invalid_argument, EINVAL);
	CHECK_EQ((int)cxx14::errc::not_enough_memory, ENOMEM);
	CHECK_EQ((int)cxx14::errc::resource_unavailable_try_again, EAGAIN);
	CHECK_EQ((int)cxx14::errc::timed_out, ETIMEDOUT);
	CHECK_EQ((int)cxx14::errc::operation_would_block, EWOULDBLOCK);

	// 类别名字与单例身份。
	const cxx14::error_category& g = cxx14::generic_category();
	const cxx14::error_category& s = cxx14::system_category();
	CHECK(std::strcmp(g.name(), "generic") == 0);
	CHECK(std::strcmp(s.name(), "system") == 0);
	CHECK(&g == &cxx14::generic_category());
	CHECK(&s == &cxx14::system_category());
	CHECK(&g != &s);

	// default_error_condition 的标准 POSIX 映射（errno 域 → generic）。
	CHECK_EQ(s.default_error_condition(ENOENT).value(), ENOENT);
	CHECK(std::strcmp(s.default_error_condition(ENOENT).category().name(),
	                  "generic") == 0);
	CHECK_EQ(g.default_error_condition(ENOENT).value(), ENOENT);
	CHECK(std::strcmp(g.default_error_condition(ENOENT).category().name(),
	                  "generic") == 0);

	// BUG-ERROR-009 语义（C++14 [syserr.errcat.virtuals]/7）：
	const cxx14::error_code generic_enoent(ENOENT, g);
	CHECK(!s.equivalent(generic_enoent, ENOENT));      // 类别不同 → false
	const cxx14::error_code system_enoent(ENOENT, s);
	CHECK(s.equivalent(system_enoent, ENOENT));        // 同类别同值 → true
	CHECK(!s.equivalent(system_enoent, EACCES));       // 同类别异值 → false
	CHECK(s.equivalent(ENOENT,
	                   cxx14::error_condition(ENOENT, g)));   // POSIX 正向 true
	CHECK(!s.equivalent(ENOENT,
	                    cxx14::error_condition(ENOENT, s)));  // system 条件 false
	CHECK(!g.equivalent(generic_enoent, ENOENT + 1));

	// 四类比较运算符的基本分支。
	CHECK(generic_enoent == generic_enoent);
	CHECK(!(generic_enoent == cxx14::error_code(EACCES, g)));
	CHECK(generic_enoent == cxx14::error_condition(ENOENT, g));
	CHECK(cxx14::error_condition(ENOENT, g) == generic_enoent);
	CHECK(generic_enoent
	      == cxx14::make_error_condition(
	             cxx14::errc::no_such_file_or_directory));
	CHECK(!(generic_enoent
	        == cxx14::error_condition(ENOENT, s)));
	CHECK(generic_enoent != cxx14::error_condition(EACCES, g));
	CHECK(!cxx14::error_code());
	CHECK(cxx14::error_code(EINVAL, g));

	// 消息：errno 域文本 = strerror；与 std::string 比较。
	const std::string sys_msg = s.message(ENOENT);
	const std::string gen_msg = g.message(ENOENT);
	CHECK(!sys_msg.empty());
	CHECK_EQ(sys_msg == ::std::strerror(ENOENT), 1);
	CHECK_EQ(gen_msg == ::std::strerror(ENOENT), 1);
	CHECK(!s.message(0).empty());
	// 越界值：strerror 实现定义文本（GCC 6.4 语义：恒 generic 条件）。
	CHECK(!s.message(1000).empty());
	CHECK(std::strcmp(s.default_error_condition(1000).category().name(),
	                  "generic") == 0);

	// system_error：六个构造器 + what() 形制 + code()。
	cxx14::system_error e0;
	CHECK_EQ(e0.code().value(), 0);
	cxx14::system_error e1(system_enoent);
	CHECK_EQ(e1.code().value(), ENOENT);
	CHECK_EQ(e1.what() == sys_msg, 1);
	cxx14::system_error e2(system_enoent, "ctx");
	CHECK_EQ(e2.what() == (cxx14::string("ctx: ") + sys_msg), 1);
	cxx14::system_error e3(system_enoent, cxx14::string("ctx2"));
	CHECK_EQ(e3.what() == (cxx14::string("ctx2: ") + sys_msg), 1);
	cxx14::system_error e4(ENOENT, s);
	CHECK_EQ(e4.what() == sys_msg, 1);
	cxx14::system_error e5(ENOENT, s, "ctx3");
	CHECK_EQ(e5.what() == (cxx14::string("ctx3: ") + sys_msg), 1);
	cxx14::system_error e6(ENOENT, s, cxx14::string("ctx4"));
	CHECK_EQ(e6.what() == (cxx14::string("ctx4: ") + sys_msg), 1);
	cxx14::system_error ecopy(e2);
	CHECK_EQ(ecopy.what() == e2.what(), 1);
	try
	{
		cxx14::__throw_system_error(ENOENT);
		CHECK(false);
	}
	catch (const cxx14::system_error& ex)
	{
		CHECK_EQ(ex.code().value(), ENOENT);
	}

	// 流输出 "category:value"。
	{
		std::ostringstream os;
		os << cxx14::error_code(ENOENT, s);
		char expected[64];
		std::sprintf(expected, "system:%d", (int)ENOENT);
		CHECK_EQ(os.str() == cxx14::string(expected), 1);
	}

	// traits：errc 只能作 condition 枚举，不能作 code 枚举。
	CHECK(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value);
	CHECK(!cxx14::is_error_code_enum<cxx14::errc::_enum>::value);

	// 自定义类别：基类默认虚函数与身份比较。
	struct CustomCat : public cxx14::error_category
	{
		virtual const char* name() const throw() { return "custom"; }
		virtual std::string message(int i) const
		{ return std::string(i ? "custom:x" : "custom:0"); }
	};
	static CustomCat c1;
	static CustomCat c2;
	cxx14::error_code cc(5, c1);
	CHECK_EQ(cc.value(), 5);
	CHECK(std::strcmp(cc.message().c_str(), "custom:x") == 0);
	CHECK(&cc.default_error_condition().category() == &c1);
	CHECK_EQ(cc.default_error_condition().value(), 5);
	CHECK(c1.equivalent(cc, 5));
	CHECK(!c1.equivalent(cc, 6));
	CHECK(!(c1 == c2));
	CHECK(c1 == c1);

	// bad_alloc 语义（throw_helpers）。
	bool bad_ok = false;
	try { cxx14::detail::error::__throw_bad_alloc(); }
	catch (const std::bad_alloc&) { bad_ok = true; }
	CHECK(bad_ok);

	std::printf("[hunt_error_code_cxx98] checks=%d fail=%d (no-std-oracle)\n",
	            g_checks, g_fail);
	return g_fail == 0 ? 0 : 1;
}
