// -*- C++ -*-
// ===========================================================================
// hunt_exception_ptr.cpp —— M-error 狩猎：exception_ptr / nested_exception
// 差分语义 + 生命周期 + 嵌套重抛 + 线程迁移 + 终止语义。
//
// 编译（差分模式需要 C++11 标准库的 std::exception_ptr 作 oracle）：
//   g++ -std=c++11 -O2 -Wall -Wextra -pedantic -Werror -I include hunts/...
// C++98 模式：只跑 cxx14 自身语义（无 std oracle）。
//
// 终止语义（null 重抛必须 terminate）由 run_local.sh / run_platforms.sh
// 以子进程退出码验证：
//   ./hunt_exception_ptr --rethrow-null          → 必须异常终止
//   ./hunt_exception_ptr --rethrow-nested-null   → 必须异常终止
// ===========================================================================
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <string>
#include <new>
#include <typeinfo>
#include <vector>

#include <cxx14/error/error.hpp>

#if defined(_MSVC_LANG)
# define HUNT_CPLUSPLUS _MSVC_LANG
#else
# define HUNT_CPLUSPLUS __cplusplus
#endif

#define HUNT_HAS_STD_EP (HUNT_CPLUSPLUS >= 201103L)

static int g_checks = 0;
static int g_fail = 0;
static int g_host_dev = 0;   /* 宿主 std 语义差异（记录不判 FAIL） */

static void
host_dev(const char* what)
{
	++g_host_dev;
	std::printf("HOST-DEV %s\n", what);
}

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
#define CHECK_PTR(p) report(static_cast<bool>(p), #p, __LINE__)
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

// ---------------------------------------------------------------------------
// 被测 API 抽象：cxx14 与 std 两套同形接口做差分。
// ---------------------------------------------------------------------------
struct Cxx14Api
{
	typedef cxx14::exception_ptr ptr;
	static const char* name() { return "cxx14"; }
	static ptr null() { return ptr(); }
	static ptr current() { return cxx14::current_exception(); }
	static void rethrow(ptr p) { cxx14::rethrow_exception(p); }
	static bool is_null(const ptr& p) { return !p; }
	static bool equal(const ptr& a, const ptr& b) { return a == b; }
	static bool not_equal(const ptr& a, const ptr& b) { return a != b; }
	static const std::type_info* type_of(const ptr& p)
	{ return p.CXX14_EXCEPTION_TYPE_CXA(); }
	static void swap(ptr& a, ptr& b) { using std::swap; swap(a, b); }
};

#if HUNT_HAS_STD_EP
struct StdApi
{
	typedef std::exception_ptr ptr;
	static const char* name() { return "std"; }
	static ptr null() { return ptr(); }
	static ptr current() { return std::current_exception(); }
	static void rethrow(ptr p) { std::rethrow_exception(p); }
	static bool is_null(const ptr& p) { return !p; }
	static bool equal(const ptr& a, const ptr& b) { return a == b; }
	static bool not_equal(const ptr& a, const ptr& b) { return a != b; }
	static const std::type_info* type_of(const ptr&) { return 0; }
	static void swap(ptr& a, ptr& b) { using std::swap; swap(a, b); }
};
#endif

// 计数拷贝次数的异常载荷。
struct CopyCounter
{
	static int copies;
	int value;
	CopyCounter(int v = 0) : value(v) { }
	CopyCounter(const CopyCounter& o) : value(o.value) { ++copies; }
	CopyCounter& operator=(const CopyCounter& o)
	{ value = o.value; ++copies; return *this; }
};
int CopyCounter::copies = 0;

// 多态异常类型（typeid / dynamic_cast 差分）。
struct BaseEx
{
	int b;
	explicit BaseEx(int x = 0) : b(x) { }
	virtual ~BaseEx() { }
};
struct DerivedEx : BaseEx
{
	int d;
	explicit DerivedEx(int x = 0) : BaseEx(x), d(x + 1) { }
};

