# type_traits 模块 1.1.9 审查报告（声明 / 链接 / ODR）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.9（声明与链接 / ODR：`static`/`inline`/`friend`/`using`/默认实参/hidden friend/`extern`/匿名命名空间/模板静态成员 `value` 类外定义与 ODR-use/跨 TU 取地址一致/头文件非 inline 强符号） |
| 模块 | type_traits（公开头 1 个 `include/cxx14/type_traits/type_traits.hpp`，5736 行；**库改动 1 处 +17 行**：BUG-TT-017 P1 修复；新增 2-TU ODR 测试 2 组 4 TU、`NEG-STD: c++14` 负向 2 条；更新契约 `docs/test-contract/type_traits.md`；新增本报告；共享平台头只读未改） |
| 任务 | `task-220`（1.1.9 模块队列；owner `w118b-4`） |
| 分支 / 基线提交 | `ver119/integration` @ `a1a2f52a`（起点；共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base` 含 lead/T0/T1 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0**（公开 API 2-TU ODR 探针 16/16 PASS，无公开声明/链接/ODR 缺陷）；**P1 = 1**（已修复：BUG-TT-017 4 个 `cxx14::detail` 内部探针 `value` 缺类外定义；残留边界登记 B39）；**P2 = 2**（①新增 2-TU ODR 正向 2 TU/8 TEST + 2 条 C++14 只读静态成员负向；②契约 §0/§1/§3/§6/§7/§8/§10.1/§14 与本报告同步）；**B 类边界新增 1 项**：§7 #25 / §8 #8（内部探针 `value` 类外定义 / 内部名 ODR 边界）；C/D 行不变（C28 / D6） |
| 测试 | 新增 `tests/cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp`（263 行 / 4 TEST / 9 个 `// CONTRACT:` 标记）+ `type_traits_cxx14_odr_link_test_tu2.cpp`（128 行，辅助 TU）；新增 `tests/unit/type_traits/odr_link_test.cpp`（207 行 / 4 TEST / 14 个 `// CONTRACT:` 标记）+ `odr_link_test_tu2.cpp`（129 行，辅助 TU）；新增 `neg_cxx14_integral_constant_value_read_only.cpp`、`neg_cxx14_aligned_union_alignment_value_read_only.cpp`（均 `NEG-STD: c++14`）；`tests/cxx14/type_traits/` 16→17 TU / 55→59 TEST；`tests/unit/type_traits/` 14+1→15+2 TU / 97→101 TEST；`tests/negative/type_traits/` 55→57 条；`tests/regression/type_traits/` 2 TU / 8 TEST 未改；契约 125→126 行（A 53 / B 39 / C 28 / D 6） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：2-TU 测试严格档 8/8 PASS（`-O2`；g++ 与 clang++）；负向 57/57 PASS（两编译器）；2-TU ODR 探针矩阵（公开 16/16、detail pre 8/8 LINKFAIL → post 8/8 PASS、MSVC 分支强制宏 pre 4/4 LINKFAIL → post 4/4 PASS）；`-m32` 探针（公开 PASS、detail post PASS / pre 6 undefined）；独立 Ninja 构建 + `ctest -R type_traits` **34/34 PASS**；`test_purity` 16 项 0 FAIL；`check_contract_refs` 5 项 PASS（92 A/B 行、205 标记/24 文件）；includes PASS（1404 条/0 detail）；license bad=0（total=1111）；platform_guard 10 项 FAIL 0；layer_guard PASS（162 头/0 违规）；`git diff --check` rc=0 |
| 文件清单 | 修改 `include/cxx14/type_traits/type_traits.hpp`（+17 行，5719→5736）、`docs/test-contract/type_traits.md`（+95/−22 行，573→630 行）；新增 `tests/cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp`、`type_traits_cxx14_odr_link_test_tu2.cpp`、`tests/unit/type_traits/odr_link_test.cpp`、`odr_link_test_tu2.cpp`、2 条 `tests/negative/type_traits/neg_cxx14_*`、本报告；**未改** `include/cxx14/detail/**`（含 `detail/platform/**`）、`tests/CMakeLists.txt`、`tests/regression/type_traits/**`、其它模块写域、根文档、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-119b4/tt/`（`gtest_gcc/`、`gtest_clang/` 自建 gtest 1.8.1 静态库；`probes/` 2-TU ODR 探针；`pre_include/` HEAD 头副本；`out/` 探针产物；`build/` 独立 CMake/Ninja 构建目录；`run/` 严格档运行产物；未使用其它 worker 构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 公开 API 的 2-TU ODR 探针（`true_type`/`false_type`/`integral_constant`/`is_same`/`is_pointer`/`is_convertible`/`rank`/`extent`/`alignment_of`/`aligned_union::alignment_value`）pre/post 修复 16/16 配置 PASS；`type_traits.hpp` 无重复强符号（`nm -C` 仅用户符号）、无默认实参、无 hidden friend、无 `extern`/`inline`/匿名命名空间、无 `using` 公开名泄漏（仅 `:2842` 内部 `using detail::none;`） |
| **P1 / P1-B** | **1**（已修复 + B 登记） | BUG-TT-017：4 个 `cxx14::detail` 内部探针 `value` 仅有类内 `static const bool` 初始化、缺类外定义；直接 odr-use 时 2-TU 链接报 `undefined reference`（预修复 8/8 配置 LINKFAIL，g++/clang++ × c++98/c++14 × `-O0`/`-O2`）。按 BUG-TT-014（`c7709755`）同形补 4 条类外定义（+17 行），post-fix 8/8 PASS；残留边界登记 B39（内部名不属公开面、链接期负向不可表达、MSVC 分支仅强制宏、旧工具链未实机） |
| **P2** | **2** | ①2-TU ODR 正向测试（C++14 1 TU/4 TEST + TU2；C++98 unit 1 TU/4 TEST + TU2）+ 2 条 C++14 只读静态成员负向；②契约计数/行/负向清单/§7 #25/§8 #8/§10.1/§14 与本报告同步 |
| **B 类边界** | 1 项新增（§7 #25、§8 #8） | 内部探针 `value` 类外定义 / 内部名 ODR 边界（详 §5） |
| **C 类（明确不提供）** | 不变 | 28 行；本轮无新增 C 项 |
| **D 类** | 不变 | 6 行；本轮无新增 D 项 |

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §6（1.1.9 专章，含 §6.1 范围、§6.2 审计内容 A–D、§6.3 P 级定义、§6.4 约束与任务划分）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/type_traits.md`（1.1.8 基线 573 行/125 行）。
- **C++14 参照基准**：`third_party/gcc-6.4/`（`include/c++/6/type_traits`、`include/c++/6/bits/`）为唯一实现定义基准；宿主 `std`（libstdc++ 15.2 / libc++ 22）仅作 C++14 标准强制可观察语义补充（C++14 标准模式对拍）。
- **写域**：`include/cxx14/type_traits/**`、`include/cxx14/detail/type_traits/**`、`tests/{unit,regression,cxx14,negative}/type_traits/**`、`docs/test-contract/type_traits.md`、`docs/验证/1.1.9/type_traits.md`。共享平台头 `include/cxx14/detail/platform/**` 只读引用（本轮 0 改动）。T0（task-215，`placeholders` 外部链接）与 T1（task-216，专章/文档）由 lead 推进，本轮未改 `functional/**`、`src/**`、`CMakeLists.txt`、README、根文档。
- **基线状态（开工时）**：分支 `ver119/integration` HEAD `a1a2f52a`；工作区含 lead/T0/T1 未提交改动（`CMakeLists.txt`、`README.md`、`include/cxx14/functional/bind.hpp`、`src/CMakeLists.txt`、`src/libs.cpp`、`接口属性审查范围.md`、`tests/unit/functional/placeholders_odr_test.cpp` + `_tu2.cpp` 等）；`docs/验证/1.1.9/` 仅有 `README.md`（索引，模块报告 0/20）。`type_traits.hpp` 开工时为 HEAD 基线（5719 行，1.1.8 的 BUG-TT-016 修复已合入基线）。
- **基线门禁（开工前）**：`check_contract_refs --module type_traits` → 5 项 PASS（125 行、A/B 91 条、182 标记/22 文件）；`run_negative_tests --module type_traits` → 55/55 PASS（g++、clang++）；`test_purity --module type_traits --gate` → 16/16 PASS。开工时原 `/tmp/cxx14-118b4`、`/tmp/cxx14-119b4` 曾被清理，本轮在 `/tmp/cxx14-119b4/tt/` 重建 gtest 静态库与全部探针。
- **定级口径（§6.3）**：**P0** = 公开 API 的声明/链接/ODR 与 C++14/GCC 6.4 不一致且可观察；模块内修复并补正/负向/2-TU 测试。**P1** = C++98/旧编译器边界、GCC 6.4 与宿主/平台差异、链接期负向不可表达等，登记 B 类；不伪造可选设施。**P2** = 测试/契约/报告同步、计数/行号/残留口径。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

