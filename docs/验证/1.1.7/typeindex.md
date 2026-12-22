# typeindex 模块 1.1.7 审查报告（virtual/override/final）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.7（`virtual` / `override` / `final` 及异常类层次、访问控制、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`） |
| 模块 | typeindex（公开头 `include/cxx14/typeindex/typeindex.hpp` 133 行；**库文件 0 改动**；模块内无 `detail/` 头） |
| 任务 | `task-179`（owner worker-8，1.1.7 审查线程池；`blocked_by` task-161/162 均已完成） |
| 分支 / 基线提交 | `ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-21（许可头补齐与复跑 2026-12-22） |
| 结论 | **P0 = 0（结构性：公开面 `type_index` 与 `hash<type_index>` 均非多态类，无基类、无虚函数、无虚析构、无 override/final 站点、无内部类 final 候选）**；P1 = 0；P2 = 2（新增 C++14 正/负向证据测试；契约计数与 §8 同步）；B 类沿用 3 项（B3 复核 `-fno-rtti` 探针登记）；C 类 2 项、D 类 2 项不变 |
| 测试 | 新增 `tests/cxx14/typeindex/typeindex_cxx14_virtual_final_test.cpp`（344 行 / 4 TEST / 48 `static_assert` / 42 `EXPECT_*` / 12 `CONTRACT:` 标记）与 2 条 C++14 负向 `tests/negative/typeindex/neg_typeindex_not_polymorphic.cpp`、`neg_typeindex_private_member_not_accessible.cpp`（各 24 行，`NEG-STD: c++14`）；既有 `tests/cxx14/typeindex/` 2 TU（spec 3 TEST + return_type 3 TEST）、`tests/unit/typeindex/` 5 个 gtest TU + 2 个辅助 TU / 37 TEST 未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 4/4 PASS（两编译器严格档 + `-Wsuggest-override`，0 告警）；全套 typeindex 8/8 目标 PASS（两编译器：cxx14 10 TEST + unit 37 TEST）；负向 6/6 PASS（两编译器）；`-Wsuggest-override` 探针 4/4 rc=0 0 告警；`-fno-rtti` 消费探针 4/4 rc=0、`typeid` 探针 4/4 报错；traits 对拍探针 `PROBE-OK`；门禁 purity 16/16、includes PASS、license bad=0、layer PASS、platform PASS、contract refs 5/5；`git diff --check` rc=0、库头 `git diff` 为空 |
| 文件清单 | 新增 2 条负向 + 1 个 C++14 测试 TU + 本报告；修改 `docs/test-contract/typeindex.md`（计数、B3 证据、负向清单、§8）；**未改** `include/cxx14/typeindex/typeindex.hpp` 及任何共享平台头/根文档/CMake/tools/version；**未改** `tests/negative/typeindex/` 既有 4 条与 `tests/unit/typeindex/` |
| 独立构建/验证目录 | `/tmp/cxx14-117-worker8/`（`gtest/` 自建 `libgtest.a`/`libgtest_main.a`；`typeindex/` 存探针与产物；`ti_suite_gcc/`、`ti_suite_clang/` 为两次全套运行目录；未使用共享 `build-1.1.6`，未与其它 worker 并发跑全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：公开头 133 行中 `virtual`=0、`override`=0、`final`=0、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`=0、`__is_final`=0、`constexpr`=0、`auto`=0、`throw`=0；`type_index` 与 `hash<type_index>` 均无基类、无虚函数/虚析构/纯虚、无 override/final 站点、无内部类 final 候选；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；B 类边界沿用 1.1.6 的 B1/B2/B3（B3 1.1.7 复核补探针证据） |
| **P2** | **2** | ①新增 C++14 无多态类/访问控制正负向证据测试；②契约计数、B3 证据、负向清单与 §8 同步（`docs/test-contract/typeindex.md`，本任务写域内） |
| **B 类边界** | 3 项（沿用） | B1 动态对拍宿主 `type_info`；B2 `hash_code()` 数值不承诺；B3 `-fno-rtti` 构造（1.1.7 复核：不写 `typeid` 的消费 TU 4/4 编译通过，使用 `typeid` 4/4 报错） |
| **C 类（明确不提供）** | 2 项 | C1 `type_index::before()` 不提供；C2 `operator<<` 不提供（1.1.5 既有） |
| **D 类（内部/名义）** | 2 项 | D1 `raw_name()` 不提供；D2 默认构造不提供（1.1.6 既有） |

