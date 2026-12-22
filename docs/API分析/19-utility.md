# utility —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/utility/`（聚合头 `utility.hpp`；`index_sequence.hpp`） |
| 标准头 | `<utility>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [utility.md](../test-contract/utility.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：`move`/`forward`/`declval`、`piecewise_construct`/`piecewise_construct_t`、`pair` 的 `get`/`tuple_size` 支持；`pair` 在本库提供 **tag 转发构造三段形态**（`pair(tag,tag)`/`pair(tag,const&)`/`pair(const&,tag)`）用于 move-only 元素就地构造。
- C++14 新增：`exchange`、`integer_sequence`/`index_sequence`（及 `_t` 别名，别名不提供、不占契约行）。
- C++20 移除：`rel_ops`；本库 D 类不提供（#40 负向锁定）。
- **不提供（契约行计数）**：`pair` 的 piecewise 构造（C，#23）。`pair` 的 `T&&` 构造、`initializer_list` 重载、`_t` 别名、C++17 的 `in_place*`/`apply`/`as_const` 等不提供且不占 41 行（负向/文档登记）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `pair`/`make_pair` 基本构造、`get<I>`/比较、`get<T>(pair&)`（#41） | **A（B：tag 转发构造 #9–#12 为单独 B 行，`make_pair` #21 按值/C++98 载体记 B 边界）** | 直接复用宿主 `std::pair`；`get<T>` 要求 T 恰出现一次；**C++14 移动入口不承诺**：pair 自身 tag 移动构造 / `make_pair` tag 重载不提供（C++98 下 pair 保持值语义） |
| `pair` 的 tag 转发构造三段形态 | **B（本库扩展）** | 供 `map::emplace`/`operator[]`/`insert(make_pair(k, tag(v)))` 消费；非标准入口，已在契约登记 |
| `piecewise_construct_t`/`piecewise_construct`（#22） | **B** | 仅类型/常量对象可用；pair piecewise 构造入口不提供（#23） |
| `pair` piecewise 构造（#23） | **C** | C++98 无变参模板与 tuple 解包，不提供；负向 `pair_piecewise_ctor_not_provided.cpp` |
| `exchange`（#24/#25） | **A（B：C++98 近似）** | 按 move 文档两入口；自交换保护 |
| `integer_sequence`/`index_sequence`/`make_index_sequence`（#32–#39） | **B** | `index_sequence.hpp` 惰性区间实现；支持大 N（`make_index_sequence<16384>` 回归，P1 BUG-UTILITY-005；非 0~8 元上限）；`tuple_size`/`seq_at` 为 C++98 适配层扩展 |
| `move`/`forward`/`declval`/`swap`（#26–#31） | **B** | 走 `tag<T>` 载体/单跳转发（详见 move 文档）；`declval` 用 tag + 引用降级实现；标量 `swap` 走宿主兜底（K3） |
| `rel_ops` | **D** | 不模拟 |

## 3 实现要点

- **复用**：`::std::pair`（不自造 pair；避免与宿主 `get`/`tuple_size` 冲突）；`::std::swap` 作为兜底。
- **必须自研**：tag 转发构造三段形态、`declval`、`piecewise_construct`、`exchange`、`integer_sequence`/`index_sequence`/`make_index_sequence`（`index_sequence.hpp` 惰性区间实现；`make_index_sequence<16384>` 回归）。
- 移动语义统一经 `cxx14::tag<T>`；`pair` 的 tag 构造只做“就地构造”，不提供完整 `T&&` 移动构造语义。
- `integer_sequence` 由 `index_sequence.hpp` 的区间/序列编码生成，不经 `variadic` 0~8 元定长展开（`integer_sequence` 支持大 N）。

## 4 已知边界与校验

- 契约：`utility.md` 共 41 行（A 19 / B 20 / C 1 / D 1；另 §1.4 1.1.8 B 类边界 3 行，不计入 41 行）；单测 `tests/unit/utility/` 12 TU / 68 TEST；`tests/cxx14/utility/` 5 TU / 21 TEST；负向 20 条；1.1.8 复核报告 `docs/验证/1.1.8/utility.md`（P0=0、库实现 0 改动；新增 `pair` 自然对齐/非 over-aligned、`thread_local pair` 不豁免元素默认构造等负向）；集成 `xintegration_utility_traits_variadic_test.cpp`。
- 已知边界：pair 的 tag 移动构造 / `make_pair` tag 重载不提供（B 类，容器域已登记）；`integer_sequence` 走惰性区间实现（大 N 可用，不是 0~8 元）；`rel_ops` D 类；`pair` piecewise 构造 C 类。
- `pair` 的布局/ABI 与宿主 `std::pair` 一致（直接复用），但移动入口语义只承诺 tag 三形态。
