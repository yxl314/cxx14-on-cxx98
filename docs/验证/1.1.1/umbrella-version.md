# umbrella / version —— 1.1.1 第一轮属性验证（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（属性族：**const · volatile · mutable**） |
| 模块 | `umbrella/version`：`include/cxx14/cxx14.hpp`（伞头，52 行）+ `include/cxx14/version.hpp`（版本入口，51 行）+ 伞头聚合的 17 个模块聚合头与 2 个公开基础头；实现 TU `src/libs.cpp`（版本函数） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/umbrella-version` / `ver111/umbrella-version` |
| 基线 | `11c465f3`（`cxx14_on_cxx98` 1.1.0，tag `1.1.0`） |
| C++14 参考 | 本模块是**本库扩展配置面/聚合面**，无单个 std 对应（`version` 无 std 设施，伞头不引入语义）；const 属性以 C++14 同类实体的规则对照：`static constexpr` 静态成员（`integral_constant::value`/`ratio::num`/`tuple_size::value` 等）、`const char*` 返回（`what()/c_str()` 类只读指针）、常量表达式/`#if` 可用性 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径）；版本 TU 链接 `src/libs.cpp` |
| 审计维度 | `cxx14.hpp`/`version.hpp`/聚合头的 const 属性、const 对象聚合可用性、版本宏常量表达式/`#if`、导出/顺序/幂等；`volatile`/`mutable`/ref 限定面（本模块无此维度则登记 N/A） |
| 结论 | **P0 = 0**：版本函数返回 `const char*`（不可写、只读语义正确）、版本宏全部可用于常量表达式与 `#if`、伞头聚合导出的 const 静态成员可读且 const 限定（非 const 指针赋值编译期拒绝）、const 对象跨 17 模块经伞头可用、顺序/自足/幂等全绿；**源码无改动**；P1 = 1 项（版本函数缺 `throw()`，登记不改）；P2 = 4 项（const 专项测试缺口本轮已补等） |
| 测试 | 新增 `tests/unit/cxx14/const_test.cpp`（5 TEST；只 include 伞头/`version.hpp` + 标准头） |
| 结果 | cxx14 模块 ctest **11/11 PASS**（含新增 TU）；全量 ctest **248/248 PASS**；负向 cxx14 **6/6 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；探针矩阵 **12/12 PASS**（版本 `#if` + const 属性正/负向）、伞头 const 压测 TU 编译运行 PASS |
| 探针 | `/home/wpx/桌面/tmp/cxx14-111-probes-umbrella/`：`const_probe.cpp`（伞头 const 跨模块压测）、`version_if_probe.cpp`（版本宏 `#if` 可用性）、`run_umbrella_probes.py` + `umbrella_probe_matrix.log`（12 项 const 正/负向对拍） |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.1 其他模块一致）**
  - **P0**：C++14 合法用法在 cxx14 不可用（**const 对象或 const API 不可用一律 P0**）；可编译但 const 传播/语义错误；const 成员缺失或非 const 误暴露。
  - **P1**：属性差异影响可观察行为（异常规格、常量求值等），C++98 可表达但未表达或影响面受限，登记不改。
  - **P2**：文档化边界、诊断差异、测试/契约缺口。
  - **A / B / D / N/A**：A = 与 C++14 同类规则一致（或契约等价）；B = 已登记 C++98 近似边界；D = 本库扩展配置面（无 std 对应，按扩展政策口径）；N/A = 该维度在本模块公开面本来不存在。