- **P0 = 0 判定依据**（范围 §4.3）：typeindex 公开面仅为 `struct type_index` 与 `struct hash<type_index>` 特化（另 1 个前置声明 `template<typename _Tp> struct hash;`）；`type_index` 仅 1 个 private 数据成员 `const ::std::type_info* _M_target`（`:114`）与 9 个非虚成员函数（构造 `:65-66`、六比较 `:68-90`、`hash_code()` `:92-107`、`name()` `:111`），**无基类、无用户声明析构/拷贝/赋值/移动、无虚函数、无纯虚、非 final**；`hash<type_index>` 为空类仿函数（`operator()` 非虚）。6 个公开多态类（functional/error/concurrency）、6 个内部 final 候选（smart_ptr/future）、4 个 C 组真实 P0（tuple/hashtable/allocate_shared/throw_with_nested）均不在 typeindex。
- **范围对照**：`接口属性审查范围.md` §4.2 的 typeindex 项为“无公开多态类 → 记录 N/A 证据”；`docs/1.1.7计划书.md` typeindex 任务行（`N/A` 型，审计 + 证据 + 报告）逐项落实；`docs/铁面测试规范.md` 与 `tests/cxx14/README.md` 约束全部遵守（见 §4）。
- **1.1.6 语义保持**：库头 0 改动（`git diff --stat -- include/cxx14/typeindex` 为空）；1.1.6 的 constexpr/auto/返回类型结论（P0=0、2 TU / 6 TEST、39 `static_assert` 含 1 注释）原样保持；1.1.7 未给非多态/非字面类误加 `virtual`/`override`/`final`/T0 宏。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §4（v1.1.7 版：§4.2 模块映射、§4.3 P0/P1/B/P2、§4.4 内部类 final 候选与 `__is_final`、§4.5 任务编号）；`docs/1.1.7计划书.md`（typeindex 任务行）；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/typeindex.md`；`docs/验证/1.1.6/typeindex.md`（1.1.6 基线）。
- **口径**：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 `final` 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- **环境**：Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++14 TU 另加 `-Wsuggest-override`；C++98 unit 用 `-std=c++98`）。GCC 6.4 仅作仓库源码对照（`third_party/gcc-6.4/`），未实机运行。
- **T0/T1 依赖**（lead 任务 task-161/162 已完成，本任务只读引用，不改共享平台头）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL(_Tp)`；由 `platform.hpp:51` include。**typeindex 头与测试 0 引用该头/宏**；模块无 override/final 站点，T0 宏行为变化对 typeindex 无影响。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（本任务新增负向使用）；`NEG-LINE` 行内诊断命中、措辞无关正则。
- **1.1.6 基线事实**（未改，摘录）：公开头 133 行；`type_index` 存 `const std::type_info*`（非字面类型），全部成员无 `constexpr`、无 `auto`/尾置返回；C++14 档成员带 `CXX14_DETAIL_NOEXCEPT`，C++98 档展开 `throw()`；`before()`/C2 负向 4 条；`tests/cxx14/typeindex/` 2 TU / 6 TEST；`tests/unit/typeindex/` 5 gtest TU + 2 辅助 TU / 37 TEST。

