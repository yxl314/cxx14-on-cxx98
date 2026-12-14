# cstdint.hpp —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/cstdint.hpp`（公开基础头，B13） |
| 标准头 | `<cstdint>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [cxx14.md](../test-contract/cxx14.md)（#18） |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增 `<cstdint>`：定宽整型（`int8_t`…`uint64_t`）、least/fast/ptr/max 宽度族、`INT*_MIN/MAX`/`UINT*_MAX`、常量构造宏 `INT*_C`/`UINT*_C`、`INTMAX_C`/`UINTMAX_C`。
- C++14 对定宽整型无新增接口。
- **本库提供**：`cxx14::` 下全部定宽/最小/快速/指针/最大宽度类型与 55 个 MIN/MAX/常量宏（宿主优先，旧 glibc 兜底）。
- **不提供（C）**：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（非定宽整型域）；无 C99 `<stdint.h>` 的极老平台不满足支持面（结构性 C 类）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| 28 个整数类型（exact/least/fast/ptr/max） | **A** | 统一取宿主 `<stdint.h>` 的 typedef；fast 族与宿主 `std::int_fast*` 同型 |
| 55 个 MIN/MAX/常量构造宏 | **A（B：宿主宏门控）** | 旧 glibc（如 CentOS 6/glibc 2.12）C++98 下需 include 前临时定义 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS`，include 后恢复 |
| 与宿主 `<stdint.h>`/`<cstdint>` 共存（双向 include 顺序） | **A** | 无重定义告警；宏展开告警面与宿主逐条同形 |
| `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` | **C** | 非定宽整型域，不提供 |
| 无 C99 `<stdint.h>` 平台 | **C（结构性）** | 不满足“C++98 + 定宽整型”支持面 |

## 3 实现要点

- `detail/platform/compiler/stdint.hpp` + `stdint_limits.hpp`：include 宿主 `<stdint.h>` 前定义/后恢复 `__STDC_*_MACROS`；宿主缺失时 `#ifndef` 兜底。
- 全部类型/宏以宿主为单一事实源，本库不重定义数值；平台差异（LLP64、ILP32、MSVC）在 detail 头吸收。
- 宏残留面登记在 `cxx14.md` 白名单（B13 新增 59 = 55 宏 + 4 guard）。

## 4 已知边界与校验

- 契约：`cxx14.md` #18；单测 `tests/unit/cxx14/cstdint_test.cpp`、回归 `hunt_ex_b13_test.cpp`；跨平台样例 CQ 迁移已消费该头。
- 平台边界：旧 glibc 宏门控、Clang LLP64 的 `-Wc++11-long-long`（测试目标级抑制）、MSVC 的 `intmax_t`/`uintmax_t` 形态差异，均按契约登记。
- 宏数值/告警面与宿主 `<stdint.h>` 逐条同形，不在本库承诺内重新定义。
