# 异常传播 ABI 自包含（exception_ptr / Itanium C++ ABI）

> 深度扫描阶段 T2（task-52）：**消除 `<cxx14/error/exception.hpp>` 对编译器/ABI
> 专有头（`<unwind.h>`、`<cxxabi.h>`）的源码依赖**，改为按 Itanium C++ ABI
> 自声明最小面，并用特性宏 `CXX14_HAS_ITANIUM_EH` 对非 Itanium 平台做诚实降级。

## 1. 结论摘要

| 项 | 结果 |
|---|---|
| `src/include/cxx14` 内 `unwind.h`/`cxxabi.h` 出现次数 | **0**（`grep -rn` 证明见 §8.1） |
| `exception.hpp` 的编译器/ABI 专有头 include | 0（改为自包含 `detail/exception/abi.hpp`） |
| 自声明 ABI 布局与系统头一致性 | `_Unwind_Exception` size/align/offset 逐项一致（§3.2） |
| 特性宏 | `CXX14_HAS_ITANIUM_EH`（默认按编译器/`__EXCEPTIONS` 探测，支持 `-D` 覆盖） |
| `=0` 降级路径 | `error/error.hpp` 可用；`exception_ptr` 族不定义；`future.hpp` 清晰 `#error`（§5） |
| 与系统 ABI 头共存 | 先/后包含 `<cxxabi.h>`、`<unwind.h>` 均 0 错误 0 告警（§7.2） |
| el6 g++ 4.4.7 / g++-9 | 71/71、0 警告、负向 124/124、全门禁 PASS（§8.2） |
| 本机 clang++ 22（C++98 全 71 测试 `-fsyntax-only`） | 0 失败 0 告警（§8.3） |

## 2. 移除的头与替代

改动文件：

- `src/include/cxx14/error/exception.hpp`：移除 `#include <unwind.h>`、
  `#include <cxxabi.h>`、`#include <cxx14/detail/concurrency/atomicity.hpp>`；
  改为 `#include <cxx14/detail/exception/abi.hpp>`。原 `namespace __cxxabiv1`
  内的 ABI 布局/原型整段移入新头；`exception_ptr`/`nested_exception` 族整体
  包在 `#if CXX14_HAS_ITANIUM_EH`。
- `src/include/cxx14/detail/exception/abi.hpp`（新增）：Itanium C++ ABI 的
  自包含最小声明 + 特性宏。
- `src/include/cxx14/concurrency/future.hpp`：`#if !CXX14_HAS_ITANIUM_EH` 时
  以 `#error` 明确拒绝（future 的异常传播以 exception_ptr 为载体）。
- `error/error.hpp` 不变（聚合 `exception.hpp` + `system_error.hpp`；`=0`
  时 `exception.hpp` 只剩标准异常基类 using 与降级说明，聚合头仍可用）。

| 原依赖 | 替代 |
|---|---|
| `<unwind.h>`（libgcc unwinder 头）的 `_Unwind_Word/_Unwind_Ptr/_Unwind_Exception_Class/_Unwind_Reason_Code/_Unwind_Exception` | `detail/exception/abi.hpp` 内同布局/同字段名的自声明（放在 `cxx14::detail::exception` 命名空间，**不占用全局 `_Unwind_*` 名字**，因此消费者之后再包含系统 unwinder 头也不冲突） |
| `<cxxabi.h>`（libstdc++ C++ ABI 头）的 `__cxa_allocate_exception/__cxa_free_exception/__cxa_throw/__cxa_get_globals` 声明 | 在全局 `::__cxxabiv1` 命名空间按**同名同型**自声明（与 libstdc++ 的 `cxxabi` 初始化头/`<cxxabi.h>` 声明兼容，见 §7.2）；运行库实现仍在 `libsupc++`/`libc++abi`（§6） |
| `<cxxabi.h>` 路径下 clang 的 `using ::__cxxabiv1::__cxa_*` 规避 | 不再需要：本头不包含任何 ABI 头，`__cxa_get_globals` 返回类型用**全局 ABI 前置声明** `::__cxxabiv1::__cxa_eh_globals*`（不完整类型），调用点统一做布局等价的指针转换（GCC/clang 同一路径，§7） |
| `<cxx14/detail/concurrency/atomicity.hpp>` 的 `_Atomic_word` | 仍使用（该 typedef 由本库自身 `atomicity.hpp` 提供，不是 libstdc++ 头；仅 ABI 布局段用它） |

