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
- C++14 新增：`_t` 别名模板族（`tuple_element_t` 等，属 C++14；本库**不提供**，C++98 无 alias template）、`integer_sequence`（utility 面）；`apply` 是 C++17 名字，**不提供**。
- **不提供（契约行计数）**：`apply`（D，#31，C++17 且 GCC 6.4 无）、`initializer_list` 构造（D，#32）、allocator-extended 构造（C，#30）。`_t` 别名族、元素 `constexpr` 求值承诺、`pair` 的 tag 移动构造均不提供且不占 46 行（文档/负向登记）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `tuple` 默认/逐元素/拷贝/转换构造、赋值、`get`、`tuple_size`/`tuple_element`、比较、`swap` | **A（B：个别边界）** | 0~8 元；引用元素与 `tie` 赋值按标准；`get<T>` 要求 T 恰出现一次（BUG-TUPLE-001 已修）；转换构造条件 explicit 用恒非 explicit 近似（#6） |
| 转发构造（#4）、`tag` 移动构造/赋值（#7）、move-only 元素（#25） | **B** | C++98 无右值引用：转发构造经 `detail::tuple_forward` 归一，移动走 `tag<tuple>` 载体；元素对齐/引用语义保持 |
| `make_tuple`/`tie`/`ignore`/`tuple_cat` | **A（B：`forward_as_tuple` 左值限制与 arity/cat 边界）** | 0~8 元；`forward_as_tuple` 仅接受左值（#17/#35 K1）；`tuple_cat` 限 2 源（#34）；右值源/元素取址边界 #36/#37 |
| 编译器 EBO 与布局 | **B** | MSVC 的 EBO 行为差异（K4）已登记；cv 空元素不 EBO（K10）；大小/对齐不承诺与 libstdc++ 逐字节一致 |
| over-aligned 元素与 `operator new`（1.1.8） | **B（K11）** | 元素自然对齐传递（`alignof(tuple<Over32,int>)==32`）；C++14 无 aligned `operator new`，堆分配边界登记 |
| 标准属性零消费点 / TLS 载体（1.1.8） | **B（K12/K13）** | 公开面无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点；无 TLS 公开 API/内部载体 |
| allocator-extended 构造（#30） | **C** | 不提供（C++98 无 `allocator_arg_t`/uses_allocator 分派） |
| `apply`（#31）、`initializer_list` 构造（#32） | **D** | 不提供，负向锁定 |
| `_t` 别名族、`constexpr` 求值承诺 | **不提供（不在 46 行计数）** | C++98 无 alias template/`constexpr`，不提供；负向/文档登记 |

## 3 实现要点

- **必须自研**：`tuple`/`tuple_cat`/`get` 的变参展开；`variadic::construct` 0~8 元构造；移动走 `tag<T>`。
- **复用**：`::std::pair`（见 utility 文档）；比较运算符按元素字典序。
- 元素存储用递归/EBO 基类；`tuple_size`/`tuple_element` 特化与 `get` 按索引/类型双入口。
- 引用元素与 `tie` 的赋值语义按标准；`ignore` 为占位类型。

## 4 已知边界与校验

- 契约：`tuple.md` 共 46 行（A 28 / B 15 / C 1 / D 2；1.1.8 新增 K10–K13 共 4 条 B 类边界行）；公开头 4440 行；单测 `tests/unit/tuple/` 13 TU / 88 TEST；`tests/cxx14/tuple/` 8 TU / 33 TEST；回归 4 TU / 15 TEST；负向 24 条；1.1.8 复核报告 `docs/验证/1.1.8/tuple.md`（P0=0、源码未改）；回归 `hunt_r2_tt_common_type_enum` 相关用例、集成 `tuple_invoke_test.cpp`。
- 已知边界：0~8 元上限；MSVC EBO（K4）登记；cv 空元素布局（K10）、over-aligned（K11）、属性零消费（K12）、TLS（K13）；`is_default_constructible<tuple<NoDef>>` 在 C++98 下有限制（B 类）；`apply`（D）/`initializer_list`（D）/allocator-extended（C）；`_t`/constexpr 不提供（不占行）。
- `pair` 的 tag 移动构造不提供（见 utility 文档），tuple 自身移动走 tag 载体。
