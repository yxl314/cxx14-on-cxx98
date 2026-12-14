# typeindex —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/typeindex/`（聚合头 `typeindex.hpp`） |
| 标准头 | `<typeindex>`（及宿主 `<typeinfo>`） |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [typeindex.md](../test-contract/typeindex.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增 `<typeindex>`：`type_index`（持有 `const std::type_info*`，相等/序委托宿主 `type_info`）与 `hash<type_index>`。
- C++14 无新增接口。
- 本模块是薄封装：契约 = 标准成员语义 + 与宿主 `type_info` 委托一致性 + 容器键可用性 + 跨 TU 一致性。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `type_index` 构造/拷贝/赋值/`==`/`!=`/`<`/`<=`/`>`/`>=`/`name()` | **A** | 全部委托宿主 `type_info`；序用 `type_info::before`，序本身依宿主 ABI 实现定义 |
| `hash_code()` 与 `hash<type_index>` | **A（B：数值不跨实现）** | `hash_code` 统一为 `name()` 的 FNV-1a 字节哈希（BUG-TYPEINDEX-002 修复）；相等类型同值，数值不跨实现承诺 |
| 作有序/无序容器键（含 `swap`） | **A** | 严格弱序/哈希一致；`unordered_*<type_index>` 的 `swap` 回归（BUG-TYPEINDEX-001） |
| 内部链接类型跨 TU 身份 | **B** | C++98/宿主 `type_info` 语义边界；跨 DSO 身份不承诺 |
| 更晚版本/非标准入口 | **D** | C++23 `type_info` 新成员等不提供（逐条见契约） |

## 3 实现要点

- **必须自研**：`type_index` 薄封装与 `hash` 特化；`hash_code` 用 FNV-1a 对 `name()` 字节哈希，与宿主 `std::type_index` 数值不同但同进程内自洽。
- **复用**：宿主 `std::type_info`（`typeid`、`==`、`before`、`name`）；不复制/不解析 typeinfo 内部布局。
- 契约还覆盖容器键用法（`set`/`map`/`unordered_*`）与 `swap` 的 ADL 正确性。

## 4 已知边界与校验

- 契约：`typeindex.md`（23 行：A16/B3/C2/D2）；单测 `tests/unit/typeindex/`，负向 4 条。
- 平台边界：`hash_code` 数值依实现（本库 FNV-1a）；`type_info::before` 顺序依宿主 ABI；内部链接类型跨 TU/DSO 身份不承诺。
- 依赖 RTTI：`-fno-rtti` 不在承诺面。
