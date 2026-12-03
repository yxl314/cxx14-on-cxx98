# MSVC 测试兼容层与独立验证用例

> **文档口径（零容忍整改期；历史证据，非当前基线）**：本目录说明 MSVC 测试兼容层与独立验证用例；
> 文中 **MSVC 实测通过/PASS 均为历史实测记录**，不是当前通过依据。兼容层的 `win32-emulation`
> 单列分类现已接入 CMake/CTest（标签 `cxx14_win32_emulation`）与 `tools/msvc` 矩阵
> （结果表 `layer` 列、`win32_emulation.txt`、`public_matrix_pass` 只算 native），见 §3.1/§3.2；
> 但这些只是**证据分列机制**，emulation PASS 仍不得当作 POSIX/公开矩阵通过，当前结果须按当前基线重跑。
> 历史快照与可引用范围见 [`docs/历史文档索引.md`](../../../docs/历史文档索引.md)。

本目录放 **MSVC（VS2022 / MSVC 19.51，x86 与 x64）** 的两类东西：

1. 测试专用 Win32 兼容层（`pthread.h` + `sys/time.h`）——让使用 POSIX
   pthread 的测试源码能在 cl.exe 下编译运行；
2. 独立原子 / exception_ptr 后端验证用例（不依赖完整库，见 §5）。

> **红线（零容忍口径）**
> - 本目录不是库公共头：`#include <cxx14/...>` 的消费者不应依赖它。
> - 兼容层**不是 POSIX 等价实现**。使用兼容层的测试在 MSVC 上 PASS，只代表
>   "在该 Win32 模拟层上的行为"，**不得计为 POSIX/公开矩阵通过**，不得进入
>   任何白名单或"已知差异"豁免。
> - 兼容层每次被 MSVC 编译都会输出显式提示：
>   `cxx14-tests-msvc-compat: ... 结果不得计为 POSIX 通过`
>   （`#pragma message`，见两个头的 `_MSC_VER` 分支）。

## 1. 测试专用 Win32 兼容层

| 文件 | 作用 |
| --- | --- |
| `pthread.h` | pthread 子集 → Win32：`pthread_t/_create/_join/_detach/_self/_equal/_exit`、`pthread_mutex_t`（SRWLOCK）、`pthread_cond_t`（CONDITION_VARIABLE）、`pthread_once`（INIT_ONCE）、TLS key（TlsAlloc），以及 timedlock/timedwait |
| `sys/time.h` | `struct timeval` + `gettimeofday`（FILETIME 换算 Unix 墙钟），供构造 CLOCK_REALTIME 绝对超时 |
| ~~`unistd.h`~~ | **已删除**：唯一包含它的用例并未使用 `usleep/sleep`，保留即是无意义的平台模拟；现由测试自身平台分支或标准设施处理。 |

启用方式：**只对真正 include 了 POSIX 头的测试 TU** 加
`-I "<src>\tests\msvc"`；库 TU 与其余测试 TU 不加，避免兼容层泄漏到库本身
或“原生 Win32 后端”用例：

- CMake/CTest（MSVC）：`src/CMakeLists.txt` 按测试源码的
  `#include <pthread.h>/<sys/time.h>/<unistd.h>` 自动识别，只给这些目标加 include
  路径并标 `cxx14_win32_emulation`（见 §3.1）；
- MSVC 矩阵：`tools/msvc/run_matrix.sh` 把同一分类写进 `tests/manifest.txt`，
  `tools/msvc/run_one.bat` 据此只对 `win32-emulation` TU 加 `TEST_INCLUDES`
  （见 §3.2）。
- 非 MSVC 编译器（GNU/Linux、MinGW、Clang）走 `#include_next`，使用真实系统头，
  POSIX 门禁行为不变；且这些平台不会加入本目录 include 路径。

## 2. 兼容层掩盖的平台差异（逐项盘点）