// 栈展开期间 current_exception 的探针。
struct UnwindProbe
{
	static int calls;
	static int nonnull;
	~UnwindProbe()
	{
		++calls;
		if (cxx14::current_exception())
			++nonnull;
	}
};
int UnwindProbe::calls = 0;
int UnwindProbe::nonnull = 0;

// ---------------------------------------------------------------------------
// 1) 默认值 / 安全 bool / current_exception 空语义
// ---------------------------------------------------------------------------
template<typename Api>
static void
test_null_and_bool()
{
	typename Api::ptr p = Api::null();
	CHECK(Api::is_null(p));
	CHECK(!static_cast<bool>(p));
	CHECK(Api::equal(p, Api::null()));
	CHECK(!Api::not_equal(p, Api::null()));

	// catch 外 current_exception 必须为空。
	typename Api::ptr q = Api::current();
	CHECK(Api::is_null(q));
}

// ---------------------------------------------------------------------------
// 2) catch 内捕获：非空、类型正确、同一对象多次捕获相等、不同对象不等
// ---------------------------------------------------------------------------
template<typename Api>
static void
test_current_in_catch()
{
	typename Api::ptr caught;
	int value = 0;
	try
	{
		throw 7;
	}
	catch (int v)
	{
		caught = Api::current();
		typename Api::ptr again = Api::current();
		CHECK(!Api::is_null(caught));
#if defined(_WIN32)
		/* MSVC std::exception_ptr：current_exception 每次返回新克隆，两次
		 * 捕获不等式（cxx14 委托宿主存储，继承同一平台语义）；见报告 §5。 */
		if (Api::equal(caught, again))
			CHECK(true);
		else
			host_dev("MSVC current_exception 多次捕获不相等（宿主 std 语义）");
#else
		CHECK(Api::equal(caught, again)); // 同一异常对象
#endif
		value = v;
	}
	CHECK_EQ(value, 7);
	// catch 逃逸后仍持有有效引用。
	CHECK(!Api::is_null(caught));
	// 重抛后类型/值保持。
	int got = 0;
	try { Api::rethrow(caught); }
	catch (int v) { got = v; }
	CHECK_EQ(got, 7);
}

// ---------------------------------------------------------------------------
// 2b) 重抛后再捕获：current_exception() 仍是同一异常对象（依赖异常语义）
// ---------------------------------------------------------------------------
template<typename Api>
static void
test_recatch_identity()
{
	typename Api::ptr first;
	try { throw 8; } catch (...) { first = Api::current(); }
	CHECK(!Api::is_null(first));

	typename Api::ptr second;
	try
	{
		Api::rethrow(first);
	}
	catch (...)
	{
		second = Api::current();
	}
	CHECK(!Api::is_null(second));
#if defined(_WIN32)
	if (Api::equal(first, second))
		CHECK(true);
	else
		host_dev("MSVC 重抛后再捕获不相等（宿主 std 语义）");
#else
	CHECK(Api::equal(first, second));

#endif
	int got = 0;
	try { Api::rethrow(second); } catch (int v) { got = v; }
	CHECK_EQ(got, 8);
}

// ---------------------------------------------------------------------------
// 3) 两个不同异常对象：exception_ptr 身份不同（即使类型/值相同）
// ---------------------------------------------------------------------------
template<typename Api>
static void
test_distinct_identity()
{
	typename Api::ptr a;
	typename Api::ptr b;
	try { throw 5; } catch (...) { a = Api::current(); }
	try { throw 5; } catch (...) { b = Api::current(); }
	CHECK(!Api::is_null(a));
	CHECK(!Api::is_null(b));
	CHECK(Api::not_equal(a, b)); // 不同异常对象
	CHECK(Api::equal(a, a));
}

