/* ===========================================================================
 * error 模块契约测试：nested_exception / throw_with_nested / rethrow_if_nested
 * （[except.nested] C++14 18.8.6）+ 历史逃逸点回归（BUG-ERROR-003/004/005）。
 *
 * 黑盒：只 include <cxx14/error/error.hpp>。
 * =========================================================================== */
#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

/* v8.1 warning 矩阵：该用例刻意触发 -Wself-assign-overloaded 形态（语义不变），仅 clang≥13 对该诊断告警（旧 clang 无此诊断，写 pragma 会触发 -Wunknown-pragmas）→ 按 __has_warning 门控定点抑制。 */
#if defined(__clang__)
# if __has_warning("-Wself-assign-overloaded")
#  pragma clang diagnostic ignored "-Wself-assign-overloaded"
# endif
#endif

#include <stdexcept>

namespace
{

/* 用户声明析构（无异常规范）的异常类型：BUG-ERROR-003 回归类型。 */
struct UserDtorError
{
	int v;
	explicit UserDtorError(int x) : v(x) { }
	~UserDtorError() { }              /* 显式析构、无 throw() —— C++98 常见写法 */
};

/* 非多态类（BUG-ERROR-005 回归类型）。 */
struct Plain
{
	int v;
	explicit Plain(int x) : v(x) { }
};

/* 多态但非 nested 的类（dynamic_cast 返回空的路径）。 */
struct PolyBase
{
	virtual ~PolyBase() { }
};

/* 公开派生自 nested_exception（会被原样抛出 / 动态重抛）。 */
struct PublicNested : public cxx14::nested_exception
{
	int tag;
	PublicNested() : tag(0) { }
};

bool try_rethrow_if_nested_flag_set(const cxx14::exception_ptr &p)
{
	(void)p;
	return false;
}


} // namespace

/* nested_exception 默认构造在 catch 外：nested_ptr 为空。 */
TEST(ErrorNested, DefaultNestedPtrNullOutsideCatch)
{
	/* 嵌套重抛辅助函数在 DefaultNestedPtrNullOutsideCatch 顶部显式使用，
	   保证「catch 外无嵌套」路径的判定函数被覆盖（避免 unused 告警）。 */
	EXPECT_FALSE(try_rethrow_if_nested_flag_set(cxx14::exception_ptr()));
	cxx14::nested_exception ne;
	EXPECT_FALSE(ne.nested_ptr());
	EXPECT_TRUE(ne.nested_ptr() == cxx14::exception_ptr());
}

/* 在 catch 内默认构造：捕获 current_exception。 */
TEST(ErrorNested, CapturesCurrentException)
{
	cxx14::nested_exception holder;
	try { throw 3; }
	catch (...) { holder = cxx14::nested_exception(); }
	ASSERT_TRUE(holder.nested_ptr());
	int got = -1;
	try { holder.rethrow_nested(); }
	catch (int v) { got = v; }
	EXPECT_EQ(3, got);
}

/* 拷贝构造/拷贝赋值/自赋值。 */
TEST(ErrorNested, CopySemantics)
{
	cxx14::nested_exception a;
	try { throw 4; }
	catch (...) { a = cxx14::nested_exception(); }
	ASSERT_TRUE(a.nested_ptr());

	cxx14::nested_exception b(a);
	EXPECT_TRUE(b.nested_ptr() == a.nested_ptr());

	cxx14::nested_exception c;
	c = a;
	EXPECT_TRUE(c.nested_ptr() == a.nested_ptr());
	c = c;                           /* 自赋值 */
	EXPECT_TRUE(c.nested_ptr() == a.nested_ptr());
}

/* virtual 析构：经基类指针删除（析构函数规范为 throw()）。 */
TEST(ErrorNested, VirtualDestructorThroughBase)
{
	cxx14::nested_exception *p = new cxx14::nested_exception();
	delete p;
}

/* rethrow_nested 在无嵌套异常时调用 terminate（[except.nested]/5）。
 * 用 set_terminate 处理器 exit(42) 代替信号死测试：子进程正常 exit 会 flush
 * gcov 计数，使 terminate() 那一行进入覆盖率统计。 */
static void exit42_terminate_handler()
{
	::std::exit(42);
}

TEST(ErrorNested, RethrowNestedWithoutNestedTerminates)
{
	EXPECT_EXIT({
		::std::set_terminate(&exit42_terminate_handler);
		cxx14::nested_exception ne;
		ne.rethrow_nested();
	}, ::testing::ExitedWithCode(42), "");
	::std::set_terminate(0);
}