| # | 兼容层实际行为 | POSIX 真实语义 | 被掩盖/未覆盖的点 |
| --- | --- | --- | --- |
| 1 | `pthread_mutex_t` = `SRWLOCK`（非递归） | 默认非递归，但属性对象可配置 recursive/errorcheck/robust/pshared | `pthread_mutexattr_*` 被忽略（类型仅前向声明）：属性相关语义（递归、错误检查、robust）在 MSVC 下不被覆盖 |
| 2 | `pthread_cond_t` = `CONDITION_VARIABLE`+SRW；timedwait 把绝对 `CLOCK_REALTIME` 换算成相对毫秒 | 内核条件变量 + 绝对时钟，早/晚唤醒时序由实现保证 | 时钟基准、超时精度（相对毫秒、`Sleep` 粒度）与唤醒顺序不保证；绝对/相对超时混淆不会被发现 |
| 3 | `pthread_mutex_timedlock` 用 `TryAcquire`+`Sleep(1)` 轮询 | 内核阻塞排队，超时语义精确 | 超时精度、公平性、伪超时/伪唤醒行为不同 |
| 4 | `pthread_t` = `HANDLE`；`pthread_self` 返回 `GetCurrentThread` 伪句柄；`pthread_equal` 用 `CompareObjectHandles`（Win8+） | `pthread_t` 不透明、可复用、比较由实现定义 | 线程身份/复用语义不同；把 `pthread_t` 当句柄的代码会被误判通过 |
| 5 | `pthread_join`/`pthread_detach` 直接 `CloseHandle`；错误码只映射 `EINVAL`/`EBUSY` | 详尽的错误码（EDEADLK、ESRCH、EINVAL 等）与资源生命周期 | 错误路径与重复 join/detach 的资源语义未覆盖 |
| 6 | `pthread_once` 回调异常未捕获/未定义 | 回调抛异常 → `std::terminate`（POSIX 亦未定义） | once 与异常交互语义未覆盖 |
| 7 | `pthread_key_create` 的 **TLS 析构器不执行**（TlsAlloc 无析构回调） | 线程退出时对非空 key 值调用 destructor | **真实遮蔽**：依赖 key 析构清理/重复调用析构器的用例在 MSVC 下会漏报资源泄漏或析构顺序问题 |
| 8 | `pthread_create` 把 `void*` 返回值经 `UINT_PTR` 截断后回传 | 指针宽度完整 | 指针返回值依赖实现宽度；大地址/负值场景不保真 |
| 9 | `gettimeofday` 用 FILETIME（100ns）换算墙钟，`long tv_sec` 为 32 位 | 标准 `timeval`，64 位 `time_t` 时代无 2038 问题 | 2038 边界、时区字段（忽略 `tz`）、时钟调整行为不同 |
| 10 | 线程由 `_beginthreadex` 创建，无 pthread 属性（栈大小/调度/sigmask） | 可配置栈、调度、信号屏蔽 | 线程属性相关语义未被覆盖 |
| 11 | （已删除的 `unistd.h`）`usleep/sleep` 按毫秒向上取整 | 微秒级睡眠 | 精度与信号中断语义不同；已删除该层，不再模拟 |

## 3. 受兼容层影响的测试（MSVC 结果必须单列）

以下用例直接 `#include <pthread.h>`（或 `sys/time.h`），只有借助本兼容层才能
在 MSVC 上编译运行：

`unit/smart_ptr/shared_ptr_test`、`unit/concurrency/shared_mutex_test`、
`unit/concurrency/mutex_test`、`unit/concurrency/condition_variable_test`、
`unit/concurrency/concurrency_gthread_test`（sys/time.h）、
`unit/atomic/atomic_test`、`unit/atomic/stress_atomic_seq_cst_test`、
`unit/atomic/stress_atomic_refcount_test`、`unit/atomic/atomic_sync_wide_test`、
`integration/composite/shared_atomic_stress_test`、
`integration/composite/diamond_resource_test`。

