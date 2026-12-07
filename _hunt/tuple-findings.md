# M-tuple 狩猎发现报告（task-38）

> 模块：`tuple`（`include/cxx14/tuple/tuple.hpp`，2880 行；`tests/unit/tuple/` 11 TU + 2 组 oracle + 54 组合矩阵；负向 20 条）
> 仓库 HEAD：`d86bb70`（= 最新 main）；分支 `hunt/tuple`（worktree `_wt/fix-docs-tuple` 隔离）
> 方法：**只读代码**；差分探针（同源码 `-std=c++14 -DREF_SIDE`（std）vs `-std=c++98 -I include`（cxx14）逐行 diff）+ 负向 + ASan/UBSan + 32 位 + 多编译器 + 6 平台矩阵。
> 产出：本文件 + `probe/`（可复跑源码）。未改 `include/`、`tests/`。

## 0. 结论摘要

| 编号 | 严重度 | 结论 |
|---|---|---|
| **T-01** | **P2（未修/契约不一致）** | 1 元 `tuple<T>` 的**转换拷贝构造恒 explicit**：`cxx14::tuple<long> t = cxx14::make_tuple(1);` 等合法 C++14 拷贝初始化**编译失败**（std 通过）。C++14 [tuple.cnstr]/8 要求条件 explicit（元素均可隐式转换时非 explicit）。能力对照表已登记 R2-TUPLE-006（P3 fix-deferred），但 `docs/test-contract/tuple.md` #6 标 A 类「逐元素隐式转换构造」未标注该偏差 → 契约不一致，需修或同步契约 |
| **T-02** | **P2（未登记）** | `pair` → `tuple` 的转换构造**恒 explicit**：`tuple<int,double> t = make_pair(1,2.5);` 编译失败（std 通过；直接初始化 OK）。契约 #9「pair 互操作」标 A 类未记该偏差 |
| **T-03** | **P2（未登记）** | `make_tuple` **未按 C++14 [tuple.creation]/1 解包 `reference_wrapper`**：`make_tuple(ref(x))` 类型为 `tuple<reference_wrapper<int>>`（std 为 `tuple<int&>`），`tuple<int&> t = make_tuple(ref(x));` 编译失败。契约 #14 `make_tuple` decay 规则未列该形态 |
| **T-04** | P3（未登记，T-01 同族） | 转换构造对「仅显式可转换」元素的直接初始化失败：`tuple<E> t(make_tuple(1))`（`E::E(int)` 为 explicit）std 通过、cxx14 编译失败（`_Head_base` 形参 `const int&` 要求隐式转换） |
| **T-05** | P3（已登记边界，复现确认） | R2-TUPLE-002（`sizeof(tuple<const E,int>)` cxx14=8 vs std=4）、R2-TUPLE-004（`tuple_cat` 不支持 pair 源）、R2-TUPLE-005（`tuple<>` 缺 tag 移动构造）、R2-TUPLE-006 → 全部按登记复现；**非新缺陷** |
| — | — | 运行时语义/布局/异常安全/32 位/O3/哈希无关（tuple）**未发现新运行时缺陷**（数据见 §3） |

## 1. T-01（P2）：1 元转换拷贝构造恒 explicit

### 最小复现

```cpp
#include <cxx14/cxx14.hpp>
int main() {
  cxx14::tuple<long> t = cxx14::make_tuple(1);   // 编译失败
  return (int)cxx14::get<0>(t);
}
```

```
std 侧（-std=c++14）：通过
cxx14 侧（-std=c++98 -I include）：
  error: conversion from '... tuple<int,...>' to non-scalar type '... tuple<long,...>' requested
```

- 证据：`probe/api_compat.txt`（`convert_implicit_ok` ref=OK/cc=OK 是同型 `tuple<int>` 拷贝、不触发转换构造；`probe/api_compat2.txt` 的 `convert_copy_init_1` ref=OK/cc=FAIL 即此条）。
- 代码位置：`include/cxx14/tuple/tuple.hpp:1448-1458`（1 元 `tuple(const tuple<_U0>&, enable_if<...>*)`）、`:1463-1473`（1 元 tag 转换移动）等 8 个转换构造重载**均写死 `explicit`**；GCC 6.4 用 C++14 条件 explicit（`is_convertible<const U&, T>` 全真时非 explicit），C++98 无此语法 → 保守选择恒 explicit。
- 影响：C++14 源码兼容性（拷贝初始化形式），且与契约 #6 的 A 类承诺冲突（该行称「逐元素隐式转换构造/赋值」）。直接初始化 `tuple<long> t(make_tuple(1));` 正常（api_compat2 `convert_assign_*` 与 2 元 `convert_copy_init_2` ref/cc 均 OK）。
- 关联：T-02（pair→tuple 同因）、T-04（explicit-only 元素）。
- 修复建议：8 个转换构造去掉 `explicit`（与 `pair` 的近似口径一致；C++98 无法表达条件 explicit 时，非 explicit 近似比恒 explicit 更接近 A 类承诺），并补「拷贝初始化的隐式转换」正向用例与契约 #6 的 B 类标注；或维持恒 explicit 但把 #6 降级为 B 并登记 R2-TUPLE-006 复现。

