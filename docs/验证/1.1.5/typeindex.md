# typeindex 模块 · 1.1.5 属性审计报告（noexcept / throw() 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报）** |
| 模块 | `include/cxx14/typeindex/typeindex.hpp`；`tests/unit/typeindex/**`、`tests/negative/typeindex/**`、`tests/cxx14/typeindex/**`、本报告 |
| 参考 | C++14 [type.index]（`type_index` 构造、六比较、`hash_code`、`name`、`hash<type_index>` 全部无条件 `noexcept`）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/typeindex:54,58,62,66,70,74,78,82,86,103`；宿主 `std::type_index`/`std::hash`（g++ 13.3.0 `-std=c++14`）；编译器 `g++ 13.3.0` / `clang++ 18.1.3` |
| 结论 | **P0 = 1 类（已修）**：`type_index` 10 个标准无条件 `noexcept` 声明全部缺失（构造/六比较/`hash_code`/`name`/`hash::operator()`），导致 `noexcept(expr)` 与 `is_nothrow_*` 全线误判；修复为 `CXX14_DETAIL_NOEXCEPT`（C++98 展开 `throw()`，C++11+/MSVC 展开 `noexcept`；C++98 函数类型不变，C++14 真实 `noexcept` 与 GCC 6.4/std 一致）。**P1/B = 4 类**（B-1…B-4，登记不改，见 §4）。**P2 = 4 项（已闭环）**：契约/注释/README/新增 C++14 对拍测试。**测试侧零平台/编译器/配置宏、零能力分档、无 `#if`（include guard 除外）、无跳过/放宽**。 |
| 测试 | `tests/unit/typeindex` **5 TEST TU + 2 辅助 TU + 共享头（37 TEST，1,406 行 + 33 行共享头）**、`tests/cxx14/typeindex` **1 TU（3 TEST，292 行，26 `static_assert`，9 成员指针）**、`tests/negative/typeindex` **4/4**；模块 6 个目标（5 unit + 1 cxx14）两编译器全过；平台/能力/配置宏命中 **0** |
| 验证 | `g++ 13.3.0` / `clang++ 18.1.3`：模块 6/6、负向 4/4；集成最终全量 ctest **374/374**（干净严格档）；新铁面门禁 15 项 0 FAIL；`check_test_includes`/`platform_guard`/`layer_guard`/`check_license_headers`/`check_contract_refs` PASS |

## 1. 审计口径与范围