以上 11 个是当前仓库里**唯一**直接 include POSIX 头的测试用例；分类按源码
include 自动推导，不是 allowlist，新增用例只要 include 这些头就自动进入
`win32-emulation` 单列。

**判定口径**：MSVC 上这些用例的 PASS 只代表“在该 Win32 模拟层上的行为”，
必须全部标 `win32-emulation` 单列，不得计入 POSIX/公开模块矩阵通过数；其失败
必须照实暴露。库 TU（`src/src/libs.cpp`）和 `native` 层用例不加入本目录
include 路径，库本体只走自身 Win32 concurrency backend。

### 3.1 CMake / CTest（MSVC）

- 分类：`src/CMakeLists.txt` 的 `cxx14_test_uses_win32_emulation()` 用
  `file(STRINGS <test.cpp> REGEX ...)` 读测试源码 include，命中
  `pthread.h`/`sys/time.h`/`unistd.h` 才判为 emulation；非 MSVC 一律 native
  （走真实系统头）。
- emulation 目标的 CMake include 路径额外加 `tests/msvc`，CTest 标签为
  `cxx14_win32_emulation`，并且**不带 `cxx14_public`**：
  `ctest -L cxx14_public` 只覆盖原生 Win32 后端用例，
  `ctest -L cxx14_win32_emulation` 单列运行模拟层用例。
- 用例照常 `add_test` 注册、照常真实执行，没有任何 skip/return；configure 时
  逐条打印 `WIN32 win32-emulation: <target>`，并输出公开矩阵分列计数。
- MSVC 构建必须显式 `/utf-8`（`src/CMakeLists.txt` 已在 MSVC 编译选项里加）：
  否则 cl 按本地代码页（936）解码 UTF-8 注释，可能拆坏注释并产生假语法错误。

### 3.2 MSVC 矩阵（`tools/msvc/run_matrix.sh` + `run_one.bat`）

- `run_matrix.sh` 按同一规则把 `path|layer` 写入 `tests/manifest.txt`；
  `run_one.bat` 只对 `win32-emulation` TU 加兼容层 include 路径，其余按
  `native` 编译（库 TU 永远 `native`，不加兼容层路径）。
- 结果表新增 `layer` 列：
  `build_results.txt` 为 `arch|test|compile_rc|link_rc|status|layer|log`，
  `run_results.txt` 为 `arch|test|rc|status|layer|log`；
  `layer` 取值为 `native` / `win32-emulation`。
- `summary` 同时给出合并计数与两层分列计数，并单独给出
  `public_matrix_pass`（**只算 native 层**）；`win32_emulation.txt` 把每个
  emulation 用例的 build/run 状态单列。`analyze.py` 会校验分列计数与
  `run_one.bat` 自报 summary 一致，不一致视为 harness 问题。
- 因此 emulation PASS 永远不会进入 `public_matrix_pass`，也不得被引用成
  POSIX/公开矩阵通过。

## 4. 独立原子后端验证用例（atomic 组）

两个 TU 都不依赖完整 cxx14 库的其它模块，可直接用 cl.exe 编译运行（不经过
上述兼容层）。

| 文件 | 作用 | 包含的头 |
| --- | --- | --- |
| `atomic_msvc_standalone_test.cpp` | 后端原语直测：1/2/4/8 字节整型与指针的 load/store/exchange/CAS/fetch_*、atomic_flag、is_lock_free、多线程计数、CAS 循环、Dekker 栅栏、x86 8 字节原子性 | 仅 `cxx14/detail/platform/compiler/msvc_atomic.hpp` |
| `atomic_header_smoke.cpp` | 集成冒烟：真实 `cxx14/atomic/atomic.hpp` 可编译/链接/运行 | `cxx14/atomic/atomic.hpp` |

## 5. 独立 exception_ptr 后端验证用例（exception 组）