## 2. 审计：多态类 / 内部类 / override / final / 虚析构 / 访问控制 / 异常规范

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头关键词与结构**（`include/cxx14/typeindex/typeindex.hpp`，133 行）：
   - `virtual`=0、`override`=0、`final`=0、`explicit`=0、`constexpr`=0、`auto`=0、`decltype`=0、`throw`=0、`friend`=0、`protected`=0、`public`=0、`CXX14_DETAIL_OVERRIDE`=0、`CXX14_DETAIL_FINAL`=0、`CXX14_DETAIL_IS_FINAL`=0、`__is_final`=0；
   - `class`=1（仅注释 `:59`）、`struct`=4（`:36` 注释 + `:63` `struct type_index` 定义 + `:117` 前置声明 + `:121` `struct hash<type_index>` 特化）、`template`=2（`:117`、`:121`）、`operator`=8（六比较 `operator==/!=/</<=/>/>=` + `hash<type_index>::operator()` + 注释 1）、`private`=1（`:113`）、`noexcept`=2（仅注释 `:37`、`:40`）。
   - 唯一数据成员：`:114` `const ::std::type_info* _M_target;`（private）。
   - 公开成员函数：构造 `:65-66`、六比较 `:68-90`、`hash_code()` `:92-107`、`name()` `:111`（`hash<type_index>::operator()` `:127-128`）；全部非虚、无析构声明、无拷贝/赋值/移动声明。
2. **`-Wsuggest-override` 探针**：`/tmp/cxx14-117-worker8/typeindex/probe_ti.cpp`（仅 `#include <cxx14/typeindex/typeindex.hpp>` + `<typeinfo>`，使用 `type_index` 构造/拷贝/比较/`hash`/`hash_code`），g++ 15.2.0 / clang++ 22.1.2 × `-std=c++98`/`-std=c++14` + 严格档 + `-Wsuggest-override` → **4/4 rc=0、0 告警**；新 TU 严格档 + `-Wsuggest-override` 两编译器 0 告警。
3. **类型特征对拍探针**：`/tmp/cxx14-117-worker8/typeindex/traits_probe.cpp`（`std::` 为 oracle，g++ 15.2.0 严格档编译运行）→ `PROBE-OK (traits parity with std)` rc=0：
   - 双方均 `!is_polymorphic`、`!has_virtual_destructor`、`!is_abstract`、`!is_final`、`is_standard_layout`、`is_trivially_copyable`、`is_trivially_destructible`、`!is_default_constructible`、`is_copy_constructible`、`is_nothrow_copy_constructible`、`is_nothrow_copy_assignable`、`is_nothrow_destructible`；
   - `sizeof(cxx14::type_index) == sizeof(const std::type_info*) == sizeof(std::type_index)`（单指针、无 vptr）；
   - `cxx14::hash<type_index>` 与 `std::hash<type_index>` 均 `!is_polymorphic`、`!has_virtual_destructor`、`!is_final`、`is_empty`、`is_default_constructible`、`is_nothrow_default_constructible`、`is_trivially_copyable`。
4. **`-fno-rtti` / RTTI 边界探针**：
   - 消费探针 `/tmp/cxx14-117-worker8/typeindex/probe_nortti.cpp`（不写 `typeid`，仅 `type_index` 引用 + `name()`/`hash`/比较）：`-fno-rtti` 下 g++/clang++ × c++98/c++14 → **4/4 rc=0、0 stderr**（B3 边界：纯消费可用）；
   - `typeid` 探针 `probe_use_typeid.cpp`（`typeid(int)`）：`-fno-rtti` 下两编译器 × 两标准档 → **4/4 rc=1**；g++ 报 `error: cannot use 'typeid' with '-fno-rtti'`、clang++ 报 `error: use of typeid requires -frtti` → 确认 B3 构造受限，A16 互操作仍与宿主一致。
