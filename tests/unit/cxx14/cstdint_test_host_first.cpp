// cxx14 定宽整型公开面：宿主头在前（<stdint.h> → <cxx14/cstdint.hpp>）。
//
// 只 include 宿主 C99 定宽类型头与本库公开头；定义 support_cstdint.hpp 的 probe。
// 本 TU 的编译成功即证明「与宿主 <stdint.h> 同时包含不冲突」（宏 `#ifndef`
// 守卫跳过宿主已定义项、类型同一）。
//
// 严格档口径：取值校验只用 8/16/32 位与指针/尺寸宽度（展开 64 位字面量在
// ILP32 + C++98 -pedantic 下与宿主 <stdint.h> 同源地产生 -Wlong-long，本 TU
// 保持 0 告警）；64 位族只锁「已定义」。

#include <stdint.h>

#include <cxx14/cstdint.hpp>

#include <cstring>

#include "unit/cxx14/support_cstdint.hpp"

namespace
{

// 宏是否已定义：未定义时字符串化回拼写本身。
#define CXX14_TEST_STRINGIZE_RAW(x) #x
#define CXX14_TEST_STRINGIZE(x) CXX14_TEST_STRINGIZE_RAW(x)
#define CXX14_TEST_MACRO_DEFINED(expr) \
  (std::strcmp(#expr, CXX14_TEST_STRINGIZE(expr)) != 0)

} // namespace

namespace cxx14_test_cstdint
{

int host_header_first_probe()
{
  // 类型同一（宿主已定义 int64_t 等，本库 using 转发后必须是同一类型）。
  ::int64_t host64 = 0;
  cxx14::int64_t lib64 = host64;
  host64 = lib64;

  // 宏取值与宿主一致（宿主已定义 → 本库守卫跳过，取宿主值）。
  if (INT8_MAX != 127)
    return 0;
  if (UINT32_MAX != 4294967295U)
    return 0;
  if (SIZE_MAX != static_cast<std::size_t>(-1))
    return 0;
  if (PTRDIFF_MAX != static_cast<std::ptrdiff_t>(
          static_cast<cxx14::uintptr_t>(-1) >> 1))
    return 0;

  // 64 位/最大宽度族：只锁已定义（见文件头严格档口径）。
  if (!CXX14_TEST_MACRO_DEFINED((INT64_MAX)))
    return 0;
  if (!CXX14_TEST_MACRO_DEFINED((INT64_MIN)))
    return 0;
  if (!CXX14_TEST_MACRO_DEFINED((UINT64_MAX)))
    return 0;
  if (!CXX14_TEST_MACRO_DEFINED((INTMAX_MAX)))
    return 0;
  if (!CXX14_TEST_MACRO_DEFINED((UINTMAX_MAX)))
    return 0;
  return 1;
}

} // namespace cxx14_test_cstdint
