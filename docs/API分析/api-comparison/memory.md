# memory 模块 API 对照表（1.0.6）

> 模块：`memory` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `memory` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**128 行 = A 100 / B 1 / C 2 / D 25**，其中 C++98 可直接使用（inherited）**39** 行、C++14 delta **89** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **128 差异行**；`docs/test-contract/memory.md` 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面 2 个头：`memory.hpp`（70 行，**聚合/转发面**：只 include + `using` 转发，0 可执行行）与
`allocator.hpp`（61 行，`allocator`/`new_allocator` 定义）。真实实体 owner 分散在 container/allocator.hpp、
type_traits（`uses_allocator`/`allocator_arg`）、smart_ptr（`default_delete`/`make_unique`）；因此 target 面只有 21 行，
reference 面 115 行中 107 行落为 `reference_only`、8 行为 `kind_mismatch`，其中 85 行 A 是“实体已由其它模块等价提供”的抽取/表示口径差异，不是缺面。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/memory/memory.hpp` | 70 | 聚合/转发头（70 行）：`using` 转发各 owner 实体 |
| `include/cxx14/memory/allocator.hpp` | 61 | `allocator`/`new_allocator` 面（61 行） |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [allocator.requirements] 17.6.3.5、[allocator.traits] 20.6.8、[default.allocator] 20.6.9、[pointer.traits] 20.6.3、[specialized.addressof] 20.6.5、[ptr.align] 20.6.6、[allocator.uses] 20.6.7、[uninitialized.copy]/.fill 20.6.12/20.6.13 | — |
| reference 面（GCC 6.4 C++14） | 115 行 | `api-surface/reference.csv` 中 `module=memory` 的公开条目 |
| target 面（本库） | 21 行 | `api-surface/target.csv` 中 `module=memory` 的公开条目 |
| 差异行（A/B/C/D 全集） | 128 行 | `diff/differences.csv`；本模块 128 = A+B+C+D（见 §2） |
| 模块归属 | `memory` + `smart_ptr; memory`（`default_delete`/`make_unique` 公开名同属 smart_ptr 实体） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 107 |
| target_only | 13 |
| kind_mismatch | 8 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 99 | 100 | +1：cxx14::default_delete 1.0.5 B→A |
| B | 2 | 1 | −1：同上 |
| C | 2 | 2 | 不变 |
| D | 25 | 25 | 不变 |
| **合计** | 128 | 128 | A+B+C+D = 本模块 128 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 29 | 71 | 100 |
| B | 0 | 1 | 1 |
| C | 0 | 2 | 2 |
| D | 10 | 15 | 25 |
| **合计** | 39 | 89 | 128 |

1.0.5 B 行处置（`b-actions/core.csv`）：

| 1.0.5 处置 | 行数 | 说明 |
|---|---|---|
| keep-B（保留可复现边界） | 1 | 1.0.5 B 处置 `keep-B`，逐行见 `b-actions/core.csv` |
| fix（修证据缺口，仍为 B） | 0 | 补负向/边界测试或订正契约，分类不变 |
| upgrade-A（复核后 B→A） | 1 | 语义等价可证，无源码语义改动 |

> A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的**完整差异分类**，不是“需实现清单”：
> A = 语义等价（含纯表示/抽取/转发差异与已提供）；B = 有可复现边界的近似（C++98 语言/平台/载体限制）；
> C = C++98 不可诚实模拟、显式不提供；D = 废弃/C++17+/SD-6 宏/超标准扩展等政策不提供。

## 3. 按接口组的 A/B/C/D 分类表

> 一行一个接口组（`classification/core.csv` 的 `group` 列）；行数是**差异行**计数，与契约 §1 的「接口族」口径不同（见 §6）。
> A/B/C/D 为 **1.0.5 值**（已含 10 行 B→A 中属于本模块的升级）；`diff_type` 是该组行的差异类型分布。
> B 组逐行处置与可复现边界见 `b-actions/core.csv` 与 `docs/test-contract/memory.md` §9；C/D 组由负向用例锁定“真的没有”。

| 接口组 | 行数 | diff_type | A/B/C/D | 标准条款 | 目标状态 | 边界 / 处置 / 证据 | 证据（ref → target） | 契约锚点 |
|---|---|---|---|---|---|---|---|---|
| `memory-alloc-provided` | 85 | reference_only×85 | A×85 | [default.allocator] 20.6.9 / [allocator.traits] 20.6.8 /… | A85 已提供·语义等价 | 实体已由 target 等价提供：cxx14::allocator/new_allocator（detail/container/allocator.hpp… | `bits/allocator.h:68`（reference-only） | `docs/test-contract/memory.md` §1 |
| `memory-extension-d` | 8 | target_only×8 | D×8 | 组织契约（模块聚合）/GCC ext/new_allocator.h | D8 不提供（废弃/C++17+/政策） | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | `memory/allocator.hpp:34`（target-only） | `docs/test-contract/memory.md` §1 |
| `memory-kind-using` | 8 | kind_mismatch×8 | A×8 | [pointer.traits] 20.6.3 / [ptr.align] 20.6.6 / [util.dynamic.safety]… | A8 已提供·语义等价 | kind_mismatch 为 using 转发（target）vs 直接定义（reference）的表示差异：pointer_traits（struct→using）、pointer_safety（enum class→enum-class… | `bits/ptr_traits.h:123` → `memory/memory.hpp:41` | `docs/test-contract/memory.md` §1 |
| `memory-raw-storage-d` | 8 | reference_only×8 | D×8 | [storage.iterator]（C++17 deprecated） | D8 不提供（废弃/C++17+/政策） | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | `bits/stl_raw_storage_iter.h:68`（reference-only） | `docs/test-contract/memory.md` §1 |
| `memory-cpp17-d` | 4 | reference_only×4 | D×4 | [allocator.traits.types]（C++17 N4659） | D4 不提供（废弃/C++17+/政策） | is_always_equal（allocator::/allocator_traits::）是 **C++17** 设施（GCC 6.4 以 C++14 扩展提前提供）… | `bits/allocator.h:86`（reference-only） | `docs/test-contract/memory.md` §1 |
| `memory-ftm` | 3 | reference_only×3 | D×3 | SD-6 feature-test macro | D3 不提供（废弃/C++17+/政策） | SD-6 特性检测宏（__cpp_lib_allocator_is_always_equal 等），非 C++14 标准接口；本库不提供特性检测宏族 | `bits/allocator.h:54`（reference-only） | `docs/test-contract/memory.md` §1 |
| `memory-pointer-safety` | 3 | reference_only×3 | A×3 | [util.dynamic.safety] 20.6.4 | A3 已提供·语义等价 | pointer_safety 枚举值：target 以 C++98 enum-class 模拟载体提供（struct pointer_safety + enum _enum {relaxed,preferred,strict}，取值 0/1/2 与 GCC 6.4 一致）… | `memory:131`（reference-only） | `docs/test-contract/memory.md` §1 |
| `memory-uses-allocator` | 3 | target_only×3 | A×3 | [allocator.uses] 20.6.7 | A3 已提供·语义等价 | 标准名 allocator_arg/allocator_arg_t/uses_allocator 的顶层暴露；reference 因未映射 bits/uses_allocator.h 漏采（extra-audit §4.5 NA）… | `memory/allocator.hpp:56`（target-only） | `docs/test-contract/memory.md` §1 |
| `memory-internal-d` | 2 | reference_only×2 | D×2 | [default.allocator] 20.6.9（实现细节） | D2 不提供（废弃/C++17+/政策） | extern template 实例化声明是 libstdc++ 实现细节、非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | `bits/allocator.h:173`（reference-only） | `docs/test-contract/memory.md` §1 |
| `memory-rebind-alloc-c` | 2 | reference_only×2 | C×2 | [allocator.traits.types] 20.6.8.1/11 | C2 不提供（C++98 不可模拟） | allocator_traits::rebind_alloc 是 C++14 alias template，C++98 无 alias template 不可诚实模拟 → 不提供… | `bits/alloc_traits.h:206`（reference-only） | `docs/test-contract/memory.md` §1 |
| `memory-smartptr-forward` | 2 | target_only×2 | A×1/B×1 | [unique.ptr.dltr.dflt]/[make.unique] | A1 已提供·语义等价；B1 已提供·可复现边界 | `cxx14::default_delete` 唯一实体 owner = smart_ptr（`detail::memory::default_delete`），`memory.hpp:31,44` 只做同一实体 `using` 转发 → 1.0.5 升 A 1 行；`make_unique` 的工厂边界（0~8 元定长、tag 载体、非 wrapper 实参 `const&` 转发）继承 smart_ptr，保留 B 1 行。契约 #41；证据 `unit/memory/memory_smoke_test.cpp:TEST(MemorySmoke, DefaultDeleteAndMakeUniqueReachable)`、`unit/smart_ptr/unique_ptr_array_test.cpp`。 | `memory/memory.hpp:44`（target-only） | `docs/test-contract/memory.md` §1；§9 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 128 行中 inherited **39** 行、delta **89** 行。

| 接口组 | inherited | delta | 代表 inherited 接口（完整清单见 cxx98-inherited.csv） |
|---|---|---|---|
| `memory-alloc-provided` | 29 | 56 | `std::allocator`、`std::allocator::rebind`、`std::allocator::allocator<type-parameter-0-0>`、`std::allocator::~allocator<type-parameter-0-0>` 等 |
| `memory-ftm` | 1 | 2 | `__cpp_lib_incomplete_container_elements` |
| `memory-internal-d` | 2 | 0 | `std::allocator` 等 |
| `memory-raw-storage-d` | 7 | 1 | `std::raw_storage_iterator`、`std::raw_storage_iterator::raw_storage_iterator<_OutputIterator, _Tp>`、`std::raw_storage_iterator::base`、`std::raw_storage_iterator::operator*` 等 |

> 上表只列 `inherited>0` 的接口组（delta 列是该组内 delta 行数）；本模块其余 delta 行见 §3 分组表。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 本模块公开面是聚合/转发面，无独立 A 实现 | — |
| 1.0.5 B→A | 1 | `cxx14::default_delete`：唯一实体 owner=smart_ptr，`memory.hpp` 只做同一实体 `using` 转发，原 B 仅反映模块归属口径 | 契约 `memory.md` #41（1.0.5 拆 A/B）；`unit/memory/memory_smoke_test.cpp:TEST(MemorySmoke, DefaultDeleteAndMakeUniqueReachable)` |

## 5. 与 GCC 6.4 公开面差异摘要

reference **115** 行 / target **21** 行 / diff **128** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 107 | 88 | 0 | 2 | 17 |
| target_only | 13 | 4 | 1 | 0 | 8 |
| kind_mismatch | 8 | 8 | 0 | 0 | 0 |

**差异要点（与 GCC 6.4 `<memory>` 对比）**

- **target 面只有 21 行**：`memory.hpp`（70 行）是**聚合/转发面**，只做 `using` 转发；真实实体 owner 分散在
  container/allocator.hpp、type_traits（`uses_allocator`）、smart_ptr（`default_delete`）。因此 reference 115 行中 107 行落为 `reference_only`、8 行为 `kind_mismatch`，其中 85 行 A 是“实体已由其它模块等价提供”的抽取口径差异，不是缺面。
- **等价面（A）**：allocator/new_allocator/allocator_traits/pointer_traits/uninitialized_* 85 行；using vs 定义 8 行；
  `pointer_safety` 枚举模拟 3 行；`allocator_arg/uses_allocator` 3 行（reference 漏采）；`default_delete` 1 行（1.0.5 B→A）。
- **不提供面**：`allocator_traits::rebind_alloc`（C++14 alias template）2 行（C）；`raw_storage_iterator` 8 行（C++17 弃用）、
  `is_always_equal` 4 行（C++17）、`__cpp_lib_*` 3 行、extern template 2 行、`cxx14::memory::` 组织扩展 8 行（D）。
- **边界**：`make_unique` 1 行继承 smart_ptr 的工厂边界（0~8 元定长/tag 载体），保留 B。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。 B 1 行是 C++98 语言/载体限制下的**可复现近似**（边界与证据见 §3/§9），不得当 A 等价。 C 2 / D 25 行是**显式不提供**，均有负向用例锁定“真的没有”。 1.0.5 只有本模块 1 行经复核 B→A（语义等价可证），不存在“近似冒充 A”。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `memory.md` | 45 行 = A 33 / B 10 / C 1 / D 1 | 有（§9：2 行 smartptr-forward） | `tests/unit/memory/`：8 主 TU + 1 辅助 TU / 68 TEST | `tests/negative/memory/`：13 条 |

**契约口径说明**：契约 45 行是接口族（A 33 / B 10 / C 1 / D 1），分类 CSV 128 行是差异行。1.0.5 更新：`#41`
拆为 **A（`default_delete`）/ B（`make_unique`）**，与 runtime.csv 对 smart_ptr 侧同实体的 A 判定一致；源码未改。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module memory --gate`。

## 7. 复现与维护

```bash
# 1) 公开面抽取（GCC 6.4 C++14 参考面 / 本库 target 面）
python3 tools/api_surface.py --repo . --surface reference --formats csv
python3 tools/api_surface.py --repo . --surface target --formats csv
# 2) 差量
python3 tools/api_surface_diff.py --repo .
# 3) C++98 可直接使用面标注（inherited / delta）
python3 tools/api_surface.py --repo . --classify-cxx98
```

> 口径自检：本模块 128 = A 100 + B 1 + C 2 + D 25；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [契约（§1 / §9）](../../test-contract/memory.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/memory/`](../../../tests/unit/memory/)、[`tests/negative/memory/`](../../../tests/negative/memory/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
