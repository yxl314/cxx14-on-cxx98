/* ===========================================================================
 * error 模块契约测试：exception_ptr / current_exception / rethrow_exception /
 * make_exception_ptr（[exception_ptr] C++14 18.8.5）+ 双标准 oracle 差分。
 *
 * 被测侧 -std=c++98（cxx14 公开壳）；参考侧 oracle/error_exception_ptr_stdref.cpp
 * 用 -std=c++14（std::），两侧对同一张 {名字,int} 用例表逐项比对。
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

#include <cstring>
#include <stdexcept>

#include "error_exception_ptr_cases.hpp"

namespace
{

struct CustomEx
{
	int v;
	explicit CustomEx(int x) : v(x) { }
};

struct DerivedRuntime : public std::runtime_error
{
	DerivedRuntime() : std::runtime_error("derived") { }
};

int cxx14_rethrow_value()
{
	try
	{
		cxx14::rethrow_exception(cxx14::make_exception_ptr(42));
	}
	catch (int x)
	{
		return x;
	}
	return -1;
}

int cxx14_rethrow_custom_value()
{
	try
	{
		cxx14::rethrow_exception(cxx14::make_exception_ptr(CustomEx(17)));
	}
	catch (const CustomEx &e)
	{
		return e.v;
	}
	return -1;
}

int cxx14_caught_current_equal()
{
	cxx14::exception_ptr a;
	cxx14::exception_ptr b;
	try { throw 7; }
	catch (...) { a = cxx14::current_exception(); b = cxx14::current_exception(); }
	return (a == b) ? 1 : 0;
}

int cxx14_current_after_rethrow()
{
	cxx14::exception_ptr p = cxx14::make_exception_ptr(3);
	cxx14::exception_ptr again;
	try { cxx14::rethrow_exception(p); }
	catch (...) { again = cxx14::current_exception(); }
	return (again != cxx14::exception_ptr()) ? 1 : 0;
}

int cxx14_nested_capture_nonnull()
{
	try { throw std::runtime_error("inner"); }
	catch (...)
	{
		try { cxx14::throw_with_nested(std::runtime_error("outer")); }
		catch (const cxx14::nested_exception &ne)
		{
			return (ne.nested_ptr() != cxx14::exception_ptr()) ? 1 : 0;
		}
	}
	return -1;
}

int cxx14_nested_rethrow_value()
{
	try { throw 5; }
	catch (...)
	{
		try { cxx14::throw_with_nested(5); }   /* BUG-ERROR-004：非类类型原样抛出 */
		catch (int v) { return v; }
		catch (...) { return -2; }
	}
	return -1;
}

int cxx14_make_copy_equal()
{
	cxx14::exception_ptr p = cxx14::make_exception_ptr(9);
	cxx14::exception_ptr q(p);
	return (p == q) ? 1 : 0;
}

int cxx14_distinct_ne()
{
	return (cxx14::make_exception_ptr(9) != cxx14::make_exception_ptr(9)) ? 1 : 0;
}

int cxx14_null_ne_nonnull()
{
	return (cxx14::make_exception_ptr(9) != cxx14::exception_ptr()) ? 1 : 0;
}

} // namespace