P17 起 exception_ptr / nested_exception 只有唯一公共壳
`<cxx14/error/exception.hpp>`，两个 TU 都只包含公共聚合头，可用 cl.exe 直接
编译运行（与 `tests/integration/composite/cross/odr_exception_ptr_*` 的跨 TU
ODR 探针互补）。

| 文件 | 作用 | 包含的头 |
| --- | --- | --- |
| `error_exception_msvc_standalone_test.cpp` | 公共面全量语义：空值/copy/assign/swap/move(tag)/make/current/rethrow/type/nested/跨线程 | `<cxx14/error/error.hpp>` |
| `error_exception_header_smoke.cpp` | 集成冒烟：公共别名面 + 异常传播往返 + nested 族 | `<cxx14/error/error.hpp>` |

## 6. 构建与运行

`vcvarsall.bat x64` / `x86` 之后（`-I src/include` 指向库头）：

```bat
cl /nologo /std:c++14 /EHsc /utf-8 /O2 /W4 /WX atomic_msvc_standalone_test.cpp
atomic_msvc_standalone_test.exe

cl /nologo /std:c++14 /EHsc /utf-8 /O2 /W3 /WX /I <cxx14 include 目录> atomic_header_smoke.cpp
atomic_header_smoke.exe

cl /nologo /std:c++14 /EHsc /utf-8 /W4 error_exception_msvc_standalone_test.cpp
error_exception_msvc_standalone_test.exe
```

期望输出：独立测试 `checks=4287 failures=0` / `PASS`；集成冒烟
`checks=2078 failures=0` / `PASS`；exception 两个 TU 输出 `PASS`；退出码 0。
以上期望值只针对独立用例（不经兼容层），与 §3 的 pthread 用例无关。

## 7. 状态与边界

- 独立原子/exception 用例：MSVC 19.51 x64/x86 **历史实测通过**（不经兼容层；历史证据，非当前基线，
  当前需按当前基线重跑，不得作为当前通过依据）。
- pthread 兼容层用例：仅代表 Win32 模拟层行为，**不是** POSIX/公开矩阵通过
  证据（§2/§3）；最终验收必须单列。
- 完整库在 MSVC 上其它模块（thread/mutex/futex 等）的历史适配状态见
  `docs/evidence/msvc_historical_snapshots/history.md`，该文件是历史记录，不作为当前通过依据。
- **当前基线定向实测（非全量矩阵，不得当全量通过）**：Windows 11 + MSVC
  19.51.36260，工作树分支 `platform/r81`（基线 `d91de27` + 本次 windows 接入改动）：
  - CMake/Ninja x64：`ctest -L cxx14_public` = 83 个原生用例，
    `ctest -L cxx14_win32_emulation` = 12 个（10 公开 + 2 infra composite），
    公开分列为 native 83 / win32-emulation 10；定向构建的 13 个目标
    （11 emulation + `thread_test`/`future_test` 两个 native）全部 BUILD_OK，
    ctest 13/13 PASS。
  - `tools/msvc` 过滤矩阵（12 个相关用例 × x64/x86，**不是全量 84 矩阵**）：
    每架构 native=2 / win32-emulation=10，24/24 编译+链接+运行 PASS；
    `public_matrix_pass` 只算 native（每架构 2），emulation PASS 全部单列在
    `win32_emulation.txt`；`consistency=ok`，`--strict` 退出 0。
  - 库侧配套：无内建编译器（含 MSVC intrinsics 后端）的 `atomic_builtin_shim`
    整型 fetch 族替身名与 `CXX14_ATOMIC_RAW_*` 宏名集合对齐，否则 MSVC 下库 TU
    无法编译（该修复不改 POSIX/公开语义；GCC 侧 atomic/mutex/shared_mutex 定向
    重跑仍 PASS）。
  - 以上均为定向验证；全量 MSVC 矩阵与全平台矩阵仍需后续新跑，旧结果不构成豁免。
