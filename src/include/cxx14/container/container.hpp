#ifndef _CXX14_CONTAINER_HPP
#define _CXX14_CONTAINER_HPP 1

// ===========================================================================
// cxx14/container/container.hpp —— 容器模块聚合头
//
// 本文件是容器模块的唯一公共聚合入口：伞头 <cxx14/cxx14.hpp> 经本头引入容器
// 模块的全部公开设施。聚合内容 = 容器支撑层（detail/container/，属根 detail/
// 内部实现，不对外承诺）+ 14 个容器公共细头（连同本聚合头共 15 个公开头），
// 按容器族分组。
//
// 支撑层（容器实现共同依赖）：
//   allocator.hpp        allocator / new_allocator / allocator_traits
//   memory.hpp           addressof / construct / destroy / uninitialized_* /
//                        __allocated_ptr（异常安全分配守卫）
//   iterator.hpp         iterator tags/traits、reverse_iterator、
//                        distance/advance/next/prev、插入迭代器
//   algorithm.hpp        copy/fill/equal/lexicographical_compare/min/max/
//                        find/count/二分查找、堆四算法
//   pair.hpp             pair / make_pair / 比较运算
//   functional.hpp       算术/比较/逻辑/位函数对象（less 在 detail 层）
//   functional_hash.hpp  cxx14::hash 主模板 + 整型/浮点/枚举特化
//   string_hash.hpp      cxx14::hash<std::string/std::wstring> 特化（C++11 面）
//
// 纪律
//   - 消费者只包含本聚合头（或伞头 cxx14.hpp），不要直接包含细头或 detail/
//     实现细节；布局由 src/tools/check_layout.py 机器校验。
//   - 容器模块内细头之间可以互相 include（check_layout.py 放行同模块细头互包
//     含；跨模块仍只允许经聚合头）。新增公共细头须同时登记到本聚合头。
// ===========================================================================

#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/string_hash.hpp>

// ---- 序列容器 ----
#include <cxx14/container/array.hpp>
#include <cxx14/container/vector.hpp>
#include <cxx14/container/deque.hpp>
#include <cxx14/container/list.hpp>
#include <cxx14/container/forward_list.hpp>

// ---- 关联容器 ----
#include <cxx14/container/map.hpp>
#include <cxx14/container/multimap.hpp>
#include <cxx14/container/set.hpp>
#include <cxx14/container/multiset.hpp>

// ---- 无序关联容器 ----
#include <cxx14/container/unordered_map.hpp>
#include <cxx14/container/unordered_multimap.hpp>
#include <cxx14/container/unordered_set.hpp>
#include <cxx14/container/unordered_multiset.hpp>

// ---- 容器适配器 ----
#include <cxx14/container/stack.hpp>
#include <cxx14/container/queue.hpp>
#include <cxx14/container/priority_queue.hpp>

#endif // _CXX14_CONTAINER_HPP
