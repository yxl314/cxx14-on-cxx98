#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/attributes.hpp —— 编译器属性层（P1 占位）
//
// 平台层差异优化方案 P1：本文件是 P4a 的接口占位，**P1 不定义任何宏/类型**，
// 也不改变现有行为 —— 属性宏当前仍在 <cxx14/detail/compiler/compiler.hpp>
// （CXX14_NORETURN / CXX14_ALIGNAS / CXX14_ALIGNOF / CXX14_ATTRIBUTE_* /
// __has_builtin 判断等）。P4a 会把它们集中到本目录，旧头改为兼容转发。
//
// 本目录（detail/platform/compiler/）是**后端轴**：允许出现原始编译器宏
// （__GNUC__ / _MSC_VER / __has_builtin）与裸属性；select/ 与业务头不允许。
//
// 领域：属性/内建/版本判断（不含异常 ABI —— 那是 abi/ + select/
// exception_ops.hpp）。
// ===========================================================================

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
