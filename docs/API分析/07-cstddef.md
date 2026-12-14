# cstddef.hpp —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/cstddef.hpp`（公开基础头，B13） |
| 标准头 | `<cstddef>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [cxx14.md](../test-contract/cxx14.md)（#19） |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 `<cstddef>` 新增 `max_align_t`；`nullptr_t` 属 C++11 语言特性。
- C++98 已有：`size_t`、`ptrdiff_t`、`offsetof`、`NULL`。
- **本库提供**：`cxx14::size_t`、`cxx14::ptrdiff_t`（与宿主同型）、`cxx14::max_align_t`、`offsetof` 转发。
- **不提供（C）**：`nullptr_t`（只有配 `nullptr` 关键字才有语义，C++98 伪造类型是虚假模拟）。
- C++17 的 `byte`/`std::byte` 不在目标范围（C++14 口径）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `size_t` / `ptrdiff_t` | **A** | 与 `::std::size_t`/`::std::ptrdiff_t` 同一类型（using 转发） |
| `max_align_t` | **A（B：对齐数值平台相关）** | GNU/Clang 用无参 `__attribute__((aligned))`（实测 i386/x86_64 = 16、**macOS arm64 AppleClang = 16**）；MSVC 用自然 ABI 最大对齐（x86/x64 = 8，与 MSVC `std::max_align_t` 一致）；对齐不小于 C++11 `std::max_align_t`（arm64 上 16 > libc++ 的 8，属 B 类过对齐，POD 载体安全） |
| `offsetof` | **A** | 转发宿主 C 标准宏 |
| `nullptr_t` | **C** | C++98 无 `nullptr` 关键字，不提供 |

## 3 实现要点

- 平台细节集中在 `detail/platform/compiler/stddef.hpp`；类型从宿主 `<stddef.h>`/`<cstddef>` 取（using/typedef），`max_align_t` 按编译器/ABI 分支定义对齐。
- `max_align_t` 为 POD 载体类型，非函数/非命名空间；对齐口径与宿主 `std::max_align_t` 对齐（MSVC 例外见边界）。
- 与宿主 `<cstddef>`/`<stddef.h>` 两种 include 顺序均无冲突。

## 4 已知边界与校验

- 契约：`cxx14.md` #19；单测 `tests/unit/cxx14/cstddef_test.cpp`、回归 `hunt_ex_b13_test.cpp`。
- 平台边界：MSVC 的 `max_align_t`=8（宿主同口径）；ILP32 平台对齐可能大于 C++11 要求（过对齐对 POD 载体安全）。
- `nullptr_t` 为 C 类，负向/契约登记“不提供”。