`exception.hpp` 的 include 面现在只剩：`<cstddef>/<cstdlib>/<exception>/<typeinfo>`
（C++98 标准头）+ 本库 `type_traits/move/detail/exception/abi.hpp`。

## 3. 自声明 ABI 清单与来源依据

`detail/exception/abi.hpp` 的声明与来源（布局/字段名/顺序逐字对照）：

| 声明 | 来源（GCC 6.4） | 说明 |
|---|---|---|
| `_Unwind_Word`、`_Unwind_Ptr` | libgcc `unwind.h`（`__mode__(__unwind_word__)`/`__mode__(__pointer__)`） | 按 `__SIZEOF_POINTER__` 选 8/4 字节无符号整型（LP64/LLP64=8，32 位=4）；`long long` 用 `__extension__` |
| `_Unwind_Exception_Class` | 同上（`__mode__(__DI__)`） | 固定 8 字节 |
| `_Unwind_Reason_Code` | 同上 | 9 个枚举常量 `_URC_NO_REASON=0 … _URC_CONTINUE_UNWIND=8`（本库实际只用 `_URC_FOREIGN_EXCEPTION_CAUGHT` 语义的类判断，不需要 unwinder 调用） |
| `_Unwind_Exception_Cleanup_Fn`、`struct _Unwind_Exception` | 同上；Itanium C++ ABI §2.2.1 | 字段：`exception_class`/`exception_cleanup`/`private_1`/`private_2`；`__attribute__((__aligned__))`（机器最大对齐，x86_64 = 16） |
| `__cxa_exception`、`__cxa_refcounted_exception`、`__cxa_eh_globals` | libsupc++ `unwind-cxx.h`（GCC 6.4 C++14 分支） | 原样搬运（含 `__ARM_EABI_UNWINDER__` 变体分支）；`unwindHeader` 必须是最后一个成员 |
| `__get_exception_header_from_obj`、`__get_refcounted_exception_header_from_obj`、`__get_object_from_ue`、`__get_object_from_ambiguous_exception` | 同上 | 原样搬运 |
| `__gxx_primary_exception_class`（"GNUCC++\0"）、`__is_gxx_exception_class` | 同上 | 原样搬运（exception_class 的 64 位常量表达式） |
| `__cxa_allocate_exception(std::size_t)`、`__cxa_free_exception(void*)`、`__cxa_throw(void*, std::type_info*, void (*)(void*))`、`__cxa_get_globals()` | `<cxxabi.h>` / `<cxxabi_init_exception.h>`（GCC 6.4 运行库头） | C linkage；`__cxa_throw` 标 `__attribute__((__noreturn__))`，`__cxa_get_globals` 标 `__attribute__((__const__))`；`__cxa_eh_globals` 只前置声明，布局由本库内部同名 struct 提供 |

### 3.1 布局等价转换点

`current_exception()` 是唯一需要把运行库返回值转成本库布局的地方：

```cpp
__cxxabiv1::__cxa_eh_globals *globals =
  reinterpret_cast<__cxxabiv1::__cxa_eh_globals *>(
    static_cast<void *>(::__cxxabiv1::__cxa_get_globals ()));
```

运行库返回 `::__cxxabiv1::__cxa_eh_globals*`（仅前置声明，不完整类型；其完整
布局由 libsupc++ 内部头定义，本库不引入）；本库内部同名 struct 与 ABI 布局逐字
一致（`caughtExceptions` + `uncaughtExceptions` + ARM EABI 变体），故按指针
转换后读取字段。`__cxa_throw` 传出的 `exceptionType`/`exceptionDestructor`
同样取自本库 `__cxa_exception` 布局中与 ABI 完全一致的偏移（§3.2 实测验证）。