- **对照方式（声明级 + 编译级 + 测试级）**
  1. **声明级**：`version.hpp` 7 个宏 + 1 个函数声明（`version.hpp:25-47`）逐项对照 C++14 同类 const/常量表达式规则；`cxx14.hpp` 52 行纯聚合（20 个 include：17 模块聚合头 + `cstddef`/`cstdint` + `version`，`cxx14.hpp:22-50`），自身无声明；
  2. **编译级**：
     - 伞头 const 跨模块压测 TU（`const_probe.cpp`，只 include 伞头）用 const 对象/const 引用/const 静态成员遍历 17 模块代表性公开面；
     - 版本宏 `#if` 可用性 TU（`version_if_probe.cpp`，`ATLEAST`/编码/单调 `#if` 断言）；
     - const 属性正/负向矩阵（`run_umbrella_probes.py`，12 项：版本函数与 4 个 const 静态成员的非 const 指针赋值必须拒绝、const 引用/const 指针绑定必须通过，std C++14 同类实体对照 3 项）；
  3. **测试级**：新增 `tests/unit/cxx14/const_test.cpp`（5 TEST）固化；既有 24 个 cxx14 TEST（含 order/selfsuff/export/version/宏）全部重跑。

## 2. 审计矩阵

> 等级列：**P0** = 缺陷；**A** = 与 C++14 同类规则一致；**B** = 已登记近似边界；**D** = 本库扩展面（无 std 对应）；**N/A** = 无此维度。
> 行号：cxx14 `include/cxx14/version.hpp`、`include/cxx14/cxx14.hpp`；std 对照为本机 g++ 15.2 `-std=c++14`。

### 2.1 `version.hpp`：版本宏与版本函数的 const 属性

| # | 维度 | cxx14 声明 / 位置 | C++14 同类规则 | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | 版本三元组宏 | `CXX14_VERSION_MAJOR/MINOR/PATCH`：`version.hpp:25-27` | 无 std 对应（扩展配置面）；常量表达式可用 | 整型字面量宏，可用于数组界/枚举/命名空间 const/类内 static const | A / D | 单测 `VersionMacrosUsableInConstContexts`；`const_probe.cpp`（`version=10100 static=10100 enum=10100`） |
| 2 | 编码宏 | `CXX14_VERSION_ENCODE`：`version.hpp:30-31` | C++14 `constexpr` 函数等价语义 | 宏展开为括号化整数常量表达式；与三元组一致、段边界单调 | A | 单测 + `version_if_probe.cpp`（`#if CXX14_VERSION != CXX14_VERSION_ENCODE(...)` 不触发） |
| 3 | 编码整数宏 | `CXX14_VERSION`：`version.hpp:33-35` | 同上 | 可用于 `#if`、数组界、`static const int`、`enum` | A | 单测；`version_if_probe.cpp`（`#if CXX14_VERSION < CXX14_VERSION_ENCODE(1,0,0)` 不触发） |
| 4 | 版本串宏 | `CXX14_VERSION_STRING`：`version.hpp:37` | 字符串字面量（`const char[]`，只读） | 与三元组逐段展开一致；可构造 `std::string`/作 `const char*` | A | 单测 `VersionMacrosUsableInConstContexts` |
| 5 | 版本比较宏 | `CXX14_VERSION_ATLEAST`：`version.hpp:40-41` | 常量表达式/`#if` 可用 | `#if` 与运行期均可用；ATLEAST(self) 真、ATLEAST(higher) 假 | A | 单测；`version_if_probe.cpp`（两个 `#if` 断言均通过） |
| 6 | 版本函数返回类型 | `const char *smart_ptr_module_version();`：`version.hpp:47`；实现 `src/libs.cpp:19-23` | 只读指针语义（C++14 对照 `const char*` 返回 API，如 `what()`/`c_str()`） | 返回 `const char*`；`char* p = ...` 编译期拒绝（cons 正确）；内容嵌入 `CXX14_VERSION_STRING` | **A（const 面）** / **P1（异常规格缺）** | 单测 `VersionFunctionReturnsConstCString`；探针矩阵（`const char*` 可赋、`char*` 拒绝） |
| 7 | 版本函数异常规格 | 同 #6 | C++98 可用 `throw()` 声明不抛（本函数不抛） | 无 `throw()`/`noexcept` | **P1** | 声明对照；§5 登记 |
| 8 | 单一事实源 | `version.hpp` 是三元组/STRING 唯一来源；CMake 抽取（`CMakeLists.txt:83-115`） | — | 宏值 == 运行期函数内容 == CMake 包版本（1.1.0） | A | 单测；`version_if_probe.cpp`；CMake 抽取日志（configure 输出） |
| 9 | 版本宏的 const 限定 | 宏无 `const` 属性（预处理文本替换） | N/A（C++ 宏无类型） | 展开为字面量/常量表达式，只读语义由使用点决定 | N/A | 语言事实 |

