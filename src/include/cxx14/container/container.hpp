#ifndef _CXX14_CONTAINER_HPP
#define _CXX14_CONTAINER_HPP 1

// ===========================================================================
// cxx14/container/container.hpp —— 容器模块聚合头（骨架）
//
// 定位
//   本库按「伞头 → 模块聚合头 → 细头/detail」两级公开面组织；容器模块的
//   聚合头在这里建立骨架，六个容器任务（vector/list/deque/map/set/
//   unordered_*）后续各自把公共头 include 追加到本文件下方，最后 lead 整合。
//
// 当前内容（容器前置基础设施，task-22）
//   容器实现共同依赖的核心支撑层，均位于 detail/container/（属根 detail/
//   内部实现，不对外承诺）：
//     - allocator.hpp        allocator / new_allocator / allocator_traits
//     - memory.hpp           addressof / construct / destroy /
//                            uninitialized_copy/copy_n/fill/fill_n /
//                            __allocated_ptr（异常安全分配守卫）
//     - iterator.hpp         iterator tags/traits、reverse_iterator、
//                            distance/advance/next/prev、插入迭代器
//     - algorithm.hpp        copy/fill/equal/lexicographical_compare/
//                            min/max/find/count/二分查找、堆四算法
//     - pair.hpp             pair / make_pair / 比较运算
//     - functional.hpp       算术/比较/逻辑/位函数对象（less 在 detail 层，
//                            顶层 cxx14::less 由 smart_ptr 兼容层提供，
//                            冲突点见 docs/容器基础设施.md §6）
//     - functional_hash.hpp  cxx14::hash 主模板 + 整型/浮点/枚举特化
//
// 纪律
//   - 消费者只包含本聚合头（或伞头 cxx14.hpp），不要直接包含细头或
//     detail/ 实现细节；布局由 src/tools/check_layout.py 机器校验。
//   - 容器模块内部其它公共细头（vector.hpp 等）由后续任务追加；它们之间
//     互相 include 合法（check_layout.py 对 container 模块放行同模块细头
//     互包含，跨模块仍只允许聚合头）。
// ===========================================================================

#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>

// ---- 容器公共细头（六个容器任务各自追加；当前：deque / vector / array /
//      stack / queue / priority_queue）----
#include <cxx14/container/deque.hpp>
#include <cxx14/container/vector.hpp>
#include <cxx14/container/array.hpp>
#include <cxx14/container/stack.hpp>
#include <cxx14/container/queue.hpp>
#include <cxx14/container/priority_queue.hpp>


// ---- 容器公共细头（本任务追加：list / forward_list）----
#include <cxx14/container/list.hpp>
#include <cxx14/container/forward_list.hpp>

// ---- 容器公共细头（本任务追加：map / multimap / unordered_map）----
#include <cxx14/container/map.hpp>
#include <cxx14/container/multimap.hpp>
#include <cxx14/container/unordered_map.hpp>

// set / multiset / unordered_set（task-27）
#include <cxx14/container/set.hpp>
#include <cxx14/container/multiset.hpp>
#include <cxx14/container/unordered_set.hpp>

#endif // _CXX14_CONTAINER_HPP
