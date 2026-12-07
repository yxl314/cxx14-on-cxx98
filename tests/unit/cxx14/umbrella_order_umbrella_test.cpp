/* ===========================================================================
 * 包含顺序契约（cxx14 伞头模块 task-63）——TU3：伞头在中间 + 文档化易错序
 *
 * 先 include memory（文档强调 memory 必须先于/可与 smart_ptr 任意顺序），再
 * include 伞头，再 include smart_ptr（重复包含走 guard），最后按混序重复包含
 * 若干模块头。之后同一份跨模块不变量必须成立。
 * =========================================================================== */

#include <cxx14/memory/memory.hpp>
#include <cxx14/cxx14.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/cxx14.hpp> /* 伞头重复包含：include guard 安全 */

#include <gtest/gtest.h>

#include <cstddef>
#include <typeinfo>

#include "umbrella_order_contract.hpp"

TEST(UmbrellaOrder, UmbrellaInTheMiddleKeepsCrossModuleContract)
{
	EXPECT_EQ(0, cxx14_order_contract::umbrella_order_contract_mask());
}
