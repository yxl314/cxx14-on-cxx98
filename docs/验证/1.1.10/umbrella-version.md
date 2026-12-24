# umbrella/version 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

> 轮次：1.1.10（类型、成员与模板属性复核）；任务：**task-256**（owner: `w118b-5`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver1110/integration`（HEAD `c64f4bf7`，pause snapshot `02d60606`；基线 `b591ff97` 1.1.9 发布源码，T1 文档 `c5450a44`）。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/bits/` 与 `include/c++/6/`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 0、P1 = 0、P2 = 3（新增 C++14/C++98 类型属性用例、5 条负向与宏残留/计数刷新、三块契约增量与报告）**；审计阶段库实现**零改动**（`include/`、`src/`、CMake 无审计 diff；`cxx14.hpp` 54 行未改）；审计完成后按 lead m06461 授权执行 **1.1.10 版本 bump**（`version.hpp` 4 行 + 硬编码断言同步，见 §6/§8；CMake/install 自动抽取无需手改）；`tests/unit/cxx14` 24 主+29 辅/116 → **25 主+29 辅/119 TEST**；`tests/cxx14/` 自有目录 14 主+2 辅/58 → **17 主+3 辅/79 TEST**；负向 16 → **30**；契约 26 行 → **27 行**（A 15/B 3/C 6/D 3），标记 147 个/37 文件 → **173 个/41 文件**；本机 g++ 15.2.0 / clang++ 22.1.2 严格档、负向、独立 CMake/Ninja ctest **64/64** 全过，per-TU **84/84**。

## 0. 结论摘要

