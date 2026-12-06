#ifndef _CXX14_VERSION_HPP
#define _CXX14_VERSION_HPP 1

// cxx14 版本标识。
//
// 库本体是 header-only；版本串的实现放在 src/src/libs.cpp（唯一 TU），
// 让下游可以用 cxx14::smart_ptr_module_version() 确认链接到的实现版本。
//
// 编译期版本宏（v8.1 吸收项：参考项目 CXX14 的「编译期版本宏」）
// ---------------------------------------------------------------
// 运行时函数只能给已链接的程序用；下游需要 `#if` 条件编译时必须有宏。
// 本头是伞头第一个 include，因此包含 <cxx14/cxx14.hpp> 即可在预处理阶段
// 按版本分支：
//
//   #if CXX14_VERSION_ATLEAST(8, 1, 0)
//   ...
//   #endif
//
// 口径：
//   * CXX14_VERSION_MAJOR / MINOR / PATCH —— 三元组，与发布版本号一致；
//   * CXX14_VERSION —— 编码整数（major*10000 + minor*100 + patch），
//     可用于 `#if CXX14_VERSION >= 80100`（单调可比）；
//   * CXX14_VERSION_STRING —— 版本串字面量 "8.1.0"；
//   * CXX14_VERSION_ATLEAST(major, minor, patch) —— 版本 >= 指定三元组。
//
// 一致性由 src/tests/unit/cxx14/version_macros_test.cpp 的编译期合同测试
// 锁定（三元组 == 字符串展开 == 编码展开），CMake/install 侧从本头抽取
// 三元组生成包版本（单一事实源，避免版本漂移）。
//
// 注：CXX14_VERSION_* 是编译期宏（预处理期可用，不依赖链接）；
//     smart_ptr_module_version() 是运行时函数（模块实现串，历史口径保留）。

#define CXX14_VERSION_MAJOR 8
#define CXX14_VERSION_MINOR 1
#define CXX14_VERSION_PATCH 0

// 编码：三段十进制拼接入同一整数（major 最大 3 位 → *10000）。
#define CXX14_VERSION_ENCODE(major, minor, patch) \
  (((major) * 10000) + ((minor) * 100) + (patch))

#define CXX14_VERSION \
  CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, \
                       CXX14_VERSION_PATCH)

#define CXX14_VERSION_STRING "8.1.0"

// 版本比较：任一段更大即视为更新（按编码单调性等价）。
#define CXX14_VERSION_ATLEAST(major, minor, patch) \
  (CXX14_VERSION >= CXX14_VERSION_ENCODE(major, minor, patch))

namespace cxx14
{

// 版本标识，实现在 src/src/libs.cpp。
const char *smart_ptr_module_version();

} // namespace cxx14

#endif // _CXX14_VERSION_HPP
