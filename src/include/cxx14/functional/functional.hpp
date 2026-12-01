// ===========================================================================
// cxx14/functional/functional.hpp —— 函数对象模块聚合头（GCC 6.4 C++14 分支改造）
//
// 本文件是函数对象模块的唯一公共聚合入口：伞头 <cxx14/cxx14.hpp> 经本头引入
// 函数对象全家、适配器与 <functional> 公开设施。按 GCC 6.4 <functional> /
// bits/stl_function.h 的 C++14 分支逐段改造，C++98 词汇替换矩阵见
// docs/cxx14差分-02-STL.md。
//
// 聚合内容（按 GCC 头文件顺序）：
//   function_objects.hpp  函数对象（算术/比较/逻辑/位运算 + 透明比较/逻辑形态）
//   invoke.hpp            invoke / __invoke（C++14 内部 __invoke 的公开等价物）
//   reference_wrapper.hpp reference_wrapper / ref / cref（全库唯一实现）
//   mem_fn.hpp            mem_fn / _Mem_fn
//   bind.hpp              bind / _Bind / _Bind_result / placeholders
//   function.hpp          function / bad_function_call
// ===========================================================================
#ifndef _CXX14_FUNCTIONAL_FUNCTIONAL_HPP
#define _CXX14_FUNCTIONAL_FUNCTIONAL_HPP 1


#include <cxx14/functional/function_objects.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/reference_wrapper.hpp>
#include <cxx14/functional/mem_fn.hpp>
#include <cxx14/functional/bind.hpp>
#include <cxx14/functional/function.hpp>

#endif // _CXX14_FUNCTIONAL_FUNCTIONAL_HPP