5. **类层次/虚析构/纯虚/override/final/访问控制逐项**：无基类（无 `: public/private/protected` 继承表）、无虚函数/纯虚、无虚析构、无用户内容析构、无 `override`/`final` 标注、无 `friend`、无 `protected`；唯一数据成员 private；无内部类（`hash<type_index>` 是公开特化而非内部实现类，亦非 final、非多态）。
6. **回归**：库头 0 改动；既有 `tests/cxx14/typeindex/` 2 TU（spec 3 TEST + return_type 3 TEST）与 `tests/unit/typeindex/` 5 目标/37 TEST 全 PASS（两编译器严格档 0 告警，见 §7）。

### 2.2 逐项结论表

| 审计项（范围 §4.3） | 结论 | 证据 |
|---|---|---|
| 公开多态类虚析构缺失/非虚 | **N/A（无多态类）** | `type_index`/`hash<type_index>` `!has_virtual_destructor`、`!is_polymorphic`；头内 `virtual`=0、`~` 声明=0 |
| 纯虚函数未实现 | **N/A** | 无虚函数、无基类；`!is_abstract` |
| 覆盖签名/返回型/异常规范 | **N/A** | `override`=0；无基类虚函数可覆盖；`operator==` 等为自由等价成员，无继承 |
| `override` 标注未生效/缺失 | **N/A** | 头与测试目录 `override`=0；`-Wsuggest-override` 探针 4/4 0 告警；T0 `CXX14_DETAIL_OVERRIDE` 0 引用 |
| 用户 `final` 类型触发库头硬错误 | **PASS** | 新 TU `plain_final final`、`poly_leaf final : poly_base`、`derived_index final : type_index`、`derived_hash final : hash<type_index>` 构造/比较/哈希/容器键全部通过；`is_final` 对拍 std |
| `final` 标注缺失/误标（公开类不应 final） | **PASS** | `!is_final<type_index>`、`!is_final<hash<type_index>>`；标准 [type.index] 无 final；`is_final` 属 C 类不提供（`cxx14.md` #21） |
| `CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98 | **N/A（0 引用）** | 不引用 T0 宏/头；C++98 unit 37 TEST 全 PASS；C++14 严格档全 PASS |
| `__is_final`/`CXX14_DETAIL_IS_FINAL` 使用 | **N/A（0 引用）** | 模块头与测试 0 引用；`is_final` 维持 C 类（type_traits 归属） |
| 访问控制（private/protected 成员、friend、公开基类） | **PASS** | `_M_target` private（`:113-114`）；无 friend/protected/public 基类；新负向 `neg_typeindex_private_member_not_accessible.cpp` 编译失败；派生类只能经公开成员访问 |
| 内部类 final 候选（范围 §4.4） | **N/A（无内部类）** | 头内仅 `type_index` 与 `hash<type_index>` 特化，均非内部类；无 `detail/` 头；`CXX14_DETAIL_IS_FINAL` 0 引用 |
| RTTI 差异/`-fno-rtti` 构造 | **B3 沿用 + 复核探针** | `-fno-rtti` 消费 4/4 rc=0；`typeid` 4/4 报错；A16 动态类型/名称/相等对拍宿主；用户 final 多态类 RTTI 经宿主正常 |
| 异常规范（虚析构 `noexcept`、覆盖异常规范） | **N/A（无虚函数/析构）** | 成员带 `CXX14_DETAIL_NOEXCEPT`（1.1.5 已审）；`noexcept` 仅注释；新 TU 断言 `is_nothrow_copy_constructible/copy_assignable/destructible` |
| C++98/严格档回归 | **PASS** | 库头 0 改动；unit 5 目标 37 TEST C++98 严格档通过；cxx14 3 TU C++14 严格档通过 |
| C 类（明确不提供） | **C1/C2 不变** | `before()`、`operator<<` 负向 2 条维持（1.1.5 既有）；新 TU 不假定存在 |
| D 类（内部/名义） | **D1/D2 不变** | `raw_name()`、默认构造负向 2 条维持；新 TU `static_assert(!is_default_constructible)` |

## 3. P0 判定与修复

- **P0 = 0**，未修改任何库头（`git diff --stat -- include/cxx14/typeindex` 为空）。
- 反向证据（证明“确实没有多态/虚析构/覆盖/final 站点”而非漏审）：
  1. 关键词 grep：`virtual`=0、`override`=0、`final`=0、`throw`=0、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`=0、`__is_final`=0；
  2. 结构不变量：`!is_polymorphic`、`!has_virtual_destructor`、`!is_abstract`、`!is_final`、`is_standard_layout`、`sizeof == sizeof(const type_info*)`（无 vptr）经 `static_assert` 与新 TU TEST 双锁；
  3. 新负向 `neg_typeindex_not_polymorphic.cpp`：`dynamic_cast<void *>(&value)` 在 C++14 下必须编译失败（若误加虚函数/多态基类则变合法、负向转红）；
  4. `-Wsuggest-override` 4/4 0 告警（无隐藏覆盖点）；
  5. 用户 `final` 类型/派生类/切片/hash 全通过（证明 `final` 不触发库头硬错误）。

