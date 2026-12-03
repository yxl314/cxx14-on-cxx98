// ===========================================================================
// functional_addressof_test.cpp —— addressof 唯一实现 + __throw_* 统一助手回归
//
// P22（分析 D3/D4）：
//   * 库内 addressof 收敛为唯一实现 cxx14::addressof
//     （detail/container/addressof.hpp）；本用例固化「绕过用户重载 operator&」
//     这一核心语义，并验证 reference_wrapper 普通对象档改调它后行为不变；
//   * __throw_length_error/out_of_range/invalid_argument 等收敛为
//     detail/error/throw_helpers.hpp 唯一实现，调用点只做 using 转发；
//     本用例按异常类型固化 vector/array/bitset 的异常路径（含
//     __throw_out_of_range_fmt 格式化路径）。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>          // 伞头：functional/container/bitset 公开面

#include <stdexcept>
#include <string>

namespace
{

// 恶意重载 operator&：任何 `&obj` 都拿不到真实地址（返回空指针）。
struct OverloadAmp
{
  int v;

  OverloadAmp* operator&() { return 0; }
  const OverloadAmp* operator&() const { return 0; }
};

} // namespace

TEST(FunctionalAddressof, reference_wrapper_bypasses_operator_amp)
{
  OverloadAmp __a;
  __a.v = 42;

  // 先确认「普通取址」确实被劫持（否则本用例失去意义）。
  EXPECT_TRUE((&__a) == 0);

  // reference_wrapper 构造走 cxx14::addressof：拿到真实地址、可正常读写。
  cxx14::reference_wrapper<OverloadAmp> __r(__a);
  EXPECT_TRUE(cxx14::addressof(__r.get()) == cxx14::addressof(__a));
  EXPECT_TRUE(&__r.get() == 0);            // get() 返回引用，取址仍会被劫持
  __r.get().v = 7;
  EXPECT_EQ(__a.v, 7);
  EXPECT_EQ(__r.get().v, 7);

  // 唯一实现本身同样绕过重载。
  OverloadAmp *__p = cxx14::addressof(__a);
  EXPECT_TRUE(__p != 0);
  EXPECT_TRUE(__p == cxx14::addressof(__r.get()));
  EXPECT_EQ(__p->v, 7);
}

TEST(FunctionalAddressof, throw_helpers_exception_types)
{
  // length_error：vector::reserve 超过 max_size。
  cxx14::vector<int> __v;
  EXPECT_THROW(__v.reserve(__v.max_size() + 1), std::length_error);
  EXPECT_THROW(__v.at(0), std::out_of_range);

  // out_of_range（非 fmt 路径）：array::at。
  cxx14::array<int, 2> __a = {{1, 2}};
  EXPECT_THROW(__a.at(5), std::out_of_range);

  // out_of_range（__throw_out_of_range_fmt 路径）：bitset::test。
  cxx14::bitset<8> __b;
  EXPECT_THROW(__b.test(9), std::out_of_range);

  // invalid_argument：bitset 字符串构造遇到非法字符。
  EXPECT_THROW(cxx14::bitset<8> __bad(std::string("2")), std::invalid_argument);
}
