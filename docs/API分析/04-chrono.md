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
- **不提供（C）**：`chrono_literals`（#53，C++98 无字面量运算符）；无单调时钟平台上的 `steady_clock`（#36 的 C 侧面，语义不可保证，退化为墙钟即谎言）；编译期拒绝的非法用法（`duration`/`ratio` 非法模板实参、有损隐式转换、`duration_cast`/`time_point_cast` 非 duration、跨 clock 运算/比较、`ratio` 溢出除零、`common_type` 无公共 rep 或 9 元以上，#45–#50、#54）。
- **不提供（D）**：C++17 及以后时间扩展（`floor`/`ceil`/`round`、calendar、tzdb 等，契约 #55）不在 C++14 口径内。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `ratio` 全套、`duration`/`duration_cast`/单位别名、`time_point`/`time_point_cast` | **A** | 纯编译期算术与模板，C++98 可完整实现 |
| `system_clock` / `high_resolution_clock` | **A** | 取系统时间（`gettimeofday`/`clock_gettime`），运行时一致 |
| `steady_clock` | **B** | 必须单调：POSIX 用 `CLOCK_MONOTONIC`、Windows 用 `QueryPerformanceCounter`；由 `CXX14_CHRONO_HAS_STEADY_CLOCK` 门控，无单调时钟平台**不提供**该时钟 |
| `common_type` 特化、`treat_as_floating_point` | **A** | 纯模板特化 |
| `chrono_literals` | **C** | C++98 无 UDL 语法 |
| 无单调时钟平台的 `steady_clock` | **C**（#36 为 B/C 按 B 计） | 不提供而非退化；并发超时路径改走 `system_clock` 并登记 B 边界 |
| C++17+ 时间扩展（`floor`/`ceil`/`round`、calendar、tzdb 等） | **D** | 超出 C++14 口径，不实现（契约 #55） |
| 编译期非法/拒绝用法（#45–#50、#54） | **C（拒绝）** | 标准要求 ill-formed/SFINAE 的形态由本库编译期诊断拒绝；负向锁定 |
| 标准属性消费点（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`） | **B** | 公开面无消费点、不引入三者（#57）；`now()`/`to_time_t` 的 `noexcept` 属标准强制，不属属性消费点 |
| 公开 TLS API / 内部 TLS 载体 | **B** | 标准未要求 TLS 公开接口 → 不提供；内部无 TLS 载体；用户 `thread_local` 可承载 chrono 对象（#58） |
| `duration`/`time_point` 布局与对齐（over-aligned rep、i386 ABI） | **B** | 实现定义项锁 GCC 6.4：`alignof(duration<R>)==alignof(R)`；时钟为空类型（#59/#60） |

## 3 实现要点

- **必须自研**：`<ratio>`/`<chrono>`（C++98 无对应设施）；比率运算用模板元编程在编译期完成。
- 时钟落在平台层：`system_clock` 用 `gettimeofday`/`clock_gettime`，`steady_clock` 用单调时钟；Windows 用 QPC。
- `CXX14_CHRONO_HAS_STEADY_CLOCK` 为公开能力宏（可 `-D...=0` 覆盖）；该宏不满足时公开面中无 `steady_clock`。
- 不支持 `constexpr` 求值的场景，用显式常量/函数返回。

## 4 已知边界与校验

- 契约：`chrono.md` 共 59 行（A 40 / B 9 / C 9 / D 1；#57–#60 为 1.1.8 边界登记）；单测 `tests/unit/chrono/` 12 个主 TU + 2 个辅助 TU / 93 TEST；`tests/cxx14/chrono/` 6 TU / 26 TEST；负向 23 条；集成 `tests/integration/chrono_thread_test.cpp`；1.1.8 复核报告 `docs/验证/1.1.8/chrono.md`（P0=0、库文件 0 改动）。
- 平台边界：老 macOS/无 `CLOCK_MONOTONIC` 平台不提供 `steady_clock`；超时实现按单调时钟优先。
- UDL 为 C 类（语法层不可能）；`constexpr` 编译期求值承诺不在 A 类定义内。