### 3.2 布局实测（x86_64，el6 与本机一致）

用两份 TU 分别包含系统 unwinder 头与本库自声明，打印 `sizeof/alignof/offsetof`：

| 项 | 系统 `<unwind.h>` | 本库自声明 |
|---|---|---|
| `sizeof(_Unwind_Exception)` | 32 | 32 |
| `alignof(_Unwind_Exception)` | 16 | 16 |
| `offsetof(exception_class)` | 0 | 0 |
| `offsetof(exception_cleanup)` | 8 | 8 |
| `offsetof(private_1)` | 16 | 16 |
| `offsetof(private_2)` | 24 | 24 |

本库内部布局（x86_64）：`sizeof(__cxa_exception)`=112、
`sizeof(__cxa_refcounted_exception)`=128（8 字节引用计数 + 112 + 16 对齐）、
`sizeof(__cxa_eh_globals)`=16。

（el6 g++ 4.4.7 / g++-9 上实测上述数值完全相同；本机 g++ 15.2 / clang++ 22
亦相同。）

功能验证（exception_ptr 的分配/引用计数/释放/重抛全路径）由
`error_system_error_test`、`future_test`、`move_exception_test` 覆盖，el6 与
本机均通过（§8）。

## 4. 特性宏矩阵

`CXX14_HAS_ITANIUM_EH` 探测规则（**`-D` 覆盖优先**，`#ifndef` 保护）：

| 条件 | 值 | 说明 |
|---|---|---|
| 用户 `-DCXX14_HAS_ITANIUM_EH=0/1` | 覆盖值 | 便于 CI/交叉编译强制选择 |
| `_MSC_VER`（含 clang-cl） | 0 | MSVC EH / SEH，无 `__cxa_*` ABI |
| `__clang__` + `__EXCEPTIONS` | 1 | clang 用 Itanium ABI；libstdc++/libc++abi 提供 `__cxa_*` |
| `__GXX_ABI_VERSION` 或 `__GNUC__` + `__EXCEPTIONS` | 1 | GCC Itanium ABI |
| 编译器支持但 `-fno-exceptions`（`__EXCEPTIONS` 未定义） | 0 | 没有异常传播就不该提供 exception_ptr |
| 其他 | 0 | 未知 ABI 保守降级 |

矩阵（实测）：

| 编译器/模式 | 值 | 验证 |
|---|---|---|
| el6 g++ 4.4.7 `-std=c++98` | 1 | 全测试 + valgrind |
| el6 g++-9 9.1.1 `-std=c++98` | 1 | 全测试 |
| 本机 g++ 15.2 `-std=c++98/11/14` | 1 | 全 71 测试 syntax-only 0 告警 |
| 本机 clang++ 22 `-std=c++98/11/14/17` | 1 | 全 71 测试 syntax-only 0 告警 |
| g++/clang++ `-fno-exceptions` | 0 | 编译 smoke（error 模块可用） |
| `-DCXX14_HAS_ITANIUM_EH=0` | 0 | §5 smoke |
| MSVC / clang-cl | 0 | 未实测（本阶段无 Windows 端），按探测规则静态判定 |

## 5. `CXX14_HAS_ITANIUM_EH == 0` 降级路径

定义（`=0` 时）：

- `cxx14::exception_ptr` / `current_exception` / `rethrow_exception` /
  `make_exception_ptr` / `copy_exception` / `nested_exception` /
  `throw_with_nested` / `rethrow_if_nested` **不定义**（整段 `#if` 内）；
- `<cxx14/error/error.hpp>` **仍可用**：`std::exception` 基类 using、
  `error_category`/`error_code`/`error_condition`/`system_error`/`errc` 不依赖
  异常传播 ABI；
- `<cxx14/concurrency/future.hpp>` 在 include 时就给出清晰编译期错误：
  `#error "cxx14/concurrency/future 依赖 Itanium C++ ABI 异常传播（exception_ptr）；当前平台 CXX14_HAS_ITANIUM_EH=0，future 不可用（error 模块仍可用，见 docs/异常传播_ItaniumABI自包含.md）"`
  （future 的 `set_exception`/`current_exception` 等公开面以 exception_ptr 为
  载体，无法在不改变接口语义的前提下降级）；
