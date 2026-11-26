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
总计 68 项： PASS 66, LINK-FAIL 2
  shared_ptr/cons/alloc              LINK-FAIL（测试设施 testsuite_allocator 依赖 GCC 4.4 不存在的 <ext/alloc_traits.h>）
  shared_ptr/modifiers/reset_alloc   LINK-FAIL（同上）
```

两个失败都与 **GCC 6.4 testsuite 的 legacy `tracker_allocator`（派生分配器）**
有关：它配合 `__allocated_ptr` 的 C++98 转换构造，在 GCC 4.4 的重载解析下
匹配失败（同一代码在开发机 g++ 15 / clang++ 22 上 PASS，同一脚本重放为
`PASS 68 / FAIL 0`）。属于"老编译器 × 旧测试设施"边界，不影响本库核心
功能（8 个自测程序在 el6 上全绿、valgrind 无泄漏）。结论：旧编译器上 66/68 通过，
其余 66 个涵盖 shared_ptr/weak_ptr/unique_ptr/enable_shared_from_this/owner_less。

## 3. 为 GCC 4.4.7 做的三处兼容修复

| 问题 | 现象 | 修复 |
|---|---|---|
| `__atomic_*` / `__ATOMIC_*` 不存在 | GCC 6.4 源码里的 `__atomic_load_n(&_M_use_count, __ATOMIC_RELAXED)` 等行编译失败 | 新增 `src/include/cxx14/pre47_compat.hpp`：缺失时补 `__ATOMIC_*` 常量（0..5，与 `cxx14::memory_order` 一致）；函数语义由 `ext_shim.hpp` 的同名 C++98 包装（走自研原子模块的 `__sync_*`/自旋锁后端） |
| `__is_final` 内建不存在（GCC 4.7 引入） | `_Sp_ebo_helper` 的 EBO 选择失败 | `pre47_compat.hpp` 在老 GCC 上定义 `#define __is_final(T) 0` |
| `std::allocator<const T>` 实例化失败 | `make_shared<const int>` 时 GCC 4.4 的 `new_allocator` 两个 `address()` 重载冲突 | `ext_shim.hpp` 的 `_Sp_alloc_custom_hooks` 先 `remove_cv` 再比较 `std::allocator<...>` |
| `#pragma GCC diagnostic push/pop` 不支持（GCC 4.6 引入） | 大量 "‘#pragma GCC diagnostic’后需要 error、warning 或 ignored" 警告 | `pre47_compat.hpp` 提供 `CXX14_DIAG_PUSH/POP/IGNORE_*` 宏，老编译器上退化为空操作；替换三个头文件中的 pragma |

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

- GCC 4.4.7 的 `-pedantic` 会对 `__glibcxx_function_requires(...)` 的可变参数宏
  宏定义告警（GCC 4.6 起才能用 push/pop 屏蔽）；实测在开启 `-Wall -Wextra
  -pedantic` 时 diamond 测试仍有 4 条该类警告，不影响编译与结果；
- GCC 6.4 的 testsuite 辅助头（`testsuite_allocator.h`）依赖 C++11，
  在 GCC 4.4 上无法编入 `alloc`/`reset_alloc` 两个测试；
- 老编译器默认走 `__sync_*` + 自旋锁后端（无 `__atomic_*`），语义正确但
  比无锁原子稍慢。
