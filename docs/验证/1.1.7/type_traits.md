# type_traits 模块 1.1.7 审查报告（virtual/override/final）

- 模块：type_traits（公开聚合头 `include/cxx14/type_traits/type_traits.hpp`：类型特征、`integral_constant`、`declval`/`nothrow_declval`、`aligned_union` 等；`is_final` 维持 C 类不提供）
- 任务：`task-166`（owner worker-1，1.1.7 审查线程池；顺序 task-166 type_traits → task-176 cstdint → task-179 typeindex）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree）
- 审查日期：2026-12-21
- 工作树基线：1.1.7 启动后 T0/T1（`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`）与其它 worker 模块已有并发改动；本任务仅改/新增下列 7 个文件：
  - `include/cxx14/type_traits/**`：**0 改动**（P0 = 0；`git diff -- include/cxx14/type_traits` 为空）
  - `tests/cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp`（新增，405 行，6 TEST / 57 条 `STRICT_*` + 12 条 `static_assert` / 3 个 `CONTRACT` 标记）
  - `tests/negative/type_traits/neg_cxx14_final_class_inheritance_rejected.cpp`（新增，16 行，`NEG-STD: c++14`）
  - `tests/negative/type_traits/neg_cxx14_override_wrong_signature.cpp`（新增，23 行，`NEG-STD: c++14`）
  - `tests/negative/type_traits/neg_cxx14_override_not_virtual.cpp`（新增，23 行，`NEG-STD: c++14`）
  - `tests/negative/type_traits/neg_cxx14_is_final_not_provided.cpp`（新增，15 行，`NEG-STD: c++14`）
  - `docs/test-contract/type_traits.md`（同步 §0/§1/§3/§7 + 新增 §12；471 → 519 行；+59 / −11）
  - `docs/验证/1.1.7/type_traits.md`（新增，本报告）
- 独立构建/验证目录：`/tmp/cxx14-117-worker1`（未使用共享 `build-1.1.6`；g++ 15.2.0；`-O2 -Wall -Wextra -Werror -pedantic-errors -g`；gtest 1.8.1 以 `-isystem third_party/googletest/include -isystem third_party/googletest` 引入）。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 本模块无公开多态类/虚函数/override 站点/用户类型派生/用户定义析构/final 守卫；`include/cxx14/type_traits/**` 0 改动（`git diff -- include/cxx14/type_traits` 为空） |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；无 B 级降级处理 |
| **P2** | **3** | 新增 C++14 正向 TU + 4 条 `NEG-STD: c++14` 负向；契约 §0/§1/§3/§7/§12 同步；本报告 |
| **B 类边界** | **4 新增（§7 #18–21）** | C++98/C++11 无 final/override 关键字；无内建平台虚 traits 恒 false 近似（B28/B29 既有）；GCC<4.7 `__is_final` 回退 0 仅库内守卫；clang 严格档 `-Wabstract-final-class`/`-Wunnecessary-virtual-specifier` 夹具写法边界 |
| **C 类（明确不提供）** | 1 | `is_final` 维持公开不提供，**C++14 模式亦不提供**（C25）；`__is_final` 仅平台/库内兼容入口（`override_spec.hpp:38-42`、`pre47_compat.hpp:33-34`） |