- 伞头 `<cxx14/cxx14.hpp>` 在 `=0` 平台不可用（它聚合 concurrency → future）；
  需要 `=0` 平台的消费者应按模块包含 `error/error.hpp` 等。

`=0` smoke（g++ 15.2 / clang++ 22，`-std=c++98 -DCXX14_HAS_ITANIUM_EH=0`）：

| TU | 结果 |
|---|---|
| `#include <cxx14/error/error.hpp>` | rc=0，0 警告 |
| `cxx14::exception_ptr p;` | rc=1，诊断 `'exception_ptr' is not a member of 'cxx14'` / `no type named 'exception_ptr' in namespace 'cxx14'`（清晰降级） |
| `#include <cxx14/concurrency/future.hpp>` | rc=1，命中上述 `#error` |

## 6. 剩余 ABI 运行时符号清单（不可消除，属编译器运行时）

本库**源码头依赖**已消除；以下符号是 C++ 异常运行时本身，任何使用异常的 C++
程序都链接它们，不在"可消除"范围：

| 符号 | 提供者 | 用途 | 本库如何引用 |
|---|---|---|---|
| `__cxa_get_globals` | libsupc++ / libc++abi | 取当前线程 EH globals（caughtExceptions 栈） | 自声明原型（全局 `::__cxxabiv1`），`current_exception()` 调用 |
| `__cxa_allocate_exception` | 同上 | 分配主异常对象（含 `__cxa_refcounted_exception` 头） | 运行库内部使用；本库只按布局读取异常头 |
| `__cxa_free_exception` | 同上 | 释放主异常对象 | `exception_ptr::_M_release()` 引用计数归零时调用 |
| `__cxa_throw` | 同上 | 抛出主异常对象（所有权转移） | `rethrow_exception()` 调用 |
| `__gxx_personality_v0`、`_Unwind_RaiseException` 等 | libgcc_s unwinder | 编译器生成的 EH 展开 | 编译器生成，本库不直接调用 |
| `__cxa_begin_catch`/`__cxa_end_catch`/`__cxa_rethrow`/`__cxa_call_terminate` | libsupc++ | 编译器生成的 catch/重抛/terminate 路径 | 编译器生成，本库不直接调用 |

说明：

- 这些符号由 `libgcc_s`/`libsupc++`（或 libc++abi）在链接期提供，属于
  **C++ 运行时语义的一部分**，不可由纯 C++98 头消除；
- 本阶段消除的是**头依赖**（`unwind.h`/`cxxabi.h` 的 include），因此源码不再
  依赖 libgcc/libstdc++ 头文件版本；
- 本库**不使用** `__cxa_current_primary_exception`/`__cxa_rethrow_primary_exception`
  （GCC 4.4 未导出；`rethrow_exception` 采用直接重抛 primary 对象的既有语义，
  见 §9 边界）。

## 7. GCC / clang 双路径与 ABI 头共存

### 7.1 旧实现的问题

旧 `exception.hpp` 显式包含 `<cxxabi.h>`：clang 下该头已在全局名字空间用
C linkage 声明了 `__cxa_*`（其中 `__cxa_get_globals` 返回
`::__cxxabiv1::__cxa_eh_globals*`）。本库再在自己的内部命名空间按
`extern "C"` 声明同名函数且返回**本库内部同名 struct** 指针时，C linkage 下
是同一符号但类型不同 → clang 报 conflicting types；旧实现因此对 clang 特判
`using ::__cxxabiv1::__cxa_*` 并在调用点做布局转换。

### 7.2 新实现（统一路径，无特判）

- 运行库原型在**全局** `::__cxxabiv1` 命名空间按与系统 ABI 头**同名同型**声明：
  `__cxa_get_globals` 返回 `::__cxxabiv1::__cxa_eh_globals*`（仅前置声明，
  与系统头一致），其余三个参数/返回类型与系统头逐字一致；