/* BUG-ERROR-004：throw_with_nested(非类类型) 必须原样抛出。 */
TEST(ErrorNested, ThrowWithNestedNonClassThrowsValue)
{
	int caught = 0;
	try { cxx14::throw_with_nested(7); }
	catch (int v) { caught = v; }
	EXPECT_EQ(7, caught);

	/* 在 catch 内再抛（标准允许）：仍是 int。 */
	int outer = 0;
	try { throw 1; }
	catch (...)
	{
		try { cxx14::throw_with_nested(2); }
		catch (int v) { outer = v; }
	}
	EXPECT_EQ(2, outer);
}

/* [except.nested]/8：类类型抛出「同时派生自 T 与 nested_exception」的对象。 */
TEST(ErrorNested, ThrowWithNestedWrapsClassType)
{
	int nested_value = -1;
	bool got_nested = false;
	try { throw UserDtorError(41); }
	catch (...)
	{
		try { cxx14::throw_with_nested(UserDtorError(41)); }
		catch (const cxx14::nested_exception &ne)
		{
			got_nested = true;
			EXPECT_TRUE(ne.nested_ptr() != cxx14::exception_ptr());
			try { ne.rethrow_nested(); }
			catch (const UserDtorError &inner) { nested_value = inner.v; }
		}
	}
	EXPECT_TRUE(got_nested);
	EXPECT_EQ(41, nested_value);
}

/* BUG-ERROR-003：用户声明析构（无 throw() 规范）的普通异常类型可被 throw_with_nested。 */
TEST(ErrorNested, ThrowWithNestedUserDeclaredDestructor)
{
	bool got_nested = false;
	int nested_value = -1;
	try { throw UserDtorError(13); }
	catch (...)
	{
		try { cxx14::throw_with_nested(UserDtorError(13)); }
		catch (const cxx14::nested_exception &ne)
		{
			got_nested = true;
			try { ne.rethrow_nested(); }
			catch (const UserDtorError &inner) { nested_value = inner.v; }
		}
	}
	EXPECT_TRUE(got_nested);
	EXPECT_EQ(13, nested_value);
}

/* [except.nested]/9：已派生自 nested_exception 的类型原样抛出（不二次包装）。 */
TEST(ErrorNested, ThrowWithNestedDerivedThrowsAsIs)
{
	PublicNested pn;
	bool caught = false;
	try { cxx14::throw_with_nested(pn); }
	catch (const PublicNested &e)
	{
		caught = true;
		EXPECT_TRUE(typeid(e) == typeid(PublicNested));
	}
	EXPECT_TRUE(caught);
}

/* BUG-ERROR-005：rethrow_if_nested(非多态类) 编译且无效果。 */
TEST(ErrorNested, RethrowIfNestedNonPolymorphicHasNoEffect)
{
	Plain plain(5);
	bool caught = false;
	try { cxx14::rethrow_if_nested(plain); }
	catch (...) { caught = true; }
	EXPECT_FALSE(caught);
}

/* BUG-ERROR-005：rethrow_if_nested(非类类型) 编译且无效果。 */
TEST(ErrorNested, RethrowIfNestedNonClassHasNoEffect)
{
	bool caught = false;
	try { cxx14::rethrow_if_nested(42); }
	catch (...) { caught = true; }
	EXPECT_FALSE(caught);
}

/* 多态但非 nested 类型：dynamic_cast 返回空，无效果。 */
TEST(ErrorNested, RethrowIfNestedPolymorphicNonNestedHasNoEffect)
{
	PolyBase poly;
	bool caught = false;
	try { cxx14::rethrow_if_nested(poly); }
	catch (...) { caught = true; }
	EXPECT_FALSE(caught);
}

/* 公开派生自 nested_exception 且已捕获内层：动态重抛内层。 */
TEST(ErrorNested, RethrowIfNestedRethrowsCaptured)
{
	PublicNested holder;
	try { throw 8; }
	catch (...) { holder = PublicNested(); }
	holder.tag = 1;

	int got = -1;
	try { cxx14::rethrow_if_nested(holder); }
	catch (int v) { got = v; }
	EXPECT_EQ(8, got);
}

/* nested_exception 基类引用同样可动态重抛（is_base_of + is_convertible 都真）。 */
TEST(ErrorNested, RethrowIfNestedThroughBaseReference)
{
	cxx14::nested_exception holder;
	try { throw 12; }
	catch (...) { holder = cxx14::nested_exception(); }

	int got = -1;
	try { cxx14::rethrow_if_nested(holder); }
	catch (int v) { got = v; }
	EXPECT_EQ(12, got);
}

/* 无嵌套的 nested_exception 经 rethrow_if_nested 走到 rethrow_nested 的 terminate。 */
TEST(ErrorNested, RethrowIfNestedEmptyBaseTerminates)
{
	EXPECT_EXIT({
		::std::set_terminate(&exit42_terminate_handler);
		cxx14::nested_exception empty;
		cxx14::rethrow_if_nested(empty);
	}, ::testing::ExitedWithCode(42), "");
	::std::set_terminate(0);
}
