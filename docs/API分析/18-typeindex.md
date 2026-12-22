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
- **不提供（C/D）**：`type_index::before()`（C1，`before()` 是 `type_info` 成员而非 `type_index` 成员）、`operator<<(ostream&, type_index)`（C2，非标准扩展）；`raw_name()`（D1，GCC 实现私有扩展）、`type_index()` 默认构造（D2，标准只有 `type_index(const type_info&)`）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `type_index` 构造/拷贝/赋值/`==`/`!=`/`<`/`<=`/`>`/`>=`/`name()` | **A** | 全部委托宿主 `type_info`；序用 `type_info::before`，序本身依宿主 ABI 实现定义 |
| `hash_code()` 与 `hash<type_index>` | **A（B：数值不跨实现）** | `hash_code` 统一为 `name()` 的 FNV-1a 字节哈希（BUG-TYPEINDEX-002 修复）；相等类型同值，数值不跨实现承诺 |
| 作有序/无序容器键（含 `swap`） | **A** | 严格弱序/哈希一致；`unordered_*<type_index>` 的 `swap` 回归（BUG-TYPEINDEX-001） |
| 内部链接类型跨 TU 身份 | **B** | C++98/宿主 `type_info` 语义边界；跨 DSO 身份不承诺 |
| 标准属性零消费点 / 对齐与 over-aligned / TLS 载体（1.1.8） | **B（B4–B6）** | 公开面无属性消费点（B5）；`type_index` 仅持 `const std::type_info*`，对齐由指针决定，size 1 类型经 `sizeof==1`/`alignof==1` 锁定，不伪造 over-aligned（B6）；TLS 无公开 API/无内部载体（B4）；`hash_code` 的 `std::size_t` 值跨 ABI 仅作互操作对照 |
| `type_index::before()`（#C1）、`operator<<`（#C2） | **C** | `before()` 非 `type_index` 成员；无流输出运算符（非标准扩展）→ 不提供，负向锁定 |
| `raw_name()`（#D1，GCC 扩展）、`type_index()` 默认构造（#D2） | **D** | 不转售实现私有扩展；标准无默认构造（避免空 `type_index` 状态） |

## 3 实现要点

- **必须自研**：`type_index` 薄封装与 `hash` 特化；`hash_code` 用 FNV-1a 对 `name()` 字节哈希，与宿主 `std::type_index` 数值不同但同进程内自洽。
- **复用**：宿主 `std::type_info`（`typeid`、`==`、`before`、`name`）；不复制/不解析 typeinfo 内部布局。
- 契约还覆盖容器键用法（`set`/`map`/`unordered_*`）与 `swap` 的 ADL 正确性。

## 4 已知边界与校验

- 契约：`typeindex.md` 共 26 行（A 16 / B 6 / C 2 / D 2；1.1.8 新增 B4–B6 共 3 条 B 类边界）；单测 `tests/unit/typeindex/` 5 个主 TU + 2 个辅助 TU / 37 TEST；`tests/cxx14/typeindex/` 4 TU / 15 TEST；负向 8 条（4 C++98 + 4 C++14，1.1.8 新增 2 条：`type_index` 不被弱化到小于指针/不 over-aligned、`thread_local` 不豁免默认构造缺失）；1.1.8 复核报告 `docs/验证/1.1.8/typeindex.md`（P0=0、库实现 0 改动；1.1.7 已增 1 TU / 4 TEST + 2 负向）。
- 平台边界：`hash_code` 数值依实现（本库 FNV-1a）；`type_info::before` 顺序依宿主 ABI；内部链接类型跨 TU/DSO 身份不承诺。
- 依赖 RTTI：`-fno-rtti` 不在承诺面。