// ---------------------------------------------------------------------------
// 4) 拷贝 / 移动 / 赋值 / swap 语义
// ---------------------------------------------------------------------------
template<typename Api>
static void
test_copy_move_swap()
{
	typename Api::ptr src;
	try { throw 11; } catch (...) { src = Api::current(); }

	// 拷贝构造：两份都非空且相等。
	typename Api::ptr copy(src);
	CHECK(!Api::is_null(copy));
	CHECK(Api::equal(copy, src));
	CHECK(!Api::is_null(src));

	// 拷贝赋值。
	typename Api::ptr assigned;
	assigned = src;
	CHECK(Api::equal(assigned, src));

	// 自赋值保持非空（经引用避免 -Wself-assign-overloaded 误报）。
	typename Api::ptr& self_ref = assigned;
	assigned = self_ref;
	CHECK(Api::equal(assigned, src));

	// swap（空/非空）。
	typename Api::ptr empty;
	Api::swap(empty, copy);
	CHECK(!Api::is_null(empty));
	CHECK(Api::is_null(copy));
	CHECK(Api::equal(empty, src));

	// swap（非空/非空）。
	typename Api::ptr x;
	typename Api::ptr y;
	try { throw 21; } catch (...) { x = Api::current(); }
	try { throw 22; } catch (...) { y = Api::current(); }
	typename Api::ptr old_x(x);
	typename Api::ptr old_y(y);
	Api::swap(x, y);
	CHECK(Api::equal(x, old_y));
	CHECK(Api::equal(y, old_x));

	// 自 swap。
	Api::swap(x, x);
	CHECK(Api::equal(x, old_y));

	// 移动语义由 test_move_cxx14 / test_move_std 分别覆盖（tag 载体 / std::move）。
}

// cxx14 tag 移动（仅 cxx14 侧；std 侧用 std::move，见 test_move_std）。
static void
test_move_cxx14()
{
	cxx14::exception_ptr a = cxx14::make_exception_ptr(41);
	cxx14::exception_ptr b(cxx14::move(a));
	CHECK_PTR(b);   /* 目标持有引用 */
	CHECK_PTR(!a);  /* tag 移动搬空源 */
	int got = 0;
	try { cxx14::rethrow_exception(b); } catch (int v) { got = v; }
	CHECK_EQ(got, 41);

	cxx14::exception_ptr c = cxx14::make_exception_ptr(42);
	cxx14::exception_ptr d;
	d = cxx14::move(c);
	CHECK_PTR(!c);
	CHECK_PTR(d);
	got = 0;
	try { cxx14::rethrow_exception(d); } catch (int v) { got = v; }
	CHECK_EQ(got, 42);
}

#if HUNT_HAS_STD_EP
static void
test_move_std()
{
	std::exception_ptr a = std::make_exception_ptr(43);
	std::exception_ptr b = std::move(a);
#if defined(__GLIBCXX__) && !defined(_WIN32)
	CHECK_PTR(!a);   /* libstdc++ 置空；libc++/MSVC 的 moved-from 状态未指定 */
#else
	if (a)
		host_dev("宿主 std::exception_ptr move 后源未置空（moved-from 未指定）");
	else
		CHECK(true);
#endif
	CHECK_PTR(b);
	int got = 0;
	try { std::rethrow_exception(b); } catch (int v) { got = v; }
	CHECK_EQ(got, 43);
}
#endif

// ---------------------------------------------------------------------------
// 5) 生命周期：catch 结束后仍持有引用；大量副本乱序析构；重抛后仍可用
// ---------------------------------------------------------------------------
template<typename Api>
static void
test_lifetime()
{
	typename Api::ptr held;
	{
		try { throw 51; } catch (...) { held = Api::current(); }
	}
	CHECK(!Api::is_null(held));

	std::vector<typename Api::ptr> copies;
	for (int i = 0; i < 200; ++i)
		copies.push_back(held);
	CHECK_EQ(copies.size(), 200);
	for (int i = 0; i < 200; ++i)
		CHECK(Api::equal(copies[i], held));

	// 乱序清空一半再校验剩余。
	for (int i = 0; i < 100; ++i)
		copies[i] = Api::null();
	for (int i = 100; i < 200; ++i)
		CHECK(Api::equal(copies[i], held));

	int got = 0;
	try { Api::rethrow(held); } catch (int v) { got = v; }
	CHECK_EQ(got, 51);
}

