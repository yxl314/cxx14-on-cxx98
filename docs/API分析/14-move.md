# move —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/move/`（聚合头 `move.hpp`；单头模块） |
| 标准头 | 无直接标准头（本库扩展：`tag<T>`/`rvalue<T>` 复刻 C++14 移动调用点；对应 `[utility]` 的 move/forward/swap/exchange 可观察语义） |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [move.md](../test-contract/move.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 语言级右值引用/移动语义在 C++98 **不可用**；本模块以 `tag<T>`/`rvalue<T>` 载体复刻 `std::move`、`std::move_if_noexcept`、`std::forward`、`std::swap`、`std::exchange` 的**可观察调用点语义**。
- C++14 增量：`std::exchange`（本库以两个入口：拷贝版与 tag 版提供）。
- 本模块是**本库扩展**，无与 C++14 一一对应的标准头；差分口径按 `[utility.arg.requirements]`（MoveConstructible/MoveAssignable/Swappable）、`[utility.swap]`、`[utility.exchange]`、`[forward]` 的可观察等价。
- **不提供（C）**：`rvalue<T&>`（引用载体）、裸临时量/字面量的 `move`（C++98 无 `T&&`）、任意类型完美转发 `forward<T>`、标量/指针的泛型 `swap`（避免与 `std::swap` 二义）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `tag<T>`（调用点标记，`explicit tag(T&)`、`get()` 可写穿透） | **A（B：载体替代 T&&）** | 普通左值不会隐式变 tag；取地址绕过用户重载 `operator&` |
| `rvalue<T>` 持有式载体（就地对齐存储/堆壳/单次消费） | **A（B：近似 C++11 移动构造）** | 复制即转移、`release()` 搬回堆、destroy 违约兜底；不拥有 `T&&` 语言语义 |
| `move()` 七类入口 + `move_if_noexcept` | **A（B：数组/const/volatile/函数入口为近似）** | 平凡类型返回独立副本；非平凡左值返回 tag；数组/const/volatile/函数按标准可观察语义降级 |
| `move_traits<T>`/`move_traits_base<T>` 定制点 | **A** | 默认 steal/destroy/move_to_heap；按是否有 tag 构造分派 |
| `fwd`/`forward`（单跳受限转发） | **B** | 无引用折叠；tag→tag、rvalue→tag、其它左值→`const P&` |
| `swap`（类/联合三档 + 数组递归） | **A（B：标量/指针不提供）** | tag 构造/赋值三档；union 必须可 swap；自交换保护 |
| `exchange`（拷贝版/tag 版） | **A（B：旧值交付形态/源状态差异）** | tag 版旧值交 `rvalue<T>` 载体；无 tag 赋值类型回退拷贝赋值（源保持原值） |
| `rvalue<T&>`、裸临时量 `move`、完美转发、标量 `swap`、const/volatile 对象 `swap`（#29） | **C** | C++98 语言不可表达/标准约束不可交换，负向用例锁定不提供 |

## 3 实现要点

- 核心：`tag<T>` 标记 + `rvalue<T>` 载体 + `move_traits<T>` 定制点；所有容器/智能指针/tuple 的“移动”都经此路径。
- 数组/const/volatile/函数入口按 C++14 可观察语义降级；`move_if_noexcept` 用人工申报的 `nothrow_move`（C++98 无法探测 noexcept/可拷贝性）。
- `swap` 三交换按「有 tag 移动构造+tag 赋值」「只有 tag 构造」「无 tag 构造」分派；union 按 class type 处理；自交换先比较 addressof。
- 异常安全：窃取/析构违约路径按契约兜底（回收后重抛/吞下并置空），ASan/valgrind 证 0 泄漏。

## 4 已知边界与校验

- 契约：`move.md` 共 35 行（A 20 / B 10 / C 5 / D 0）；单测 `tests/unit/move/` 12 个主 TU + 1 个辅助 TU / 113 TEST；`tests/cxx14/move/` 6 TU / 23 TEST；负向 17 条；回归 1 TU / 2 TEST；1.1.8 复核报告 `docs/验证/1.1.8/move.md`（P0=0、库内 0 改动；B 类 4 项、C 类 3 项登记，新增 C++14 负向 #16/#17）。
- 历史缺陷回归：`operator&` 劫持、union swap、rvalue destroy 违约泄漏、`tag<T&>` 引用归一（均已修复）。
- 边界：无语言级移动/完美转发；`const T&` 降级、volatile/数组/函数入口、`exchange` 源状态差异均为 B 类。