审计基线：`include/cxx14/type_traits/**` 共 4 个文件（`type_traits/type_traits.hpp` 5736 行、`type_traits/detail/variadic_pp_include.hpp` 9 行、`type_traits/CMakeLists.txt`、`detail/type_traits/traits_minimal_include.hpp` 16 行）。`grep`/`nm`/2-TU 探针均以 `/tmp/cxx14-119b4/tt/` 为工作目录；`pre_include/` 为修改前（HEAD `a1a2f52a`）`include/` 副本，用于 pre/post 对照。

1. **声明修饰与可见性扫描**（`type_traits.hpp`）：
   - `grep -nE '\binline\b'` → **0**；`friend` → **0**；`extern`（含 `extern "C"`、`extern template`）→ **0**；`namespace\s*\{`（匿名命名空间）→ **0**；`thread_local`/`__thread` → **0**；默认实参（`= *[0-9A-Za-z_(]` 参数位）→ **0**。
   - `using` 声明 1 处：`:2842` `using detail::none;`（`cxx14` 命名空间内引入内部标记类型 `detail::none`，1.1.4 `aligned_union` 9 元占位实现既有内部契约；非公开名泄漏，不属可观察公开 API；本轮不改）。
   - 显式特化/显式实例化：仅 `aligned_storage` 桶特化（1/2/4/8/16/32/64/128/256）与 `aligned_union`/`common_type` 固定元数偏特化（模板特化，非显式实例化）；无 `extern template`。
   - 公开头 include：`<cstddef>`、`detail/platform/compiler/noexcept_spec.hpp`、`detail/platform/platform.hpp`（两次，条件分支）、`detail/variadic_pp_include.hpp`、`detail/type_traits/traits_minimal_include.hpp`（经 platform）；无系统/平台头直连。
