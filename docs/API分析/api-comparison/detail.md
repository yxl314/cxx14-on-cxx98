# `detail` —— 1.0.6 API 对照表（A/B/C/D，内部层 / 宏白名单）

> 1.0.6「每模块 API 对照表」· 模块 `detail`（**内部实现层，非公开标准模块**）· 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**（本模块无 1.0.5 升级行）。
> **输入**：分类 [`classification/meta-extensions.csv`](../api-surface/classification/meta-extensions.csv)、目标面 [`target/detail.md`](../api-surface/target/detail.md)、契约 [`../../test-contract/cxx14.md`](../../test-contract/cxx14.md) §1 #7 / §7 B-8、`docs/API分析/09-detail.md`、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 公开头 | `detail`；**非公开标准模块**：`include/cxx14/detail/` 内部实现层（平台探测/编译器能力/ABI 原语/容器与迭代器内部设施等），无聚合头；消费者不得直接 include（`tools/check_layout.py` 机器校验） |
| 标准对应 | **无 std 对应**：本目录是全库的编译器/平台/ABI 适配层，供 17 个公开模块复用 |
| 目标面性质 | `target.csv` 中 module=`detail` 的行 **100% 为宏**（68 行）；宏无法命名空间隔离，故只能白名单登记 |
| 宏族分布 | `CXX14_COMPILER_*` 21、`CXX14_HAS_*` 11、`CXX14_EP_*` 8、`CXX14_PLATFORM_*` 7、`CXX14_ARCH_*` 4、`CXX14_GTHREAD_*` 4、`CXX14_ABI_*` 3、属性宏 3、`CXX14_LONG_LONG_DIAG_*` 2、`CXX14_PP_NARG*` 2、EBO 访问宏 1、host 头抑制宏 1、编译器内建映射宏 1 |
| 维护门禁 | `platform_guard`（R5 身份宏/owner zone）、`layer_guard`（分层）、`test_purity`（宏/条件编译）、`tools_audit`（覆盖本目录）；宏残留白名单见 `cxx14.md §7 B-8` |
| 1.0.5 计数 | **A 0 / B 0 / C 0 / D 68 = 68**；C++98 inherited 0 / C++14 delta 68 |

## 2. A/B/C/D 对照表（1.0.5 口径，共 68 行，全部 target_only）

### 2.1 A —— 语义等价（0 行）

`detail` 无 std 对应实体，不进入 A 口径（lead 硬性要求：超标准 API/内部名不得记 A/B）。

### 2.2 B —— 可复现边界（0 行）

宏的**门禁白名单属性**（`cxx14.md §1 #7`/§7 B-8 把残留宏登记为 B 纪律边界）与**公开面归属**（本表 D-宏白名单）是同一对象的两个属性；差异行口径按公开面归属记 D（`classification/meta-extensions.md` §9、§10-X5），故差异行 B = 0。

### 2.3 C —— C++98 不可诚实模拟（0 行）

`detail` 宏是 C++98 预处理设施，可实现；不存在「C++98 不可诚实模拟」项，故 C = 0。

### 2.4 D —— 宏白名单（68 行）

