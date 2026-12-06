#ifndef CXX14_EXAMPLE_EXAMPLES_HPP
#define CXX14_EXAMPLE_EXAMPLES_HPP 1

// ===========================================================================
// cxx14_on_cxx98 官方使用示例 —— 5 个域入口
//
// 本工程的定位：**官方使用示例**，不是测试集。读者通过这 5 个入口学习
// cxx14:: 库在纯 C++98 下怎么用，以及哪些地方是"诚实边界"（B 类近似 /
// C 类不提供 / D 类按废弃不模拟）——示例里的代码都只演示**真实存在**
// 的接口，不伪造任何 C++11/14 语法。
//
// 组织：
//   examples.hpp        本文件：5 个入口声明（main.cpp 只做框架）
//   main.cpp            分节标题 + 顺序调用 5 个入口 + 打印库版本
//   stl.cpp             ① STL：容器 / 迭代器 / 算法 / 支撑层
//   smart_ptr.cpp       ② 智能指针：unique_ptr / shared_ptr / weak_ptr / <memory>
//   concurrency.cpp     ③ 并发套件：thread / mutex / condition_variable /
//                         future / atomic / shared_timed_mutex
//   chrono.cpp          ④ 时间：<chrono> / <ratio>（含时间相关的 system_error）
//   type_traits.cpp     ⑤ 类型萃取：A 类等价 + B 类有边界的构造/trivial/nothrow 族
//
// 约定：每个入口按「演示什么 / 为什么 / 边界与坑」分节，打印本域关键结果；
// 入口函数没有参数与返回值，所有状态在函数内部自包含。
// ===========================================================================

void example_stl();
void example_smart_ptr();
void example_concurrency();
void example_chrono();
void example_type_traits();

#endif // CXX14_EXAMPLE_EXAMPLES_HPP
