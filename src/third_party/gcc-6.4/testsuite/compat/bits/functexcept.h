// -*- C++ -*-
// testsuite 兼容 shim：<bits/functexcept.h>（GCC 16 libstdc++ 移除内部抛出函数）
//
// 背景
//   GCC 6.4 testsuite 的 util/testsuite_hooks.h/.cc 直接调用
//   std::__throw_runtime_error()（GCC 6.4 时代 <bits/functexcept.h> 提供的
//   libstdc++ 内部设施）。MSYS2 UCRT64 GCC 16.2（libstdc++ 16）把这批库内已
//   无人使用的 __throw_* 函数从 <bits/functexcept.h> 移除，vendor 源码原样编译
//   会报 “'__throw_runtime_error' is not a member of 'std'”。
//
// 本 shim 的职责（仅测试设施兼容，不改 GCC 测试源码原文，不改库语义）
//   * include_next 真实头，保持所有现有声明不变；
//   * 仅当宿主 libstdc++ 已移除该符号（_GLIBCXX_RELEASE >= 16）时，在
//     namespace std 内补一个语义等价的 C++98 定义（throw std::runtime_error）。
//     GCC <= 15 / GCC 4.4 的真实头仍提供该符号，补定义会造成重复定义，故不补。
//
// 用法：由 src/tools/run_gcc_tests.py 把 testsuite/compat 加入 -I（已有机制）。
#ifndef _CXX14_GCC44_COMPAT_BITS_FUNCTEXCEPT_H
#define _CXX14_GCC44_COMPAT_BITS_FUNCTEXCEPT_H 1

#pragma GCC system_header

#include_next <bits/functexcept.h>

#if defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE >= 16
#include <stdexcept>

namespace std
{
inline void
__throw_runtime_error(const char *__s)
{
	throw runtime_error(__s);
}
} // namespace std
#endif

#endif // _CXX14_GCC44_COMPAT_BITS_FUNCTEXCEPT_H