## 4. 测试变更

- **新增正测**：`tests/cxx14/typeindex/typeindex_cxx14_virtual_final_test.cpp`（344 行 / 4 TEST / 48 `static_assert` / 42 `EXPECT_*` / 12 `CONTRACT:` 标记，含纯语言 constexpr 自检与 `std::` oracle；只 include 公开聚合头 + 标准头 + gtest；无 usings/detail/宏分档）：
  - `TypeIndexCxx14VirtualFinal.PublicClassesAreNonPolymorphicAndNonFinal`：`type_index`/`hash<type_index>` 非多态、无虚析构、非抽象、非 final、标准布局、无 vptr、单指针宽度；对照 `std::type_index`/`std::hash` 同值；
  - `...RttiWorksForFinalAndPolymorphicUserTypes`：`plain_final final`、`poly_leaf final : poly_base` 的 `typeid`/动态类型/`==`/`name()` 与宿主一致；
  - `...OrderingNameAndHashMatchHostForFinalTypes`：六比较/`hash_code`/`name`/`hash<type_index>` 与 `std::type_index` 对拍；
  - `...HashAndAccessControlStayUsableForDerivedTypes`：`derived_index final : type_index`、`derived_hash final : hash<type_index>` 可比较/可哈希/可作为容器键，仅经公开成员访问 `_M_target`（封装边界）。
- **新增负向（2 条，C++14）**：
  - `tests/negative/typeindex/neg_typeindex_not_polymorphic.cpp`（24 行）：`NEG-STD: c++14`、`NEG-EXPECT: not polymorphic`、`(void)dynamic_cast<void *>(&value); // NEG-LINE`；
  - `tests/negative/typeindex/neg_typeindex_private_member_not_accessible.cpp`（24 行）：`NEG-STD: c++14`、`NEG-EXPECT: is private|private within this context|private member`、`const std::type_info *raw = value._M_target; // NEG-LINE`。
- **既有测试未改动**：`tests/cxx14/typeindex/` 2 TU（spec 3 TEST + return_type 3 TEST）、`tests/unit/typeindex/` 5 gtest TU + 2 辅助 TU / 37 TEST、既有 4 条负向均保持原样并重跑通过。
- **许可头**：3 个新文件使用仓库既有标准头（`Copyright (C) 2026 yxl` + `GPL-3.0-or-later WITH GCC-exception-3.1` + 原创声明），`check_license_headers.py` bad=0。
- **测试数量（同步契约 §0）**：`tests/cxx14/typeindex/` 3 TU / 10 TEST；`tests/negative/typeindex/` 6 条；`tests/unit/typeindex/` 5 个 gtest TU + 2 个辅助 TU / 37 TEST。

## 5. B 类边界与 C 类

