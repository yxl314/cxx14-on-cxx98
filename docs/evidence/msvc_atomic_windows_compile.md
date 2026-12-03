# MSVC / clang-cl 真实编译 Windows 平台头（task-125）

> **当前证据记录**：基线 `main = 7471d7a`，工作树 `platform/r119`。
> 在真实 Windows 主机上用 **MSVC 19.51 cl.exe x64** 与 **clang-cl 23.1.5**
> 分别单独编译 4 个目标头。结果：使用仓库 Windows 构建约定的 `/utf-8`
> 时 **4 头 × 2 编译器全部 rc=0、0 告警**；`msvc_atomic.hpp` 的
> `_MSC_VER` 分支真实命中。本文不是完整矩阵/链接运行通过依据。

## 1. 范围、环境与同步

目标头（均从 `main=7471d7a` 干净同步）：

| 头 | sha256 |
|---|---|
| `src/include/cxx14/detail/platform/compiler/msvc_atomic.hpp` | `9c81a4da…d5004` |
| `src/include/cxx14/detail/platform/os/win32/clock.hpp` | `b6fd1612…affa59` |
| `src/include/cxx14/detail/platform/os/win32/gthread.hpp` | `21a1fa15…f0a3` |
| `src/include/cxx14/detail/platform/os/win32/wait_address.hpp` | `4e376611…4c85` |

为满足头文件依赖，同步整个 `src/include` 到 Windows 新目录：

- Windows 主机：`tipray`，`Microsoft Windows 10.0.26300.9974`；
- 远程目录：`C:\Users\wpx\cxx14-msvc-r125`；
- 同步 tar sha256：`788f934ef2a48e1339347a449e17b839a1d7a0f2c23044235c19c88225036244`；
- MSVC：Visual Studio 2026 `vcvars64.bat x64`，
  `cl.exe` **19.51.36260 for x64**；
- clang-cl：MSYS2 mingw64 **clang 23.1.5**，target `x86_64-pc-windows-msvc`；
- 编译方式：`/nologo /std:c++14 /W4 /EHsc /utf-8 /I include /c`，只编译
  （不链接），每个头独立 TU。

## 2. 结果

### 2.1 正式结果（真实 Windows 主机）

| 头 | MSVC cl rc / 告警 | clang-cl rc / 告警 |
|---|---:|---:|
| `msvc_atomic.hpp` | **0 / 0** | **0 / 0** |
| `os/win32/clock.hpp` | **0 / 0** | **0 / 0** |
| `os/win32/gthread.hpp` | **0 / 0** | **0 / 0** |
| `os/win32/wait_address.hpp` | **0 / 0** | **0 / 0** |

完整 formal stdout：`msvc_atomic_windows_compile.stdout.log`；
stderr 只有 SSH 的 post-quantum warning：`msvc_atomic_windows_compile.stderr.log`；
`R125_FORMAL_FAIL=0`。

**`msvc_atomic` 的 `_MSC_VER` 分支真实命中**：

- `msvc_atomic.hpp` 自身有 `#if !defined(_MSC_VER) # error` 守卫；
- 编译 TU 另有 `#if !defined(_MSC_VER) # error` 与 `_MSC_VER` 分支内声明；
- MSVC 编译日志出现 TU 的 `R125_MSVC_ATOMIC_BRANCH_ACTIVE` marker，
  且 `MSVC_UTF8_ATOMIC_RC=0`；说明走的是 MSVC 后端，而非被跳过或
  “未验证”。clang-cl 也定义 `_MSC_VER`，4 头 rc=0。

### 2.2 无 `/utf-8` 的编码诊断（保留真实错误，不掩盖）

MSVC 在中文 Windows 默认代码页 936 下直接编译 UTF-8 无 BOM 的库头时，
会报 **C4819**（当前代码页无法表示字符），随后出现大量由错误解码引发的
语法/内建签名错误（例如 `_Interlocked*` 参数错误），4 个目标头均 rc=2。
这不是头文件 C++ 语义/库缺陷；仓库已有 Windows 构建约定统一使用
`/utf-8`（见 `tools/msvc/run_one.bat`、`src/tests/msvc/README.md`）。
诊断完整日志：`msvc_atomic_windows_compile.no_utf8_all_headers.log` 与
`msvc_atomic_windows_compile.no_utf8_diagnostic.log`。

### 2.3 C++98 / pedantic 说明（限制）

- MSVC 19.51 没有 `/std:c++98` 模式，本次 MSVC 用 `/std:c++14`；
- 尝试 `clang-cl -std=c++98 -pedantic` 时，clang-cl 驱动明确报
  `unknown argument ignored in clang-cl: '-std=c++98'` /
  `'-pedantic'`（警告），该模式**未被实际采用**；因此本次没有有效的
  “C++98 pedantic” 结果可报告；
- 在 `/std:c++14` 的正式 4 头编译中未复现 `long long` 告警（0 告警）。

## 3. 证据文件

- [`msvc_atomic_windows_compile.stdout.log`](msvc_atomic_windows_compile.stdout.log)：
  正式 4 头 × 2 编译器完整 stdout（rc=0/0 告警）；
- [`msvc_atomic_windows_compile.stderr.log`](msvc_atomic_windows_compile.stderr.log)：
  正式运行 stderr（仅 SSH PQ warning）；
- [`msvc_atomic_windows_compile.env.log`](msvc_atomic_windows_compile.env.log)：
  Windows/cl、clang-cl、CLANGCL 版本、路径、tar hash、对象列表；
- [`msvc_atomic_windows_compile.no_utf8_all_headers.log`](msvc_atomic_windows_compile.no_utf8_all_headers.log)：
  无 `/utf-8` 的真实 4 头编译错误日志（编码诊断，不是库缺陷）；
- [`msvc_atomic_windows_compile.no_utf8_diagnostic.log`](msvc_atomic_windows_compile.no_utf8_diagnostic.log)：
  `msvc_atomic` 无 `/utf-8` 诊断摘录；
- [`msvc_atomic_windows_compile.cxx98_flag_attempt.stderr.log`](msvc_atomic_windows_compile.cxx98_flag_attempt.stderr.log)：
  clang-cl 忽略 `-std=c++98/-pedantic` 的驱动告警。

## 4. 未验证 / 限制

- 仅 x64 `vcvars64`；未跑 x86 MSVC（`msvc_atomic` 的 `_M_IX86` 分支本任务
  未覆盖）；
- 仅单头 `/c` 编译；未链接、未运行、未跑完整矩阵/测试；
- 未做有效的 clang-cl C++98 模式验证（驱动不支持该参数）；
- 无 allowlist/baseline/skip；未改库代码/测试。