- 判级（`接口属性审查范围.md` §3）：P0 = C++14 无条件 `noexcept` 缺失/错误（`noexcept(expr)`/`is_nothrow_*` 误判、`throw()` 体内可抛、条件 noexcept 错写）；P1/B = 旧编译器能力、载体/ABI/宿主分歧、跨模块归属（登记不伪造）；P2 = 契约/注释/测试/文档同步。
- 声明书写口径（最终态）：库内无条件不抛声明统一写 `CXX14_DETAIL_NOEXCEPT`（`include/cxx14/detail/platform/compiler/noexcept_spec.hpp`；纯 C++98 → `throw()`，C++11+/MSVC≥1900 → `noexcept`）；宏只统一直译拼写，不改变 C++98 函数类型与「不抛承诺 + 违约 terminate」语义，C++14 模式下即真实 `noexcept`。
- 范围：`type_index` 公开声明（构造、六比较、`hash_code`、`name`、`hash<type_index>::operator()`）；`name()`/`hash_code()` 间接调用的 `std::type_info::name/before/raw_name` 属宿主 ABI，不属本库可标范围；跨模块 `_Hash_impl::hash` 登记 B-4。
- 测试分层：C++98 unit/negative 用公开头 + gtest，零 std oracle、零能力/平台宏；C++14 对拍统一在 `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（`noexcept` 表达式与 `std::type_index` 直接对拍；`type_index&&` 等 C++14 专属形态直接编译期/运行期断言）。

## 2. 规范清单与矩阵

| 行 | 声明（`include/cxx14/typeindex/typeindex.hpp`） | C++14 标准 / GCC 6.4 | 修复前 | 修复后 |
|---|---|---|---|---|
| A1 | `type_index(const std::type_info&)`（`:65`） | `noexcept`（GCC `:54`） | 无 | `CXX14_DETAIL_NOEXCEPT` |
| A2 | `operator==(const type_index&) const`（`:69`） | `noexcept`（`:58`） | 无 | 同左 |
| A3 | `operator!=(...) const`（`:73`） | `noexcept`（`:62`） | 无 | 同左 |
| A4 | `operator<(...) const`（`:77`） | `noexcept`（`:66`） | 无 | 同左 |
| A5 | `operator<=(...) const`（`:81`） | `noexcept`（`:70`） | 无 | 同左 |
| A6 | `operator>(...) const`（`:85`） | `noexcept`（`:74`） | 无 | 同左 |
| A7 | `operator>=(...) const`（`:89`） | `noexcept`（`:78`） | 无 | 同左 |
| A8 | `hash_code() const`（`:93`） | `noexcept`（`:82`） | 无 | 同左 |
| A9 | `name() const`（`:110`） | `noexcept`（`:86`） | 无 | 同左 |
| A10 | `hash<type_index>::operator()(const type_index&) const`（`:127`） | `noexcept`（`:103`） | 无 | 同左 |

- 共 **10 处**，行号 `65,69,73,77,81,85,89,93,110,127`；`grep -c CXX14_DETAIL_NOEXCEPT` = 12（含 `:37,:40` 两处文档注释）。
- **修前（base `84acc17ae`）**：10 项全部 `noexcept(...) == false`（std 全 true），`is_nothrow_constructible<type_index, const std::type_info&>`、`is_nothrow_constructible<type_index, type_index&>`、`is_nothrow_assignable<type_index&, const type_index&>` 全为 `false`（std 为 true）；六比较/`hash_code`/`name`/hash functor 运行期不抛但类型系统不可见。
- **修后**：10 项 `noexcept(expr)` 全部 true 且与 std 一致；`type_index` 为字面可析构/无抛构造形态、`is_nothrow_*` 全 true；`hash_code()==hash_code()` 与宿主 `hash_code` 数值关系不锁（B-3/B-4）。
- 函数体非抛核查（对齐 GCC 6.4）：
  - 构造 `_M_target(&__rhs)`：仅取址；六比较委托 `_M_target->before(...)`（宿主纯函数、无抛规范）；`hash_code()` 委托 `_M_target->name()` + 字节循环 + `_Hash_impl::hash`（`functional_hash.hpp:100-126`，无 noexcept 规范，见 B-4）；`name()` 委托 `_M_target->name()`；`hash::operator()` 调 `hash_code()`。均满足「体内不抛 / 依赖不抛」。
  - cxx14 适配：`hash_code()` 统一用 `name()` 字节哈希（不委托宿主 `type_info::hash_code`，C++98 目标无该成员）；该差异见 B-3（数值不跨宿主实现，仅要求同类型同值、跨 TU 一致、容器可用）。

## 3. P0 判定与修复

1. **现象**：`noexcept(std::declval<cxx14::type_index>() == std::declval<const cxx14::type_index&>())` 为 false（std true）；`hash_code`/`name`/构造/赋值 trait 失真；任何依赖 `noexcept` 的 `is_nothrow_*` 与容器优化误判。
2. **根因**：10 个标准无条件 `noexcept` 声明一处未写（C++98 源端口时 `throw()` 规范整体省略）；GCC 6.4 对应 10 处均为 `noexcept`。
3. **修法**：10 处公开声明统一补 `CXX14_DETAIL_NOEXCEPT`；不新增/删除函数、不改函数体、不改签名（C++98 函数类型不变）、不改哈希算法/结果与比较语义。
4. **先红后绿**：修前 `oracle 26 项`（`noexcept` 表达式/trait 观察）13 项 DIFF → 修后 0；`cxx14` 入库测试 3 TEST/26 `static_assert` 全绿；负向 4/4 保持。
5. **影响面**：仅异常规范与 `noexcept`/trait 观察；运行期行为、对象布局、ABI、hash 值、比较顺序 0 变化；调用方按 `noexcept` 做的优化由错误变正确。

## 4. P1 / B 登记（不伪造、不硬错误化）

| 编号 | 形态 | 表现/依据 | 处置 |
|---|---|---|---|
| B-1 | 旧编译器（无 `is_nothrow_*` 内建）`is_nothrow_*` 依赖 `type_traits` 近似路径 | `is_nothrow_constructible`/`is_nothrow_assignable` 对库类型可能保守；GCC 5–12 C++11+ 档由 1.1.5 `type_traits` P0 表达式探针覆盖；纯 C++98/CLASSIC 保守近似（1.1.4 已登记；见 type_traits 报告 B-1/B-4） | 跨模块登记、不改；C++14 模式下内建档精确 |
| B-2 | C++14 专属右值形态 `type_index&&` 经本库 `cxx14::move` 标签载体（不提供 `T&&`） | `type_index(std::move(idx))` 在 C++14 对拍中走 tag→copy/move 路径；`is_nothrow_constructible<type_index, type_index&&>` 依赖 `type_traits`（内建 true）；运行期无抛 | 1.1.4 B-① 沿用；C++14 对拍直接断言构造后原对象不变/身份一致 |
| B-3 | 宿主 ABI / 哈希实现差异：`hash_code()` 值、`name()`、`before` 顺序与 `type_info` 表示由宿主决定；`-fno-rtti` 下 `typeid` 不可用 | 本库 `hash_code` 统一 name 字节哈希（数值不保证等于 libstdc++ `type_info::hash_code()`）；只要求同类型同值、进程内稳定、跨 TU 一致、有序/无序容器可用；`-fno-rtti` 下 `std::type_info` 本身不可构造 | 登记边界；unit `HashCodeAgreesAcrossTUsForSameType` 等只锁关系不锁数值；C++14 测试对拍 `noexcept`/trait 而非数值 |
| B-4 | 跨模块 `functional_hash.hpp` 的 `_Hash_impl::hash`（`:100-126`）无 `noexcept` 规范 | `type_index::hash_code()` 标 `CXX14_DETAIL_NOEXCEPT` 后体内调用无规范函数；当前实现（FNV 循环）不抛，无假阳性；若未来 `_Hash_impl` 抛则 terminate 与标准「hash_code noexcept」语义一致（标准要求不抛） | 归 functional 模块（1.1.4 已登记）；本模块 `type_index` 侧按标准无条件 noexcept，保留 B-4 跨模块登记 |

## 5. P2 与测试整改

- P2-1 契约/注释同步：`include/cxx14/typeindex/typeindex.hpp:37,40` 说明 `CXX14_DETAIL_NOEXCEPT` 映射与 10 处清单；`docs/API分析/13-memory.md` 等契约引用保持（见 §8 未改共享文档）。
- P2-2 单测去旧注释/去 std oracle：`tests/unit/typeindex/typeindex_test.cpp` 删未用 `<algorithm>`；无 std oracle、零平台/编译器/配置宏、无跳过/放宽；`special_member_access_test.cpp` 去 `support/cxx14_trait_exact.hpp` 与 2 条 `CXX14_TT_EXACT_OR` 断言（迁入 `tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp`），其余断言保留纯 C++98。
- P2-3 C++14 对拍测试入库：`tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（292 行、**3 TEST**、26 `static_assert`、9 成员指针）：
  - `TenNoexceptExpressionsMatchStd`：10 个 `noexcept(...)` 表达式逐一与 `std::type_index` 对拍（构造、六比较、`hash_code`、`name`、`std::hash` 风格 functor 调用）；
  - `DerivedNothrowTraitsMatchStd`：`is_nothrow_constructible<type_index, const type_info&>`、`<type_index, type_index&>`、`is_nothrow_assignable` 等与 std 对拍，并核对 9 个成员函数指针（含 noexcept 型别）；
  - `ThrowSpecMemberPointersBindAndCall`：成员指针绑定（六比较、`hash_code`、`name`、hash functor）与运行期调用；纯 C++14 自检（`constexpr` 求和辅助），**零平台/编译器/配置宏、无分档/跳过**（纯 C++14 自检）。