- **范围**：`include/cxx14/cxx14.hpp`（54 行，20 include + F7 注释）、`include/cxx14/version.hpp`（51 行，版本宏/函数声明；审计时为 1.1.9，bump 后为 1.1.10）、`src/libs.cpp`（67 行，`smart_ptr_module_version` 与 29 个占位符定义）；伞头聚合面（17 模块公开类型、模板默认实参/显式实参/显式实例化/聚合边界）与全库宏残留面。`include/cxx14/detail/platform/**` 只读审计，不改。
- **P0 = 0（证伪尝试未发现库缺陷）**：版本宏/版本函数单一事实源、函数类型/链接、20 组公开类型 trait 对拍、默认/显式模板实参与 8 类模板显式实例化、跨 TU 链接与聚合边界均正确或差异全部归既有模块 B 边界；未发现可修实现缺陷。
- **P1 = 0**：无新增 P1；`CXX14_PP_NARG*` 公开便利宏（B-6）、宏纪律/文档口径（B-8）、平台限制（B-1/B-7）沿用既有登记。
- **P2 = 3**：①新增 C++14 用例 1 个（`umbrella_cxx14_type_member_template_test.cpp` 4 TEST + `_tu2.cpp` 显式实例化）与 C++98 用例 1 个（`umbrella_version_attrs_test.cpp` 3 TEST）；②负向 5 条（`neg_version_*`，均 C++14）与宏残留刷新（513/514，B-8）；③契约 §0/#7/#8/#16/#18/#19/B-8/§2/§4/#27/B-16/B-17/B-18/§8/§15/§16/§17 与本报告。
- **版本 bump（审计后、lead m06461 授权，2026-12-24 15:00 执行）**：`include/cxx14/version.hpp` 4 行（注释 `10109`→`10110`、注释 `"1.1.9"`→`"1.1.10"`、`CXX14_VERSION_PATCH` `9`→`10`、`CXX14_VERSION_STRING` `"1.1.9"`→`"1.1.10"`）；同步 `umbrella_macro_test.cpp:122`、`hunt_r1_c9_01_test.cpp:73`（`EXPECT_EQ(9,…)`→`10`）、`umbrella_version_attrs_test.cpp`（`"1.1.10"`/`ATLEAST(1,1,10)`/`10110`）、`umbrella_cxx14_type_member_template_test.cpp:126` 下界 gate；`src/libs.cpp` 经宏自动输出 `"1.1.10"`；CMake/install 自动抽取 `1.1.10`（无需手改）；bump 不增删宏（仍 513/514），不改变测试计数/标记（173/41）。
- **类型/成员/模板审计结论**：版本宏 8 个均为全局预处理宏（`int`/`bool`/`const char[N]`，不是 `cxx14` 成员）；`smart_ptr_module_version` 为 `const char* (*)()` 自由函数、返回只读串、零参、未 `noexcept`；20 组公开类型 trait 对拍差异仅 5 类（`duration`/`atomic` 平凡性、`unique_ptr`/`thread` 移动、`map` 标准布局、clang 上 `unique_ptr` 标准布局）且均归既有模块 B；默认/显式模板实参与显式实例化、聚合初始化、成员模板行为与公开头声明一致；`is_final`/`_t` 别名/`is_aggregate` 等维持 C/D 类不提供。
- **测试**：`tests/unit/cxx14` **25 主 TU + 29 辅 TU / 119 TEST**（+1 主 TU / +3 TEST）；`tests/cxx14/` 全量快照 **158** 个 `*_test.cpp`（14:36 实测）；本模块自有目录 `cxx14 3/13 + umbrella 1 主+1 辅/4`（合并 cstddef 6 主+1 辅/29、cstdint 7 主+1 辅/33 = 17 主+3 辅/79 TEST）；负向 **30**；新增 7 个 `// CONTRACT: cxx14:27` 标记（cxx14 4 + unit 3；新增总标记 26 个/4 文件 → 173 个/41 文件）。
- **验证**：严格档两编译器 per-TU **84/84**（25 unit 主 TU + 17 C++14 主 TU，含辅助 TU 与 `src/libs.cpp`）；负向 **30/30** PASS（g++/clang++）；契约对账 5/5 PASS；纯度 16/16 PASS；`check_test_includes.py --repo .` PASS（1638 条 include/21 头）；独立 CMake/Ninja `ctest -L 'cxx14_module_(cxx14|cstddef|cstdint|error)'` **64/64 PASS**；LTO `-flto -Wodr` 4/4；宏残留 513/514；license bad=0；`git diff --check` rc=0。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §7（1.1.10 专章：类型、成员与模板属性；P 级定义与写域）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/cxx14.md`。1.1.10 不重做 1.1.8/1.1.9 既有审计域（除直接回归），本轮只读复核 + 补类型/成员/模板属性测试与负向。
- **基线**：HEAD `c64f4bf7`（docs: 1.1.10 暂停快照与复工入口）；`b591ff97` 为 1.1.9 发布源码；1.1.9 结论 P0=1（B 方案修复 `exception_ops` 分发与 Win32 `static inline`）/P1=0/P2=4，相关 B-15 与负向 16 条在 1.1.10 保持。
- **写域**：`include/cxx14/{cxx14,version}.hpp`、`include/cxx14/detail/platform/**`、`src/**`、`tests/unit/cxx14/**`、`tests/negative/cxx14/**`、`docs/test-contract/cxx14.md`、`docs/验证/1.1.10/umbrella-version.md`；协作：cstdint（w118b-1，共享 `tests/cxx14/cstdint/**`、`tests/unit/cxx14/cstdint*` 与契约）、container（`detail/container/adaptor_ctor_pass.hpp` 的 guard 计数）。按 lead m05998 口径：先做只读审计 + 测试/报告，**共享契约等 cstdint 报告 §6 落盘后一次合入 cstddef+cstdint+umbrella/version 三块增量**；前缀 `umbrella_`/`version_`/`neg_umbrella_*`/`neg_version_*`。本轮未 commit、未切分支、未 push、未修改共享平台头与其它模块文件。
- **基准口径**：GCC 6.4 为唯一统一参考（`bits/stl_tempbuf.h`、`bits/stl_algo.h`、`include/c++/6/functional` 等）；宿主 std（libstdc++ 15 / libc++ 对照）仅用于标准强制可观察语义；实现定义项（布局/大小、`is_standard_layout`/平凡性等）锁 GCC 6.4 或登记 B。
- **基线测试**（改动前）：`tests/unit/cxx14` 24 主+29 辅/116 TEST；`tests/cxx14/` 全量 134 个 `*_test.cpp`；负向 16；契约 251 行（A14/B3/C6/D3=26 行）、标记 147 个/37 文件；1.1.9 基线验证 per-TU 76/76、ctest 60/60、负向 16/16。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 方法与原始证据（全部本机真实执行；探针与日志位于 `/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/` 与 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b-5/verify/`，不入库）

1. **版本头与聚合头结构**：`cxx14.hpp` 54 行 = 20 个模块 include（version→cstddef→cstdint→type_traits→move→variadic→atomic→error→tuple→utility→functional→bitset→typeindex→chrono→concurrency→iterator→container→smart_ptr→memory→algorithm）+ F7 宏纪律注释；`version.hpp` 51 行 = 1.1.9 版本三元组（`CXX14_VERSION_MAJOR/MINOR/PATCH`=1/1/9）、`CXX14_VERSION_ENCODE`、`CXX14_VERSION`=10109、`CXX14_VERSION_STRING`="1.1.9"（注释亦写 "1.1.9"）、`CXX14_VERSION_ATLEAST` 3 参函数式宏、`const char *smart_ptr_module_version();` 声明；`src/libs.cpp` 定义该函数（返回 `"cxx14::smart_ptr " CXX14_VERSION_STRING " (pure C++98, ported from GCC 6.4 libstdc++)"`）与 `placeholders::_1.._29` 29 个 const 实体。`CMakeLists.txt` 无版本号；`include/`/`src/` 内 "1.1.9" 仅出现在 `version.hpp:19` 注释与 `:37` 宏定义（单一事实源）。
2. **宏残留复测**（`-E -dM` 差集 + `include/cxx14/**` 内 `#define` 名过滤，方法同 B-8）：空 TU vs `#include <cxx14/cxx14.hpp>`：g++ 15.2.0 c++98 **513**、c++14 513；clang++ 22.1.2 c++98 **514**、c++14 514（差在 `CXX14_TT_*` 43 vs 42）；相对 1.1.9 基线 512/513 **仅 +1** `CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP`（`include/cxx14/detail/container/adaptor_ctor_pass.hpp` 的非 detail include guard，container 1.1.10）。版本宏 8 个：`CXX14_VERSION`/`_ATLEAST`/`_ENCODE`/`_HPP`/`_MAJOR`/`_MINOR`/`_PATCH`/`_STRING`；非库残留均为宿主头宏（`ADJ_*` 等，差集总数 3964）。
3. **版本函数/宏语义探针** `p98.cpp`（C++98，含 `<cxx14/version.hpp>` + `<cxx14/cxx14.hpp>`）：`bad=0`、`ver=cxx14::smart_ptr 1.1.9 (pure C++98, ported from GCC 6.4 libstdc++)`（g++/clang++ 一致）；`p_umbrella.cpp`：20 行（ver=10109，16 个代表类型 + `i64`，20 行全输出、`fail=0`，两编译器输出逐字节一致）。
4. **公开类型 trait 对拍** `p_traits_cmp.cpp`（20 组 `cxx14::X` vs `std::X`：array/pair/tuple/error_code/bitset/chrono::duration/shared_ptr/unique_ptr/function/vector/map/mutex/thread/type_index/atomic/allocator/exception_ptr/bad_function_call/system_error/bad_weak_ptr；23 项：sizeof、alignof、standard_layout、trivial、trivially_copyable、trivially_destructible、default/copy/move_constructible、copy/move_assignable、empty、polymorphic、final、`__is_aggregate`）：两编译器 20 行全部输出，**差异仅** `duration triv 0/1`、`atomic triv 0/1`、`unique_ptr move 0/1 + mpass 0/1`（clang 另 `unique_ptr sl 1/0`）、`thread move 0/1 + mpass 0/1`、`map sl 1/0`；其余全部相同（归既有模块 B：chrono/atomic/smart_ptr/concurrency/container；不新增）。
5. **模板默认/显式实参探针** `p_umbrella.cpp` 覆盖 `array<int,3>`、`pair<int,long>`、`tuple<int,char>`、`bitset<65>`、`duration<int>`、`shared_ptr<int>`、`unique_ptr<int>`、`function<int(int)>`、`vector<int>`、`map<int,int>`、`mutex`、`thread`、`type_index`、`atomic<int>`、`allocator<int>`、`exception_ptr`、`i64` 的声明/构造/成员调用；`p_inst_main.cpp` + `p_inst_tu2.cpp`（8 个 `extern template` + 8 个显式实例化定义：`array<int,3>`、`bitset<65>`、`pair<int,long>`、`tuple<int,char>`、`chrono::duration<int>`、`shared_ptr<int>`、`unique_ptr<int>`、`function<int(int)>`）：`inst_ok=1`（g++/clang++ 均链接运行成功）。
6. **静态扫描**：`cxx14.hpp`/`version.hpp` 无 `[[...]]`/`__attribute__`/`alignas`/`thread_local`/`static`/`extern`/`inline` 变量/模板/类；`version.hpp` 只有宏与 1 个函数声明；`src/libs.cpp` 只有函数定义与 29 个 `const _Placeholder<N>` 实体；`cxx14.hpp` 只 include（20 行）与注释。全库 `extern "C"` 仅 `abi/itanium.hpp:98`、`:363`（1.1.9 B-15 登记，不变）。

### 2.2 逐项结论（对照 1.1.10 审计维度）

| 维度 | 结论 | 证据 |
|---|---|---|
| 版本宏类型/成员 | 8 个宏均为全局预处理宏、单一定义点：`CXX14_VERSION*` 为 `int` 常量表达式，`_ATLEAST` 为 `bool`，`_STRING` 为 `const char[6]`；不属 `cxx14` 成员（负向 26）；与 `ENCODE` 公式、`ATLEAST` 边界、运行时串一致 | `VersionMacroTypesAndFunctionAttributes`、`VersionFunctionTypeAndMacrosInCxx98`、`neg_version_*` |
| 版本函数型 | `const char* (*)()`；非成员模板、无默认实参、零参；返回只读 `const char*`；**未声明 `noexcept`**；定义于 `src/libs.cpp`，与 `CXX14_VERSION_STRING` 单一事实源；跨 TU 取址唯一（1.1.9 `umbrella_linkage_test` 维持） | `VersionMacroTypesAndFunctionAttributes`、`neg_version_function_*`（4 条） |
| 聚合类型属性 | 15 个代表类型 24 trait 与宿主差异 0 或归既有 B；伞头 include 顺序不影响类型属性（20 include 单 TU）；`exception_ptr`/`error_code`/异常类多态性符合既有口径 | `UmbrellaExposedTypesKeepModuleTypeTraits` + `p_traits_cmp` |
| 模板默认/显式实参 | 参数族与公开头声明一致；默认实参在 C++98/C++14 均可用；`bitset<65>::to_string` 成员模板显式模板实参可用；`array` 非类型参数/聚合初始化可用 | `TemplateDefaultsAndAggregateInitThroughUmbrella`、`TemplateDefaultsAndExplicitArgumentsInCxx98` |
| 显式实例化/2-TU | 8 类模板 `extern template`（主 TU）+ `_tu2` 显式实例化定义 + `src/libs.cpp` 混链，跨 TU 地址唯一、成员调用正常；两编译器 `-flto -Wodr` 0 告警 | `ExplicitInstantiationDefinitionsShareAcrossTUs`、LTO 4/4 |
| 聚合/非聚合边界 | `cxx14::bitset` 等非聚合（负向 `neg_bitset_*` 1.1.8/1.1.9 维持）；`is_aggregate` 属 C++17 标准 trait、不属 `cxx14`；测试不依赖 `__is_aggregate`（仅 scratch 探针用），聚合性边界由负向锁 | 负向 `tests/negative/cxx14/` 既有 + 本报告 §5 |
| 已登记不提供项 | `is_final`（C25）、`_t` 别名、`is_pod`/`is_literal_type`/`is_aggregate`、`byte`、`nullptr_t`、`initializer_list`、`apply`、异常 ABI 原语与 `_1` 顶层等维持既有 C/D 与 B 行 | 1.1.9 契约 §4 / §7 |

## 3. P0 判定与修复

- **P0 = 0，无库修复**。证伪尝试与结论：
  1. 版本宏/函数"单一事实源"：`CXX14_VERSION_STRING` 与三元组、`smart_ptr_module_version` 运行时串、`ENCODE`/`ATLEAST` 边界探针与测试一致；审计时 `version.hpp` 仅 2 处 "1.1.9"（注释 + 宏），未发现多处硬编码漂移；`CMakeLists.txt` 无版本号，`src/libs.cpp` 只引用宏（此处为审计时快照；bump 后为 1.1.10 对应值）。
  2. 函数类型/成员/链接：`const char* (*)()` 取址、const 返回、零参、`noexcept` 探针与负向均按预期；`version.hpp` 无 `inline`/静态/外部变量；占位符 `_1`/`_29` 地址跨 TU 唯一（1.1.9 `umbrella_linkage_test` 3/3 维持）。
  3. 类型属性回归：20 组对拍未发现新差异；5 类差异均归既有 B（`duration`/`atomic` 平凡性、`unique_ptr`/`thread` 移动、`map` 标准布局、clang `unique_ptr` 标准布局）；`std::exception_ptr` 能力口径（1.1.7 C 类）不变。
  4. 模板默认/显式实参与显式实例化：8 类模板跨 TU 混链地址唯一、`-flto -Wodr` 0 告警；`bitset<65>::to_string` 成员模板、`array`/`pair`/`tuple` 聚合初始化未发现缺陷。
  5. 聚合边界/宏纪律：无新公开宏；宏残留仅 +1（container 的非 detail guard，已按 B-8 更新）；未发现版本/属性/TLS/对齐新增消费点（`cxx14.hpp`/`version.hpp` 无属性/对齐/TLS 声明）。
- **未修复项的诚实边界**：审计阶段 `version.hpp` 为 1.1.9（bump 属 lead 统一动作）；审计完成后按 lead m06461 授权执行 1.1.10 bump（仅 `version.hpp` 4 行 + 硬编码断言同步，见 §6/§8），未改 `cxx14.hpp` 或其它库头。
- **既有 P0 维持**：1.1.9 的 `exception_ops` 分发归位与 Win32 `static inline` 修复已合入基线，本轮负向 `neg_umbrella_*` 与 `umbrella_linkage_test` 复跑通过，无回归。

## 4. 测试变更

### 4.1 新增 C++14 用例

- `tests/cxx14/umbrella/umbrella_cxx14_type_member_template_test.cpp`（352 行，4 TEST，4 个 `CONTRACT: cxx14:27`，仅 include `<gtest/gtest.h>` 与 `<cxx14/cxx14.hpp>` + 标准头）：
  1. `VersionMacroTypesAndFunctionAttributes`：宏表达式类型（`int`/`bool`/`const char[N]`、`ENCODE(1,2,3)==10203`、`ATLEAST` 自身/未来主版本）、字符串单一事实源、`smart_ptr_module_version` 函数型/只读返回/零参/非 `noexcept`；
  2. `UmbrellaExposedTypesKeepModuleTypeTraits`：15 个代表类型 24 项标准 trait（与宿主 `std` 对拍；差异项按既有 B 登记、不断言）；
  3. `TemplateDefaultsAndAggregateInitThroughUmbrella`：`array` 非类型参数与聚合初始化、`pair`/`tuple`/`bitset`/`duration`/`shared_ptr`/`unique_ptr`/`function`/`vector`/`map`/`queue`/`priority_queue` 默认实参族、成员模板显式实参；
  4. `ExplicitInstantiationDefinitionsShareAcrossTUs`：8 类模板 `extern template` 与 `_tu2` 显式实例化混链，地址/成员调用/跨 TU 一致。
- `tests/cxx14/umbrella/umbrella_cxx14_type_member_template_test_tu2.cpp`（30 行）：8 个显式实例化定义（`array<int,3>`、`bitset<65>`、`pair<int,long>`、`tuple<int,char>`、`chrono::duration<int>`、`shared_ptr<int>`、`unique_ptr<int>`、`function<int(int)>`）+ 8 个取址函数。

### 4.2 新增 C++98 用例

- `tests/unit/cxx14/umbrella_version_attrs_test.cpp`（216 行，3 TEST，3 个 `CONTRACT: cxx14:27`，C++98 严格档；final3 收口：代表类型精确 trait 矩阵移入 C++14 档，见 §8）：
  1. `VersionFunctionTypeAndMacrosInCxx98`：`CXX14_VERSION_*` 类型/取值/`ENCODE`/`ATLEAST`、`const char* (*)()` 函数型与只读串、逐字符校验 `CXX14_VERSION_STRING` 与运行时返回串（不用 `std::strcmp`，满足 R10）；
  2. `UmbrellaExposedTypesKeepTypeTraitsInCxx98`：旧 C++98 编译器可保证的 cxx14 类型 trait（`trivially_copyable`/`trivially_destructible`/copy constructible/empty/`!polymorphic` 等）与代表类型属性（精确 `standard_layout`/`default_constructible`/`!copy_constructible` 由 C++14 档对拍，见 §8）；
  3. `TemplateDefaultsAndExplicitArgumentsInCxx98`：C++98 下默认模板实参/显式实参/`bitset` 等可用性。

### 4.3 负向用例（均带 `NEG-EXPECT` 措辞无关正则 + `NEG-LINE`；C++14 档带 `NEG-STD: c++14`）

- `neg_version_macro_not_member.cpp`：`&::cxx14::CXX14_VERSION_ATLEAST` 非 `cxx14` 成员（`is not a member|no member named|has not been declared`）；
- `neg_version_function_returns_const_char.cpp`：`char* p = cxx14::smart_ptr_module_version();` 只读返回（`invalid conversion|cannot initialize|cannot convert`）；
- `neg_version_function_takes_no_arguments.cpp`：`fn(1)` 零参无默认实参（`too many arguments|no matching function|cannot convert`）；
- `neg_version_function_not_global.cpp`：`::smart_ptr_module_version()` 非全局（`has not been declared|is not a member|no member named`）；
- `neg_version_function_not_noexcept.cpp`：`static_assert(noexcept(cxx14::smart_ptr_module_version()), ...)` 未声明 `noexcept`（`static assertion failed|static_assert failed|static_assertion<false>`）。
- 试验记录：`neg_version_macro_argument_count.cpp`（宏实参个数）在预处理期失败，被 `run_negative_tests.py` 判 `MISCONFIG`（不产生编译期诊断），已弃用并改为 `noexcept` 负向；其余 9 组草稿（宏做函数/限定名/头文件行定位/`int` 赋值等）因诊断落在 `version.hpp` 内部或过于宽泛未采用。

### 4.4 计数

- `tests/unit/cxx14`：**25 主 TU + 29 辅 TU / 119 TEST**（+1 主 TU / +3 TEST）；`tests/cxx14/` 自有目录：`cxx14 3/13 + umbrella 1 主+1 辅/4` → 与 cstddef（6 主+1 辅/29）、cstdint（7 主+1 辅/33）合计 **17 主+3 辅/79 TEST**（+3 主+1 辅/21 TEST）；全量 `tests/cxx14/` 快照 **158** 个 `*_test.cpp`（14:36 实测）；负向 **30**（16+14）；契约标记新增 26 个/4 文件（cxx14 4 + unit 3 = 7；cstddef 8；cstdint 11）→ **173 个/41 文件**。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **P1 = 0**；**B 新增 B-18**（契约 §7）：umbrella/version 1.1.10 类型/成员/模板属性边界（版本宏全局性/类型、版本函数自由函数/只读/零参/未 `noexcept`、15 类型 trait 与宿主差异归既有 B、模板默认/显式实参与 8 类显式实例化、`is_final`/`_t`/`is_pod`/`is_literal_type`/`is_aggregate` 维持 C/D、`version.hpp` 已 bump 为 1.1.10（PATCH=10/10110/`"1.1.10"`，见 §6/§8）、宏残留 513/514、未实机平台）。
- **B-16/B-17**：由 cstddef（w118b-3）/cstdint（w118b-1）报告登记，本任务只合入契约与计数，不重复登记；B-11/B-13/B-14 维持不变。B-8 刷新为 513/514（+1 adaptor guard；`CXX14_DETAIL_*` 128 不变、非 detail guard 60→61）；B-9/B-15 维持。
- **C 类（维持不提供）**：`is_final`、`_t` 别名（`aligned_storage_t`/`aligned_union_t`）、`byte`、`nullptr_t`、`initializer_list`/`apply`、`CXX14_PP_NARG*` 之外未登记宏、`std::exception_ptr` 能力口径等；**D 类**：`is_pod`/`is_literal_type`/`is_aggregate` 等 C++17/type_traits 判定不属本模块公开面。
- **TLS/对齐/标准属性**：`cxx14.hpp`/`version.hpp` 无 `thread_local`/TLS 载体/对齐/`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点；不新增公开 TLS/属性 API（1.1.8 B-9 维持）；`CXX14_PP_NARG*` 与 `CXX14_STATIC_ASSERT*` 等公开便利宏沿用 B-6。

## 6. P2 与契约/报告同步

- **`docs/test-contract/cxx14.md`**（251 → **314 行**，A 15/B 3/C 6/D 3=27 行）：
  - §0：测试目录计数（unit 25 主+29 辅/119、负向 30、自有 17 主+3 辅/79、快照 158）、契约维护、完成状态、契约/计数更新；新增 **1.1.10 审计与版本 bump 记录**（审计阶段 version 1.1.9；bump 经 lead m06461 授权执行：`CXX14_VERSION_PATCH` 9→10、`CXX14_VERSION` 10109→10110、`CXX14_VERSION_STRING` "1.1.9"→"1.1.10"、`version.hpp:18/19` 注释、`umbrella_macro_test.cpp:122` 与 `hunt_r1_c9_01_test.cpp:73` 的 `EXPECT_EQ(9)`→10、`umbrella_version_attrs_test.cpp` 断言同步、`umbrella_cxx14_type_member_template_test.cpp:126` 下界 gate `ATLEAST(1,1,10)`；宏残留 513/514 仅 +1 adaptor guard，bump 不增宏；API 快照待 lead 重生成）；
  - §1：#7 宏 513/514、#8 版本函数、#16 多 TU 证据追加、#18/#19 追加 1.1.10 类型属性测试与负向、新增 **#27**（类型/成员/模板属性；A；6 条语义点）；
  - §2：多 TU 行追加 1.1.10 显式实例化；全库公开测试行更新为 1.1.10 数字；新增类型/成员/模板属性矩阵行；
  - §4：负向 16→**30**（#17–#30）+ 说明；
  - §7：新增 **B-18**（B-16/B-17 同批合入）；§8：1.1.10 清单；新增 §15（cstddef）、§16（cstdint）、§17（umbrella/version）；标记 147→**173 个/41 文件**。
- **版本 bump 落盘（2026-12-24，lead m06461 授权）**：`include/cxx14/version.hpp`（line 18 注释 `10110`、line 19 注释 `"1.1.10"`、line 27 `PATCH 10`、line 37 `STRING "1.1.10"`）；`tests/unit/cxx14/umbrella_version_attrs_test.cpp`（`sizeof("1" "." "1" "." "10")`、逐字符 `1/./1/./1/0`、`ATLEAST(1,1,10)` 真/`(1,1,11)` 假、`>= 10110`）；`tests/unit/cxx14/umbrella_macro_test.cpp:122` 与 `tests/regression/cxx14/hunt_r1_c9_01_test.cpp:73`（`EXPECT_EQ(10, CXX14_VERSION_PATCH)`）；`tests/cxx14/umbrella/umbrella_cxx14_type_member_template_test.cpp:126` 下界 gate `ATLEAST(1,1,10)`；`umbrella_version_test.cpp`/`umbrella_linkage_test*.cpp` 无硬编码未改；`CMakeLists.txt`/`cmake/cxx14_install.cmake` 无需改。
- **`docs/验证/1.1.10/umbrella-version.md`**：本报告（9 节，真实命令/输出摘要、未执行声明）。
- 与 lead 协调：按 m05998 等 cstdint §6 落盘后一次合入三块增量；cstdint 报告 13:54 落盘后本任务 14:46 合并并复跑契约（5 项 PASS，173/41）；未分两次改共享契约。

## 7. 验证命令与结果（真实执行，2026-12-24）

| 验证项 | 命令（摘要） | 结果 |
|---|---|---|
| 严格档 per-TU | `verify/per_tu.sh`：g++ 15.2.0 / clang++ 22.1.2，`-std=c++98`（unit 主 TU）/`-std=c++14`（C++14 主 TU），`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，每 TU 自动链接辅助 TU 与 `src/libs.cpp` + gtest 静态库，编译并运行 | **84/84**（42 TU × 2 编译器；`verify/per_tu.log`：`PER_TU_TOTAL=84 FAIL=0`；日志含 84 个 `[  PASSED  ]` 行） |
| 版本 bump 严格档验证（bump 后） | g++/clang++ `-std=c++98`/`-std=c++14`：`umbrella_version_attrs_test`（+`src/libs.cpp`）、`umbrella_macro_test`、`umbrella_version_test`、`umbrella_linkage_test`（3 TU）、`hunt_r1_c9_01_test`；C++14：`umbrella_cxx14_type_member_template_test`+`_tu2`；`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include` + gtest 静态库 | 全部编译 rc=0、运行 PASS：`umbrella_version_attrs_test` **3/3**（C++98 与 C++14 两档 ×2 编译器）、`hunt_r1_c9_01_test` **2/2**、`umbrella_macro_test` **4/4**、`umbrella_version_test` **2/2**、`umbrella_linkage_test` **3/3**、`umbrella_cxx14_type_member_template_test` **4/4**；日志 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b-5/version_bump/version_bump_tests.log` |
| CMake 版本自动抽取 | `cmake -S . -B cmake`（既有构建目录重配） | `-- cxx14 版本（源码事实源 include/cxx14/version.hpp）：1.1.10`；`cxx14-config-version.cmake`：`set(PACKAGE_VERSION "1.1.10")`；配置 rc=0（0.9 s），无需手改 |
| 新增 C++14 用例 | 上述脚本（`umbrella_cxx14_type_member_template_test` + `_tu2`） | **4/4** PASS ×2 编译器 |
| 新增 C++98 用例 | 上述脚本（`umbrella_version_attrs_test`） | **3/3** PASS ×2 编译器 |
| LTO/Wodr | g++/clang++ 严格档 + `-flto -Wodr` 编译 3/4 TU 并运行 | **4/4**（uv_g/uv_clang 3 tests，ut_g/ut_clang 4 tests；`verify/lto.log`，0 告警） |
| 负向 | `python3 tools/run_negative_tests.py --repo . --module cxx14 --cxx g++` 与 `--cxx clang++` | **30/30** PASS ×2（`FAIL 0`） |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | 5 项 PASS（**173 标记 / 41 文件**；A/B 行 18、幽灵 0） |
| 纯度 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` | 16 项 PASS（R1–R16 均 0 违规） |
| 测试 include | `python3 tools/check_test_includes.py --repo .` | PASS（**1638** 条 cxx14 include / 21 头 / 0 细粒度） |
| 独立 CMake/Ninja | `cmake -S . -B cmake -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON`；`ninja -C cmake -j2` 64 目标；`ctest --test-dir cmake -L 'cxx14_module_(cxx14\|cstddef\|cstdint\|error)' -j2` | configure rc=0；build rc=0（163 步，0 error/warning）；ctest **64/64** PASS（cxx14 31、cstddef 6、cstdint 7、error 20；0.26 s；`umbrella_ninja.log`/`umbrella_ctest.log`） |
| 宏残留 | `g++/clang++ -std=c++98/c++14 -I include -E -dM` 空 TU vs 伞头 TU 差集，过滤 `include/cxx14/**` 内 `#define` 名（711 个） | g++ **513**、clang++ **514**（c++98/c++14 相同）；版本宏 8；+1 `CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP` |
| license | `tools/check_license_headers.py --repo .` | `total=1310 derived=68 self=1242 bad=0` |
| diff 卫生 | `git diff --check` | rc=0 |
| 探针 | `p98`、`p_umbrella`、`p_traits_cmp`、`p_inst`（g++/clang++） | `bad=0`/`fail=0`/20 行差异仅既有 B/`inst_ok=1` |

## 8. 跨模块风险与遗留

1. **1.1.10 版本 bump（已执行，2026-12-24 15:00，lead m06461 授权）**：`version.hpp` 已更新为 `1.1.10`/`10110`/`"1.1.10"`（PATCH 9→10，4 行）；`umbrella_macro_test.cpp:122`、`hunt_r1_c9_01_test.cpp:73` 断言已改 10；`umbrella_version_attrs_test.cpp` 与 `umbrella_cxx14_type_member_template_test.cpp` 断言/gate 已同步；bump 后严格档复跑全 PASS（§7）；CMake 重配抽取 `1.1.10`。API 快照 `docs/API分析/api-surface/target/version.md:13` 已同步为 `"1.1.10"`（本报告定稿前复验）；集成/tag 相关动作由 lead 统一完成。
2. **`src/libs.cpp` 与 `CXX14_VERSION_STRING` 同步**：bump 只改 `version.hpp` 宏即可使运行时串自动变为 `"1.1.10"`；`p98` 探针验证机制；不需要改 `src/libs.cpp`。
3. **共享契约竞态**：`docs/test-contract/cxx14.md` 同时被 cstddef/cstdint/umbrella 与本任务写；本任务按 lead 指示待 cstdint §6 落盘后一次合并（已合入 cstddef+cstdint+umbrella/version；合并后 5 项 PASS、173/41）。后续若 cstdint/cstddef 更新计数/宏残留，需以本任务 §15/§16 与 B-8 为准再对账；`tests/unit/cxx14` / `tests/negative/cxx14` 文件前缀已隔离（`umbrella_*`/`version_*`/`neg_version_*`/`neg_umbrella_*`），未覆盖他人文件。
4. **其它 worker 未提交改动**：工作树包含 container/iterator/atomic/functional/move/tuple/smart_ptr/utility/error/type_traits 等并发改动（`git status` 37 文件 + 报告）；本任务未改其文件；`detail/container/adaptor_ctor_pass.hpp` 引入的 guard 计入宏残留（B-8）已登记；若其最终命名/归属变化，需同步 B-8 计数。
5. **探针未入库**：`p98`/`p_umbrella`/`p_traits_cmp`/`p_inst`/`probe_*` 位于 scratch；报告引用的 trait 差异与宏计数需复现时可按 §2.1 方法重跑。
6. **独立复核**：1.1.9 的 B 方案改造有 w118b-6 独立复核；本任务为只读审计 + 测试/契约/报告，未单独请求复核（如需可交 lead 安排 cross-review）。
7. **1.1.9 B-15 的 Win32 路径**：Windows 未实机，本任务未改变其结论；`neg_umbrella_*` 与 `umbrella_linkage_test` 复跑通过。
8. **final3 收口修订（C++98 旧编译器 trait 近似去化，`ebea6440`）**：centos6 final2 轮（GCC 4.4.7 / Clang 3.4.2，C++98 严格档）`#143 cxx14_test_unit_cxx14_umbrella_version_attrs_test` 20 项断言失败——旧编译器 C++98 档无精确 `__is_standard_layout`/`__is_trivially_*`/constructible/assignable 内建：`standard_layout`/`trivial` 以 `__is_pod` 近似、2 参 `is_constructible` 回退 `false_type`、copy/assign 回退乐观判真。按「C++98 档只断言旧编译器可保证行为 + 精确矩阵移入 C++14 档」最小修订：`umbrella_version_attrs_test.cpp` 移除 `standard_layout<Bits65/ErrorCode/PairIL/DurationInt/SharedInt/VectorInt>`、`default_constructible<Bits65/ErrorCode/PairIL/DurationInt/SharedInt/UniqueInt/FunctionInt/MapII/Mutex/ExceptionPtr>`、`!copy_constructible<UniqueInt/Mutex/AtomicInt>` 精确断言，保留 `trivially_copyable`/`trivially_destructible`/copyable/empty/`!polymorphic` 等旧编译器可保证断言；TEST 数 3 不变、无 `#if`、无 TEST 删除。精确矩阵覆盖：`tests/cxx14/umbrella/umbrella_cxx14_type_member_template_test.cpp:158-217`（逐条 `static_assert`，与宿主 std 对拍；覆盖全部被移除类型/属性）。库头 0 改动；final3 终验：本机 g++/clang++ 严格档 3/3，centos6 GCC 4.4.7/Clang 3.4.2 全量 **350/350 PASS**（final3 归档 `94a27b07f73c3ede4f7ac4c265a66614`，源码 `ebea6440`；见 `docs/验证/1.1.10-three-machine.md`）。

## 9. 未执行声明与结论

- **未执行（本报告范围）**：① MSVC（x64/x86）/Win32/mingw/macOS/GCC 6.4/4.4–5.4 实机编译运行（仅本机 g++ 15.2.0 / clang++ 22.1.2 x64；centos6 GCC 4.4.7 / Clang 3.4.2 final3 全量 350/350 由 lead 统一组织验证并记录于 `docs/验证/1.1.10-three-machine.md`，见 §8 第 8 项；本报告不重复记录三机结果）；② API 快照重生成（`docs/API分析/api-surface/target/version.md:13` 已由 lead 同步为 `"1.1.10"`，本报告定稿前复验）与 tag 相关动作（由 lead 统一完成）；③ 本机未重跑全量 158 个 `tests/cxx14/` 目标（仅本模块 + cstddef/cstdint/error 子集 64 目标构建/运行；全量由 final3 在 centos6 完成 350/350，见 §8）；④ 未重跑六机矩阵与 `九机验证报告`；⑤ 未改 `docs/README`/根文档/CMake/API 快照；⑥ 未运行 1.1.9 特有的 `platform_guard`/`layer_guard` 全套（本任务除 version.hpp 外无库头改动；1.1.9 基线已过）。
- **结论**：umbrella/version 1.1.10 类型/成员/模板属性审计 **P0=0 / P1=0 / P2=3**，审计阶段无库改动；新增 C++14 4 TEST + C++98 3 TEST + 5 负向，抽检 20 组公开类型 trait 与模板/显式实例化/版本宏函数语义全部通过；契约三块增量（cstddef §15、cstdint §16、umbrella/version §17）与 B-16/B-17/B-18 已落盘，负向 30/30、per-TU 84/84、ctest 64/64、LTO 4/4、契约 5 项、纯度 16/16、includes/license 全过。审计后经 lead 授权完成 **1.1.10 版本 bump**（`version.hpp` 4 行 + 硬编码断言同步；bump 后严格档复跑全 PASS、CMake 抽取 `1.1.10`）。未闭环项：**API 快照待 lead 重生成** 与实机平台矩阵（按计划留待三机/九机验收）。