2. **静态数据成员清单与类外定义配对**（`type_traits.hpp`，修复后）：
   - 类内 `static const bool value = ...` 探针类 13 个：`:219 is_pointer_formable`、`:699 pointer_converts_to_voidp`、`:1567 is_function_size_probe`、`:2300 copy_construct_probe`、`:2372 constructible_ref_probe`、`:2456 constructible1_direct_init_expr_impl`、`:2473 is_convertible_implicit_expr_impl`、`:2496 static_cast_expr_probe`、`:2571 is_convertible_probe`、`:2630 is_convertible_prvalue_probe`、`:3183 is_complete_class_probe`、`:4162 assign_probe`、`:4195 assign_rvalue_probe`；对应类外定义 `:223/:705/:1572/:2304/:2376/:2460/:2477/:2500/:2576/:2635/:3187/:4166/:4199` → **13/13 配对**（修复前 9/13；缺 `pointer_converts_to_voidp`/`is_function_size_probe`/`is_convertible_probe`/`is_convertible_prvalue_probe`）。
   - 公开静态成员：`integral_constant<T,V>::value` 类内 `:130` / 类外定义 `:158`（`static constexpr` 在 C++11+ 档，C++98 档 `static const`；1.1.6 修复）；`aligned_union<Len,T1..T8>::alignment_value` 类内 `:5654` / 类外定义 `:5674`（1.1.8 BUG-TT-016 修复）；`_M_size_value` 为 private（`:5643`），不属公开面。`true_type`/`false_type` 为 `integral_constant<bool,true/false>` 别名，无自有成员。
3. **公开 `value` 实体归属链**（代码走查，修复前/后一致）：
   - `is_pointer`（`:1023/:1030` `: integral_constant<bool, ...>`）、`is_same`（`:754` `: integral_constant<bool, minimal::is_same<...>>`）、`is_function`（`:1615/:1620` `: integral_constant<bool, ...>`）、`is_convertible`（`:2981` → `is_convertible_builtin_select` → `:2867-2873` `: integral_constant<bool, ...>` / `:2876` `true_type/false_type`）、`is_constructible` 族（如 `:4536-4543` `construct_impl_1 : integral_constant<bool, __is_constructible(...)>`）、`is_assignable`（`:4107` `: integral_constant<bool, __is_assignable(...)>` / `:4300/:4306` 假分支）、`rank`/`extent`（`:1506-1538` `: integral_constant<::std::size_t, ...>`）、`aligned_union::alignment_value`（自身静态成员，有类外定义）。
   - 结论：公开 A/B trait 的 `value` 实体统一为 `integral_constant<bool|size_t, V>::value` 或 `aligned_union::alignment_value`，**无一 odr-use 内部探针 `value`**（内部探针仅在常量表达式 `sizeof(...)` 与条件编译常量中使用，不构成 odr-use）。
