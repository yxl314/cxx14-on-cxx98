# GCC 6.4 libstdc++ 编译单元参考源

本目录保存本项目移植时对照使用的 GCC 6.4.0 libstdc++ **编译单元（`.cc`）原文**。
它们是只读参考资料：**不参与构建、不加入 include 路径、不得修改**；需要改动时
请从上游重新获取。头文件参考源在 `../include/c++/6/`（`bits/`、`ext/`、顶层头）。

- 上游：<https://gcc.gnu.org/git/?p=gcc.git>
- 获取标签（tag）：`releases/gcc-6.4.0`（GCC 6.4.0 发布版）
- 获取方式：每个文件用下面的 URL 逐字下载，未做任何改写（换行、缩进、注释均保持原样）。

## 文件清单

| 文件（本目录） | 上游路径（`libstdc++-v3/` 下） | 行数 | 用途：对应的本库头文件 / 函数 |
| --- | --- | --- | --- |
| `shared_ptr.cc` | `src/c++11/shared_ptr.cc` | 96 | 对应 `src/include/cxx14/smart_ptr/*.hpp`：提供 `bad_weak_ptr`、`_Sp_locker` 的类外定义参考；`../reference/vendor.py` 以它为输入转换生成 `src/src/shared_ptr_support.cpp` |
| `hashtable_c++0x.cc` | `src/c++11/hashtable_c++0x.cc` | 101 | 对应 `src/include/cxx14/detail/container/hashtable_policy.hpp`：`__detail::_Prime_rehash_policy::_M_next_bkt` / `_M_need_rehash`、素数表 `__prime_list`、`__fast_bkt`；`hashtable.hpp` 的桶数/重散列策略以它为参考 |
| `tree.cc` | `src/c++98/tree.cc` | 466 | 对应 `src/include/cxx14/detail/container/tree.hpp`：`_Rb_tree_increment` / `_Rb_tree_decrement` / `_Rb_tree_insert_and_rebalance` / `_Rb_tree_rebalance_for_erase` 等红黑树旋转与重平衡例程 |
| `list.cc` | `src/c++98/list.cc` | 147 | 对应 `src/include/cxx14/container/list.hpp`：`__detail::_List_node_base::swap` / `_M_transfer` / `_M_reverse` / `_M_hook` / `_M_unhook` 等链表节点维护例程 |
| `eh_ptr.cc` | `libsupc++/eh_ptr.cc` | 264 | 对应 `src/include/cxx14/error/exception.hpp`：`std::exception_ptr` 的类外定义（`__cxa_exception` 引用计数、`current_exception`/`rethrow_exception`/`make_exception_ptr` 的控制流参考） |
| `system_error.cc` | `src/c++11/system_error.cc` | 184 | 对应 `src/include/cxx14/error/system_error.hpp`：`error_category` 的类外定义（`default_error_condition`/`equivalent`/`message` 的 `generic_category`/`system_category` 实现） |
| `thread.cc` | `src/c++11/thread.cc` | 252 | 对应 `src/include/cxx14/concurrency/thread.hpp`：`execute_native_thread_routine`、`thread::_M_start_thread`/`join`/`detach`、`__sleep_for`、`hardware_concurrency` 的类外定义与控制流参考 |
| `condition_variable.cc` | `src/c++11/condition_variable.cc` | 158 | 对应 `src/include/cxx14/concurrency/condition_variable.hpp`：`__condvar` 的 wait/timedwait/notify 等类外实现（pthread_cond_* 映射参考） |

各文件的逐字来源 URL（`<path>` 即上表“上游路径”）：

```
https://gcc.gnu.org/git/?p=gcc.git;a=blob_plain;f=libstdc++-v3/<path>;hb=releases/gcc-6.4.0
```

例如 `tree.cc`：

<https://gcc.gnu.org/git/?p=gcc.git;a=blob_plain;f=libstdc++-v3/src/c++98/tree.cc;hb=releases/gcc-6.4.0>

## 许可证

这些文件与 GCC 6.4 libstdc++ 其余源码相同：**GNU GPL v3（GPL-3.0）**，并附带
**GCC Runtime Library Exception 3.1**（运行时库例外）。上游许可证原文见：

- `COPYING3`：<https://gcc.gnu.org/git/?p=gcc.git;a=blob_plain;f=COPYING3;hb=releases/gcc-6.4.0>
- `COPYING.RUNTIME`：<https://gcc.gnu.org/git/?p=gcc.git;a=blob_plain;f=COPYING.RUNTIME;hb=releases/gcc-6.4.0>

各 `.cc` 文件头部的版权声明与许可证段落亦为原文的一部分，请勿删除。

## 与审计工具的关系

`src/tools/port_audit_container.py` 把本目录的 `.cc`（按模块映射）与 `../include/c++/6/`
下对应的 GCC 头文件合并为参考语料，统计本库容器/支撑层代码的“严格同源率 / 松命中率”。
因此这些文件属于审计基础设施的一部分，删除或替换会直接改变审计基线。