- **P0 判定依据**：type_traits 公开面只有类型特征/常量/声明，无多态类与虚函数：关键字扫描 `grep -nE '\bvirtual\b|\boverride\b|\bfinal\b' include/cxx14/type_traits/type_traits.hpp` 仅命中注释 `:5657`；`0` 个公开多态类、`0` 个 override 站点、`0` 处用户类型派生、`0` 个用户定义析构、`0` 个 final 守卫（tuple/exception/hashtable_policy/shared_ptr_base 的 final 守卫均不在本模块）。
- **范围对照**：`接口属性审查范围.md` §4.2 type_traits 行（无 virtual 代码；`is_polymorphic`/`is_abstract`/`has_virtual_destructor` 内建精确、无内建近似；`is_final` C 类不提供；`__is_final` 仅内部/兼容入口）与 `docs/1.1.7计划书.md` type_traits 行全部一致；6 个公开多态类（functional/error/concurrency）与 6 个内部 final 候选（smart_ptr/future）均不在本模块。
- **验证概览**：私有构建 `ctest -R 'cxx14_test_(cxx14|unit|regression)_type_traits_'` **31/31 PASS**（cxx14 15 + unit 14 + regression 2）；新 TU 6/6 PASS（g++ 链接与 clang++ 独立链接各 6/6，严格档 0 告警）；负向 **50/50 PASS**（g++；4 条 `NEG-STD: c++14` clang++ 4/4 PASS）；门禁 purity 16/16、contract 5/5（89 A/B 行、168 标记/21 文件）、test_includes/license/platform_guard/layer_guard 全 PASS；`git diff --check` rc=0。未执行：MSVC、GCC 6.4、GCC<4.7 实机、全库 `build-1.1.6`。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（属性族 `virtual`/`override`/`final` 及适用项；§4.2 type_traits 行、§4.5 共享任务拆分）；`docs/1.1.7计划书.md` §1（type_traits 任务行）、§3（T0/T1 前置）、§4（type_traits 审查行）、§5（报告模板）、§6（验收/严格档/负向/C++14 对拍/不写宿主 std 实现定义差异）；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/验证/1.1.6/type_traits.md`。
- 审查口径（沿 brief）：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、覆盖签名/返回型/异常规范错误、`override` 未生效、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档构建、用户 final 触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` 与 `clang++ 22.1.2`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 unit/regression 用 `-std=c++98`，cxx14 用 `-std=c++14`）。GCC 6.4 仅仓库源码 `third_party/gcc-6.4/include/c++/6/type_traits` 对照，未实机。
- T0/T1 依赖（lead 已完成，task-161/162，本任务只读引用）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`（仅 C++14+ 展开；C++98/C++11 为空，B-8 宏口径）与 `CXX14_DETAIL_IS_FINAL(_Tp)`（GCC<4.7 回退 0，否则 `__is_final(_Tp)`）；由 `platform.hpp:51` include。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（缺省 `c++98`）。
- 1.1.6 已发布语义保持：`type_traits.hpp` 0 改动，1.1.6 的 `integral_constant` constexpr/B-3 noexcept 与 `declval` A52 近似均未动；C++98 档行为逐字不变。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚 traits

| 审计项 | 结论 | 证据（`include/cxx14/type_traits/type_traits.hpp` 或命令实测） |
|---|---|---|
| 公开多态类（虚析构/纯虚/覆盖） | **0 个**；无虚函数声明 | `grep -cE '\bvirtual\b'` = 0；关键字 grep 仅注释 `:5657` |
| `override`/`final` 关键字站点 | **0 处**（仅注释中的 trait 名/说明） | `grep -cE '\boverride\b'` = 0；`:5657` 为 `is_final` 说明 |
| 内部 final 候选 / final 守卫 | **0**（无用户类型派生） | `grep -c CXX14_DETAIL_IS_FINAL` = 0；`grep -c __is_final` = 0；base-specifier grep 无命中 |
| 用户定义析构 / 异常规范 | 无；`throw(` 仅注释 `:110`、`:138` | 公开 `declval` `:2131`、`nothrow_declval` `:3713` 与 `integral_constant` 两成员沿用 1.1.6 B-3 `CXX14_TT_CXX11_NOEXCEPT` |
| 虚 traits（A26 / B28 / B29） | 内建精确（`CXX14_TT_CLASSIC`：GCC 4.4+/Clang/MSVC）；无内建恒 false（B28/B29 既有） | `is_polymorphic_impl` `:3274`/`:3289`，`is_abstract_impl` `:3279`/`:3294`，`has_virtual_destructor_impl` `:3284`/`:3299`；公开 `:3306`/`:3311`/`:3316`（先 `remove_cv`） |
| `is_final` | C 类不提供（C25）；**C++14 亦不提供** | 公开符号 `grep` 0；负向 `neg_is_final_not_provided.cpp`（C++98）与 `neg_cxx14_is_final_not_provided.cpp`（C++14） |
| 内部 `__is_final` 统一入口 | 全库使用方（tuple、exception、hashtable_policy、shared_ptr_base）均已走 T0 `CXX14_DETAIL_IS_FINAL`；本模块 0 引用 | `grep -rln CXX14_DETAIL_IS_FINAL include/` 命中 5 文件（4 使用方 + 定义头）；`override_spec.hpp:38-42`；`pre47_compat.hpp:33-34` |
| `-Wsuggest-override` | 本模块库头无虚函数；新 TU 在 g++/clang++ 严格档均 0 告警 | `-Wsuggest-override` 编译新 TU（gtest 以 `-isystem` 引入）rc=0 |
| C++14 对拍 | 57 条 `STRICT_VALUE_EQ`/`STRICT_TYPE_EQ` 全过：final 类/抽象类/非虚析构多态类/空类/联合虚 traits、关系/变换、`override` 签名、noexcept/`declval` | 新 TU 6 TEST 全 PASS |

- **C 类/历史边界未变**：`is_pod`、`is_literal_type`、`is_null_pointer`、`result_of`、`has_trivial_*` 等 1.1.6 既有 C 类/边界项本版未改（1.1.7 属性族不涉及）；`declval` 左值近似（A52 / §7 #16，B）维持并排入 1.2.0。
- **范围外**：`__is_final` 定义本体在平台层（`override_spec.hpp`、`pre47_compat.hpp`），本任务只读引用，未改。

## 3. P0 证据（红→绿 / 负向对照）

**本模块 P0 = 0，无红→绿源码修复**。以下为 C++14 语言边界与负向对照实测（均由新增负向用例在严格档锁定）：

- final 类不可派生：`tests/negative/type_traits/neg_cxx14_final_class_inheritance_rejected.cpp` 以 `struct D : F final {}` 形态触发 g++ `cannot derive from 'final' base` / clang++ `base ... is marked 'final'`（`NEG-EXPECT: cannot derive from .final.|is marked .final.`），两编译器 C++14 均 PASS（编译失败且命中正则）。
- override 缺 const 限定不匹配：`neg_cxx14_override_wrong_signature.cpp`（基类 `virtual int value() const` 派生类 `int value() override`）触发 `marked 'override'` / `does not override` 类错误（g++/clang++ C++14 PASS）。
- override 非虚基类成员：`neg_cxx14_override_not_virtual.cpp`（基类无对应虚函数）触发同样错误（两编译器 PASS）。
- `is_final` 不提供：`neg_cxx14_is_final_not_provided.cpp`（`typedef cxx14::is_final<int> ...`）在 C++14 编译失败（`is not a member|no member named`）；C++98 侧既有 `neg_is_final_not_provided.cpp` 保持 PASS。
- 正向对照：`type_traits_cxx14_virtual_final_test.cpp` 证明合法 `final` 类/`override` 覆盖/协变返回/虚析构/noexcept 覆盖在 C++14 档编译通过并行为正确，`final` 类虚 traits 与 `std` 一致。

## 4. P1 / P1-B

**0 项**。本模块无 C++98 可近似未做的 virtual/override/final 项；1.1.6 遗留 B 项（`declval` 左值近似、C++98 constexpr 等）已登记且本轮未改。

## 5. C 类（明确不提供）与 B 类边界

- C 类：`is_final` 维持不提供（C25），C++14 模式亦不提供；`__is_final` 仅作平台/库内兼容入口（`override_spec.hpp`、`pre47_compat.hpp`），不进入 `cxx14::` 公开面。
- B 类新增登记 4 项（详见 `docs/test-contract/type_traits.md` §7 #18–21）：
  - **#18**：C++98/C++11 无 `final`/`override` 语言关键字 → 正向/负向只在 C++14 档锁定，C++98 档由既有 unit/regression 锁定。
  - **#19**：无内建平台虚 traits 恒 false 近似（B28/B29 既有边界；C++14 模式 GCC 4.4+/Clang/MSVC 精确，对 final 类与 std 同值）。
  - **#20**：GCC<4.7 `__is_final` 回退 0（`pre47_compat.hpp:33-34` / T0 `override_spec.hpp:38-42`）只影响库内 final 守卫；本模块 0 引用、不暴露 `is_final`。
  - **#21**：严格档 clang 22.1.2 对「final 类内新声明 virtual」报 `-Wunnecessary-virtual-specifier`、对「抽象且 final」类报 `-Wabstract-final-class` → 属测试夹具写法边界（基类声明虚函数、final 仅 `override` 覆盖；不构造抽象 final 类），非库缺陷。

## 6. P2：测试与契约/文档

- 新增正向 TU（`tests/cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp`，405 行）：6 TEST / 57 条 `STRICT_VALUE_EQ`/`STRICT_TYPE_EQ` + 12 条 `static_assert`（合计 69 条编译期断言）/ 3 个 `CONTRACT` 标记（`:286-288`，A26/B28/B29）。
  - `FinalClassVirtualTraitsMatchStd`、`OverrideSignaturesAndDispatchWork`、`PolymorphicDispatchThroughBaseAndMemberPointer`、`VirtualDestructorRunsOnPolymorphicDelete`、`NoexceptVirtualOverrideAndHelpers`、`FinalClassTransformAndRelationParity`。
  - 夹具包含 final 多态/抽象/非多态/空类/联合，`override` 全签名对照（返回、参数、const、协变返回、虚析构、noexcept），基类引用/指针/成员函数指针派发，多态删除计数，noexcept 虚覆盖与 `declval`/`integral_constant` 异常规范。
- 新增负向 4 条（`NEG-STD: c++14`）：`neg_cxx14_final_class_inheritance_rejected.cpp`（16 行）、`neg_cxx14_override_wrong_signature.cpp`（23 行）、`neg_cxx14_override_not_virtual.cpp`（23 行）、`neg_cxx14_is_final_not_provided.cpp`（15 行）。
- 契约 `docs/test-contract/type_traits.md`：
  - §0：负向 46 → 50、cxx14 14 TU/41 TEST → 15 TU/47 TEST，补 1.1.7 完成状态与 §12 索引。
  - §1：A26/B28/B29 测试用例列追加新 TU 与 1.1.7 复核说明；C25 边界列补「C++14 模式亦不提供、`__is_final` 仅平台/库内入口」，证据列补 `neg_cxx14_is_final_not_provided.cpp`。
  - §3：标题与结果行 46 → 50 条（50/50 PASS；4 条 `NEG-STD: c++14` clang++ 4/4 复跑）；新增 #44–50（#44–46 补 3 个 1.0.3 公开面收缩既有负向的行；#47–50 为 1.1.7 新增 C++14 负向）。
  - §7：新增 #18–21（见 §5）。
  - §12：新增「1.1.7 virtual/override/final 复核（task-166）」小节（审计口径与结论、P0 修复、正向/负向证据与验证、B 类边界与跨模块事项）。
- `docs/验证/1.1.6/type_traits.md` 为历史快照，未改；`docs/验证/1.1.5/type_traits.md` 未改。

## 7. 验证命令与结果（2026-12-21 实测）

1. **私有构建**（重新 configure 以纳入新 TU；未触碰 `build-1.1.6`）：
   `cmake -S . -B /tmp/cxx14-117-worker1 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS='-O2 -Wall -Wextra -Werror -pedantic-errors -g' -DCXX14_ENABLE_INFRA_TESTS=ON`
   - `ctest --test-dir /tmp/cxx14-117-worker1 -R 'cxx14_test_(cxx14|unit|regression)_type_traits_'` → **100% tests passed, 0 tests failed out of 31**（cxx14 15 + unit 14 + regression 2）。
2. **新 TU clang++ 独立严格档**（g++ 严格档由构建覆盖）：
   `clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -isystem third_party/googletest tests/cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp /tmp/cxx14-117-worker1/tests/libcxx14_gtest_main.a /tmp/cxx14-117-worker1/tests/libcxx14_gtest.a -lpthread -o /tmp/w1_tt_clang` → build rc=0；运行 **6/6 PASS**。
3. **负向**：`python3 tools/run_negative_tests.py --repo . --module type_traits --jobs 2` → **50/50 PASS**（g++）；`--filter neg_cxx14 --cxx clang++` → **4/4 PASS**。
4. **门禁**：
   - `python3 tools/test_purity.py --repo . --module type_traits --gate` → **16 项 0 FAIL**（扫描 31 gtest TU、50 负向、1 辅助 TU、4 helper、86 测试源；其中 C++14 目录 15 TU）。
   - `python3 tools/check_contract_refs.py --repo . --module type_traits` → **5 项 0 FAIL**（89 A/B 接口行、168 契约标记/21 文件）。
   - `python3 tools/check_license_headers.py --repo .` → bad=0；`python3 tools/check_test_includes.py --repo .` → PASS（0 条 detail include）。
   - `python3 tools/platform_guard.py --repo . --gate` → **10 项 0 FAIL**（R7 死宏 PASS；R9 建议级 3 文件 `!defined(_WIN32) || defined(__CYGWIN__)` 非 FAIL）；`python3 tools/layer_guard.py` → PASS（161 头、646 include 边、0 违规、悬空 0）。
   - `git diff --check -- docs/test-contract/type_traits.md` rc=0。
5. **`-Wsuggest-override`**：新 TU 以 g++ 与 clang++ 严格档 + `-Wsuggest-override` 编译均 rc=0（gtest 以 `-isystem` 引入，排除 gtest C++98 头自身告警干扰）。
6. **C++98 档**：未改库头与既有测试；`test_purity` 覆盖现有 C++98 unit/regression 纪律；31/31 中 unit 14 TU/97 TEST 与 regression 2 TU/8 TEST 全绿。

## 8. 跨模块与共享事项

- 共享平台/根文档/CMake/tools/version：**未改**；未发现 type_traits 需要 lead 处理的 P0 共享改动。
- `docs/API分析/17-type_traits.md` 口径漂移（不在本模块写域，报 lead）：`:15`/`:17` 称 C++14 新增 `is_final` 且可与 std 精确对拍、`:28`/`:36` 称 cxx14 9 个 TU（实际 15 个，含本次新增）——与 C25「`is_final` 不提供」及 `tests/cxx14/type_traits/` 现状不符，建议 lead 另派文档同步。
- `platform_guard` R9 建议级命中（`detail/platform/os/win32/*` 3 文件重复复合条件）非 FAIL、非本模块写域，无需处理。
- 内部 `__is_final` 统一走 T0 `CXX14_DETAIL_IS_FINAL` 已由各使用模块完成；本模块无引用，无需迁移。
- 历史报告 `docs/验证/1.1.6/type_traits.md` 未改。

## 9. 未执行项与残余风险

- 未执行：MSVC、GCC 6.4 实机、GCC<4.7 实机（`__is_final` 回退 0 仅源码对照）；全库 `build-1.1.6` 全量构建/ctest（共享构建不触碰；本任务只跑 type_traits 相关 31 项与独立新 TU/负向）。
- `-Wsuggest-override` 仅在新 TU 上验证（本模块库头无虚函数，无其它覆盖点可告警）。
- 严格档 clang 22.1.2 的 `-Wabstract-final-class`/`-Wunnecessary-virtual-specifier` 为夹具写法边界（§5 #21）；本库公开面不提供 final 类/多态类，无用户可见影响。
- 负向运行器仅对 4 条 `NEG-STD: c++14` 用例以 clang++ 复核；其余 46 条仅 g++ 实测（与 1.1.6 既有做法一致）。

## 10. 文件清单

- 源码：无改动（`include/cxx14/type_traits/**` 0 改动）。
- 新增测试：`tests/cxx14/type_traits/type_traits_cxx14_virtual_final_test.cpp`；`tests/negative/type_traits/neg_cxx14_final_class_inheritance_rejected.cpp`、`neg_cxx14_override_wrong_signature.cpp`、`neg_cxx14_override_not_virtual.cpp`、`neg_cxx14_is_final_not_provided.cpp`。
- 文档：`docs/test-contract/type_traits.md`（+59/−11，471 → 519 行）、`docs/验证/1.1.7/type_traits.md`（本报告）。
- 证据目录：`/tmp/cxx14-117-worker1`（构建/ctest/门禁输出）；`/tmp/w1_tt_clang`（clang++ 独立链接产物）。

## 参考

- 契约：`docs/test-contract/type_traits.md` §0/§1/§3/§7/§12。
- 1.1.6 报告：`docs/验证/1.1.6/type_traits.md`。
- 计划/规范/范围：`docs/1.1.7计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`接口属性审查范围.md` §4。
- T0/T1：`include/cxx14/detail/platform/compiler/override_spec.hpp`、`tools/run_negative_tests.py`。
