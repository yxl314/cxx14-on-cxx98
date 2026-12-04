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
