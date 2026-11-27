# GCC 4.4.7（CentOS 6.10）兼容性验证报告

本报告记录在 **CentOS 6.10 + GCC 4.4.7** 上对本库做的真实实验：既验证了
"复杂使用场景"（多态菱形继承 + 复杂资源），也跑通了全部自测与 GCC 原生测试。

## 1. 环境

| 项 | 值 |
|---|---|
| 主机 | `el6`（192.168.253.130），CentOS release 6.10 (Final)，x86_64 |
| 编译器 | g++ (GCC) 4.4.7 20120313 (Red Hat 4.4.7-23) |
| 内核 | 2.6.32-754.35.1.el6.x86_64 |
| 其它 | Python 3.4（自带）；另有 /usr/local/bin/python3.11 可运行测试运行器；valgrind 可用 |
| 验证方式 | 源码在 honor（唯一真实源），编译/运行/测试在 el6 与开发机分别执行 |

## 2. 验证结果

### 2.1 本库自测（全部在 el6 上用 g++ 4.4.7 编译运行，0 警告）

| 测试 | 结果 |
|---|---|
| type_traits_test | PASS |
| move_test | PASS |
| variadic_test | PASS |
| atomic_test | 249 checks, 0 failures |
| unique_ptr_test | PASS |
| shared_ptr_test | 179 checks, 0 failures |
| **diamond_resource_test** | **63 checks, 0 failures** |
| smoke | PASS（模块版本串正确） |

### 2.2 菱形继承 + 复杂资源专项（diamond_resource_test）

覆盖：虚继承菱形（Base←Left/Right←Bottom，虚基类偏移非零）、unique_ptr 转虚基类
指针调整、shared_ptr 多路径转型（dynamic/static/const）、别名构造、菱形 +
enable_shared_from_this、weak_ptr 环打断、FILE*/socketpair/池化缓冲区/数组
自定义删除器"恰好释放一次"、资源嵌在菱形对象内经虚基类销毁、构造抛异常不泄漏、
shared_ptr 原子自由函数、4 线程 × 2 万次共享/转型/释放压力测试。

- 四种优化级别 `-O0/-O1/-O2/-O3` 各 3 轮重复：全部 PASS；
- `valgrind --leak-check=full`：**0 errors，0 leaks**（diamond_resource_test、
  shared_ptr_test、unique_ptr_test 均通过）；
- 开发机对照（g++ 15.2 / clang++ 22.1.2）：同样 63 checks 全过。

### 2.3 GCC 6.4 原生测试集（适配副本重放）

开发机运行器生成 137 个测试的适配副本，其中 68 个是"纯 C++98 可表达"的测试；
在 el6 上用 g++ 4.4.7 重放：

```
总计 68 项： PASS 68, FAIL 0
  含 shared_ptr/cons/alloc、shared_ptr/modifiers/reset_alloc
```

68 项**全部通过**，其中两个 legacy 分配器测试
`shared_ptr/cons/alloc` 与 `shared_ptr/modifiers/reset_alloc` 也已转绿。

这两个测试引用 GCC 6.4 testsuite 的 `testsuite_allocator.h`，该头依赖
`<ext/alloc_traits.h>` / `__gnu_cxx::__alloc_traits`（GCC 4.5 才引入），
GCC 4.4.7 没有对应头，导致 `testsuite_allocator.cc` 与这两个测试编不过
（表现为 util 目标文件缺失 → LINK-FAIL/COMPILE-FAIL）。修复方式是新增
**测试设施兼容头**，不改 GCC 测试源码原文、不改库语义：

- `src/third_party/gcc-6.4/testsuite/compat/ext/alloc_traits.h`：
  - 新编译器（GCC ≥ 4.5，或 clang + 新 libstdc++）走
    `#include_next <ext/alloc_traits.h>`，使用真实头；
  - GCC 4.4.7 走其中与 GCC 6.4 该头 C++98 分支逐项对齐的
    `__gnu_cxx::__alloc_traits` 实现（`pointer/size_type/rebind/
    allocate/deallocate/construct/destroy/max_size/_S_on_swap` 等），
    并补上 `_GLIBCXX_USE_NOEXCEPT`（GCC 4.6+ 的宏）的 C++98 等价定义
    `throw()`；
