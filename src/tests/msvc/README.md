# MSVC 测试兼容层与独立验证用例

> **文档口径（零容忍整改期；历史证据，非当前基线）**：本目录说明 MSVC 测试兼容层与独立验证用例；
> 文中 **MSVC 实测通过/PASS 均为历史实测记录**，不是当前通过依据。当前 `tools/msvc/run_matrix.sh`
> 尚未输出 `win32-emulation` 单列标记（已知缺口），因此**不得用 MSVC 矩阵结果宣称任何 POSIX/公开矩阵
> 用例通过**；当前 main 上 MSVC 结果须按当前基线重跑，门禁在违规清零前应 FAIL。历史快照与可引用范围见
> [`docs/历史文档索引.md`](../../../docs/历史文档索引.md)。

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

启用方式：**只对测试 TU** 加 `-I "<src>\tests\msvc"`（见
`tools/msvc/run_one.bat` 的 `TEST_INCLUDES`），且 `tools/msvc/run_matrix.sh`
会把本目录镜像到 Windows。非 MSVC 编译器（GNU/Linux、MinGW、Clang）走
`#include_next`，使用真实系统头，POSIX 门禁行为不变。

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

**判定口径**：MSVC 全量预检中这些用例的 PASS 必须标记为
`win32-emulation` 单列，不得计入 POSIX/公开模块矩阵通过数；其失败必须照实
暴露。当前 `tools/msvc/run_matrix.sh` 尚未输出该单列标记（属 msvc-harness
后续任务，本任务不修改 `tools/`），因此**现阶段不得用 MSVC 矩阵结果宣称这些
用例通过**。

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
  `tools/msvc/BASELINE.md`，该文件是历史记录，不作为当前通过依据。