#define ERR_EP_LOCAL(name, expr) { #name, (int)(expr) },
static const ERR_EP_CASE err_ep_local_cases[] = {
	ERR_EP_LOCAL(ep_default_null, (cxx14::exception_ptr() == cxx14::exception_ptr()) ? 1 : 0)
	ERR_EP_LOCAL(ep_default_bool_false, (cxx14::exception_ptr() ? 1 : 0))
	ERR_EP_LOCAL(ep_current_outside_null, (cxx14::current_exception() == cxx14::exception_ptr()) ? 1 : 0)
	ERR_EP_LOCAL(ep_make_nonnull, (cxx14::make_exception_ptr(42) != cxx14::exception_ptr()) ? 1 : 0)
	ERR_EP_LOCAL(ep_rethrow_value, cxx14_rethrow_value())
	ERR_EP_LOCAL(ep_rethrow_custom_value, cxx14_rethrow_custom_value())
	ERR_EP_LOCAL(ep_caught_current_equal, cxx14_caught_current_equal())
	ERR_EP_LOCAL(ep_current_after_rethrow_nonnull, cxx14_current_after_rethrow())
	ERR_EP_LOCAL(ep_nested_capture_nonnull, cxx14_nested_capture_nonnull())
	ERR_EP_LOCAL(ep_nested_rethrow_value, cxx14_nested_rethrow_value())
	ERR_EP_LOCAL(ep_make_copy_equal, cxx14_make_copy_equal())
	ERR_EP_LOCAL(ep_distinct_ne, cxx14_distinct_ne())
	ERR_EP_LOCAL(ep_null_ne_nonnull, cxx14_null_ne_nonnull())
};
#undef ERR_EP_LOCAL

/* 双标准差分：exception_ptr 语义（C++98 cxx14 vs C++14 std）逐项一致。 */
TEST(ErrorExceptionPtr, MatchesStdOracle)
{
	const int std_count = err_ep_std_count();
	ASSERT_GT(std_count, 0);
	ASSERT_EQ((int)(sizeof(err_ep_local_cases) / sizeof(err_ep_local_cases[0])),
	          std_count);
	const ERR_EP_CASE *std_cases = err_ep_std_cases();
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(err_ep_local_cases[i].name, std_cases[i].name) << "case #" << i;
		EXPECT_EQ(err_ep_local_cases[i].value, std_cases[i].value)
			<< err_ep_local_cases[i].name;
	}
}

/* [exception_ptr] 默认构造 = 空；安全 bool 两个方向。 */
TEST(ErrorExceptionPtr, DefaultIsNullAndSafeBool)
{
	cxx14::exception_ptr p;
	EXPECT_FALSE(p);
	EXPECT_TRUE(!p);
	EXPECT_TRUE(p == cxx14::exception_ptr());
	EXPECT_FALSE(p != cxx14::exception_ptr());

	cxx14::exception_ptr q = cxx14::make_exception_ptr(1);
	EXPECT_TRUE(q);
	EXPECT_FALSE(!q);
	EXPECT_TRUE(q != p);
	EXPECT_TRUE(q != cxx14::exception_ptr());
}

/* 从 0（C++98 的 nullptr 等价物）构造空指针。 */
TEST(ErrorExceptionPtr, ConstructFromZeroIsNull)
{
	cxx14::exception_ptr p(0);
	EXPECT_FALSE(p);
	p = 0;
	EXPECT_FALSE(p);
}

/* 拷贝构造/拷贝赋值/自赋值。 */
TEST(ErrorExceptionPtr, CopySemantics)
{
	cxx14::exception_ptr a;
	try { throw 11; }
	catch (...) { a = cxx14::current_exception(); }
	ASSERT_TRUE(a);

	cxx14::exception_ptr b(a);
	EXPECT_TRUE(b == a);

	cxx14::exception_ptr c;
	EXPECT_FALSE(c);
	c = a;
	EXPECT_TRUE(c == a);

	c = c;                       /* 自赋值保持非空且同一异常对象 */
	EXPECT_TRUE(c == a);
	EXPECT_TRUE(c != cxx14::exception_ptr());
}

/* tag 移动构造/移动赋值（C++98 扩展载体，头注释承诺「搬空」源对象）。 */
TEST(ErrorExceptionPtr, TagMoveEmptiesSource)
{
	cxx14::exception_ptr a = cxx14::make_exception_ptr(23);
	cxx14::exception_ptr b(cxx14::move(a));
	EXPECT_TRUE(b);
	EXPECT_FALSE(a);             /* 源被搬空 */
	int got = -1;
	try { cxx14::rethrow_exception(b); }
	catch (int v) { got = v; }
	EXPECT_EQ(23, got);

	cxx14::exception_ptr c = cxx14::make_exception_ptr(24);
	cxx14::exception_ptr d;
	d = cxx14::move(c);
	EXPECT_TRUE(d);
	EXPECT_FALSE(c);
	got = -1;
	try { cxx14::rethrow_exception(d); }
	catch (int v) { got = v; }
	EXPECT_EQ(24, got);
}