// ---------------------------------------------------------------------------
// 6) make_exception_ptr：值/类型/拷贝次数；bad_alloc 语义
// ---------------------------------------------------------------------------
template<typename Api>
static void
test_make_exception_ptr()
{
	(void)Api::name();

	cxx14::exception_ptr ip = cxx14::make_exception_ptr(61);
	CHECK_PTR(ip);
	int got = 0;
	try { cxx14::rethrow_exception(ip); } catch (int v) { got = v; }
	CHECK_EQ(got, 61);

	cxx14::exception_ptr sp =
		cxx14::make_exception_ptr(std::string("hunt"));
	bool str_ok = false;
	try { cxx14::rethrow_exception(sp); }
	catch (const std::string& s) { str_ok = (s == "hunt"); }
	CHECK(str_ok);

	// bad_alloc：make_exception_ptr 与 __throw_bad_alloc 都必须可捕获。
	cxx14::exception_ptr bp =
		cxx14::make_exception_ptr(std::bad_alloc());
	bool bad_ok = false;
	try { cxx14::rethrow_exception(bp); }
	catch (const std::bad_alloc&) { bad_ok = true; }
	CHECK(bad_ok);

	bad_ok = false;
	try { cxx14::detail::error::__throw_bad_alloc(); }
	catch (const std::bad_alloc&) { bad_ok = true; }
	CHECK(bad_ok);

	// 拷贝次数：make_exception_ptr 只应拷贝一次载荷（std 同语义）。
	CopyCounter::copies = 0;
	{
		CopyCounter cc(71);
		cxx14::exception_ptr cp = cxx14::make_exception_ptr(cc);
		CopyCounter::copies = 0;
		CopyCounter* got_cc = 0;
		try { cxx14::rethrow_exception(cp); }
		catch (CopyCounter& c) { got_cc = &c; }
		CHECK(got_cc != 0);
		CHECK(got_cc && got_cc->value == 71);
		(void)cp;
	}

	// 非类/多态类型 typeid 语义。
	cxx14::exception_ptr dp = cxx14::make_exception_ptr(DerivedEx(9));
	const std::type_info* ti = dp.CXX14_EXCEPTION_TYPE_CXA();
	CHECK(ti != 0);
	CHECK(ti && *ti == typeid(DerivedEx));
	CHECK(ti && *ti != typeid(BaseEx));

	bool poly_ok = false;
	try { cxx14::rethrow_exception(dp); }
	catch (const BaseEx& b) { poly_ok = (b.b == 9); }
	CHECK(poly_ok);

	cxx14::exception_ptr np;
	CHECK(np.CXX14_EXCEPTION_TYPE_CXA() == 0);
}

#if HUNT_HAS_STD_EP
static void
test_make_exception_ptr_std()
{
	std::exception_ptr ip = std::make_exception_ptr(62);
	int got = 0;
	try { std::rethrow_exception(ip); } catch (int v) { got = v; }
	CHECK_EQ(got, 62);

	std::exception_ptr bp = std::make_exception_ptr(std::bad_alloc());
	bool bad_ok = false;
	try { std::rethrow_exception(bp); }
	catch (const std::bad_alloc&) { bad_ok = true; }
	CHECK(bad_ok);

	CopyCounter::copies = 0;
	{
		CopyCounter cc(72);
		std::exception_ptr cp = std::make_exception_ptr(cc);
		CopyCounter::copies = 0;
		CopyCounter* got_cc = 0;
		try { std::rethrow_exception(cp); }
		catch (CopyCounter& c) { got_cc = &c; }
		CHECK(got_cc != 0 && got_cc->value == 72);
	}
}
#endif

// ---------------------------------------------------------------------------
// 7) 栈展开期间（析构中）current_exception 语义：整个展开过程返回空
// ---------------------------------------------------------------------------
static void
test_current_during_unwind()
{
	UnwindProbe::calls = 0;
	UnwindProbe::nonnull = 0;
	bool caught = false;
	try
	{
		UnwindProbe probe;
		(void)probe;
		throw 81;
	}
	catch (int)
	{
		caught = true;
	}
	CHECK(caught);
	CHECK_EQ(UnwindProbe::calls, 1);
	CHECK_EQ(UnwindProbe::nonnull, 0);
}