- P2-4 负向测试保持 4/4：`tests/negative/typeindex`（不可自 `type_info` 以外源构造、无默认构造、非 bool 转换、`raw_name` 不可用等），不因补 `noexcept` 放宽。
- 测试同步：unit 37 TEST 不删断言（仅删 1 个未用 include 与旧契约宏引用）；负向 4 条不改语义。

## 6. 验证与证据

- 编译器/环境：`Ubuntu 24.04.5 LTS` aarch64，`g++ 13.3.0`、`clang++ 18.1.3`。
- C++14 对拍：`tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp` 3/3 PASS（g++/clang，`-std=c++14 -pedantic-errors -Wall -Wextra -Werror`，0 告警）。
- C++98：unit/typeindex 37/37（`tests/unit/typeindex/*` 5 TEST TU + `typeindex_test_tu1/tu2` + `typeindex_cross_tu_shared.hpp`）、负向 4/4；严格单头/多 TU 编译探针 4/4。
- 修前→修后：`noexcept`/trait oracle 26 项 13 DIFF → **0**；`noexcept` 表达式 10 项全由 false→true（与 std 一致）；`is_nothrow_*` 3 项 false→true。
- 最终集成：模块 6 目标 6/6、负向 4/4；`g++ 13.3.0` 与 `clang++ 18.1.3` 干净严格档全量 ctest **374/374**。
- 门禁：`tools/test_purity.py --gate` 15 项 0 FAIL（目标目录测试侧 `CXX14_*` 平台/能力/配置宏 0 引用、零跳过/放宽）；`check_test_includes.py` PASS；`platform_guard --gate` PASS；`layer_guard --gate` PASS；`check_license_headers.py` bad=0；`check_contract_refs.py` PASS。
- 变更文件：`include/cxx14/typeindex/typeindex.hpp`（+10 处 `CXX14_DETAIL_NOEXCEPT`，现行号 `65,69,73,77,81,85,89,93,110,127`；总 133 行，`grep -c` 12 含注释 2）；`tests/unit/typeindex/typeindex_test.cpp`（删 `<algorithm>`）；`tests/unit/typeindex/special_member_access_test.cpp`（去 support 与 2 条 `CXX14_TT_EXACT_OR` 门控断言）；`tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（新 292 行 3 TEST）。测试净变化：unit 37 TEST 不变；新增 cxx14 3 TEST；负向 4 不变。

## 7. 跨模块、风险与合并注意

- `type_traits`（1.1.5 P0）：C++98/低档 `is_nothrow_*` 精确性由该模块负责；本模块不重复实现 trait。
- `functional`：B-4 `_Hash_impl::hash` 无规范/跨模块；`type_index::hash_code` 的 `noexcept` 依赖其「实际不抛」，已在 B-4 登记。
- `ABI/宿主`：`name`/`before` 直接委托宿主 `type_info`，跨库/跨标准库版本不保证相同表示（B-3）；`-fno-rtti` 场景为宿主约束。
- 合并注意：10 处 `CXX14_DETAIL_NOEXCEPT` 必须随 `detail/platform/compiler/noexcept_spec.hpp` 一同合入；不可把这些声明改回字面 `throw()`/`noexcept` 造成跨标准模式不一致；不可改 `hash_code()` 算法或比较语义。

## 8. 整改历史（已废止）

- 1.1.5 早期报告中「30 处 `throw()` 口径」「旧编译器 `CXX14_TT_*` 能力宏/档位」「手工 `-DCXX14_TEST_STD_LEVEL`/`-DCXX14_TEST_TT_*` 旗标验证」「五机汇总轮补充/宿主适配轮」「仅断言本库侧/跳过旧能力」「旧行号（130 行/281 行/throw() 行 62…124）」「旧 CTest #328」等过程记录均已废止，不作为结论依据；相关测试实现已删除或改为无条件严格断言。
- 最终口径以正文为准：库内 10 处统一 `CXX14_DETAIL_NOEXCEPT`（C++98 `throw()`、C++11+/MSVC `noexcept`）；C++14 对拍统一 `tests/cxx14/typeindex/`（1 TU/3 TEST/26 `static_assert`/9 成员指针）；C++98 unit 只做公开 API 与关系断言（37 TEST）；测试侧零能力/平台/配置宏、零 `#if`（include guard 除外）、零跳过/放宽；旧 `-D` 旗标与旧能力档模拟命令行不再使用。