## 2. T-02（P2）：pair→tuple 转换构造恒 explicit

```cpp
#include <cxx14/cxx14.hpp>
#include <cxx14/detail/container/pair.hpp>   // 经 cxx14.hpp 可达
int main() {
  cxx14::tuple<int, double> t = cxx14::make_pair(1, 2.5);  // 编译失败
  return cxx14::get<0>(t);
}
```

- std：通过（[tuple.cnstr]/20-27 pair 转换构造，元素可隐式转换 → 非 explicit）；cxx14：`error: no matching function ... _Tuple_impl(const cxx14::pair<int,double>&)`（`tuple.hpp:1394` 转发构造兜底失败）。
- 直接初始化 `tuple<int,double> t(make_pair(1,2.5));` 与赋值 `t = make_pair(...)` 均 OK（`probe/api_compat2.txt`：`pair_copy_init_init` / `pair_assign` 两侧一致）。
- 契约 #9 标 A 类「pair → tuple 构造/赋值；元素可转换」未记 explicit 偏差 → 未登记（**新**）。

## 3. T-03（P2）：make_tuple 未解包 reference_wrapper

```cpp
#include <cxx14/cxx14.hpp>
int main() {
  int x = 1;
  cxx14::tuple<int&> t = cxx14::make_tuple(cxx14::ref(x));  // 编译失败
  cxx14::get<0>(t) = 5;
  return x;
}
```

- std C++14 [tuple.creation]/1：`make_tuple` 结果元素类型为 `__decay_and_strip<Ti>`，其中 `reference_wrapper<X>` 解包为 `X&` → `tuple<int&>` 可绑定；cxx14 的 `__decay_and_strip`（`tuple.hpp:1897-1912`）只处理 `decay` 与 `tag`，**未解包 reference_wrapper** → `make_tuple(ref(x))` 类型为 `tuple<reference_wrapper<int>>`（值语义），上述代码编译失败。
- 探针证据：`probe/api_compat2.txt` `make_const_ref` ref=OK/cc=FAIL；`probe/api_compat.txt` `make_ref_decay` 两侧类型不同（该条因 `__typeof__` 无法表达引用类型，改用上面的可观察失败形态）。
- 影响：`make_tuple(ref(x))` 是通用库/转发代码常用形态；`tuple<int&> t = make_tuple(ref(x))` 静默变为值拷贝或编译失败。契约 #14 decay 规则未登记 → **新**（建议补 `detail::__strip_reference_wrapper` 特化，参考 GCC 6.4 `__decay_and_strip`）。

## 4. T-04（P3）：explicit-only 元素的直接初始化

```cpp
struct E { int v; explicit E(int x) : v(x) {} };
cxx14::tuple<E> t(cxx14::make_tuple(1));   // std 通过；cxx14 编译失败
```

- 原因：`_Head_base` 的转换构造形参为 `const int&`（`tuple.hpp:438`），需要 `int → E` **隐式**转换；std 的 `_Head_base` 用转发构造 + 直接初始化，允许 explicit 转换。C++14 [tuple.cnstr] 以 `is_constructible` 为准。
- 与 T-01/T-02 同族（条件 explicit 缺失的后果）；P3（显式转换元素较少见）。

## 5. 已登记边界复现（非新缺陷，供修复任务核对）

| 编号 | 复现 | 结果 |
|---|---|---|
| R2-TUPLE-002（cv 空元素 EBO） | `sizeof(cxx14::tuple<const E,int>)` | cxx14=**8** vs std=**4**（已登记待修） |
| R2-TUPLE-004（tuple_cat 源类型） | `tuple_cat(make_pair(1,2))` / 数组源 | std 支持 pair 源（tuple-like）；cxx14 硬错（已登记） |
| R2-TUPLE-005（`tuple<>` tag 移动） | `tuple<> b(cxx14::move(a));` | cxx14 编译失败（已登记待修） |
| R2-TUPLE-006（转换构造恒 explicit） | 见 T-01 | 已登记（P3 fix-deferred）；本次补充 1 元 copy-init / pair→tuple / explicit-only 三个窄化复现与契约不一致证据 |
| R2-TUPLE-003（`tuple<pair<int,int>>` swap 二义） | 当前 GCC 15 本机未复现（两侧均 OK） | 以登记为准，未作为新缺陷 |

