# chrono —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/chrono/`（聚合头 `chrono.hpp`、`ratio.hpp`） |
| 标准头 | `<chrono>`、`<ratio>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [chrono.md](../test-contract/chrono.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增 `<ratio>` 与 `<chrono>`：`ratio` 及算术/比较、`duration`/`duration_cast`/`duration_values`/单位别名、`time_point`/`time_point_cast`、`system_clock`/`steady_clock`/`high_resolution_clock`、`common_type` 特化、`treat_as_floating_point`。
- C++14 对时间库无新增接口（`chrono_literals` UDL 属 C++14 但语法层不可提供）。
- **不提供（C）**：`chrono_literals`（C++98 无字面量运算符）；无单调时钟平台上的 `steady_clock`（语义不可保证，退化为墙钟即谎言）。
- **废弃（D）**：时间库为 C++11 全新引入，C++14 无废弃项。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `ratio` 全套、`duration`/`duration_cast`/单位别名、`time_point`/`time_point_cast` | **A** | 纯编译期算术与模板，C++98 可完整实现 |
| `system_clock` / `high_resolution_clock` | **A** | 取系统时间（`gettimeofday`/`clock_gettime`），运行时一致 |
| `steady_clock` | **B** | 必须单调：POSIX 用 `CLOCK_MONOTONIC`、Windows 用 `QueryPerformanceCounter`；由 `CXX14_CHRONO_HAS_STEADY_CLOCK` 门控，无单调时钟平台**不提供**该时钟 |
| `common_type` 特化、`treat_as_floating_point` | **A** | 纯模板特化 |
| `chrono_literals` | **C** | C++98 无 UDL 语法 |
| 无单调时钟平台的 `steady_clock` | **C** | 不提供而非退化；并发超时路径改走 `system_clock` 并登记 B 边界 |

## 3 实现要点

- **必须自研**：`<ratio>`/`<chrono>`（C++98 无对应设施）；比率运算用模板元编程在编译期完成。
- 时钟落在平台层：`system_clock` 用 `gettimeofday`/`clock_gettime`，`steady_clock` 用单调时钟；Windows 用 QPC。
- `CXX14_CHRONO_HAS_STEADY_CLOCK` 为公开能力宏（可 `-D...=0` 覆盖）；该宏不满足时公开面中无 `steady_clock`。
- 不支持 `constexpr` 求值的场景，用显式常量/函数返回。

## 4 已知边界与校验

- 契约：`chrono.md`；单测 `tests/unit/chrono/`、集成 `integration/chrono_thread_test.cpp`。
- 平台边界：老 macOS/无 `CLOCK_MONOTONIC` 平台不提供 `steady_clock`；超时实现按单调时钟优先。
- UDL 为 C 类（语法层不可能）；`constexpr` 编译期求值承诺不在 A 类定义内。