### 2.2 `cxx14.hpp` 伞头：聚合导出的 const 属性、顺序与幂等

| # | 维度 | cxx14 位置 | C++14 同类规则 | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 10 | 聚合导出的 const 静态成员可读 | `cxx14.hpp:22-50`（转发 17 模块聚合头） | `integral_constant::value`/`is_same::value`/`tuple_size::value`/`ratio::num/den` 在 C++14 为 `static constexpr`（只读） | 只 include 伞头即可读；`const int&`/`const intmax_t&` 可绑定；非 const 指针赋值拒绝（const 限定正确） | A | 单测 `ConstQualifiedStaticsReadableThroughUmbrella`；探针矩阵 4 项负向 + 2 项正向 |
| 11 | const 对象跨 17 模块可用 | `cxx14.hpp:22-50` | C++14 各模块 const 对象 API | 只 include 伞头时，const `atomic`/`error_code`/`exception_ptr`/`duration`/`tuple`/`pair`/`less`/`plus`/`hash`/`bitset`/`type_index`/`thread::id`/`reverse_iterator`/`vector`/`map`/`shared_ptr`/`unique_ptr`/`allocator` 观察器与算法均可用 | A | 单测 `ConstObjectsAcrossAggregatedModules`；`const_probe.cpp` 编译运行 `UMBRELLA_CONST_OK` |
| 12 | 重复包含幂等 + const 语义稳定 | `cxx14.hpp:9-10`（include guard） | C++14 头重复包含幂等 | 伞头在同一 TU include 两次 + 单独 include `version.hpp` 后：版本宏/版本函数/const 对象使用不变 | A | 单测 `RepeatedUmbrellaIncludeKeepsConstSemantics`（TU 顶部重复 include） |
| 13 | 含 const 用法的 include 顺序/自足/导出 | `cxx14.hpp` 全文件；17 个模块聚合头 | C++14 头自足、顺序无关 | 既有 `selfsuff_*`（17+）、`umbrella_order_test*`（正/反/伞头居中/多 TU）、`umbrella_export_test` 全绿 | A | `ctest -L cxx14_module_cxx14` 11/11（含新增 TU） |
| 14 | `const` 成员函数 / `const`/`volatile` 成员 / `mutable` | `cxx14.hpp`、`version.hpp` | — | 两个头**无任何类/成员声明**（纯聚合 + 宏 + 1 个自由函数声明），无 `const` 成员函数、无 `volatile`、无 `mutable` | N/A | 源码对照（`cxx14.hpp` 仅 20 个 include；`version.hpp` 仅宏 + 1 个函数声明） |
| 15 | volatile 元素/对象面 | 同 #14 | C++14 无对应声明 | 本模块无 volatile 属性面（版本宏/版本函数与 volatile 无关） | N/A | 源码对照 |
| 16 | ref 限定 `&`/`&&` | 同 #14 | C++14 无对应声明 | 无 ref 限定的成员/函数 | N/A | 源码对照 |
| 17 | const/volatile/mutable 关键字宏污染 | 全库头（`grep` 检查） | 标准库不得宏化关键字 | `#define const/volatile/mutable` 命中 **0**；伞头不宏化这些关键字（关键字宏卫生面由既有 `umbrella_macro_test` 覆盖 noexcept/constexpr 等窗口宏） | A | `grep -rn "define const\b\|define volatile\b\|define mutable\b" include/` → 0 |
| 18 | 伞头不引入非 const 全局/静态可变状态 | 全库聚合面 | — | 伞头/版本头无全局变量、无 `mutable`、无可变静态对象；版本函数返回字符串字面量（只读） | A | 源码对照 + `const_probe.cpp` |

