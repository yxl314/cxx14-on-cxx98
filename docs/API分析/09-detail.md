# detail —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/detail/`（内部实现层，非公开标准头） |
| 标准头 | 无（内部层，不对应标准头） |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | 无公开契约；宏/平台约束见 [cxx14.md](../test-contract/cxx14.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- 本目录**没有 C++14 标准对应物**：它是全库的编译器/平台/ABI 适配层，供 17 个公开模块复用。
- 公开面禁止包含 `detail/` 路径（伞头/模块聚合头不得泄漏 detail 名）；`CXX14_DETAIL_*` 宏是白名单内的内部实现宏。
- 唯一允许出现“标准版本分支”（`#if __cplusplus >= 201103L`、MSVC `_MSVC_LANG`）的文件是 `detail/platform/compiler/type_traits_language.hpp`（platform_guard R5 的 `tt_language` owner zone）；1.1.8 新增的 `detail/platform/compiler/attributes.hpp` 只消费其能力宏 `CXX14_TT_CXX14` 做属性映射（`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_NORETURN`），本身不写版本分支。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| 编译器/平台探测（`detail/platform/`） | 内部 | 识别 GCC/Clang/MSVC/Intel、架构、ABI、C++ 标准能力；不对外承诺 |
| 原子/并发后端原语（`detail/atomic/`、`detail/concurrency/`） | 内部 | `__sync_*`/`__atomic_*`、pthread/Win32 封装；供 atomic/concurrency 使用 |
| 异常 ABI 原语（`detail/platform/abi/`） | 内部 | Itanium（libstdc++ C++11 ABI 入口）/libc++abi/`__ExceptionPtr*`；仅供 `error/exception.hpp` |
| 容器/迭代器/智能指针/类型萃取内部设施 | 内部 | 节点、哈希、EBO、tag 载体、traits 探针等，不构成公开 ABI |
| 公开 `detail` 名/ABI 稳定性 | **不承诺** | 任何版本可改；消费者不得直接 include |

## 3 实现要点

- 平台宏按族管理：`CXX14_COMPILER_*`、`CXX14_ARCH_*`、`CXX14_PLATFORM_*`、`CXX14_ABI_*`、`CXX14_HAS_*` 等；新增内部宏必须归入登记族，否则 `cxx14.md` 白名单与 `platform_guard` 会失败。
- 标准版本分支只允许在 `type_traits_language.hpp`；`attributes.hpp` 经能力宏 `CXX14_TT_CXX14` 分派、不引入新版本分支；其余模块保持纯 C++98、零语言标准分支（`platform_guard` R5）。
- 平台头统一按系统头处理（`#pragma GCC system_header` 等价），宏展开告警面与宿主一致。
- ABI 层只保留原语，不在 detail 定义公开类（公开壳在 `error/`、`smart_ptr/` 等模块头）。

## 4 已知边界与校验

- 无公开契约；`detail` 稳定性、命名、ABI 均不承诺；消费者不得依赖。
- 维护约束：`platform_guard`（R5 身份宏/owner zone）、`layer_guard`（分层）、`test_purity`（宏/条件编译）、`tools_audit` 覆盖本目录。
- 1.1.8 复核：`attributes.hpp` 标准属性/对齐映射为 T0 共享平台头，跨模块只读引用；cstddef/cstdint/bitset/atomic/chrono/concurrency/container/error/iterator/memory/move/smart_ptr/tuple/type_traits/typeindex/utility/variadic 均按其 owner 约束登记（各模块 `docs/验证/1.1.8/*.md`；`functional` 的 1.1.8 复核截至本次清理尚未交付）。
- 平台矩阵：Windows(MSVC/MinGW)、Linux(GCC/Clang 旧新)、macOS(AppleClang) 均需可编译；无法覆盖的平台走退化后端。