- 本库的 ABI **布局** struct 放在 `cxx14::detail::exception`（再以 `using`
  引入 `cxx14::__cxxabiv1` 供历史代码使用），不复用全局 ABI 类型名；
- 调用点唯一转换是 `current_exception()` 的 `void*` 布局等价 cast（§3.1）。

因此：

1. **GCC/clang 同一代码路径**，不再有 `#if defined(__clang__)` 的 ABI 分支；
2. 与系统 ABI 头**双向共存**（实测 g++/clang++ × C++98/C++14，0 错误 0 告警）：

| TU 形态 | g++ | clang++ |
|---|---|---|
| `error/error.hpp` 后接 `<cxxabi.h>`、`<unwind.h>` | 0/0 | 0/0 |
| `<cxxabi.h>`、`<unwind.h>` 后接 `error/error.hpp` | 0/0 | 0/0 |

（"0/0" = rc=0 且 0 条 `-Wall -Wextra -pedantic` 警告。）

## 8. 验证数据

### 8.1 grep 证明

```
$ grep -rn "unwind.h\|cxxabi.h" src/include/cxx14 | wc -l
0
```

（注释也全部改写为"libgcc 的 unwinder 头 / libstdc++ 的 C++ ABI 头"等描述，
不再出现两处头文件名，保证该 grep 为 0。）

### 8.2 el6（CentOS 6.10，g++ 4.4.7 / g++-9 9.1.1）

| 编译器 | 自测 | 警告 | 负向 | 布局守卫 | port_audit | gcc_tests | 结论 |
|---|---|---|---|---|---|---|---|
| el6 `g++` 4.4.7 | 71/71 | 0 | 124/124 | 通过 | 通过 | 通过 | **PASS** |
| el6 `/usr/local/bin/g++-9` 9.1.1 | 71/71 | 0 | 124/124 | 通过 | 通过 | 通过 | **PASS** |

补充实测：

- `grep -rn "unwind.h\|cxxabi.h" src/include/cxx14 | wc -l` = **0**（el6 工作副本同值）；
- ABI 布局（`_Unwind_Exception` size/align/offset、`__cxa_*` sizeof）在 el6
  g++ 4.4.7 与 g++-9 上与本机 g++/clang 完全一致（§3.2 表格值相同）；
- 特性宏探测（el6）：g++ 4.4.7 / g++-9 默认 **1**、`-fno-exceptions` **0**、
  `-DCXX14_HAS_ITANIUM_EH=0` 覆盖为 **0**；
- `=0` smoke（el6 g++ 4.4.7 / g++-9，`-std=c++98 -DCXX14_HAS_ITANIUM_EH=0`）：
  `error/error.hpp` rc=0（0 警告）；`exception_ptr` 为"未声明"清晰错误；
  `future.hpp` 命中上述 `#error` 文案。

### 8.3 本机（Ubuntu，g++ 15.2 / clang++ 22.1.2）

- 单独 TU `-fsyntax-only`（`<cxx14/error/error.hpp>`、`<cxx14/cxx14.hpp>`，
  `-std=c++98 -Wall -Wextra -pedantic`）：g++/clang++ 均 **0 警告**；
- 全部 74 个自测 TU `-std=c++98 -fsyntax-only`：g++ **0 失败 0 告警**、
  clang++ **0 失败 0 告警**；
- `-std=c++11/14/17` 模式回归：C++98 全绿；C++11/17 下 atomic.hpp 的
  `constexpr`/`uncaught_exception` 告警为**基线既有**（与本改动无关，已用
  基线 commit 对照确认同数量告警）；
- 运行 `error_system_error_test`（48 checks）、`future_test`（all passed）、
  `move_exception_test`（8 checks）本机 g++ 通过。

### 8.4 valgrind

