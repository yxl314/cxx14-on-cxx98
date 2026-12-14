# tuple —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/tuple/`（聚合头 `tuple.hpp`） |
| 标准头 | `<tuple>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [tuple.md](../test-contract/tuple.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：`tuple`、`make_tuple`、`tie`、`forward_as_tuple`、`tuple_cat`、`ignore`、`tuple_size`/`tuple_element`/`get`、`tuple` 比较与 `swap`；`piecewise_construct`（pair 面引用）。
- C++14 新增：`_t` 别名模板族（`tuple_element_t` 等，属 C++14）、`integer_sequence`（utility 面）；`apply` 是 C++17 名字，**不提供**。
- **不提供（C）**：`_t` 别名（C++98 无 alias template）、`apply`（C++17 且 GCC 6.4 无）、元素 `constexpr` 求值承诺。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `tuple` 构造/`get`/`tuple_size`/`tuple_element`/比较/`swap` | **B** | 变参上限 **0~8**；元素按值/引用存储；与标准可观察语义一致 |
| `make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`/`ignore` | **B** | 变参 0~8；`tuple_cat` 嵌套展开；引用元素按标准 |
| 编译器 EBO 与布局 | **B** | MSVC 的 EBO 行为差异（K4 边界）已登记；大小/对齐不承诺与 libstdc++ 逐字节一致 |
| `apply` | **C** | C++17 名字，不提供 |
| `_t` 别名族、`constexpr` 求值 | **C** | 语法/编译期语义不可诚实模拟 |

## 3 实现要点

- **必须自研**：`tuple`/`tuple_cat`/`get` 的变参展开；`variadic::construct` 0~8 元构造；移动走 `tag<T>`。
- **复用**：`::std::pair`（见 utility 文档）；比较运算符按元素字典序。
- 元素存储用递归/EBO 基类；`tuple_size`/`tuple_element` 特化与 `get` 按索引/类型双入口。
- 引用元素与 `tie` 的赋值语义按标准；`ignore` 为占位类型。

## 4 已知边界与校验

- 契约：`tuple.md`；单测 `tests/unit/tuple/`、回归 `hunt_r2_tt_common_type_enum` 相关用例、集成 `tuple_invoke_test.cpp`。
- 已知边界：0~8 元上限；MSVC EBO（K4）登记；`is_default_constructible<tuple<NoDef>>` 在 C++98 下有限制（B 类）；`apply`/`_t`/constexpr 为 C 类。
- `pair` 的 tag 移动构造不提供（见 utility 文档），tuple 自身移动走 tag 载体。