| 子类 | 行数 | 标准条款 | 目标状态 | 边界/内容 |
|---|---:|---|---|---|
| D-宏白名单（编译器探测） | 21 | 无（本库内部实现宏；C++ 标准无对应） | 保留（白名单登记，不承诺兼容） | `CXX14_COMPILER_GNU/CLANG/MSVC/KNOWN/VERSION`、`CXX14_COMPILER_GNU_AT_LEAST_*`/`BEFORE_*`、`CXX14_COMPILER_HAS_*`（builtin/异常/pragma/strerror_s…）、`CXX14_COMPILER_MEMORY_BARRIER` |
| D-宏白名单（能力探测） | 11 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_HAS_BUILTIN/FEATURE/ITANIUM_EH/MSVC_EH/RTTI/SYNC_BUILTINS/ATOMIC_BUILTINS/ALWAYS_LOCK_FREE/MSVC_ATOMIC/MSVC_X86_BACK_INSERT_ALIAS_BUG/STABLE_LVALUE_CALLABLE_PROBE` |
| D-宏白名单（异常后端） | 8 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_EP_BACKEND_*`（HOST_LIBSTDCXX/LIBCXXABI/MSVC_VCRUNTIME/UNAVAILABLE/ID）、`CXX14_EP_LIBCXX_ABI_*` |
| D-宏白名单（平台探测） | 7 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_PLATFORM_POSIX/WINDOWS/ID/HAS_PTHREAD/HAS_FUTEX/HAS_SYSCALL/HAS_CLOCK_GETTIME` |
| D-宏白名单（架构探测） | 4 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_ARCH_X86/X86_64/ARM/ARM64` |
| D-宏白名单（线程后端） | 4 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_GTHREAD_PTHREAD/ONCE_INIT/RECURSIVE_MUTEX_INIT/HAS_RWLOCK_TIMED` |
| D-宏白名单（ABI 选择） | 3 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_ABI_ITANIUM/MSVC/SYMBOL_PREFIX` |
| D-宏白名单（属性） | 3 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_FORCE_INLINE/NORETURN/PURE` |
| D-宏白名单（诊断） | 2 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_LONG_LONG_DIAG_PUSH/POP` |
| D-宏白名单（预处理计数） | 2 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_PP_NARG`/`CXX14_PP_NARG_` |
| D-宏白名单（其它） | 3 | 无（本库内部实现宏） | 保留（白名单登记） | `CXX14_HASHTABLE_EBO_ACCESS`、`CXX14_SYSTEM_HEADER`（host 头抑制）、`CXX14_TYPEOF`（内建映射） |
| **D 小计** | **68** | — | 保留 + 白名单登记，**不计 std C++14 兼容面** | — |

- **不删除的硬理由**（`classification/meta-extensions.md` §9；`extra-audit §4.4.2`）：detail 宏被平台适配、白名单门禁（`platform_guard`/`layer_guard`/`test_purity`）与其它模块实现依赖，删除会破坏平台适配与门禁；**正确做法是「报告标注 internal，不计 std 兼容面」**。
- **宏总量口径**（`classification/meta-extensions.md` §7.4）：g++ 15 `-std=c++98` 实测宏残留 486 = detail 104 + 非 detail guard 74 + 公开能力宏 141 + 已登记内部实现宏 112 + 定宽整型宏 55；本模块 68 行是其中 `source_file ∈ include/cxx14/detail/` 且进入 `target.csv` 的部分（`target.csv` 抽取口径，非全部宏）。

### 2.5 计数闭合（1.0.5 口径）

| 类 | 行数 | diff_type 构成 | 1.0.3→1.0.5 |
|---|---:|---|---|
| A | 0 | — | 不变 |
| B | 0 | — | 不变 |
| C | 0 | — | 不变 |
| D | 68 | target_only 68 | 不变 |
| **合计** | **68** | target_only 68 | — |

## 3. C++98 inherited vs C++14 delta

| 类 | C++98 inherited | C++14 delta | 行数 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 0 | 0 | 内部层无 std 对应 |
| B | 0 | 0 | 0 | 内部层无 std 对应 |
| C | 0 | 0 | 0 | — |
| D | 0 | 68 | 68 | 全部为内部实现宏（无 C++98 参考面实体可 inherited） |
| **合计** | **0** | **68** | **68** | — |

- `detail` 的「C++98 可直接使用」形态就是其本身：宏在 C++98 档展开（`CXX14_COMPILER_*` 等由编译器/平台决定），其余 16 个模块保持纯 C++98、零语言标准分支（platform_guard R5）。
- **标准版本分支唯一 owner zone**：`detail/platform/compiler/type_traits_language.hpp`（`tt_language`）允许 `#if __cplusplus >= 201103L` / MSVC `_MSVC_LANG`；其余文件禁止。

## 4. 扩展模块政策说明

