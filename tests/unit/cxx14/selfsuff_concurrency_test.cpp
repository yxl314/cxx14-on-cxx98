/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— concurrency
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/concurrency/concurrency.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/concurrency/concurrency.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

int ss_once_calls = 0;
void ss_once_fn() { ++ss_once_calls; }

} // namespace

TEST(UmbrellaSelfSuffConcurrency, StandaloneHeaderUsable)
{
	cxx14::thread::id id;
	EXPECT_TRUE(id == cxx14::this_thread::get_id() || id != cxx14::this_thread::get_id());
	cxx14::mutex m;
	{
		cxx14::lock_guard<cxx14::mutex> g(m);
	}
	cxx14::once_flag flag;
	cxx14::call_once(flag, ss_once_fn);
	cxx14::call_once(flag, ss_once_fn);
	EXPECT_EQ(1, ss_once_calls);
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
