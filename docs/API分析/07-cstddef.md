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
- C++14 对 `<cstddef>` 无新增接口；1.1.8 仅补标准属性/对齐/TLS 边界登记与正负证据（见 §2、§4）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `size_t` / `ptrdiff_t` | **A** | 与 `::std::size_t`/`::std::ptrdiff_t` 同一类型（using 转发） |
| `max_align_t` | **A（B：对齐数值平台相关）** | GNU/Clang 用无参 `__attribute__((aligned))`（实测 i386/x86_64 = 16、**macOS arm64 AppleClang = 16**）；MSVC 用自然 ABI 最大对齐（x86/x64 = 8，与 MSVC `std::max_align_t` 一致）；对齐不小于 C++11 `std::max_align_t`（i386 clang 宿主 `std::max_align_t` 为 8、本库 16，arm64 上 16 > libc++ 的 8，均属 B 类过对齐，POD 载体安全） |
| `offsetof` | **A** | 转发宿主 C 标准宏 |
| `nullptr_t` | **C** | C++98 无 `nullptr` 关键字，不提供 |
| 标准属性消费点（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`） | **B（B-9，无消费点）** | 无函数声明点、无废弃公开名，三者均无适用对象；不伪造属性 |
| 对齐与 over-aligned / 弱化 `alignas` / `operator new` | **B（B-10，边界）** | `alignof(max_align_t)=16`（x64/i386）与 GCC 6.4/宿主对照；C++14 无 aligned `operator new`，over-aligned 堆分配不承诺；弱化 `alignas` 的 g++/clang 诊断差异属编译器边界，不作本库承诺 |
| TLS（`thread_local`） | **B（B-11，无公开 API）** | 标准无 TLS 公开接口，本库不新增；公开头无 `thread_local`/内部 TLS 载体；C++11+ 用户可 `thread_local cxx14::max_align_t`（每线程独立、对齐不变） |

## 3 实现要点

- 平台细节集中在 `detail/platform/compiler/stddef.hpp`；类型从宿主 `<stddef.h>`/`<cstddef>` 取（using/typedef），`max_align_t` 按编译器/ABI 分支定义对齐。
- `max_align_t` 为 POD 载体类型，非函数/非命名空间；对齐口径与宿主 `std::max_align_t` 对齐（MSVC 例外见边界）。
- 与宿主 `<cstddef>`/`<stddef.h>` 两种 include 顺序均无冲突。

## 4 已知边界与校验

- 契约：`cxx14.md` #19（A 类）；单测 `tests/unit/cxx14/cstddef_test.cpp`、回归 `hunt_ex_b13_test.cpp`；`tests/cxx14/cstddef/` 4 TU / 18 TEST；负向 2 条（`neg_cstddef_max_align_t_not_weaker_than_pointer.cpp`、`neg_cstddef_max_align_t_not_weaker_than_long_double.cpp`）；1.1.8 复核报告 `docs/验证/1.1.8/cstddef.md`（P0=0、库头 0 改动；B-9–B-11 登记；新 TU 390 行 / 5 TEST / 44 `static_assert` / 54 `EXPECT_*`）。
- 平台边界：MSVC 的 `max_align_t`=8（宿主同口径）；ILP32 平台对齐可能大于 C++11 要求（过对齐对 POD 载体安全）。
- `nullptr_t` 为 C 类，负向/契约登记“不提供”。