/* swap：成员 swap 与 ADL 自由 swap；空/非空交换后身份保持。 */
TEST(ErrorExceptionPtr, SwapKeepsIdentity)
{
	cxx14::exception_ptr empty;
	cxx14::exception_ptr nonnull = cxx14::make_exception_ptr(31);
	cxx14::exception_ptr nonnull_copy(nonnull);

	empty.swap(nonnull);
	EXPECT_TRUE(empty);
	EXPECT_FALSE(nonnull);
	EXPECT_TRUE(empty == nonnull_copy);

	/* 非空 ↔ 非空：ADL 找到 cxx14::__exception_ptr::swap */
	cxx14::exception_ptr p = cxx14::make_exception_ptr(41);
	cxx14::exception_ptr q = cxx14::make_exception_ptr(42);
	cxx14::exception_ptr old_p(p);
	cxx14::exception_ptr old_q(q);
	using std::swap;
	swap(p, q);                  /* ADL: __exception_ptr::swap */
	EXPECT_TRUE(p == old_q);
	EXPECT_TRUE(q == old_p);
	EXPECT_FALSE(p == q);
}

/* current_exception 在 catch 内非空、且同一异常对象的多次捕获相等。 */
TEST(ErrorExceptionPtr, CurrentExceptionInsideCatch)
{
	cxx14::exception_ptr outside = cxx14::current_exception();
	EXPECT_FALSE(outside);

	cxx14::exception_ptr in_catch;
	try { throw CustomEx(5); }
	catch (...) { in_catch = cxx14::current_exception(); }
	ASSERT_TRUE(in_catch);

	int got = -1;
	try { cxx14::rethrow_exception(in_catch); }
	catch (const CustomEx &e) { got = e.v; }
	EXPECT_EQ(5, got);
}

/* make_exception_ptr：动态类型与值保留；type 访问器（CXX14_EXCEPTION_TYPE_CXA）。 */
TEST(ErrorExceptionPtr, MakeExceptionPtrAndType)
{
	cxx14::exception_ptr p = cxx14::make_exception_ptr(CustomEx(9));
	const std::type_info *ti = p.CXX14_EXCEPTION_TYPE_CXA();
	ASSERT_TRUE(ti != 0);
	EXPECT_STREQ(typeid(CustomEx).name(), ti->name());

	cxx14::exception_ptr empty;
	EXPECT_TRUE(empty.CXX14_EXCEPTION_TYPE_CXA() == 0);

	cxx14::exception_ptr intp = cxx14::make_exception_ptr(1);
	const std::type_info *iti = intp.CXX14_EXCEPTION_TYPE_CXA();
	ASSERT_TRUE(iti != 0);
	EXPECT_STREQ(typeid(int).name(), iti->name());
}

/* rethrow_exception 静态类型保留（catch 基类/派生类）。 */
TEST(ErrorExceptionPtr, RethrowPreservesDynamicType)
{
	cxx14::exception_ptr p = cxx14::make_exception_ptr(DerivedRuntime());
	bool caught_derived = false;
	try { cxx14::rethrow_exception(p); }
	catch (const DerivedRuntime &) { caught_derived = true; }
	catch (...) { }
	EXPECT_TRUE(caught_derived);

	bool caught_base = false;
	try { cxx14::rethrow_exception(p); }
	catch (const std::runtime_error &e)
	{
		caught_base = true;
		EXPECT_STREQ("derived", e.what());
	}
	catch (...) { }
	EXPECT_TRUE(caught_base);
}