4. **强符号检查**（`nm -C`）：仅含 `#include <cxx14/type_traits/type_traits.hpp>` + `void f(){}` 的 TU（`g++ -std=c++14 -O0 -Iinclude -c`）→ `nm -C` 仅 `0000000000000000 T f()`；头文件无强符号定义，无多重定义风险。
5. **2-TU ODR 探针矩阵**（`/tmp/cxx14-119b4/tt/probes/`，g++ 15.2.0 / clang++ 22.1.2 × c++98/c++14 × `-O0`/`-O2` × `pre_include`/`include`）：
   - **公开 ODR 探针**（`pub_tu1.cpp` + `pub_tu2.cpp` + `pub_main.cpp`；两 TU 取址/绑定 `true_type::value`、`false_type::value`、`integral_constant<int,7>::value`、`is_same<int,int>::value`、`is_pointer<int*>::value`、`alignment_of<double>::value`、`aligned_union<0,char,long double>::alignment_value`、`rank<int[2][3]>::value`、`extent<int[2][3],1>::value` 并比较地址）：**pre 16/16 PASS、post 16/16 PASS**，输出 `pub-odr bad=0`。
   - **detail 探针**（`det_tu1.cpp` + `det_tu2.cpp` + `det_main.cpp`；取址/绑定 `cxx14::detail::is_convertible_probe<int,long>::value`、`is_convertible_prvalue_probe<long,long const&>::value`、`pointer_converts_to_voidp<int*>::value`）：**pre 8/8 LINKFAIL → post 8/8 PASS**（输出 `det=111 bad=0`）。pre-fix 典型诊断（g++ c++14 `-O0`）：
     ```
     det_tu1.cpp:(.text+0xb): undefined reference to `cxx14::detail::is_convertible_probe<int, long>::value'
     det_tu1.cpp:(.text+0x1c): undefined reference to `cxx14::detail::is_convertible_prvalue_probe<long, long const&>::value'
     det_tu1.cpp:(.text+0x2d): undefined reference to `cxx14::detail::pointer_converts_to_voidp<int*>::value'
     ```
     （`det_tu2.cpp` 同 3 条；两 TU 共 6 条未定义引用。）
   - **MSVC 分支探针**（`msvc_tu1/2.cpp` + `msvc_main.cpp`，外部 `-DCXX14_TT_FUNCTION_SIZE_PROBE=1` 强制进入 MSVC 分支；取址 `cxx14::detail::is_function_size_probe<int()>::value`）：**pre 4/4 LINKFAIL → post 4/4 PASS**（输出 `msvc-branch fsp=0 bad=0`；GNU 默认不实例化该分支）。
   - **`-m32`**：`g++ -m32 -std=c++14 -O0` 公开探针 `pub-odr bad=0`；detail post-fix `det=111 bad=0`；detail pre-fix 6 条 `undefined reference`；`g++ -m32 -std=c++98 -O2` 公开探针 `pub-odr bad=0`。
6. **GCC 6.4 对照**：`third_party/gcc-6.4/include/c++/6/type_traits` 的探测实现经 `true_type`/`false_type`/`__bool_constant` 派生与内建（`__is_convertible_helper`、`__is_function` 等；`:1450-1545` 一带），无自有 static `value` 载体，故无同类类外定义缺口；本库 13 个探针类为 C++98 回退实现细节。含 `value` 的类外定义惯例对照：GCC 6.4 `type_traits:84`（`integral_constant` 等）与本库 `:158` 一致；`aligned_union` 见 `type_traits:2105-2106` 与本库 `:5674`（1.1.8 已对齐）。GCC 6.4 无 C++14 之外 1.1.9 相关声明修饰差异。
7. **类型/功能回归**：2-TU 测试与既有 34 个 type_traits 测试目标全绿（§7）；`-std=c++98`/`-std=c++14` 两档均编译运行通过；C++14 的 `std::is_same`/`is_pointer`/`is_convertible`/`rank`/`extent`/`alignment_of` 值对拍在 cxx14 2-TU 测试内完成。

### 2.2 逐项结论（按 §6.2 A–D）

- **A. 声明修饰与可见性**：`static`/`inline`/`friend`/`using`/默认实参 —— 公开面 0 违规；无 hidden friend（`operator`/比较/哈希均无）；`using detail::none;` 为 1.1.4 既有内部契约，只在 `cxx14` 命名空间引入内部占位类型，不进入公开签名/文档面，保持不动（是否收紧由 lead/后续裁决，本轮不改，登记为只读观察）。默认实参 0（无与 GCC 6.4 默认实参差异项）。
- **B. 链接与 ODR**：公开 API 无 `extern`/非 inline 强符号/重复符号；公开静态成员取址/引用/跨 TU 地址一致 **16/16 PASS**；`integral_constant`/`aligned_union::alignment_value` 类外定义存在；内部探针 13/13 配对（修复后）。**BUG-TT-017（P1）**：4 个 detail 探针缺定义 → 已修复。
- **C. 边界登记**：链接期负向不可表达（`run_negative_tests.py` 仅 `-c`）；内部名不属公开面（`tests/` 禁 `cxx14::detail::`，R14）；MSVC 分支仅以 `-DCXX14_TT_FUNCTION_SIZE_PROBE=1` 强制宏验证（未实机）；旧工具链（GCC 4.4–4.9 无表达式 SFINAE 档）未实机；`private` 不假装 `=delete`（既有 C 类边界不变）。→ B39（§7 #25、§8 #8），不伪造可选设施。
- **D. 跨模块**：`variadic/typelist.hpp`、`align/ratio.hpp`、`chrono/chrono.hpp` 只读抽查（见 §8），未改其它模块写域。

## 3. P1 判定与修复

### 3.1 P0 判定 = 0

- 公开 API 的 2-TU ODR 探针在修复**前**即 16/16 PASS；`nm` 无强符号；无默认实参/hidden friend/extern/默认实参差异；`type_traits.hpp` 的 13 个探针类中缺定义的 4 个全部位于 `cxx14::detail`（非公开面），公开 trait 的 `value` 均归 `integral_constant`/`aligned_union::alignment_value`（常量表达式消费，不 odr-use 内部探针）。
- 因此不满足 §6.3 P0 的「公开 API … 可观察」判据 → **P0 = 0**。

### 3.2 P1 = 1：BUG-TT-017（已修复）+ B39 边界

- **缺陷**：`cxx14::detail::pointer_converts_to_voidp`（类内 `:699`，类外定义缺失于修复前）、`is_function_size_probe`（`:1567`，仅 `#if defined(CXX14_TT_FUNCTION_SIZE_PROBE)` MSVC 分支）、`is_convertible_probe`（`:2571`）、`is_convertible_prvalue_probe`（`:2630`）的 `static const bool value` 均无类外定义。对内部名直接 odr-use（取址或绑定 `const&`）时，2-TU 链接在 g++ 15.2.0 / clang++ 22.1.2 × c++98/c++14 × `-O0`/`-O2` **8/8 配置复现** `undefined reference to cxx14::detail::...::value`（`-O0` 与 `-O2` 均复现，与 BUG-TT-016 仅 `-O0` 复现不同）；`is_function_size_probe` 经强制宏 4/4 复现。
- **分类依据**：内部名不属公开契约面（P0 不成立）；缺定义属类外定义/ODR 口径的历史欠账（BUG-TT-014/c7709755 已为另外 9 个探针补过定义，这 4 个被遗漏），且链接期负向不可用负向用例框架表达、MSVC 分支/旧工具链未实机 → 按 §6.3 P1 处理：**模块内补定义修复 + 登记 B39**。
- **修复**：`include/cxx14/type_traits/type_traits.hpp`（+17 行，5719→5736）在对应类定义后补 4 条类外定义（每条含 2 行注释，形状与既有 `is_pointer_formable` 一致；`is_function_size_probe` 定义位于 MSVC 分支 `#if defined(CXX14_TT_FUNCTION_SIZE_PROBE)` 内）：
  - `:703-705` `template <typename P> const bool pointer_converts_to_voidp<P>::value;`
  - `:1569-1572` `template <typename T> const bool is_function_size_probe<T>::value;`
  - `:2573-2576` `template <typename From, typename To> const bool is_convertible_probe<From, To>::value;`
  - `:2632-2635` `template <typename T, typename To> const bool is_convertible_prvalue_probe<T, To>::value;`