### 2.3 版本号处理说明（非 const 族，登记）

- 本分支**保持版本三元组 1.1.0**：1.1.1 的发布 bump 由发布流程统一执行（`tests/regression/cxx14/hunt_r1_c9_01_test.cpp` 硬编码 1.1.0/10100/"1.1.0" 快照，不在本轮写范围；本分支改动会与回归断言冲突）。本分支审计确认**三元组 == 编码 == STRING == 运行期函数内容 == CMake 抽取包版本**（1.1.0）一致，无漂移。

## 3. 探针矩阵（12/12 PASS）

`run_umbrella_probes.py`（日志 `umbrella_probe_matrix.log`）：

| # | case | cxx14(C++98) | std(C++14) | 结果 |
|---|---|---|---|---|
| 1 | 版本宏在 `#if` 中可用（ATLEAST/编码/单调） | ACCEPT | n/a（扩展宏） | PASS |
| 2 | 版本函数 `const char*` 不可赋给 `char*` | REJECT | n/a（无 std 对应） | PASS |
| 3 | `integral_constant<int,3>::value` 不可绑 `int*` | REJECT | REJECT（对照） | PASS |
| 4 | `is_same<int,int>::value` 不可绑 `bool*` | REJECT | REJECT（对照） | PASS |
| 5 | `ratio<1,1000>::num` 不可绑 `intmax_t*` | REJECT | REJECT（对照） | PASS |
| 6 | `tuple_size<tuple<int>>::value` 不可绑 `size_t*` | REJECT | n/a（未对照，同族） | PASS |
| 7 | 版本函数 `const char*` 可赋 `const char*` | ACCEPT | n/a | PASS |
| 8 | `integral_constant::value` 可绑 `const int&` | ACCEPT | n/a | PASS |
| 9 | `ratio::num` 可绑 `const intmax_t&` | ACCEPT | n/a | PASS |
| 10 | `[std] integral_constant::value` 拒绝 `int*` | — | REJECT | PASS |
| 11 | `[std] is_same::value` 拒绝 `bool*` | — | REJECT | PASS |
| 12 | `[std] ratio::num` 拒绝 `intmax_t*` | — | REJECT | PASS |

另：`const_probe.cpp`（只 include 伞头，链接 `src/libs.cpp`）编译运行通过并输出 `UMBRELLA_CONST_OK`（版本常量 `10100`/`static`/`enum`、`integral_constant=3`、`is_same=1`、`remove_const=1` 及 17 模块 const 观察器）。

## 4. 测试补充（`tests/unit/cxx14/const_test.cpp`，5 TEST）

| TEST | 覆盖 |
|---|---|
| `VersionMacrosUsableInConstContexts` | 版本宏作数组界/枚举/命名空间 const/类内 `static const`；三元组==编码==STRING；ATLEAST 自身真/更高假 |
| `VersionFunctionReturnsConstCString` | `const char*` 返回、`const char* const` 绑定、内容含 `CXX14_VERSION_STRING` 与 `cxx14`、多次调用内容稳定 |
| `ConstQualifiedStaticsReadableThroughUmbrella` | 伞头导出的 `integral_constant::value`、`is_same/true_type/false_type/is_const::value`、`tuple_size::value`、`ratio::num/den` 只读且可绑 const 引用 |
| `ConstObjectsAcrossAggregatedModules` | 只 include 伞头时 17 模块代表性公开类型的 const 对象/const 引用观察器（atomic/error/exception_ptr/chrono/tuple/pair/functional/bitset/typeindex/thread::id/reverse_iterator/vector/map/shared_ptr/unique_ptr/allocator_traits/algorithm） |
| `RepeatedUmbrellaIncludeKeepsConstSemantics` | 伞头重复包含 + `version.hpp` 重复包含后版本常量/函数/const 对象语义不变 |