- **B1（沿用）**：`type_index` 比较/名称委托宿主 `std::type_info`；只对拍关系与动态类型语义，不锁宿主实现细节（新 TU 以 `std::type_index` 为 oracle）。
- **B2（沿用）**：`hash_code()` 数值不承诺；只对拍相等/稳定/与 `hash<type_index>` 一致（1.1.6 已锁）。
- **B3（沿用 + 1.1.7 复核）**：`-fno-rtti` 下构造受限 —— g++/clang++ 对静态/动态 `typeid` 均报错（本次实测 4/4 rc=1：g++ `cannot use 'typeid' with '-fno-rtti'`、clang++ `use of typeid requires -frtti`）；MSVC `/GR-` 允许静态 `typeid(T)`（未实机复核）；**纯消费 TU（不写 `typeid`）在 `-fno-rtti` 下两编译器 × c++98/c++14 4/4 编译通过**；因此 `-fno-rtti` 是编译档边界而非源码负向，不新增 B 行/负向。
- **C1/C2（不变）**：`before()`、`operator<<` 不提供（1.1.5 负向 2 条维持）。
- **D1/D2（不变）**：`raw_name()`、默认构造不提供（1.1.6 负向 2 条维持）。

## 6. P1/P2 与文档交接

- **P1 = 0**：模块无虚函数/override/final 站点，无 C++98 可近似未做项。
- **P2-1（已做）**：新增 C++14 正/负向证据测试（§4）。
- **P2-2（已做）**：`docs/test-contract/typeindex.md` 更新：§0 测试目录/契约维护/完成状态计数；B3 证据列补 1.1.7 探针；§3 负向清单 4→6 条；§7 清单新增 1.1.7 项并更新 ctest 复核行；文末新增 §8 1.1.7 审查章节。
- **交接**：`docs/验证/1.1.7/` 其它模块报告与 `docs/验证/1.1.7/README.md`（若由 lead/其他 worker 统一生成）可引用本报告；`cxx14.md` 契约中 typeindex 相关计数（cxx14 自有目录/负向总数）由 task-182（umbrella-version）统一维护，本任务不改 `cxx14.md` 与根文档。
- **跨模块风险**：`is_final` 维持 C 类不提供，由 type_traits 契约/负向锁定；typeindex 新 TU 不依赖 `cxx14::is_final`（用 `std::is_final` 对拍）。`std::hash` 参数/返回型差异不比较（1.1.6 既有口径）。

## 7. 验证与证据

环境：g++ 15.2.0、clang++ 22.1.2；独立路径 `/tmp/cxx14-117-worker8/`；`libgtest.a`/`libgtest_main.a` 在 `/tmp/cxx14-117-worker8/gtest/` 自建（`third_party/googletest/src` 源码编译）；未使用共享 `build-1.1.6-lead`/`build-1.1.6`。

