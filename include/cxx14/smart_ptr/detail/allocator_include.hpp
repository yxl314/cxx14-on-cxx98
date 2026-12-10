// 模块私有实现 detail：智能指针控制块所需的分配器设施唯一转发点。
//
// 控制块分配/释放复用容器支撑层的 allocator 与 allocated_ptr，分配器 traits 复用
// memory 模块的完整版 allocator_traits；公共模块头只包含本模块私有 detail，
// 不直接包含其它模块 detail（module_guard cross_module_detail 收口）。
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/allocated_ptr.hpp>
#include <cxx14/detail/memory/allocator_traits.hpp>
