/* ===========================================================================
 * 包含顺序契约（cxx14 伞头模块 task-63）——TU2：全反序（无伞头）
 *
 * 与 TU1 完全相反的 include 顺序（concurrency → … → type_traits），同一份
 * 跨模块不变量必须全部成立 → 包含顺序无关。
 * =========================================================================== */

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <typeinfo>

#include "umbrella_order_contract.hpp"

TEST(UmbrellaOrder, ReverseOrderKeepsCrossModuleContract)
{
	EXPECT_EQ(0, cxx14_order_contract::umbrella_order_contract_mask());
}