## 6. 未发现缺陷的覆盖（可复跑，探针在 `probe/`）

| 探针 | 覆盖 | 结果 |
|---|---|---|
| `layout.cpp` | 39 种 tuple/pair 形态的 `sizeof`/对齐/EBO/嵌套/引用/const/指针偏移（含 pair 成员 `offsetof`） | 两侧**逐字节一致**（x86-64 与 `-m32` 均一致；MSVC 布局差异 K4 属平台边界） |
| `semantics.cpp` | 11 组运行时语义：get/set、拷贝/转换/赋值/自赋值、tag 移动（源搬空）、比较六件套+自定义类型、swap（成员/自由/空 tuple）、make_tuple/tie/forward_as_tuple/ignore、tuple_cat（值/引用/const/空源/嵌套）、引用与 const 元素身份、pair 互操作、嵌套/8 元/get<T>、空 tuple 比较 | 两侧输出**逐字节一致** |
| `exc_invariants.cpp` | 构造（第 k 元素抛）/tag 移动抛出/拷贝赋值/swap/tuple_cat/make_tuple/tie 赋值/比较/转换构造 的活对象计数与异常透传 | 两侧 **fail=0，live=0**（无泄漏/无 double-free），ASan+UBSan+LSan 干净（rc=0 无报告） |
| `api_compat.sh` + `api_compat2.sh` | 60 条 C++14 API 类型/返回值/转换/布局/边界矩阵 | 除 §1-§4 外全部一致；`pair_piecewise`（D 类负向）、`constexpr`（C 类）、`get<0>(tag)` 右值形态（C++98 语法边界）均按登记差异 |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module tuple` | **20/20 PASS**（含 TB-TUPLE-01 歧义拒绝、元数上限、C/D 类不提供） |
| 单元/oracle | `ctest -L cxx14_module_tuple` | **11/11 PASS**（2 组 oracle + 54 组合矩阵） |
| 多配置 | `-O3`、`-O3 -D_FORTIFY_SOURCE=2`、`-m32`、clang 22、gcc 11 下重跑上述三个探针 | **全部逐字节一致**（18/18） |
| sanitizer | ASan+UBSan+LeakSanitizer（`-O1 -g`） | rc=0，无任何报告 |

## 7. 平台矩阵（`_matrix/run_matrix.sh`，源码 `git archive HEAD`）

| 标签 | 平台/编译器 | 结果 |
|---|---|---|
| hunt-tuple-local-gcc15-O2-64 | localhost gcc 15.2 / O2 / 64 | **335/335 PASS, warns=0** |
| hunt-tuple-local-gcc15-O3-32 | localhost gcc 15.2 / O3 / **-m32** | **334/335**：唯一失败 `install_export_guard`（infra，32 位安装路径，非 tuple）；`warns=2` 在 `tests/unit/chrono/ratio_test.cpp`（`-Wlong-long`，非 tuple）；**tuple 11/11 PASS** |
| hunt-tuple-gcc54-O2-64 | ubuntu16 gcc 5.4 / O2 / 64 | **311/311 PASS**（`warns=17` 为旧编译器下测试文件既有警告，非 tuple 头） |
| hunt-tuple-gcc447-O2-64 | centos6 gcc 4.4.7 / CMake 2.8.12 | **275/275 PASS**（`warns=22` 同上） |
| hunt-tuple-gcc11-O2-64 | ubuntu22 gcc 11.4 / O2 / 64 | 快照传输失败（SSH banner 超时，主机负载；可重跑） |
| hunt-tuple-appleclang-O2-64 | macos AppleClang / O2 / 64 | 超时未完成（SSH 阻塞；为降负载放弃，可重跑） |

## 8. 给修复任务的建议（按优先级）

1. **T-01（P2）**：1 元（及所有）转换拷贝构造去 `explicit`（与 pair 近似口径一致），或提供「隐式转换元素」的非 explicit 重载 + 保留 explicit 版本；补 `tuple<long> t = make_tuple(1);` 正向回归；同步契约 #6 与 R2-TUPLE-006 状态。
2. **T-02（P2）**：pair→tuple 转换构造同样去 `explicit`（或增加非 explicit 重载）；补 `tuple<int,double> t = make_pair(1,2.5);` 回归。
3. **T-03（P2）**：`detail::__decay_and_strip` 增加 `reference_wrapper<X>` 特化（`__type = X&`，含 const），补 `make_tuple(ref(x))` 类型/写穿回归；同时检查 `make_tuple(cref(x))` 的 const 保留。
4. **T-04（P3）**：转换构造经 `is_constructible` 语义改造（C++98 可用重载分派近似），或登记为已知边界。
5. **T-05**：R2-TUPLE-002/004/005/006 按原登记推进（本报告仅确认复现与影响面）；
6. 其余无运行时缺陷，**不要**为本报告未见问题做无依据改动；回归直接复用 `probe/` 下差分探针。

---

## F. task-39 修复记录（2026-12-07）

分支 `hunt/tuple`；修复提交 `aa88a14 fix(tuple): ...`（在 task-38 狩猎报告 T-01~T-04 之上）。

| 编号 | 原状态 | 修复 | 证据 |
|---|---|---|---|
| **T-01** | P2：1 元 `tuple<T>` 转换拷贝构造恒 explicit | `tuple.hpp`：tuple→tuple 1~8 元转换构造（含 tag 载体）**去 explicit**（C++98 用恒非 explicit 近似 C++14 条件 explicit；`is_convertible` 形态与 std 等价） | `tuple_converting_ctor_test.cpp`：`CopyInitializationArities`（1~8 元）、`TagMoveCopyInitialization`、`ConvertingAssignmentUnaffected`；`probe/api_compat.after.txt` 中 `convert_copy` 族 ref=cc=OK |
| **T-02** | P2：pair→tuple 转换构造恒 explicit | 同上去 explicit（`tuple(const pair<_U1,_U2>&)` 与 tag 载体） | `PairCopyInitialization`、`PairTagMoveCopyInitialization`；api_compat `pair_copy_init` ref=cc=OK |
| **T-03** | P2：make_tuple 未解包 reference_wrapper | `detail::__decay_and_strip<reference_wrapper<_Tp> >` 特化 → `_Tp&`；补类型前向声明（不引入模块依赖） | `ReferenceWrapperUnwrapped`（类型 = `tuple<int&>` + 写穿）、`ConstReferenceWrapperUnwrapped`、`ValueDecayUnaffected`；api_compat `make_ref_decay` ref=cc=OK |
| **T-04** | P3：仅显式可转换元素转换构造失败 | **不修（C++98 无法诚实表达 is_constructible/条件 explicit）**，登记 B 类边界 K6 + 负向锁定 | `docs/test-contract/tuple.md` §7.2 K6；`neg_tuple_explicit_element_ctor_not_provided.cpp`（20→21 条负向） |

契约同步：`docs/test-contract/tuple.md` #6/#9/#14 证据、§7.2 K6、负向 21/21、ctest 11/11。

### F.1 回归证据（task-39）

| 项 | 结果 |
|---|---|
| 全量 ctest（INFRA ON） | **336/336 PASS**（含新增 TU 9 用例；负向 21/21） |
| `run_all --repo .` | **14/14 PASS**，违规 0 |
| 构建告警 | **0**（全量构建日志） |
| ASan+UBSan+LSan | tuple 12 个 TU 全 PASS，0 报告（含新 TU） |
| 平台矩阵 | localhost gcc15 O2-64 **336/336**（warns=0）；localhost O3-32 **335/336**（唯一 `install_export_guard` infra 既有失败，tuple 12/12）；ubuntu16 gcc5.4 **312/312**；centos6 gcc4.4.7 **276/276**（两边新 TU 均 0 本地告警）；**ubuntu22 主机 22 端口连接超时（环境问题，未跑，非改动引入）**；**macos AppleClang 17**：构建 0 tuple 告警、tuple 12/12 PASS、`contract_refs` 手工 PASS、`run_negative_tests --module tuple` **21/21 PASS**；整机 ctest 326/336，10 项失败全为 infra（`gcc_tests` 遗留语料未装 + 慢机 `-j2` 下守卫超时；串行重跑 6/10 转绿，剩余 4 项仍为守卫超时/遗留语料，与 tuple 无关，属 macos 环境既有项） |
| 探针 | 修复后重跑 `api_compat.sh`（基线 `probe/api_compat.after.txt`）：T-01/T-02/T-03 相关项 ref=cc，T-04 两侧均失败（诊断文本不同属正常） |
