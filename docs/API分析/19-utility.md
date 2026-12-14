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
- C++14 新增：`exchange`、`integer_sequence`/`index_sequence`（及 `_t` 别名，别名属 C）。
- C++11 废弃：`rel_ops`（C++20 废弃）；本库不模拟。
- **不提供（C）**：`pair` 的 `T&&` 构造（C++98 无右值引用）、`initializer_list` 重载、`_t` 别名、C++17 的 `in_place*`/`apply`/`as_const` 等。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `pair`/`make_pair` 基本构造与 `get`/比较（复用 `::std::pair`） | **B** | 直接复用宿主 `std::pair`；**C++14 移动入口不承诺**：pair 自身 tag 移动构造 / `make_pair` tag 重载不提供（C++98 下 pair 保持值语义，容器域 pair 头不承诺 C++14 移动入口） |
| `pair` 的 tag 转发构造三段形态 | **B（本库扩展）** | 供 `map::emplace`/`operator[]`/`insert(make_pair(k, tag(v)))` 消费；非标准入口，已在契约登记 |
| `move`/`forward`/`declval` | **B** | 走 `tag<T>` 载体/单跳转发（详见 move 文档）；`declval` 用 tag + 引用降级实现 |
| `piecewise_construct(_t)` | **B** | 纯标签类型 + `pair` 分段构造；变参 0~8 |
| `exchange`、`integer_sequence`/`index_sequence`（C++14） | **A（B：0~8 元）** | `exchange` 按 move 文档两入口；`integer_sequence` 用 variadic 0~8 实现 |
| `rel_ops` | **D** | 不模拟 |

## 3 实现要点

- **复用**：`::std::pair`（不自造 pair；避免与宿主 `get`/`tuple_size` 冲突）；`::std::swap` 作为兜底。
- **必须自研**：tag 转发构造三段形态、`declval`、`piecewise_construct`、`exchange`、`integer_sequence`（0~8 元）。
- 移动语义统一经 `cxx14::tag<T>`；`pair` 的 tag 构造只做“就地构造”，不提供完整 `T&&` 移动构造语义。
- `integer_sequence` 用 `variadic` 的定长展开生成。

## 4 已知边界与校验

- 契约：`utility.md`；单测 `tests/unit/utility/`、集成 `xintegration_utility_traits_variadic_test.cpp`。
- 已知边界：pair 的 tag 移动构造 / `make_pair` tag 重载不提供（B 类，容器域已登记）；`exchange`/`integer_sequence` 0~8 元；`rel_ops` D 类。
- `pair` 的布局/ABI 与宿主 `std::pair` 一致（直接复用），但移动入口语义只承诺 tag 三形态。