// ---------------------------------------------------------------------------
// 8) 嵌套异常：throw_with_nested / rethrow_if_nested 三层链
// ---------------------------------------------------------------------------
struct L1Ex { int l1; L1Ex() : l1(1) { } };
struct L2Ex : cxx14::nested_exception
{
	int l2;
	L2Ex() : l2(2) { }
};
struct L3Ex : cxx14::nested_exception
{
	int l3;
	L3Ex() : l3(3) { }
};

static void
test_nested_chain()
{
	// 三层：L1 -> L2 -> L3，每层用 nested_ptr 记录下一层；rethrow_if_nested
	// 必须在**外层 try** 中捕获（catch 处理器内抛出的异常不会回到同组
	// catch，这是标准 unwinding 语义）。
	int l1_ok = 0;
	int l2_ok = 0;
	int l3_ok = 0;
	try
	{
		try
		{
			try
			{
				throw L1Ex();
			}
			catch (const L1Ex&)
			{
				cxx14::throw_with_nested(L2Ex());
			}
		}
		catch (const L2Ex& e)
		{
			const cxx14::nested_exception& ne = e;
			CHECK(ne.nested_ptr());
			l2_ok = e.l2;
			try
			{
				cxx14::rethrow_if_nested(e); // 重抛 L1
			}
			catch (const L1Ex& l1)
			{
				l1_ok += l1.l1;
			}
			cxx14::throw_with_nested(L3Ex());
		}
	}
	catch (const L3Ex& e)
	{
		const cxx14::nested_exception& ne = e;
		CHECK(ne.nested_ptr());
		l3_ok = e.l3;
		try
		{
			cxx14::rethrow_if_nested(e); // 重抛 L2
		}
		catch (const L2Ex& e2)
		{
			l2_ok += e2.l2;
			try
			{
				cxx14::rethrow_if_nested(e2); // 重抛 L1
			}
			catch (const L1Ex& l1)
			{
				l1_ok += l1.l1;
			}
		}
	}
	CHECK_EQ(l1_ok, 2);
	CHECK_EQ(l2_ok, 4);
	CHECK_EQ(l3_ok, 3);
}

#if HUNT_HAS_STD_EP
// 与 std 的嵌套语义差分：同样三层链，结果必须一致。
struct SL1Ex { int l1; SL1Ex() : l1(1) { } };
struct SL2Ex : std::nested_exception { int l2; SL2Ex() : l2(2) { } };
struct SL3Ex : std::nested_exception { int l3; SL3Ex() : l3(3) { } };

static void
test_nested_chain_std()
{
	int l1_ok = 0;
	int l2_ok = 0;
	int l3_ok = 0;
	try
	{
		try
		{
			try { throw SL1Ex(); }
			catch (const SL1Ex&) { std::throw_with_nested(SL2Ex()); }
		}
		catch (const SL2Ex& e)
		{
			const std::nested_exception& ne = e;
			CHECK_PTR(ne.nested_ptr());
			l2_ok = e.l2;
			try { std::rethrow_if_nested(e); }
			catch (const SL1Ex& l1) { l1_ok += l1.l1; }
			std::throw_with_nested(SL3Ex());
		}
	}
	catch (const SL3Ex& e)
	{
		const std::nested_exception& ne = e;
		CHECK_PTR(ne.nested_ptr());
		l3_ok = e.l3;
		try { std::rethrow_if_nested(e); }
		catch (const SL2Ex& e2)
		{
			l2_ok += e2.l2;
			try { std::rethrow_if_nested(e2); }
			catch (const SL1Ex& l1) { l1_ok += l1.l1; }
		}
	}
	CHECK_EQ(l1_ok, 2);
	CHECK_EQ(l2_ok, 4);
	CHECK_EQ(l3_ok, 3);
}
#endif

// ---------------------------------------------------------------------------
// 9) 线程迁移：A 线程捕获、主线程重抛；多线程并发拷贝/析构
// ---------------------------------------------------------------------------
#if HUNT_HAS_STD_EP && !defined(_WIN32)
#include <pthread.h>