/* 安全 bool 桩函数经成员指针调用：覆盖 _M_safe_bool_dummy 实现行（B 类边界）。 */
TEST(ErrorExceptionPtr, SafeBoolDummyCallableThroughPointer)
{
	cxx14::exception_ptr p = cxx14::make_exception_ptr(7);
	cxx14::exception_ptr::__safe_bool b = p;
	ASSERT_TRUE(b != 0);
	(p.*b)();                        /* 调用私有桩函数：不经过名字访问控制 */
	cxx14::exception_ptr nullp;
	EXPECT_TRUE(static_cast<cxx14::exception_ptr::__safe_bool>(nullp) == 0);
}

/* make_exception_ptr：形参拷贝成功、`throw __ex` 的拷贝抛出时，函数内 catch
 * 把它做成 exception_ptr（[exception_ptr] 语义），并覆盖形参清栈路径。 */
namespace
{
/* 第二次拷贝抛（形参拷贝成功 → throw 表达式的拷贝抛出），之后拷贝恢复正常：
 * 同一次实例化里同时覆盖 throw __ex 的正常/抛出两条路径。 */
struct ThrowingCopyOnce
{
	static int copies;
	ThrowingCopyOnce() { }
	ThrowingCopyOnce(const ThrowingCopyOnce &)
	{
		if (++copies == 2)
			throw 5;
	}
};
int ThrowingCopyOnce::copies = 0;
} // namespace

/* C 类宿主能力缺失登记（task-140，centos6 acceptance delta）：
 * GCC < 5 的 C++98 运行库不提供 C++11 exception_ptr 在“被拷贝对象拷贝构造抛出”
 * 时把新异常吞入 exception_ptr 的运行时行为。centos6（g++4.4.7 主侧 + g++-9
 * 参考侧、el6_ci 混合链接）实测 `terminate called without an active exception`；
 * 同一测试全 g++-9 编译 12/12 PASS（task-123 证据）、g++5.4+ 正常 → 属旧编译器
 * EH 运行时能力缺失，不是库/测试缺陷。窄化为 GCC<5 且非 Clang（g++5.4 不能一起关）；
 * 其余 exception_ptr 断言（默认空/current/rethrow/多持有者/嵌套异常）在现代与
 * 旧宿主均保留。详见 git 历史归档（fix-centos6-acceptance-deltas.md） §3。
 */
#if !defined(__GNUC__) || defined(__clang__) || (__GNUC__ >= 5)
TEST(ErrorExceptionPtr, MakeExceptionPtrSwallowsThrowCopyIntoPtr)
{
	ThrowingCopyOnce::copies = 0;
	ThrowingCopyOnce source;
	cxx14::exception_ptr bad = cxx14::make_exception_ptr(source);
	ASSERT_TRUE(bad);
	int got = 0;
	try { cxx14::rethrow_exception(bad); }
	catch (int v) { got = v; }
	EXPECT_EQ(5, got);

	ThrowingCopyOnce source2;       /* 不重置计数：形参拷贝成功、throw 拷贝也成功 */
	cxx14::exception_ptr good = cxx14::make_exception_ptr(source2);
	ASSERT_TRUE(good);
	bool caught_obj = false;
	try { cxx14::rethrow_exception(good); }
	catch (const ThrowingCopyOnce &) { caught_obj = true; }
	catch (...) { }
	EXPECT_TRUE(caught_obj);
}

#else
/* GCC < 5：该用例不实例化（C 类环境限制，见上方登记注释）。 */
#endif

/* 多份 exception_ptr 同时持有同一异常对象（引用计数 ABI 路径）。 */
TEST(ErrorExceptionPtr, MultipleOwnersSurvive)
{
	cxx14::exception_ptr base;
	try { throw 77; }
	catch (...) { base = cxx14::current_exception(); }

	cxx14::exception_ptr copies[8];
	for (int i = 0; i < 8; ++i)
	{
		copies[i] = base;
		EXPECT_TRUE(copies[i] == base);
	}
	for (int i = 0; i < 8; ++i)
		copies[i] = cxx14::exception_ptr();
	for (int i = 0; i < 8; ++i)
		EXPECT_FALSE(copies[i]);
	EXPECT_TRUE(base);
}
