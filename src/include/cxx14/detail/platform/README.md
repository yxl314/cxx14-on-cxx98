# cxx14 平台层（detail/platform/）—— P1 骨架与并行任务分工

本目录实现《平台层差异优化方案》的「现状 + 局部 TMP 分发」结构。P1 只搭
骨架、**不改变现有行为**；P2a/P2b/P4a/P4b/P5/P6a 在其上分头实现。

## 分层与职责

| 路径 | 职责 | 允许原始宏/系统头 | P1 状态 | 后续任务 |
|---|---|---|---|---|
| `detect.hpp` | 唯一探测边界：原始宏 → 归一化宏/平台 ID | **是（唯一）** | 完成（迁移自旧 `detail/platform.hpp`） | 保持 |
| `platform.hpp` | 总伞头：detect + select/*，旧宏兼容 | 否 | 完成 | 保持 |
| `select/platform_id.hpp` | 4 轴 ID 枚举（platform/compiler/arch/abi） | 否 | 完成 | 保持 |
| `select/traits.hpp` | `platform_traits<id>` 能力查询 | 否 | 骨架（基础字段） | P3/P5 按需补字段 |
| `select/backend.hpp` | `platform_backend<id>` 后端类型选择 | 否 | 骨架（os_tag） | P2/P3/P5 补 typedef |
| `select/exception_ops.hpp` | `exception_ptr_ops<id>` ABI 操作分发 | 否 | 空特化 | P4b |
| `compiler/` | 属性/内建/版本判断（`__has_builtin`、`CXX14_NORETURN` 等） | 是 | 占位接口 | **P4a** |
| `os/posix/` | POSIX gthread 原语 / wait_address / clock | 是 | 已迁移现有 pthread 后端（行为不变） | **P2a** |
| `os/win32/` | Win32 gthread 原语 / wait_address / clock | 是 | 转发既有 `detail/concurrency/win32_thread.hpp` | **P2b** |
| `os/single/` | 单线程退化原语 + busy-wait wait_address | 是 | 已迁移现有单线程后端（行为不变） | **P2b** |
| `arch/` | cache line / 原子宽度 / 32 位撕裂 | 是 | 占位接口 | **P5** |
| `abi/` | Itanium EH / MSVC EH / 符号前缀 | 是 | 占位接口 | **P4b** |

旧 include 路径 `#include <cxx14/detail/platform.hpp>` 现在是兼容 shim
（转发到 `detail/platform/platform.hpp`），旧宏 `CXX14_PLATFORM_*` /
`CXX14_GTHREAD_*` 的取值与语义全部保持不变。

`detail/concurrency/gthread.hpp` 已改为薄转发层：只按归一化宏
（`CXX14_GTHREAD_PTHREAD/WIN32/SINGLE`）选择一个 `os/<name>/gthread.hpp`，
自身不实现语义。

## P1 迁移说明（给 P2/P4/P5 的接手约定）

- `os/posix/gthread.hpp`、`os/single/gthread.hpp` 是**从
  `detail/concurrency/gthread.hpp` 原样迁移**的现有实现（逐行未改），
  P2a/P2b 在各自目录内重构/清洗，不必回改别的轴。
- `os/win32/gthread.hpp` 目前只 `#include` 既有
  `detail/concurrency/win32_thread.hpp`（38KB 实现仍在旧路径）；P2b 可把实现
  迁入 `os/win32/`，旧文件由 P6b 整合时清掉（P1 不动它，避免越界）。
- 三套后端对公共头提供同一套 `__gthread_*` C API；新增 OS 原语只加在对应
  `os/<name>/gthread.hpp`，不要再回到 `detail/concurrency/gthread.hpp`。
- `select/` 里只消费 `detect.hpp` 的 `CXX14_*` 归一化宏/ID；不要 include
  系统头、不要写原始平台宏或裸属性（P6a platform_guard 会扫）。
- 能力判断：优先 `platform_traits<CXX14_PLATFORM_ID>::...`；条件 include 仍用
  预处理（模板不能条件包含头文件）。
- 公开类型布局/ABI 不变：平台层只做选择/适配，不定义公开类型的存储。

## 构建/回归

```bash
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
cd build && ctest -j8            # 基线 85/85（P1 前后均应保持）
```

单线程/无 POSIX 降级编译（P1 后应仍可编译）：

```bash
g++ -std=c++98 -DCXX14_GTHREAD_SINGLE -I src/include -fsyntax-only src/tests/platform_test.cpp
g++ -std=c++98 -DCXX14_PLATFORM_NO_POSIX -I src/include -fsyntax-only src/tests/platform_test.cpp
```