- **正确性**：未改任何 `value` 值/类型/可见性、未改公开面、未改平台层；`-std=c++98 -pedantic-errors` 与 `-std=c++14 -pedantic-errors` 均 0 告警；13 个探针类 13/13 配对；`det` 探针 8/8 PASS、MSVC 分支强制宏 4/4 PASS、`-m32` PASS。
- **为何仍登记 P1/B39**：修复只覆盖内部名 odr-use；链接期负向仍不可表达（以 `/tmp` 2-TU pre/post 替代，不伪造负向用例）；MSVC 分支仅源码对照 + 强制宏编译验证（未在 MSVC 实机）；GCC 4.4–4.9 旧工具链 ODR-use 未实机。B 类边界见 §5。

## 4. 测试变更

- **新增 2-TU ODR 测试（C++14 标准模式）**：`tests/cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp`（263 行；4 TEST；9 个 `CONTRACT` 标记：A30/A31/B39、B30/B32/B33、A31/B33、B39；88 处 `EXPECT_*`；对拍 `std::` 常量）+ `type_traits_cxx14_odr_link_test_tu2.cpp`（128 行；辅助 TU，提供地址/引用/读取函数）。`tests/CMakeLists.txt` 按 `<stem>_test_*.cpp` 自动把 TU2 链入同一目标，**不改 CMake**。
- **新增 2-TU ODR 测试（C++98 主交付档）**：`tests/unit/type_traits/odr_link_test.cpp`（207 行；4 TEST；14 个 `CONTRACT` 标记：A30/A31/B39、A05/A27/A50/A51/B30、A31/B32/B33、A30/A31/B30；67 处 `EXPECT_*`）+ `odr_link_test_tu2.cpp`（129 行；辅助 TU）。
- **断言面**：公开静态成员取址非空、两 TU 地址一致（`true_type`/`false_type`/`integral_constant<int,7>`/`alignment_of<double>`/`aligned_union<0,char,long double>::alignment_value`/`is_same<int,int>`/`is_pointer<int*>`/`is_convertible<int,long>`/`rank<int[2][3]>`/`extent<int[2][3],1>`）；`const&` 绑定可链接且两 TU 同址；同值公开 trait 的 `value` 共享 `integral_constant<bool|size_t,V>::value` 实体、异值实体地址互异（`true_type`≠`false_type`、`integral_constant<int,1>`≠`<int,2>`、`rank<int[2][3]>`≠`rank<int[3]>`）；两 TU 读到的静态成员值一致。TUs 只 include 公开聚合头/gtest/本地辅助头，无 `cxx14::detail::` 引用（R14）。
- **新增 C++14 负向（`NEG-STD: c++14`；§3 #56–57）**：`tests/negative/type_traits/neg_cxx14_integral_constant_value_read_only.cpp`（`:19:43` 赋值 `integral_constant<int,1>::value`）、`neg_cxx14_aligned_union_alignment_value_read_only.cpp`（`:19:49` 赋值 `aligned_union<0,int>::alignment_value`）；`NEG-EXPECT: assignment of read-only|cannot assign to variable|read-only variable`。实测：g++ 报 `error: assignment of read-only variable '...'`；clang++ 报 `error: cannot assign to variable 'value' with const-qualified type 'const int'` / `'const ::std::size_t'`，均 PASS。
- **计数变化**：`tests/cxx14/type_traits/` 16→17 TU / 55→59 TEST；`tests/unit/type_traits/` 14+1→15+2 TU / 97→101 TEST；`tests/negative/type_traits/` 55→57 条（C++98 46 + C++14 11）；`tests/regression/type_traits/` 2 TU / 8 TEST 未改；契约 125→126 行（A 53 / B 39 / C 28 / D 6）。

