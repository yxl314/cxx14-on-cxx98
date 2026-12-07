/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 5：error + exception 流
 *
 * 真实场景：服务端错误处理——错误码表 + system_error 抛出/捕获、异常链
 * （nested_exception）跨线程经 exception_ptr 传播、future 异常再抛出。
 * 调用链跨 5 个模块：
 *   error（error_code/errc/make_error_code/system_error/exception_ptr/
 *   nested_exception） + concurrency（thread/future/promise） + container
 *   （map 错误码表） + utility（pair 码值登记） + functional（错误处理器
 *   function）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>

namespace
{

struct CustomError
{
	int code;
	explicit CustomError(int c) : code(c) {}
};

/* 工作线程可调用体：线程函数对象（C++98 无 lambda）。 */
struct ThrowAndCapture
{
	cxx14::exception_ptr *out;
	explicit ThrowAndCapture(cxx14::exception_ptr *p) : out(p) {}
	void operator()() const
	{
		try
		{
			throw CustomError(7);
		}
		catch (...)
		{
			*out = cxx14::current_exception();
		}
	}
};

struct SetExceptionWorker
{
	cxx14::promise<int> *prom;
	explicit SetExceptionWorker(cxx14::promise<int> *p) : prom(p) {}
	void operator()() const
	{
		prom->set_exception(cxx14::make_exception_ptr(CustomError(11)));
	}
};

} // namespace

TEST(IntegrationErrorExceptionFlow, ErrorCodeTableAndSystemError)
{
	/* errc -> error_code -> 描述表（container + error）。 */
	typedef cxx14::map<int, std::string> CodeTable;
	CodeTable table;
	table.insert(cxx14::make_pair(
		cxx14::make_error_code(cxx14::errc::invalid_argument).value(),
		std::string("invalid argument")));
	table.insert(cxx14::make_pair(
		cxx14::make_error_code(cxx14::errc::file_exists).value(),
		std::string("file exists")));

	cxx14::error_code ec = cxx14::make_error_code(cxx14::errc::invalid_argument);
	EXPECT_TRUE(ec);
	EXPECT_EQ(table[ec.value()], "invalid argument");
	EXPECT_TRUE(ec == cxx14::errc::invalid_argument);
	EXPECT_FALSE(ec == cxx14::errc::file_exists);
	EXPECT_FALSE(ec.message().empty());

	/* system_error 抛出 -> 捕获 -> 按错误码分类处理。 */
	bool caught = false;
	try
	{
		throw cxx14::system_error(ec, "open failed");
	}
	catch (const cxx14::system_error &se)
	{
		caught = true;
		EXPECT_EQ(ec, se.code());
		EXPECT_TRUE(std::string(se.what()).find("open failed") != std::string::npos);
	}
	EXPECT_TRUE(caught);

	/* error_code::clear / 默认构造为成功。 */
	cxx14::error_code ok;
	EXPECT_FALSE(ok);
	EXPECT_EQ(0, ok.value());
	ok = ec;
	EXPECT_TRUE(ok);
	ok.clear();
	EXPECT_FALSE(ok);
}

TEST(IntegrationErrorExceptionFlow, NestedExceptionChain)
{
	/* 内层异常 -> throw_with_nested 包外层 -> 捕获外层后逐层 rethrow_if_nested。 */
	bool outer_caught = false;
	bool inner_caught = false;
	try
	{
		try
		{
			throw CustomError(1);
		}
		catch (...)
		{
			cxx14::throw_with_nested(
				cxx14::system_error(cxx14::make_error_code(cxx14::errc::io_error), "layer-outer"));
		}
	}
	catch (const cxx14::system_error &e)
	{
		outer_caught = true;
		EXPECT_TRUE(std::string(e.what()).find("layer-outer") != std::string::npos);
		try
		{
			cxx14::rethrow_if_nested(e);
		}
		catch (const CustomError &inner)
		{
			inner_caught = true;
			EXPECT_EQ(1, inner.code);
		}
	}
	EXPECT_TRUE(outer_caught);
	EXPECT_TRUE(inner_caught);
}

TEST(IntegrationErrorExceptionFlow, ExceptionPtrAcrossThread)
{
	/* 工作线程捕获异常 -> exception_ptr 跨线程 -> 主线程 rethrow 处理。 */
	cxx14::exception_ptr captured;
	ThrowAndCapture job(&captured);
	cxx14::thread worker(job);
	worker.join();
	ASSERT_TRUE(captured != cxx14::exception_ptr());

	bool rethrown = false;
	try
	{
		cxx14::rethrow_exception(captured);
	}
	catch (const CustomError &e)
	{
		rethrown = true;
		EXPECT_EQ(7, e.code);
	}
	EXPECT_TRUE(rethrown);

	/* make_exception_ptr 直接构造，不抛即得。 */
	cxx14::exception_ptr made = cxx14::make_exception_ptr(CustomError(3));
	EXPECT_TRUE(made != cxx14::exception_ptr());
	int code = -1;
	try
	{
		cxx14::rethrow_exception(made);
	}
	catch (const CustomError &e)
	{
		code = e.code;
	}
	EXPECT_EQ(3, code);
}

TEST(IntegrationErrorExceptionFlow, FuturePropagatesExceptionPtr)
{
	/* promise.set_exception -> future.get() 重抛原始异常（concurrency+error）。 */
	cxx14::promise<int> prom;
	cxx14::future<int> fut = prom.get_future();
	SetExceptionWorker setter_job(&prom);
	cxx14::thread setter(setter_job);
	setter.join();

	bool caught = false;
	try
	{
		fut.get();
	}
	catch (const CustomError &e)
	{
		caught = true;
		EXPECT_EQ(11, e.code);
	}
	EXPECT_TRUE(caught);

	/* 正常路径对照：set_value -> get 得到值。 */
	cxx14::promise<int> prom2;
	cxx14::future<int> fut2 = prom2.get_future();
	prom2.set_value(42);
	EXPECT_EQ(42, fut2.get());
}
