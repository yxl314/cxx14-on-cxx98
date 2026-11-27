// ===========================================================================
// src/tests/move_optim_test.cpp —— 移动载体“零额外堆分配”优化回归测试
//
// 背景：早期 rvalue<T> 载体持有“堆上的 T 对象”，make_unique 会分配两次
// （T 本体 + 载体的堆壳）；优化后载体把 T 就地存在自身存储里：
//   * make_unique/工厂返回：只分配 T 本体（1 次）；
//   * 从 move(x) 构造载体（存包装）：0 次额外分配（纯转移）；
//   * 载体经函数按值返回：不产生额外分配（载体拷贝 = 转移）。
//
// 本测试通过替换全局 operator new/delete 计数来验证上述不变量。
// ===========================================================================

#include <cxx14/smart_ptr.h>

#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <new>

namespace
{

long g_allocs = 0;
long g_frees = 0;
int g_checks = 0;
int g_failures = 0;

void check(bool ok, const char *what)
{
	++g_checks;
	if (!ok)
	{
		++g_failures;
		std::printf("FAIL: %s\n", what);
	}
}

struct Widget
{
	explicit Widget(int v) : value(v) { }
	~Widget() { }
	int value;
};

cxx14::rvalue<cxx14::unique_ptr<Widget> > factory()
{
	return cxx14::make_unique<Widget>(8);
}

} // namespace

// 全局替换 new/delete：只计数，不做其它事。
void *operator new(std::size_t n) throw(std::bad_alloc)
{
	++g_allocs;
	return std::malloc(n);
}

void operator delete(void *p) throw ()
{
	if (p)
		++g_frees;
	std::free(p);
}

int main()
{
	// 1) make_unique：应只分配 Widget 本体（1 次）
	{
		long before = g_allocs;
		cxx14::unique_ptr<Widget> p(cxx14::make_unique<Widget>(7));
		check(p->value == 7, "make_unique 对象值正确");
		check(g_allocs - before == 1, "make_unique 只做 1 次堆分配（无载体堆壳）");
	}

	// 2) 工厂按值返回载体：仍只分配 Widget 本体（1 次）
	{
		long before = g_allocs;
		cxx14::unique_ptr<Widget> p(factory());
		check(p->value == 8, "工厂返回载体后对象值正确");
		check(g_allocs - before == 1, "工厂返回不产生额外载体分配");
	}

	// 3) 存包装 rvalue<T> r = cxx14::move(x)：0 次额外分配（纯转移）
	{
		cxx14::unique_ptr<Widget> q(new Widget(9));
		long before = g_allocs;
		cxx14::rvalue<cxx14::unique_ptr<Widget> > r = cxx14::move(q);
		cxx14::unique_ptr<Widget> p(r);
		check(p->value == 9, "存包装后对象值正确");
		check(q.get() == 0, "存包装后源 unique_ptr 为空");
		check(g_allocs - before == 0, "存包装形态零额外堆分配");
	}

	// 4) 载体 release()：内容搬回堆（1 次分配），由调用方释放
	{
		cxx14::rvalue<Widget> r(new Widget(10));
		long before = g_allocs;
		Widget *raw = r.release();
		check(g_allocs - before == 1, "release 只分配搬回堆的那 1 次");
		check(raw != 0 && raw->value == 10, "release 返回对象内容正确");
		check(r.empty(), "release 后载体为空");
		delete raw;
	}

	// 5) 全部释放：分配/释放次数配平
	std::printf("move_optim_test: %d checks, %d failures (allocs=%ld frees=%ld)\n",
	            g_checks, g_failures, g_allocs, g_frees);
	check(g_allocs == g_frees, "分配与释放次数配平（无泄漏）");
	return g_failures ? 1 : 0;
}