- `src/tools/replay_adapted_tests.py`：编译测试与 testsuite util 目标文件时
  统一加入 `-I src/third_party/gcc-6.4/testsuite/compat`。

同一脚本在开发机 g++ 15.2 与 clang++ 22.1.2 上重放同样为 68/68 PASS，
说明兼容层对"新编译器 → 真实头"的路径无副作用。

## 3. 为 GCC 4.4.7 做的三处兼容修复

| 问题 | 现象 | 修复 |
|---|---|---|
| `__atomic_*` / `__ATOMIC_*` 不存在 | GCC 6.4 源码里的 `__atomic_load_n(&_M_use_count, __ATOMIC_RELAXED)` 等行编译失败 | 新增 `src/include/cxx14/pre47_compat.hpp`：缺失时补 `__ATOMIC_*` 常量（0..5，与 `cxx14::memory_order` 一致）；函数语义由 `ext_shim.hpp` 的同名 C++98 包装（走自研原子模块的 `__sync_*`/自旋锁后端） |
| `__is_final` 内建不存在（GCC 4.7 引入） | `_Sp_ebo_helper` 的 EBO 选择失败 | `pre47_compat.hpp` 在老 GCC 上定义 `#define __is_final(T) 0` |
| `std::allocator<const T>` 实例化失败 | `make_shared<const int>` 时 GCC 4.4 的 `new_allocator` 两个 `address()` 重载冲突 | `ext_shim.hpp` 的 `_Sp_alloc_custom_hooks` 先 `remove_cv` 再比较 `std::allocator<...>` |
| `#pragma GCC diagnostic push/pop` 不支持（GCC 4.6 引入） | 大量 "‘#pragma GCC diagnostic’后需要 error、warning 或 ignored" 警告 | `pre47_compat.hpp` 提供 `CXX14_DIAG_PUSH/POP/IGNORE_*` 宏，老编译器上退化为空操作；替换三个头文件中的 pragma |
| 变参宏定义告警 | `-std=c++98 -Wall -Wextra -pedantic` 下，GCC 4.4 对 `# define __glibcxx_function_requires(...)` 的定义报 "匿名可变参数宏在 C99 中被引入"（每个含 smart_ptr.h 的 TU 2 条，共 4 条）；GCC 4.4 没有 `#pragma GCC diagnostic`，无法就地屏蔽 | 新增 `src/include/cxx14/ext_shim_variadic.hpp`：把该变参宏定义隔离到仅有 `#pragma GCC system_header` 的小头（无任何 include，标记不外溢），GCC 4.4 / GCC 15 / Clang 22 实测均不再告警 |

## 4. 复现命令

```bash
# el6 上：本库自测
cd ~/cxx14_on_cxx98
for t in type_traits_test move_test variadic_test atomic_test \
         unique_ptr_test shared_ptr_test diamond_resource_test smoke; do
  g++ -std=c++98 -O2 -pthread -I src/include src/tests/$t.cpp src/src/libs.cpp -o /tmp/$t && /tmp/$t
done

# el6 上：菱形继承 + 复杂资源专项（多种优化级别）
for opt in -O0 -O1 -O2 -O3; do
  g++ -std=c++98 $opt -pthread -I src/include src/tests/diamond_resource_test.cpp \
      src/src/libs.cpp -o /tmp/d && /tmp/d
done

# 开发机生成适配副本后，在 el6 上重放 GCC 原生测试集：
#   （开发机）python3 src/tools/run_gcc_tests.py --profile cxx98
#   （同步 build/gcc-tests 到 el6 后）
python3.11 src/tools/replay_adapted_tests.py --repo ~/cxx14_on_cxx98 \
    --adapted /tmp/gcc-tests-adapted --cxx g++ --jobs 4
```

## 5. 已知边界

- 老编译器默认走 `__sync_*` + 自旋锁后端（无 `__atomic_*`），语义正确但
  比无锁原子稍慢。