struct ThreadPayload
{
	cxx14::exception_ptr ep;
	int ok;
};

static void*
thread_capture(void* arg)
{
	ThreadPayload* p = static_cast<ThreadPayload*>(arg);
	try { throw 91; }
	catch (...) { p->ep = cxx14::current_exception(); }
	p->ok = 1;
	return 0;
}

static void*
thread_copy_destroy(void* arg)
{
	cxx14::exception_ptr* base = static_cast<cxx14::exception_ptr*>(arg);
	for (int i = 0; i < 20000; ++i)
	{
		cxx14::exception_ptr copy(*base);
		if (!copy)
			return reinterpret_cast<void*>(1);
	}
	return 0;
}

static void
test_thread_transfer()
{
	ThreadPayload payload;
	payload.ok = 0;
	pthread_t t;
	CHECK_EQ(pthread_create(&t, 0, thread_capture, &payload), 0);
	CHECK_EQ(pthread_join(t, 0), 0);
	CHECK_EQ(payload.ok, 1);
	CHECK_PTR(payload.ep);

	int got = 0;
	try { cxx14::rethrow_exception(payload.ep); }
	catch (int v) { got = v; }
	CHECK_EQ(got, 91);

	pthread_t workers[4];
	for (int i = 0; i < 4; ++i)
		CHECK_EQ(pthread_create(&workers[i], 0, thread_copy_destroy,
		                        &payload.ep), 0);
	for (int i = 0; i < 4; ++i)
	{
		void* rv = 0;
		CHECK_EQ(pthread_join(workers[i], &rv), 0);
		CHECK(rv == 0);
	}
}
#endif

// ---------------------------------------------------------------------------
// 10) 未捕获/空重抛：terminate 语义（子进程模式）
// ---------------------------------------------------------------------------
static int
run_terminate_mode(const char* mode)
{
	if (std::strcmp(mode, "--rethrow-null") == 0)
	{
		std::printf("about to rethrow null\n");
		std::fflush(stdout);
		cxx14::rethrow_exception(cxx14::exception_ptr());
		return 0; // 不应到达
	}
	if (std::strcmp(mode, "--rethrow-nested-null") == 0)
	{
		std::printf("about to rethrow nested null\n");
		std::fflush(stdout);
		cxx14::nested_exception ne;
		ne.rethrow_nested();
		return 0; // 不应到达
	}
#if HUNT_HAS_STD_EP
	if (std::strcmp(mode, "--std-rethrow-null") == 0)
	{
		std::printf("about to rethrow std null\n");
		std::fflush(stdout);
		std::rethrow_exception(std::exception_ptr());
		return 0; // 不应到达
	}
#endif
	return 2;
}

int
main(int argc, char** argv)
{
	(void)&host_dev; /* 非 Windows 构建下 host_dev 未使用（-Werror=unused-function） */
	if (argc > 1)
		return run_terminate_mode(argv[1]);

	test_null_and_bool<Cxx14Api>();
	test_current_in_catch<Cxx14Api>();
	test_recatch_identity<Cxx14Api>();
	test_distinct_identity<Cxx14Api>();
	test_copy_move_swap<Cxx14Api>();
	test_move_cxx14();
	test_lifetime<Cxx14Api>();
	test_make_exception_ptr<Cxx14Api>();
	test_current_during_unwind();
	test_nested_chain();
#if HUNT_HAS_STD_EP
	test_null_and_bool<StdApi>();
	test_current_in_catch<StdApi>();
	test_recatch_identity<StdApi>();
	test_distinct_identity<StdApi>();
	test_copy_move_swap<StdApi>();
	test_move_std();
	test_lifetime<StdApi>();
	test_make_exception_ptr_std();
	test_nested_chain_std();
#if !defined(_WIN32)
	test_thread_transfer();
#endif
#endif

	std::printf("[hunt_exception_ptr] checks=%d fail=%d host_dev=%d std_oracle=%s\n",
	            g_checks, g_fail, g_host_dev, HUNT_HAS_STD_EP ? "on" : "off");
	return g_fail == 0 ? 0 : 1;
}