- **模块定位**：`detail` 是内部实现层（编译器/平台/ABI/容器/迭代器/智能指针/类型萃取内部设施），**无公开契约、公开 detail 名/ABI 不承诺稳定**；`include/cxx14/cxx14.hpp` 与模块聚合头不得泄漏 `detail/` 路径（伞头/聚合头纪律）。
- **公开宏 vs 内部宏**：`CXX14_DETAIL_*` 前缀为跨头内部实现宏（不承诺兼容）；`CXX14_HAS_*`/`CXX14_ATOMIC_*`/`ATOMIC_*`/`CXX14_TYPELIST*`/`CXX14_STATIC_ASSERT*` 是**文档化的公开能力宏**（`cxx14.hpp` 宏纪律注释）；`CXX14_COMPILER_*`/`CXX14_PLATFORM_*`/`CXX14_ARCH_*`/`CXX14_ABI_*`/`CXX14_EP_*`/`CXX14_GTHREAD_*` 属内部探测宏（本表 68 行主体）。
- **与其它扩展模块**：`move` 的 `move_detail`（92 行）、`variadic::detail`（1 行）仍在各自模块公开面（D-内部名），建议后续统一收敛到 `detail/`；迁移优先级（`meta-extensions.md` §9）：type_traits 探针 10 > `functional_contract`/`is_reference_wrapper` 4 > `move_detail` 92 > `variadic::detail` 1；`aligned_union::size_value` 可直接降 private（低风险）。
- **version 纪律**：扩展/内部政策由 `tools/config/api_inventory.json` 的 `internal_prefixes`（`detail/`、`move_detail`、`variadic::detail`、`namespace cxx14::detail`）固化；报告统计排除 `source_file ∈ include/cxx14/detail/` 的宏行。

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference 行数 | 0（参考面无 detail 模块） |
| target 行数 | 68 |
| matched 声明对 | 0 |
| 差异行（本模块） | **68**（全部 target_only） |

- **差异性质**：68 行全部为「本库内部实现宏 vs GCC6.4 无对应模块」的构造性差异；与 GCC 6.4 无可比对象，不构成 std 兼容面缺口。
- **与 GCC 6.4 的关系**：`CXX14_COMPILER_GNU_*`/`CXX14_EP_BACKEND_HOST_LIBSTDCXX` 等宏按 GCC/libstdc++ 版本/ABI 探测（`detect.hpp`/`version.hpp`/`abi/select.hpp`）；GCC 6.4 会命中 `CXX14_COMPILER_GNU` + host libstdc++ 异常后端分支，属平台适配而非公开面扩张。
- **快照口径**：`target/detail.md` 的宏值（如 `CXX14_ARCH_X86_64=1`、`CXX14_COMPILER_CLANG=1`）是抽取时点（clang 主机）的值；宏名单稳定，值随编译器/平台/抽取主机变化，**不得**把宏值当作公开 ABI 承诺。

## 6. 契约/测试锚点与两套账换算

- **契约归属**：`detail` 无模块契约；宏白名单在 `../../test-contract/cxx14.md` §1 #7（宏残留白名单）与 §7 B-8 登记；宏纪律注释在 `include/cxx14/cxx14.hpp:11-15`。
- **门禁/测试**：`platform_guard`（R5 身份宏/owner zone，10 项）、`layer_guard`（分层，567 边 0 违规）、`test_purity`（宏/条件编译，8/0）、`check_layout.py`（158 头/579 消费者）；`tools_audit` 覆盖 `include/cxx14/detail/`。
- **差异行与契约的换算**：差异 68 行 = `target.csv` 采到的 `include/cxx14/detail/` 来源宏；门禁白名单登记的是「宏残留纪律」，两者是同一对象的两属性（B 纪律 / D 公开面归属），报告口径统一为「宏 = 内部/政策面（D），门禁白名单用 B 登记」（`meta-extensions.md` §9 第 4 条）。

## 7. 复现

```bash
cd docs/API分析/api-surface
python3 - <<'PY'
import csv
rows=[r for r in csv.DictReader(open('classification/meta-extensions.csv')) if r['module']=='detail']
print('detail =', {c: sum(r['class']==c for r in rows) for c in 'ABCD'}, '总', len(rows))
print('全部为宏:', all(r['is_macro']=='1' for r in rows))
PY
# 期望输出：detail = {'A': 0, 'B': 0, 'C': 0, 'D': 68} 总 68；全部为宏: True
```

> 本篇为 1.0.5 口径的模块切片；全库校验：A1482 + B1570 + C297 + D652 = 4001。1.0.6 文档任务不改源码、不改分类 CSV。