## 5. B 类边界登记（P1/B；已修复 + 边界锁定）

| 边界 | 内容 | 影响接口 | 测试/证据 | 依据 |
|---|---|---|---|---|
| **§7 #25（B39）** | 4 个 `cxx14::detail` 内部探针 `value` 类外定义（BUG-TT-017 已补）；detail 名不属公开契约面（`tests/` 禁引用，R14），直接 odr-use 属链接期行为、负向用例框架不可静态表达（以 `/tmp` 2-TU 探针 pre/post 对照）；公开 `value` 统一归 `integral_constant`/`aligned_union::alignment_value`（公开 2-TU 探针 16/16 PASS，无 P0）；`is_function_size_probe` 仅 MSVC 分支（GNU 不实例化，`-DCXX14_TT_FUNCTION_SIZE_PROBE=1` 强制验证）；旧工具链（GCC 4.4–4.9 无表达式 SFINAE 档）未实机 | `cxx14::detail` 内部探针（非公开） | 公开面 2-TU：`cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp`（4 TEST）+ `unit/type_traits/odr_link_test.cpp`（4 TEST）；内部探针 pre/post 矩阵 8/8 与 4/4；`-m32` 探针 | 实现 `type_traits.hpp:705/:1572/:2576/:2635`；GCC 6.4 无同类内部探针 ODR 缺口（探针经 `true_type`/`false_type`/`__bool_constant` 派生） |
| **§8 #8** | 内部探针 `value` 的直接 odr-use 链接期行为与 MSVC 分支 `is_function_size_probe` 未实机 | — | 同上 | 链接期负向不可表达；MSVC 分支仅强制宏；GCC 4.4–4.9 未实机 |

> 不新增/不伪造可选设施：本轮无新公开属性/TLS/设施；`[[deprecated]]`/`[[carries_dependency]]`/公开 TLS 面维持 1.1.8 登记（§7 #23/#24、B37/B38）。

## 6. P1/P2 与文档交接

- **P1=1（已修复）**：BUG-TT-017，见 §3.2 与契约 §14.2、§10.1 #5。
- **P2=2**：
  - ①测试：2-TU ODR 正向 2 TU/8 TEST、C++14 只读静态成员负向 2 条（§4）。
  - ②文档：`docs/test-contract/type_traits.md` §0（公开头行数 5736、测试计数、契约维护 1.1.9、完成状态、A/B/C/D 计数 126、B 增加 B39）、§1.1 标题（B 39/126 行）、§1 新增 B39 行 + A05/A27/A30/A31/A50/A51/B30/B32/B33 行测试证据补充、§3（57 条 + #56–57）、§6 checklist、§7 #25、§8 #8、§10.1 #5、新增 §14；本报告 `docs/验证/1.1.9/type_traits.md`。
- **未改**：`docs/API分析/17-type_traits.md`（仍 1.1.8 口径 125 行矩阵，未同步 B39；跨模块只读观察，交 lead/API 分析 owner）；`docs/验证/1.1.9/README.md` 索引与根文档由 T1/lead 维护；`src/**`、`include/cxx14/detail/**`、`tests/CMakeLists.txt`。

## 7. 验证命令与结果（真实执行）

所有命令在 `/home/wpx/桌面/tmp/cxx14-111-base` 或 `/tmp/cxx14-119b4/tt` 执行；g++ 15.2.0、clang++ 22.1.2、cmake 4.2.3、ninja；gtest 1.8.1 静态库自建（`/tmp/cxx14-119b4/tt/gtest_gcc|gtest_clang`）。

