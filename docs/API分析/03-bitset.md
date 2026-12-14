# bitset —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/bitset/`（聚合头 `bitset.hpp`） |
| 标准头 | `<bitset>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [bitset.md](../test-contract/bitset.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- `bitset` 在 C++98 已存在；C++11 新增：`all()`、`to_ullong()`、`hash<bitset<N>>` 特化与 `to_string` 的字符参数重载族。
- C++14 对 `bitset` 无新增接口。
- C++11 新增的 `to_ullong` 在 C++98 无 `unsigned long long` 词法，公开签名以定宽 64 位载体表达（见模拟判定）。
- **不提供（D）**：无（本机标准面 C++14 的 `bitset` 接口全部提供）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `bitset<N>` 构造/成员/运算符/代理 `reference` | **A** | 完整实现；N=0/1/33/63/64/65/100/128 等边界实跑 |
| `to_string` 三个重载族、`all`/`any`/`none`/`count`/`set`/`reset`/`flip` | **A** | 与标准一致；N=0 的空集语义单独断言 |
| `to_ulong` / `to_ullong` 数值转换 | **A（B：64 位载体）** | 越界抛 `overflow_error`；`to_ullong` 返回 `detail::uint64_t`（C++98 无 `long long` 词法） |
| `unsigned long long` 构造/64 位值构造 | **B** | 公开签名用定宽 64 位载体；LP64/ILP32/LLP64 上拆 hi/lo 断言，保证高位不丢 |
| `hash<bitset<N>>` | **A** | 纯哈希实现 |

## 3 实现要点

- **复用**：宿主 `std::bitset` 作为基座继承（C++98 已有），补齐 C++11 增量并修正平台字宽差异。
- 64 位值构造/`to_ullong` 在 `detail::uint64_t` 上拆高低半字，避免 32 位 `unsigned long` 平台高位静默丢弃。
- 所有位运算按 N 截断并做高位 sanitize；流提取按标准置 failbit 语义修正。
- 头内宏不泄漏到用户 TU（历史 BUG-BITSET-003 已修）。

## 4 已知边界与校验

- 契约：`bitset.md`（55 行：A50/B5/C0/D0）；单测 `tests/unit/bitset/`，负向 3 条。
- 平台边界：LP64/ILP32/LLP64 的 `unsigned long` 宽不同；`to_ulong` 的越界阈值随平台变化，测试按平台真断言。
- 历史缺陷（32 位平台 64 位高位丢弃、流提取 failbit、宏泄漏）均有回归用例。
