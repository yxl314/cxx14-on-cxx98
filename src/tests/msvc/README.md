# MSVC 测试兼容层与独立验证用例

本目录放 **MSVC（VS2022 / MSVC 19.51，x86 与 x64）** 的两类东西：

1. 独立原子后端验证用例（atomic 组，见下表）——不依赖完整 cxx14 库；
2. **测试专用 POSIX 兼容层** `pthread.h` + `sys/time.h`——让 `src/tests/*.cpp`
   里的 POSIX/pthread 并发自测（mutex/condvar/线程/once、`gettimeofday` 绝对
   超时）可以原样在 cl.exe 下编译运行，不需要为 MSVC 改写测试逻辑。

## 测试专用 pthread / sys-time 兼容层（thread 组）

| 文件 | 作用 |
| --- | --- |
| `pthread.h` | pthread 子集 → Win32：`pthread_t/_create/_join/_detach/_self/_equal`、`pthread_mutex_t`（SRWLOCK，零值静态初始化 = `PTHREAD_MUTEX_INITIALIZER`）、`pthread_cond_t`（CONDITION_VARIABLE，`PTHREAD_COND_INITIALIZER`）、`pthread_once`（INIT_ONCE）、TLS key（TlsAlloc，不模拟 key 析构器）、`pthread_cond_timedwait` / `pthread_mutex_timedlock`（绝对 CLOCK_REALTIME → 剩余毫秒） |
| `sys/time.h` | `struct timeval` + `gettimeofday`（FILETIME 换算 Unix 墙钟），供构造绝对超时的测试使用 |

启用方式：**只对测试 TU** 加 `-I "<src>\tests\msvc"`（见 `tools/msvc/run_one.bat`
的 `TEST_INCLUDES`），且 `tools/msvc/run_matrix.sh` 会把本目录随测试一起镜像到
Windows。非 MSVC 编译器（GNU/Linux、MinGW、Clang）不会拿到本目录的
`pthread.h`/`sys/time.h`（两个头在非 MSVC 下走 `#include_next`），POSIX 门禁行为
完全不变。**本目录不是库公共头**：`#include <cxx14/...>` 的消费者不应依赖它。

## 独立原子后端验证用例（atomic 组）

两个 TU 都不依赖完整 cxx14 库的其它模块，可直接用 cl.exe 编译运行。

| 文件 | 作用 | 包含的头 |
| --- | --- | --- |
| `atomic_msvc_standalone_test.cpp` | 后端原语直测：1/2/4/8 字节整型与指针的 load/store/exchange/CAS/fetch_*、atomic_flag、is_lock_free、多线程计数、CAS 循环、Dekker 栅栏、x86 8 字节原子性 | 仅 `cxx14/detail/platform/compiler/msvc_atomic.hpp` |
| `atomic_header_smoke.cpp` | 集成冒烟：真实 `cxx14/atomic/atomic.hpp` 可编译/链接/运行（atomic<T>/atomic<T*>、自由函数、atomic_flag、spinlock、refcount_ops、多线程与 seq_cst 语义） | `cxx14/atomic/atomic.hpp` |

## 独立 exception_ptr 后端验证用例（exception 组）

P17 起 exception_ptr / nested_exception 只有唯一公共壳
`<cxx14/error/exception.hpp>`（内部经 `exception_ptr_ops` 分发），两个 TU 都只
包含公共聚合头，可用 cl.exe 直接编译运行（与 `tests/integration/composite/
cross/odr_exception_ptr_*` 的跨 TU ODR 探针互补）。

| 文件 | 作用 | 包含的头 |
| --- | --- | --- |
| `error_exception_msvc_standalone_test.cpp` | 公共面全量语义：空值/copy/assign/swap/move(tag)/make/current/rethrow/type/nested/跨线程 | `<cxx14/error/error.hpp>` |
| `error_exception_header_smoke.cpp` | 集成冒烟：公共别名面 + 异常传播往返 + nested 族 | `<cxx14/error/error.hpp>` |

```bat
cl /nologo /std:c++14 /EHsc /utf-8 /W4 error_exception_msvc_standalone_test.cpp
error_exception_msvc_standalone_test.exe
```

## 构建与运行

`vcvarsall.bat x64` / `x86` 之后（源码放在任意工作目录，`inc/` 为 `src/include` 拷贝或直接 `-I src/include`）：

```bat
rem 独立后端测试（x64 / x86 各一次）
cl /nologo /std:c++14 /EHsc /utf-8 /O2 /W4 /WX atomic_msvc_standalone_test.cpp
atomic_msvc_standalone_test.exe

rem 集成冒烟（真实 atomic.hpp；多线程用 MSVC STL 的 std::thread）
cl /nologo /std:c++14 /EHsc /utf-8 /O2 /W3 /WX /I <cxx14 include 目录> atomic_header_smoke.cpp
atomic_header_smoke.exe
```

期望输出：独立测试 `checks=4287 failures=0` / `PASS`；集成冒烟
`checks=2078 failures=0` / `PASS`；进程退出码 0。

## 状态与边界（待集成）

* 本目录用例已覆盖**原子后端本身**（`_Interlocked*` 内建、seq_cst 语义、
  x86 32 位 8 字节 cmpxchg8b 路径、对齐要求）——MSVC 19.51 x64/x86 实测通过。
* 仓库原 `src/tests/atomic_test.cpp` 等 POSIX/pthread 测试此前在 cl.exe 下无法
  编译（`fatal error C1083: pthread.h`）；thread 组已加入本目录的
  `pthread.h`/`sys/time.h` 兼容层，矩阵（`tools/msvc/run_matrix.sh`）现在会把
  这些测试原样编到 MSVC 上运行（见 `tools/msvc/BASELINE.md` 的更新章节）。
* 完整库在 MSVC 上还有其它模块（thread/mutex/futex 等）待适配；本组只负责
  `<cxx14/atomic/atomic.hpp>` 及其后端，不做 core/线程模块改动。
* 8 字节原子要求 8 字节对齐（x86 的 `cmpxchg8b` 硬性要求）；库内
  `atomic<long long>` 等经 `alignas` 保证，独立使用后端原语时调用方需自行保证。