| 命令 / 项 | 结果 |
|---|---|
| `bash /tmp/cxx14-117-worker8/run_typeindex.sh g++ gcc`（cxx14 typeindex 3 TU 严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`；unit 5 目标 C++98 严格档） | **SUMMARY gcc total=8 fail=0**：cxx14 return_type 3、spec 3、virtual_final **4**；unit explicit_implicit 6、special_member_access 4、typeindex_const 6、typeindex 15、typeindex_value_category 6 |
| `bash /tmp/cxx14-117-worker8/run_typeindex.sh clang++ clang` | **SUMMARY clang total=8 fail=0**：同 8 目标、同 TEST 数；0 告警 |
| `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++ --gate` | **6 项，FAIL 0**（4 既有 C++98 + 2 新 C++14 均 PASS） |
| `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx clang++ --gate` | **6 项，FAIL 0** |
| `-Wsuggest-override` 探针（`probe_ti.cpp`，g++/clang++ × c++98/c++14） | **4/4 rc=0、0 告警** |
| `-fno-rtti` 消费探针（`probe_nortti.cpp`，2 编译器 × 2 标准档） | **4/4 rc=0、0 stderr** |
| `-fno-rtti` + `typeid` 探针（`probe_use_typeid.cpp`，2 编译器 × 2 标准档） | **4/4 rc=1**（g++ `cannot use 'typeid' with '-fno-rtti'`；clang++ `use of typeid requires -frtti`） |
| traits 对拍探针（`traits_probe.cpp`，g++ 严格档） | **`PROBE-OK (traits parity with std)` rc=0** |
| `python3 tools/check_contract_refs.py --repo . --module typeindex` | **5 项，FAIL 0**（契约 1 文件、A/B 16 行、B 边界 3 行、标记 **91 个/7 文件**） |
| `python3 tools/test_purity.py --repo . --module typeindex --gate` | **16 项，FAIL 0**（扫描 gtest TU 8、辅助 TU 2、负向 6、helper 3） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（0 细粒度/detail include） |
| `python3 tools/check_license_headers.py --repo .` | **bad=0**（3 个新文件标准许可头；修复前 3 bad 已清零） |
| `python3 tools/layer_guard.py --repo . --gate` | **PASS**（违规 0、悬空 0） |
| `python3 tools/platform_guard.py --repo . --gate` | **10 项，FAIL 0** |
| `git diff --check -- docs/test-contract/typeindex.md` | **rc=0**（无空白/冲突标记） |
| `git diff --stat -- include/cxx14/typeindex` | **空**（库文件 0 改动） |
| `git status --porcelain -- <本任务文件>` | `M docs/test-contract/typeindex.md`；`??` 2 条负向 + 1 个 cxx14 TU + `docs/验证/1.1.7/typeindex.md` |

> 说明：本次许可头补齐后已复跑 negatives（两编译器 6/6）、purity、contract refs、includes、license、layer、platform；全套 8/8 为补齐后独立路径重建 gtest 并复跑结果。1.1.5 五机数据与其它模块报告不在本任务复测范围。

## 8. 跨模块风险交接

1. `cxx14.md` 契约中 typeindex 相关计数（`tests/cxx14/typeindex/` 3 TU / 10 TEST、负向 6 条）需由 umbrella-version 任务（task-182）同步进 §0 汇总；本任务只改 `typeindex.md`，未越界改 `cxx14.md`。
2. `is_final` 维持 C 类不提供（type_traits 归属）；若后续版本开启 `cxx14::is_final`，typeindex 的 non-final 断言应改用 `cxx14::is_final` 并更新 `cxx14.md` #21。
3. B3 的 MSVC `/GR-` 行为仍按 1.1.5 口径（静态 `typeid` 可用）沿用，未在 MSVC 实机复核；1.1.7 三机验证时可由 lead 复核。
4. 新负向使用 `NEG-STD: c++14` 属性（T1 已有），不依赖编译器文案；三机 clang/Windows 复跑时若诊断措辞不同，正则并集已覆盖语义。

## 9. 结论

- **P0 = 0**、**P1 = 0**、**P2 = 2（已完成）**；B 类 3 项沿用（B3 复核探针登记）；C/D 各 2 项不变；**库文件 0 改动**。
- 1.1.7 virtual/override/final 审计对 typeindex 的结论是**结构性 N/A（无多态类、无虚析构、无 override/final 站点、无内部类 final 候选）**，已用“关键词 grep + 结构不变量 `static_assert` + `-Wsuggest-override` 探针 + 用户 final/多态 RTTI + 非多态/私有访问负向”五重证据锁定，并新增 C++14 正向 TU 与 2 条负向长期防回归。
- 验证全部在本机独立路径真实执行通过：g++/clang++ 各自 8/8 目标、负向 6/6、门禁全绿（purity 16/16、contract refs 5/5、includes/license/layer/platform PASS）、`git diff --check` rc=0。
- 未 commit、未切分支、未改共享平台头/version/根文档/CMake/tools/其它模块；遗留交接项见 §8。
