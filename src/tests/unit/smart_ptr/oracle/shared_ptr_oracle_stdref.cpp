/* ===========================================================================
 * shared_ptr_oracle_stdref.cpp —— shared_ptr 组 oracle 的 std/C++14 参考侧。
 * 由 CMake 用 C++14 独立编译成 STATIC 库；只 include 标准库头 + 共享用例表。
 * =========================================================================== */
#include <memory>
#include <utility>

namespace ct = std;

/* task-184（ODR 卫生）：声明本 TU 为 std 参考侧，共享用例头据此把与
 * ct::enable_shared_from_this 相关的同名类型改为 *_STD，避免两侧同名
 * 类型不同基类定义的 ODR 违规（-flto -Wodr）。*/
#define SH_ORACLE_USE_STD 1

#include "shared_ptr_oracle_cases.hpp"

#undef SH_ORACLE_USE_STD

#define SP_ORACLE_CASE(name, expr) { #name, (int)(expr) },
static const SP_SHARED_ORACLE_CASE sp_shared_oracle_cases[] =
{
  SP_SHARED_ORACLE_CASE_LIST(SP_ORACLE_CASE)
};
#undef SP_ORACLE_CASE

extern "C" const SP_SHARED_ORACLE_CASE *
sp_shared_oracle_std_cases(void)
{
  return sp_shared_oracle_cases;
}

extern "C" int
sp_shared_oracle_std_count(void)
{
  return (int)(sizeof(sp_shared_oracle_cases) /
               sizeof(sp_shared_oracle_cases[0]));
}
