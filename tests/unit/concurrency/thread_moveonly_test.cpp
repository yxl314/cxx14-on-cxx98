/* ===========================================================================
 * A-012：thread 支持 move-only 可调用对象（cxx14::move 的 tag 载体）
 *
 * C++14 std::thread 要求 Callable 为 MoveConstructible；C++98 用 cxx14 移动
 * 协议（T(const cxx14::tag<T>&)）表达移动。thread 的 tag 构造就地移动进线程
 * 存储，不经过拷贝构造（MoveOnly 私有拷贝）。
 * =========================================================================== */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

namespace
{

struct MoveOnlyFunctor
{
	int value;
	int *sink;

	explicit MoveOnlyFunctor(int v, int *s) : value(v), sink(s) {}
	MoveOnlyFunctor(const cxx14::tag<MoveOnlyFunctor> &t)
		: value(t.get().value), sink(t.get().sink)
	{
	}
	typedef int result_type;
	int operator()()
	{
		*sink = value;
		return value;
	}

private:
	MoveOnlyFunctor(const MoveOnlyFunctor &);
	MoveOnlyFunctor &operator=(const MoveOnlyFunctor &);
};

} // namespace

TEST(ConcurrencyThreadMoveOnly, MoveOnlyCallableRuns)
{
	int sink = 0;
	MoveOnlyFunctor fn(7, &sink);
	cxx14::thread t(cxx14::move(fn)); /* tag 移动构造进线程存储 */
	t.join();
	EXPECT_EQ(7, sink);
}

/* A-012 tag 构造 1..8 元重载：带实参的 move-only 可调用体同样以 tag 载体
 * 就地移入线程存储，实参按值保存并转发给可调用体（覆盖新增构造重载面）。 */
struct MoveOnlySum
{
	int *sink;

	explicit MoveOnlySum(int *s) : sink(s) {}
	MoveOnlySum(const cxx14::tag<MoveOnlySum> &t) : sink(t.get().sink) {}
	typedef void result_type;

	void operator()(int a) { *sink = a; }
	void operator()(int a, int b) { *sink = a + b; }
	void operator()(int a, int b, int c) { *sink = a + b + c; }
	void operator()(int a, int b, int c, int d) { *sink = a + b + c + d; }
	void operator()(int a, int b, int c, int d, int e) { *sink = a + b + c + d + e; }
	void operator()(int a, int b, int c, int d, int e, int f)
	{
		*sink = a + b + c + d + e + f;
	}
	void operator()(int a, int b, int c, int d, int e, int f, int g)
	{
		*sink = a + b + c + d + e + f + g;
	}
	void operator()(int a, int b, int c, int d, int e, int f, int g, int h)
	{
		*sink = a + b + c + d + e + f + g + h;
	}

private:
	MoveOnlySum(const MoveOnlySum &);
	MoveOnlySum &operator=(const MoveOnlySum &);
};

TEST(ConcurrencyThreadMoveOnly, TagCtorWithArgsRuns)
{
	int sink = 0;
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1);
		t.join();
		EXPECT_EQ(1, sink);
	}
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1, 2);
		t.join();
		EXPECT_EQ(3, sink);
	}
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1, 2, 3);
		t.join();
		EXPECT_EQ(6, sink);
	}
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4);
		t.join();
		EXPECT_EQ(10, sink);
	}
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5);
		t.join();
		EXPECT_EQ(15, sink);
	}
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5, 6);
		t.join();
		EXPECT_EQ(21, sink);
	}
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7);
		t.join();
		EXPECT_EQ(28, sink);
	}
	{
		MoveOnlySum fn(&sink);
		cxx14::thread t(cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7, 8);
		t.join();
		EXPECT_EQ(36, sink);
	}
}
