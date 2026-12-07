/* ===========================================================================
 * 包含顺序契约（cxx14 伞头模块 task-63）——TU1：README 文档顺序（无伞头）
 *
 * 17 个模块聚合头按 README「公开面契约」列出的顺序依次 include，然后验证
 * 跨模块不变量（共享断言 oracle/umbrella_order_contract.hpp）。同一份断言在
 * TU2（反序）与 TU3（伞头在中间）重复执行 → 「任意顺序」契约。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <typeinfo>

#include "umbrella_order_contract.hpp"

TEST(UmbrellaOrder, DocumentedOrderKeepsCrossModuleContract)
{
	EXPECT_EQ(0, cxx14_order_contract::umbrella_order_contract_mask());
}
