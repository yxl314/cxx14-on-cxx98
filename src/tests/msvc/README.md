# MSVC 原子后端独立验证（atomic 组）

本目录放 **MSVC（VS2022 / MSVC 19.51，x86 与 x64）** 原子后端的独立验证用例。
两个 TU 都不依赖完整 cxx14 库的其它模块，可直接用 cl.exe 编译运行。

| 文件 | 作用 | 包含的头 |
| --- | --- | --- |
| `atomic_msvc_standalone_test.cpp` | 后端原语直测：1/2/4/8 字节整型与指针的 load/store/exchange/CAS/fetch_*、atomic_flag、is_lock_free、多线程计数、CAS 循环、Dekker 栅栏、x86 8 字节原子性 | 仅 `cxx14/detail/atomic/msvc_atomic.hpp` |
| `atomic_header_smoke.cpp` | 集成冒烟：真实 `cxx14/atomic/atomic.hpp` 可编译/链接/运行（atomic<T>/atomic<T*>、自由函数、atomic_flag、spinlock、refcount_ops、多线程与 seq_cst 语义） | `cxx14/atomic/atomic.hpp` |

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
* 仓库原 `src/tests/atomic_test.cpp` 是 POSIX/pthread 测试（`#include <pthread.h>`），
  在 cl.exe 下无法编译（`fatal error C1083: pthread.h`）。它需要 MSVC 版线程/
  测试框架适配后才能作为集成测试运行；在完成前以本目录两个 TU 为准。
* 完整库在 MSVC 上还有其它模块（thread/mutex/futex 等）待适配；本组只负责
  `<cxx14/atomic/atomic.hpp>` 及其后端，不做 core/线程模块改动。
* 8 字节原子要求 8 字节对齐（x86 的 `cmpxchg8b` 硬性要求）；库内
  `atomic<long long>` 等经 `alignas` 保证，独立使用后端原语时调用方需自行保证。
