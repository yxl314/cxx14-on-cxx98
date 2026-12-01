#ifndef _CXX14_CONTAINER_ITERATOR_HPP
#define _CXX14_CONTAINER_ITERATOR_HPP 1

// ===========================================================================
// cxx14/detail/container/iterator.hpp —— 兼容转发头（task-43 起）
//
// 迭代器设施已从容器支撑层迁到公开模块 <cxx14/iterator/iterator.hpp>
// （直接拷贝 GCC 6.4 C++14 分支的 bits/stl_iterator*.h / stream_iterator.h /
//  streambuf_iterator.h / range_access.h 改造）。本头保留为转发层，保证容器
// 模块及其它内部使用者（memory/algorithm/tree/hashtable/各容器）的
// `#include <cxx14/detail/container/iterator.hpp>` 与全部 cxx14:: 名字
// 100% 兼容；不再重复定义任何名字（迁移细节见 docs/cxx14差分-02-STL.md）。
// ===========================================================================
#include <cxx14/iterator/iterator.hpp>

#endif // _CXX14_CONTAINER_ITERATOR_HPP