## 5. P1 / P2 登记（本轮不修）

| # | 项 | 等级 | 说明 / 依据 |
|---|---|---|---|
| 1 | `smart_ptr_module_version()` 缺 `throw()`（异常规格） | **P1** | 函数只返回字符串字面量、不抛；C++98 可用 `throw()` 表达。全库统一「文档化异常保证、不写 noexcept/throw()」策略（各模块契约 §0 同口径），属异常规范族，登记不改 |
| 2 | const 专项回归测试缺口 | P2（**本轮已修**） | 1.1.0 的 cxx14 模块测试未覆盖版本宏常量表达式/版本函数 const 返回/聚合 const 静态成员/跨模块 const 对象；本轮新增 `const_test.cpp`（5 TEST） |
| 3 | 契约 `cxx14.md` 未登记 const 维度 | P2 | `docs/test-contract/cxx14.md` 契约 20 行无 const 审计行；本轮以本文档承载，未改契约（写范围限定 `docs/验证/1.1.1/`） |
| 4 | 版本宏 `#if` 可用性无法 in-tree gtest 断言 | P2（证据面登记） | 测试纯净度门禁 R2 禁止测试 TU 内任何 `#if/#ifdef` 条件分支（仅允许能力宏守卫精确形态）；故 `#if CXX14_VERSION_ATLEAST(...)` 的可用性以桌面探针 `version_if_probe.cpp` 承担，报告登记为可复现证据 |
| 5 | 1.1.1 版本三元组 bump | 说明（非缺陷） | 版本 bump 由发布流程统一执行（回归快照硬编码 1.1.0 不在本轮写范围）；本分支验证三元组/编码/STRING/运行期函数/CMake 抽取一致，无漂移 |

**明确不列 P0 的理由**：本模块 const 族的全部落点均满足——(1) 版本函数返回 `const char*`，非 const 指针赋值编译期拒绝、const 指针/引用绑定可用；(2) 7 个版本宏全部可用于常量表达式与 `#if`；(3) 伞头聚合导出的 const 静态成员只读且 const 限定正确；(4) const 对象跨 17 模块经伞头全部可用；(5) 重复包含/任意顺序/单头自足不改变 const 语义。不存在「非 const 可用而 const 不可用」的接口，故 const 族 P0 = 0，无源码可修。

## 6. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/umbrella-version \
      -B /home/wpx/桌面/tmp/cxx14-111-build-umbrella -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-111-build-umbrella -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-umbrella -L cxx14_module_cxx14 -j4  # 11/11 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-umbrella -j4                       # 248/248 PASS
python3 tools/run_negative_tests.py --repo . --module cxx14 --jobs 4                  # 6/6 PASS
python3 tools/test_purity.py --repo . --module cxx14                                  # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module cxx14                          # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                         # PASS
python3 /home/wpx/桌面/tmp/cxx14-111-probes-umbrella/run_umbrella_probes.py           # 12/12 PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j4`） | PASS |
| `ctest -L cxx14_module_cxx14` | **11/11 PASS**（含新增 `cxx14_test_unit_cxx14_const_test`） |
| 全量 `ctest -j4` | **248/248 PASS** |
| 负向用例（module cxx14） | **6/6 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵） |
| 测试包含粒度守卫 | **PASS**（852 条 include / 允许 21 头 / 0 细粒度） |
| const 属性探针矩阵 | **12/12 PASS** |
| 伞头 const 压测 TU / 版本 `#if` 探针 | 编译运行 PASS |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/cxx14/const_test.cpp` | **新增**：5 个 TEST（版本宏常量表达式、版本函数 const 返回、聚合 const 静态成员、跨 17 模块 const 对象、重复包含幂等） |
| `docs/验证/1.1.1/umbrella-version.md` | **新增**：本验证报告 |
| `include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp` | **无改动**（const/volatile/mutable 族 P0 = 0，无可诚实修复项；P1/P2 已登记） |

基线 `11c465f3`；分支 `ver111/umbrella-version`；不 push。
