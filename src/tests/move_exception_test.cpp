// ===========================================================================
// src/tests/move_exception_test.cpp —— 载体异常安全回归（E.3）
//
// 背景
//   移动契约要求“窃取不抛”，但用户类型可能违反。E.3 之后：
//     1) rvalue(T*)：steal（T 的 tag 构造）抛异常时，先把 T* 形参交进来的
//        堆壳 delete 掉再重抛（修复前这里漏堆壳；用全局 new/delete 计数锁定）；
//     2) rvalue(T&)：steal 抛异常时异常传播，载体未构造、源对象保持原样；
//     3) ~rvalue：destroy（T 析构）抛异常被吞下，不传播（C++98 15.5.1）。
//
// 仅异常开档有意义；-fno-exceptions 档直接 SKIP。
// ===========================================================================

#include <cxx14/move/move.hpp>
#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <new>

#if !defined(__EXCEPTIONS)
int main()
{
	std::printf("move_exception_test: SKIP (-fno-exceptions)\n");
	return 0;
}
#else

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char* what)
{
	++g_checks;
	if (!ok)
	{
		++g_failures;
		std::printf("FAIL: %s\n", what);
	}
}

// 堆分配计数：本 TU 替换全局 new/delete（与 move_optim_test 同法）。
long g_allocs = 0;
long g_frees = 0;

// 窃取即抛：tag 构造在“窃取前”抛出，源对象保持原样。
struct ThrowOnSteal
{
	int* p;

	explicit ThrowOnSteal(int v) : p(new int(v)) { }

	ThrowOnSteal(const ThrowOnSteal& o) : p(new int(*o.p)) { }

	// 对应 C++14 的 ThrowOnSteal(ThrowOnSteal&&)：直接抛（违反“不抛”契约）。
	ThrowOnSteal(const cxx14::tag<ThrowOnSteal>&)
		: p(0)
	{
		throw 7;
	}

	~ThrowOnSteal() { delete p; }
};

// destroy 抛异常：用 move_traits 特化注入，避免在析构函数体里写 throw
// （GCC 在 -std=c++98 -Werror 下会对“析构里的 throw”报 -Wc++11-compat：
//  C++11 起析构默认 noexcept，该 throw 会 terminate）。这里注入的 destroy
//  正是 ~rvalue 内部调用的那一步，测的就是它对 destroy 异常的兜底。
int g_destroy_throws = 0;

struct ThrowingDestroy
{
	int x;
	ThrowingDestroy() : x(0) { }
};

namespace cxx14
{

// 显式定制点：destroy 抛异常（模拟“析构违反不抛契约”），其余走最小实现。
template<>
struct move_traits<ThrowingDestroy>
{
	static void steal_from(ThrowingDestroy* dst, ThrowingDestroy& src)
	{
		(void)src;
		::new (static_cast<void*>(dst)) ThrowingDestroy();
	}

	static void destroy(ThrowingDestroy* p)
	{
		(void)p;
		++g_destroy_throws;
		throw 9;
	}

	static ThrowingDestroy* move_to_heap(ThrowingDestroy& src)
	{
		return new ThrowingDestroy(src);
	}
};

} // namespace cxx14

void* operator new(std::size_t n) throw(std::bad_alloc)
{
	++g_allocs;
	return std::malloc(n);
}

void operator delete(void* p) throw()
{
	if (p)
	{
		++g_frees;
	}
	std::free(p);
}

int main()
{
	// ---- 1) rvalue(T*)：steal 抛 -> 堆壳必须被回收后重抛 ----------------
	{
		long allocs_before = g_allocs;
		long frees_before = g_frees;

		ThrowOnSteal* raw = new ThrowOnSteal(1);   // 堆壳 + 内部 int = 2 次分配
		bool caught = false;
		try
		{
			cxx14::rvalue<ThrowOnSteal> r(raw);
		}
		catch (int v)
		{
			caught = (v == 7);
		}
		check(caught, "rvalue(T*) 窃取失败应重抛");
		check(g_allocs - allocs_before == 2, "rvalue(T*) 路径共 2 次分配");
		check(g_frees - frees_before == 2,
		      "rvalue(T*) 窃取失败后堆壳与内部缓冲都被回收（无泄漏）");
	}

	// ---- 2) rvalue(T&)：steal 抛 -> 载体未构造、源对象保持原样 ----------
	{
		ThrowOnSteal src(2);
		bool caught = false;
		try
		{
			cxx14::rvalue<ThrowOnSteal> r(src);
		}
		catch (int v)
		{
			caught = (v == 7);
		}
		check(caught, "rvalue(T&) 窃取失败应传播异常");
		check(src.p != 0, "rvalue(T&) 窃取失败后源对象未被搬空");
	}

	// ---- 3) ~rvalue：destroy 抛异常被吞下（不 terminate） ----------------
	{
		g_destroy_throws = 0;
		{
			ThrowingDestroy v;
			cxx14::rvalue<ThrowingDestroy> r(v);   // steal 走默认构造（特化）
			check(g_destroy_throws == 0, "构造阶段不应调用 destroy");
			(void)r;
		}
		check(g_destroy_throws == 1, "载体析构吞下 destroy 异常后程序仍存活");
	}

	// ---- 4) 总分派配平 ---------------------------------------------------
	check(g_allocs == g_frees, "全局分配/释放次数配平（无泄漏）");

	std::printf("move_exception_test: %d checks, %d failures (allocs=%ld frees=%ld)\n",
	            g_checks, g_failures, g_allocs, g_frees);
	return g_failures ? 1 : 0;
}
#endif