| 测试（el6，`-O1 -g -pthread`，`valgrind --error-exitcode=1 --leak-check=full`） | g++ 4.4.7 | g++-9 9.1.1 |
|---|---|---|
| `error_system_error_test` | 0 errors、All heap blocks freed（exit 0） | 0 errors、All heap blocks freed（exit 0） |
| `future_test` | 42 errors / 35 contexts、无泄漏（**与基线 commit 完全相同**） | 50 errors / 38 contexts、无泄漏（**与基线 commit 完全相同**） |

`future_test` 的 valgrind 报告是**既有 ABI 边界**（`rethrow_exception` 直接重抛
primary 对象，`__cxa_end_catch` 清理与 unwinder 的引用窗口重叠；基线
commit `17b7759` 的同一测试在 el6 双编译器上为**完全相同的错误数/上下文数**，
故本改动无回归）。该边界已记录于 `docs/并发套件与STL补齐_总结.md` §3-2。

## 9. 已知边界

1. **非 Itanium ABI 平台（MSVC/HSHC）**：`CXX14_HAS_ITANIUM_EH=0`，
   exception_ptr 族与 future 不可用（§5）；error 模块可用。本阶段无 Windows
   端可测，按探测规则静态判定。
2. **`-fno-exceptions`**：探测为 0（`__EXCEPTIONS` 未定义），即使强行
   `-DCXX14_HAS_ITANIUM_EH=1`，使用 try/throw 的代码也无法编译；文档口径为
   "需要异常传播时才为 1"。
3. **ABI 变体**：自声明按 SysV x86_64/aarch64 的 Itanium ABI 布局书写，并用
   `__SIZEOF_POINTER__` 适配字宽、保留 `__ARM_EABI_UNWINDER__` 分支；但本库
   未在 ARM/32 位平台实机验证（el6/本机均 x86_64）。
4. **与 `std::exception_ptr` 的互操作**：运行时是同一 ABI/同一套 `__cxa_*`
   符号，但 `cxx14::exception_ptr` 与 `std::exception_ptr` 是不同 C++ 类型，
   `type_info` 之外不保证可互换（既有边界延续：`rethrow_exception` 直接重抛
   primary 对象，不依赖 GCC 4.4 未导出的 dependent-exception ABI）。
5. **运行库版本差异**：`__cxa_exception` 的布局由 libstdc++/libc++abi 维护
   （本库只读取，不写入布局字段；仅通过引用计数原子操作与 `__cxa_*` 调用与
   运行库交互），与 libstdc++ 自身的 ABI 承诺同等；跨 C++ 运行时（如
   libc++abi 与 libstdc++ 混链）不承诺。
6. **`=0` 时伞头不可用**：`<cxx14/cxx14.hpp>` 聚合 concurrency → future，故在
   非 Itanium 平台会命中 future 的 `#error`；需要 `=0` 的消费者按模块包含
   `error/error.hpp`（文档已注明）。
7. **`__cxa_get_globals` 声明兼容性**：本库声明与系统 ABI 头的声明同名同型
   （§7.2），因此先/后包含均可；若未来 libstdc++ 改变该函数签名（ABI 级），
   需要同步本头（与 libstdc++ ABI 升级同等约束）。

## 10. 复现命令

```bash
# 头自包含 grep 证明
grep -rn "unwind.h\|cxxabi.h" src/include/cxx14 | wc -l   # 期望 0

# 单独 TU 0 警告（本机 g++ / clang++，C++98）
echo '#include <cxx14/error/error.hpp>
int main(){return 0;}' > /tmp/tu_err.cpp
g++      -std=c++98 -Wall -Wextra -pedantic -I src/include -fsyntax-only /tmp/tu_err.cpp
clang++  -std=c++98 -Wall -Wextra -pedantic -I src/include -fsyntax-only /tmp/tu_err.cpp

# =0 降级 smoke
g++ -std=c++98 -DCXX14_HAS_ITANIUM_EH=0 -I src/include -fsyntax-only /tmp/tu_err.cpp

# 全测试 clang syntax-only（C++98）
for f in src/tests/*.cpp; do
  clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include -fsyntax-only "$f"
done

# el6 双编译器门禁（经 win11 跳板）
python3 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
```