1. **2-TU ODR 严格档编译/运行**（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest`）：
   - `g++ -std=c++14 ... tests/cxx14/type_traits/type_traits_cxx14_odr_link_test.cpp tests/cxx14/type_traits/type_traits_cxx14_odr_link_test_tu2.cpp -L... -lgtest_main -lgtest` → compile_rc=0，**4/4 PASS**（`[  PASSED  ] 4 tests.`）。
   - `clang++` 同命令 → compile_rc=0，**4/4 PASS**。
   - `g++ -std=c++98 ... tests/unit/type_traits/odr_link_test.cpp tests/unit/type_traits/odr_link_test_tu2.cpp` → compile_rc=0，**4/4 PASS**；`clang++ -std=c++98` → **4/4 PASS**。
2. **负向**：
   - `python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++` → 小结 `57 项，FAIL 0 项`，rc=0。
   - `python3 tools/run_negative_tests.py --repo . --module type_traits --cxx clang++` → 小结 `57 项，FAIL 0 项`，rc=0。
   - 单条诊断实测：`g++ -std=c++14 -Iinclude -c tests/negative/type_traits/neg_cxx14_integral_constant_value_read_only.cpp -o /dev/null` → `error: assignment of read-only variable 'cxx14::integral_constant<int, 1>::value'`（`:19:43`）；clang++ → `error: cannot assign to variable 'value' with const-qualified type 'const int'`；`neg_cxx14_aligned_union_alignment_value_read_only.cpp` 同理（`:19:49`，g++ `assignment of read-only variable 'cxx14::aligned_union<0, int>::alignment_value'`；clang++ `cannot assign to variable 'alignment_value' with const-qualified type 'const ::std::size_t'`）。
3. **契约对账**：`python3 tools/check_contract_refs.py --repo . --module type_traits` → `A/B 接口契约行：92 条；B 边界行：0 条；契约标记：205 个（24 个文件）`；5 项 PASS，FAIL 0，rc=0。
4. **纯净度**：`python3 tools/test_purity.py --repo . --module type_traits --gate` → 16 项 0 FAIL（R1–R16 全 0），rc=0。
5. **独立 CMake/Ninja 构建与 ctest**：`cmake -S . -B /tmp/cxx14-119b4/tt/build -G Ninja -DCMAKE_BUILD_TYPE=Release` → rc=0（新 2-TU 目标自动注册）；构建 34 个 type_traits 目标 → rc=0（0 告警）；`ctest --test-dir /tmp/cxx14-119b4/tt/build -R type_traits` → `100% tests passed, 0 tests failed out of 34`（unit 15 + cxx14 17 + regression 2），rc=0。
6. **ODR 探针矩阵**（§2.1 第 5 项）：公开 pre/post 16/16 PASS；detail pre 8/8 LINKFAIL → post 8/8 PASS；MSVC 分支强制宏 pre 4/4 LINKFAIL → post 4/4 PASS；`-m32` 探针 PASS（detail pre 6 条 undefined）。
7. **其它门禁**（同一工作区快照）：
   - `python3 tools/check_test_includes.py --repo .` → PASS（1404 条 cxx14 include，允许 21 头，0 detail）。
   - `python3 tools/check_license_headers.py --repo .` → `total=1111 derived=68 self=1043 bad=0`。
   - `python3 tools/platform_guard.py --repo . --gate` → 10 项，FAIL 0。
   - `python3 tools/layer_guard.py --repo .` → PASS（头文件 162，违规 0，悬空 0）。
   - `git diff --check` → rc=0；`git diff --stat include/cxx14/type_traits/type_traits.hpp docs/test-contract/type_traits.md` → 2 files changed, 95 insertions(+), 22 deletions(-)（`type_traits.hpp` +17；契约 +95/−22）。
8. **未执行声明**：MSVC/Win32、GCC 6.4、GCC 4.4/5.4、macOS 实机；全量库构建/其它模块 ctest；TSan/多机；仓库内 ctest 为默认 Release 构建（`-O0` 仅 `/tmp` 探针矩阵覆盖，已实测 pre/post）；`-m32` 仅探针（非 gtest 32 位链接）。

## 8. 跨模块风险与遗留

- **`variadic/typelist.hpp`（1.1.9 typelist 任务/cross-module，只读抽查）**：
  - `tuple_size<null_type>` 全特化 `:98` 的 `static const ::std::size_t value = 0;` 无类外定义（C++98 全特化无法在头内定义——逐 TU 重复定义；`:343-351` 已注记为既有 B 边界，1.1.5 修复口径：取址不在 C++98 交付面）。`-O0` 2-TU 探针取址/`const&` 绑定链接失败（4/4 配置，2 条 undefined/TU），与登记一致；非本轮新回归，**未改**（不属本模块写域）。
  - 部分特化 `tuple_size<typelist<H,T>>`（`:103`）、`contains`（`:174/:177/:190`）、`index_of`（`:216/:231`）、`npos`（`:225/:236-237/:247-249`）已有类外定义（`:353-372`）；2-TU 探针（`tuple_size`/`contains`/`index_of`/`npos` 取址 + 跨 TU 地址一致）4/4 配置 PASS。lead 提示的 task-208 候选清单中，除 `tuple_size<null_type>` 外均已由既有类外定义覆盖。
- **`align/ratio.hpp`**：`ratio<N,D>::num/den` 类外定义 `:190-191`/`:418`（部分特化亦有 `:200-201`）；2-TU 探针跨 TU 地址一致 PASS。
- **`chrono/chrono.hpp`**：`__clock_steady_flag<_IsSteady>::is_steady` 类外定义 `:886`（`system_clock : __clock_steady_flag<false>` `:893`、`steady_clock : __clock_steady_flag<true>` `:940`）；`system_clock::is_steady`/`steady_clock::is_steady` 取址/地址一致 2-TU 探针 PASS。
- **`tuple`**：`tuple_size<tuple<int,char,long>>` 继承 `integral_constant<size_t,3>`（`utility.hpp:80`），2-TU 地址一致 PASS。
- **`docs/API分析/17-type_traits.md`**：仍为 1.1.8 口径（125 行矩阵 A53/B38/C28/D6；称 1.1.8 的 B37/B38，无 1.1.9 B39）；`docs/test-contract/type_traits.md` 已更新为 126 行（A53/B39/C28/D6）。跨模块文档口径差，交 lead/API 分析 owner。
- **`type_traits.hpp:2842` `using detail::none;`**：1.1.4 既有内部契约（`cxx14::none`/`cxx14::detail::none` 同型别名供 `aligned_union` 9 元占位）；非公开名泄漏（`docs/contract` 未把它当公开接口；`cxx14` 命名空间内可观察但属内部占位，非本轮 P0/P1；若后续要求收紧需全局评审 `aligned_union` 占位实现，本轮未改）。
- **旧工具链/平台**：GCC 4.4–4.9（无表达式 SFINAE 档，`is_convertible` 回退探针路径）ODR-use 未实机；MSVC `CXX14_TT_FUNCTION_SIZE_PROBE` 分支仅强制宏编译验证（GNU 编译）与源码对照，未在 MSVC 19.51 实机；AppleClang/Win32 未实机。均为既有平台/工具链边界，登记 B39 与 §8 #8，不判缺陷。
- **其它模块候选（只读观察，交对应 owner/lead）**：§6.1 所列 `atomic.hpp:1044` `using namespace detail::atomic_builtin_shim;`（`-DCXX14_HAS_ATOMIC_BUILTINS=0` 时 shim 名泄漏）、`concurrency::thread::id` hidden friend/枚举默认实参等不在本模块写域，本轮未审未改。

## 9. 结论

type_traits 模块在 1.1.9「声明 / 链接 / ODR」审查中：

- 公开 API 的声明修饰、可见性、链接属性与 ODR 面**未发现 P0 缺陷**：无占位符外部链接问题（本模块无占位符）、无重复强符号、无默认实参/hidden friend/`extern`/`inline` 违规、无公开 `using` 名称泄漏；公开 `value` 实体统一归 `integral_constant`/`aligned_union::alignment_value`，2-TU ODR 探针 16/16 配置 PASS。
- 发现并修复 **P1 BUG-TT-017**：4 个 `cxx14::detail` 内部探针 `value` 缺类外定义（与 BUG-TT-014 同类的历史遗漏）；按既有口径补 4 条类外定义（`type_traits.hpp` +17 行，5719→5736），detail 探针 8/8 + MSVC 分支强制宏 4/4 pre-fix LINKFAIL → post-fix PASS，`-m32` PASS，公开面不变。残留边界登记 B39（§7 #25、§8 #8）。
- 测试与文档同步（P2）：新增 C++14 2-TU ODR 测试 1 TU/4 TEST + TU2、C++98 2-TU ODR 测试 1 TU/4 TEST + TU2、2 条 `NEG-STD: c++14` 只读静态成员负向（负向 55→57）；契约 125→126 行（A 53 / B 39 / C 28 / D 6，§14 + B39 行 + 计数/清单/交叉引用同步）；本报告 9 节。
- 回归：`ctest -R type_traits` 34/34 PASS（unit 15 + cxx14 17 + regression 2）；负向 57/57 PASS（g++/clang++）；开放门禁 5 项（purity 16/16、contract refs 5/5、includes/layer/platform/license）全绿；未 commit / 未切分支 / 未 push。
- 范围声明：本轮仅修改 type_traits 写域内文件（`include/cxx14/type_traits/type_traits.hpp`、`docs/test-contract/type_traits.md`）与新增测试/报告；未改 `detail/platform/**`、其它模块、CMake、根文档；跨模块发现（typelist 全特化 B 边界、API 分析文档口径、`using detail::none;`、其它模块候选）已在 §8 登记并报 lead。
