# umbrella/version 模块 1.1.7 审查报告（virtual / override / final）

- 模块：umbrella-version（公开聚合头 `include/cxx14/cxx14.hpp`、版本头 `include/cxx14/version.hpp`、平台层 `include/cxx14/detail/platform/**` 的宏残留/白名单计数、`__is_final` 兼容入口 `CXX14_DETAIL_IS_FINAL`、`override`/`final` 平台映射的使用面核查）
- 任务：`task-182`（owner worker-8，1.1.7 审查线程池；T0 task-161 `override_spec.hpp`、T1 task-162 `NEG-STD: c++14` 先行落盘，本任务只读复用）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree；未触碰共享写域）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.7 启动后 T0/T1 与其它 worker 模块已有并发改动（error/tuple/container/smart_ptr/functional/concurrency/type_traits/variadic/smart_ptr 等代码、测试与 `docs/验证/1.1.7/` 报告）。本任务仅改/新增下列 **7 个文件**：
  - `docs/test-contract/cxx14.md`（+30 / −23；175 → 182 行）
  - `tests/cxx14/cxx14/umbrella_cxx14_override_final_test.cpp`（新增，425 行，3 TEST / 20 `static_assert` / 54 `EXPECT_*`·`ASSERT_*`）
  - `tests/negative/cxx14/neg_override_bad_function_call_missing_const.cpp`（新增，20 行，`NEG-STD: c++14`）
  - `tests/negative/cxx14/neg_override_system_error_wrong_return.cpp`（新增，20 行，`NEG-STD: c++14`）
  - `tests/negative/cxx14/neg_final_nested_exception_derivation.cpp`（新增，20 行，`NEG-STD: c++14`）
  - `tests/negative/cxx14/neg_is_final_not_exported.cpp`（新增，15 行，`NEG-STD: c++14`）
  - `docs/验证/1.1.7/umbrella-version.md`（新增，本报告）
  - 未修改：`include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp`、`include/cxx14/detail/platform/**`、`tests/unit/cxx14/**`（21 主 TU + 25 辅助 TU 保持不变）、`tests/cxx14/README.md`、`tests/README.md`、`docs/铁面测试规范.md`、`tools/**`、CMake、根文档、`docs/1.1.7计划书.md`、`接口属性审查范围.md`、其它模块文件；`tests/negative/negative_cxx14/` 目录按仓储约定不存在（负向按 `tests/negative/<module>/` 落盘）。
- 独立构建/验证目录：`/tmp/cxx14-117-worker8`（未使用共享 `build-1.1.6`/`build-1.1.7`；gtest 1.8.1 以 `-isystem third_party/googletest/include` 引入、链接 `/tmp/cxx14-117-worker6/gtest/{libgtest.a,libgtest_main.a}`，与其它 worker 独立；宏残留/探针输出在 `/tmp/w8-117`）。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | umbrella-version 无公开多态类、无虚函数/虚析构、无 `override`/`final` 声明，无库头硬错误；1.1.7 的 4 项 C 组 P0 落点（error `throw_with_nested`、tuple `__empty_not_final`、container hashtable EBO、smart_ptr `allocate_shared`）均不在本模块；T0/T1 由 lead 在 task-161/162 先行落地，本任务只读复核 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；无 B 级降级处理 |
| **P2** | **4**（2 项本任务完成、2 项共享文档已闭环） | P2-1 契约 `cxx14.md` 1.1.7 对齐（完成）；P2-2 负向 README/铁面文档核对（已闭环：`tests/README.md:165` 已改指 `tools/README.md` 与 `docs/铁面测试规范.md` §4，不再引用不存在的 `tests/negative/README.md`）；P2-3 `docs/验证/1.1.7/README.md` 目录索引已由 lead 在 20/20 收口时创建；P2-4 计数快照随时间漂移（收尾最终计数见 §0 与 `README.md`，历史快照保留） |
| **B 类边界** | **3 项登记（沿用/更新）** | B-1 C++98/C++11 无 `override`/`final` 关键字，`CXX14_DETAIL_OVERRIDE`/`_FINAL` 展开为空；B-2 GCC<4.7 `CXX14_DETAIL_IS_FINAL(_Tp)` 回退 0；B-3 宏残留白名单 512/513（相对 1.1.6 +4）与 `cxx14.hpp` F7 注释偏差 |
| **C 类（明确不提供）** | 1 | `cxx14::is_final` 维持不提供（C25；`__is_final` 仅经 `CXX14_DETAIL_IS_FINAL` 内部/兼容入口使用，不构成公开 API） |
| **宏残留（#7/B-8）** | **512（g++）/ 513（clang++）** | 相对 1.1.6 基线 508/509 **+4**：`CXX14_DETAIL_OVERRIDE`、`CXX14_DETAIL_FINAL`、`CXX14_DETAIL_IS_FINAL`、`CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP`；分类 `CXX14_DETAIL_*` 128 + 非 detail guard 60 + 公开能力宏 143 + 已登记内部实现宏 126（clang 127）+ B13 定宽整型族 55；未归类 0 |
| **override 站点（本模块）** | 0 | 本模块头无虚函数/覆盖声明；全库 `CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL` 引用 98 处，分布 9 个业务头（concurrency/future、concurrency/mutex、concurrency/thread、detail/container/hashtable_policy、error/exception、error/system_error、functional/function、smart_ptr/shared_ptr_base、tuple/tuple）+ `override_spec.hpp`；`CXX14_DETAIL_IS_FINAL` 落在 4 个 P0 模块（`error/exception.hpp:517`、`detail/container/hashtable_policy.hpp:156`、`smart_ptr/shared_ptr_base.hpp:656`、`tuple/tuple.hpp:884`）；伞头 TU `-Wsuggest-override` 实测 **0 条**（1.1.7 起始 37 条，各模块补齐后收敛） |

- **范围对照**：`接口属性审查范围.md` §4（1.1.7 属性族 `virtual`/`override`/`final`；§4.2 公开多态 6 类均不在 umbrella-version；§4.3 C 组 P0 落点均在其他模块；§4.4 T0 `override_spec.hpp`/`CXX14_DETAIL_IS_FINAL`/T1 `NEG-STD: c++14`/B-8 宏残留预计 +3 左右/`is_final` C 类）、`docs/1.1.7计划书.md` §2–§7（报告模板、严格档、负向 `NEG-STD`、不写宿主 std 实现定义差异、不触碰 version/CHANGELOG/根文档）与 `tests/cxx14/README.md`、`docs/铁面测试规范.md`。本任务职责定位为契约/门禁/宏残留/负向用例与文档对齐（umbrella-version 在计划书 §4 中为轻量模块）。
- **验证概览**：新 cxx14 TU **3/3 PASS**（g++ 与 clang++ 严格档）；本模块自有 `tests/cxx14/` **9 TU / 34 TEST 全 PASS**（收尾含 `umbrella_cxx14_virtual_final_test`；worker 阶段 8 TU/30 TEST）；unit/cxx14 21 主 TU + 25 辅助 TU **106/106 PASS**；regression/cxx14 3 TU **7/7 PASS**（均 g++ 与 clang++ 各一遍）；负向 cxx14 **13/13 PASS**（g++ 与 clang++，含新增 4 条 `NEG-STD: c++14`）；宏残留独立复测 **512/513**；`-Wsuggest-override` 伞头 TU 0 告警；门禁 `test_purity --module cxx14 --gate` 16/16、`check_test_includes` PASS（1268 条 include / 21 头，19:38 快照）、`check_contract_refs --module cxx14` 5/5、`check_license_headers` bad=0（983 条 / derived 68 / self 915）、`layer_guard` PASS（161 头 / 646 include 边 / 0 违规）、`platform_guard` 10/10、`git diff --check` rc=0。全量 `ctest`/覆盖率由 lead 合并后统一跑。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（1.1.7 专章）、`docs/1.1.7计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/cxx14.md`、`docs/验证/1.1.6/umbrella-version.md`、`docs/验证/1.1.7/error.md`（报告格式参照）。
- 审查口径（沿 brief/范围）：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、公开虚函数覆盖签名/返回型/异常规范可观察错误、`override` 未生效（C++14 可观察）、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 final 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：`Linux 7.0.0-31-generic` x86_64，Ubuntu 26.04.1 LTS；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 unit 用 `-std=c++98`，cxx14 用 `-std=c++14`）。GCC 6.4 仅仓库源码对照（`third_party/gcc-6.4/include/c++/6/`），未实机。
- 工作树基线：`HEAD = e282d19b`（1.1.6 已发布后 1.1.7 启动）；`version.hpp` 仍 1.1.5→1.1.6（当前 `1.1.6` / `10106`，lead release 时 bump）。1.1.7 启动时 `include/` 160 头，T0 新增 `override_spec.hpp` 后 **161 头**；`tests/cxx14/` 由 1.1.6 基线 76 TU 增长至 19:36 快照 89 TU、收尾冻结 **96 TU（96 个 ctest 项）**；`tests/negative/cxx14/` 由 8 条增至 19:36 快照 13 条（本任务 +4、协作 B13 cstddef +1，收尾仍 13 条）。上述计数随其它 worker 并发推进增长，最终以 lead 集成实测为准。
- T0/T1 依赖（lead 已完成，task-161/162，本任务只读引用、未改动）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`（44 行；含 `CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`（由 `CXX14_TT_CXX14` 驱动，C++14+ 落成关键字、C++98/C++11 空）、`CXX14_DETAIL_IS_FINAL(_Tp)`（`CXX14_COMPILER_GNU_BEFORE_4007` → 0，其余 `__is_final(_Tp)`）；已由 `platform.hpp` 聚合，`platform_guard` 10/10）；
  - `tools/run_negative_tests.py` 支持 `// NEG-STD: c++14`（缺省 c++98，仅 c++98/c++14，多条/非法 MISCONFIG），`docs/铁面测试规范.md:118`、`tests/README.md:35` 已同步。

## 2. 审计：伞头 / version / 宏残留 / `__is_final` 入口 / override·final 落地

### 2.1 `include/cxx14/cxx14.hpp`（52 行）

- 内容为 20 个公开聚合头 include + F7 宏纪律注释；公开面列尽（20 include、无额外公开声明）。本任务**未修改**。
- 1.1.7 T0 新增的 `CXX14_DETAIL_OVERRIDE`/`FINAL`/`IS_FINAL` 位于 `detail/platform/compiler/override_spec.hpp`，属 `CXX14_DETAIL_*` 内部/适配宏，不进入公开便利宏面；伞头公开能力宏集合未变（`143` 项口径不变）。
- F7 注释「跨头内部宏统一收敛到 `CXX14_DETAIL_` 前缀」与实现仍不符（`CXX14_FUNCTIONAL_*`/`CXX14_TT_*`/属性/内建宏在顶层前缀面）——属 1.1.6 既有 B-8 口径，契约以白名单为准，本任务不扩大改动（改 F7 注释会改公开头注释面，交 lead 决定；本任务未触碰 `cxx14.hpp`）。
- 伞头自足与顺序/宏/导出回归由既有 `tests/unit/cxx14/{selfsuff,umbrella_*}_test.cpp` 与 `tests/regression/cxx14/hunt_r1_c9_01_test.cpp` 覆盖，本任务重跑全绿（§7）。

### 2.2 `include/cxx14/version.hpp`（51 行）

- 当前为 1.1.6 / 10106（开发中口径）：`MAJOR/MINOR/PATCH = 1/1/6`、`CXX14_VERSION_ENCODE = 10106`、`CXX14_VERSION_STRING = "1.1.6"`；1.1.7 release 时由 lead bump 至 1.1.7 / 10107。
- 本任务**未修改** `version.hpp`；按计划书 §3.4 与范围 §4，版本/发布文档由 lead 统一处理。已在契约 §0 版本 bump 必改项中更新为 1.1.7 口径：`version.hpp:18-19` 注释 10106/"1.1.6"、`:27` PATCH 6→7、`:37` STRING "1.1.6"→"1.1.7"；两处硬编码断言 `tests/unit/cxx14/umbrella_macro_test.cpp:122`、`tests/regression/cxx14/hunt_r1_c9_01_test.cpp:73`（现为 `EXPECT_EQ(6, CXX14_VERSION_PATCH)`）；API 快照 `docs/API分析/api-surface/target/version.md`（1.1.6 快照已对齐版本宏与行号，bump 后重生成）。
- 未发现 1.1.7 属性族导致的 version 编码/字符串语义变化；无 P0。

### 2.3 宏残留白名单（#7 / B-8）

- 复测命令：空 TU 与 `#include <cxx14/cxx14.hpp>` TU 的 `g++/clang++ -std=c++98 -Iinclude -E -dM` 差集，按 `#define` 出现在 `include/cxx14/**.hpp` 过滤（`/tmp/w8-117/measure2.py include c++98`，2026-12-21 19:33–19:38 复测）。
- 实测：**g++ 15.2.0 `residue_all=512`（added=3963）；clang++ 22.1.2 `residue_all=513`（added=3938）**；与 1.1.6 基线 508/509 相比 **+4**：
  1. `CXX14_DETAIL_OVERRIDE`（`override_spec.hpp`，C++14 适配宏）
  2. `CXX14_DETAIL_FINAL`（同上）
  3. `CXX14_DETAIL_IS_FINAL`（同上，兼容入口）
  4. `CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP`（新增 detail 头 include guard）
- 分类（与契约 §7 B-8 同口径）：`CXX14_DETAIL_*` **128**（53 内部实现/适配宏 + 75 detail guard；1.1.6 为 124 = 50 + 74）+ 非 detail guard 60 + 公开能力/平台选择宏 143 + 已登记内部实现宏 126（clang 127，差在 `CXX14_TT_*` 43 vs 42；含 `CXX14_FUNCTIONAL_*` 55、`CXX14_TT_*` 42、编译器属性/内建/诊断 29）+ B13 定宽整型族 55 = **512（g++）/ 513（clang）**；未归类 0。
- 范围 §4.4 预计 1.1.7 新宏「+3 左右」，实测 **+4**（多出 1 个 detail 头 include guard，按契约既有归类计入 ① detail guard），已在契约 §1 #7 与 §7 B-8、§2 快照行同步为 512/513，并保留 1.1.6 基线 508/509 与更早历史（502/503、488/489、486）对照。
- 集成冻结后需 lead 按契约 §7 B-8 复测命令重跑并刷新契约/快照（本报告为 19:33–19:38 工作树快照；期间其它 worker 的并发改动未新增顶层宏——若后续新增宏族，须重新归类）。

### 2.4 `__is_final` 兼容入口（`CXX14_DETAIL_IS_FINAL`）与 `override_spec.hpp`

- `override_spec.hpp` 44 行：guard + `CXX14_TT_CXX14` 驱动的 `OVERRIDE`/`FINAL` 映射 + `CXX14_COMPILER_GNU_BEFORE_4007` 回退的 `IS_FINAL`；与 `pre47_compat.hpp:32-35` 的 `__is_final(_Tp) 0` 语义一致，但由共享入口统一提供、不把 `pre47_compat.hpp` 的 `__ATOMIC_*` 宏污染面带进业务头（对齐范围 §4.4）。
- 1.1.7 工作树使用面：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL` 共 98 处引用，分布于 9 个业务头（`concurrency/future.hpp`、`concurrency/mutex.hpp`、`concurrency/thread.hpp`、`detail/container/hashtable_policy.hpp`、`error/exception.hpp`、`error/system_error.hpp`、`functional/function.hpp`、`smart_ptr/shared_ptr_base.hpp`、`tuple/tuple.hpp`）+ `override_spec.hpp` 定义本身；其中 `CXX14_DETAIL_IS_FINAL` 落在 4 个 P0 模块：`error/exception.hpp:517`（`throw_with_nested` 不包装 final）、`detail/container/hashtable_policy.hpp:156`（EBO 排除 final）、`smart_ptr/shared_ptr_base.hpp:656`（`_Sp_ebo_helper`）、`tuple/tuple.hpp:884`（`__empty_not_final`）。均为只读审计证据，P0 修复与测试由对应模块 worker 交付（见 `docs/验证/1.1.7/{error,container,smart_ptr,tuple}.md`）。
- `override` 编译期检查：GCC 探针 `-Wsuggest-override` 在当前伞头 TU（`g++ -std=c++14 -O2 -Wall -Wextra -pedantic-errors -Wsuggest-override -Iinclude -fsyntax-only`）实测 **0 条告警**（1.1.7 起点 37 条/23 源码行，随各模块补 `CXX14_DETAIL_OVERRIDE` 收敛；`-Werror` 版 rc=0）；Clang 无等价探针，以各模块 `tests/cxx14` 的 `override` 派生编译期检查为主。本模块无 override 站点。
- `static_assert`/SFINAE 探针：`is_final` 维持 C 类不提供（见 §5），`__is_final` 仅经内部/兼容宏使用；未发现 `override_spec.hpp` 在 C++98 严格档引入告警或宏泄漏（`platform_guard` 10/10、`layer_guard` 0 违规；C++98 下 `CXX14_DETAIL_OVERRIDE`/`FINAL` 展开空，`IS_FINAL` 走内建/回退）。

## 3. P0 判定与修复

- **P0 = 0**：umbrella-version 无公开多态类/虚函数/虚析构，无 `override`/`final` 声明，无用户 `final` 触发库头硬错误路径；1.1.7 范围 §4 列出的 4 项 C 组 P0（error `throw_with_nested`、tuple `__empty_not_final`、container hashtable EBO、smart_ptr `allocate_shared`）落点均不在本模块。
- T0 `override_spec.hpp`/`CXX14_DETAIL_IS_FINAL` 与 T1 `NEG-STD: c++14` 是 lead 先行完成的**共享前置**（task-161/162），不是 1.1.7 模块审查中的 P0 修复；本任务只读复核其内容、使用面与门禁（§2.4、§7），未修改共享文件。
- 本模块无红→绿探针义务（无 P0 修复）；红→绿证据见 T0/T1 交付记录与 error/tuple/container/smart_ptr 模块报告。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/cxx14/umbrella_cxx14_override_final_test.cpp`（425 行 / 3 TEST / 20 `static_assert` / 54 `EXPECT_*`·`ASSERT_*`）

- 规则合规：只 include `<cxx14/cxx14.hpp>`（公开聚合头）+ `<gtest/gtest.h>` + 标准头；无内部名（`CXX14_DETAIL_*`/`cxx14::detail::`）、无 `#if`/`#pragma`/平台/标准探测宏、无 `using namespace std`、无空测试/跳过；断言直接写在 `TEST` 体内或无条件 helper；C++14 对拍与 C++98 口径分离。
- 3 个 TEST（`tests/cxx14/cxx14/umbrella_cxx14_override_final_test.cpp:198/274/386`）：
  1. `UmbrellaCxx14OverrideFinal.PublicPolymorphicClassesSupportUserOverride`：用户派生类用标准 C++14 `override` 覆写全部 6 个公开多态类——`cxx14::error_category`（`name`/`message`/`default_error_condition`/`equivalent`×2）、`cxx14::system_error`（`what`/`code`）、`cxx14::bad_function_call`（`what`）、`cxx14::bad_weak_ptr`（`what`）、`cxx14::future_error`（`code`，对拍 `future_errc` 值 4 与 "future" 类别名）、`cxx14::nested_exception`（覆写虚析构计数）；经基类指针虚派发、多态删除与 `catch` 验证；`override` 编译即证明签名/返回型/异常规范匹配。负向（错签名/缺 const/错误返回型）由 `tests/negative/cxx14/` 4 条锁定。
  2. `UmbrellaCxx14OverrideFinal.NestedExceptionCopyAndThrowHelpers`：`nested_exception` 复制保留 `nested_ptr()`、空/非空比较用 `cxx14::exception_ptr()`（`cxx14::__exception_ptr::exception_ptr` 与 `std::exception_ptr` 不同型）；`throw_with_nested` 对非 final 异常包装后 `catch(const cxx14::nested_exception&)` 命中、`rethrow_if_nested` 抛回内层异常（`what()=="inner"`）；final 异常原样抛出不被包装（`what()=="final-boom"`）；与宿主 `std::throw_with_nested`/`std::rethrow_if_nested` 同表达式对拍。
  3. `UmbrellaCxx14OverrideFinal.FinalUserTypesInteroperateWithUmbrellaModules`：`final` 用户类型 `umbrella_final_category final : cxx14::error_category`（经基类指针虚派发删除）、`umbrella_final_exception final : std::runtime_error`、`umbrella_final_empty`（进入 `cxx14::tuple` 后 `sizeof > sizeof(int)`，与 `std::tuple` 对拍）、`umbrella_final_hash`/`umbrella_final_equal` 用于 `cxx14::unordered_set<int, Hash, Eq>` 的 final 哈希/相等/分配器组合；边界注释登记 C++98/C++11 宏空展开（B 类）、`is_final` C 类不提供、`__is_final` 非公开 API。
- 不引用内部名；未新增 `CONTRACT:` 标记（新增契约 #21 为 C 类不提供项，由负向 `neg_is_final_not_exported.cpp` 承接；`check_contract_refs --module cxx14` 5/5 PASS，见 §7）。

### 4.2 新增 4 条 C++14 负向用例（`tests/negative/cxx14/`，`NEG-STD: c++14`）

| # | 负向用例 | 错误形态 | `NEG-EXPECT`（语义正则） |
|---|---|---|---|
| 1 | `neg_override_bad_function_call_missing_const.cpp`（20 行） | 用户类继承 `cxx14::bad_function_call`，声明 `const char *what() override`（缺 `const`，不覆盖基类虚函数） | `marked .override.\|does not override\|hides virtual member function` |
| 2 | `neg_override_system_error_wrong_return.cpp`（20 行） | 用户类继承 `cxx14::system_error`，声明 `int what() const noexcept override`（返回型错误） | `conflicting return type\|different return type\|not covariant\|return type.*differ` |
| 3 | `neg_final_nested_exception_derivation.cpp`（20 行） | `struct X final : cxx14::nested_exception {}` 再派生（final 类不可派生） | `cannot derive from .final.\|is marked .final.` |
| 4 | `neg_is_final_not_exported.cpp`（15 行） | `cxx14::is_final<int>::value`（`is_final` C 类不提供） | `is not a member\|no member named\|no template named\|does not name a template type` |

- 4 条均只 include `<cxx14/cxx14.hpp>`，仅 1 个 `NEG-LINE` + 1 个 `NEG-EXPECT`，无内部名、无按编译器分档；与协作 B13 的 `tests/negative/cxx14/neg_cstddef_max_align_t_not_polymorphic.cpp`（`NEG-STD: c++14`）共同构成 1.1.7 新增 5 条。`tests/negative/cxx14/` 合计由 8 → **13 条**。
- 既有负向未删除、未弱化（1.1.6 的 8 条原样保留并重跑）。

### 4.3 既有测试重跑（未改动，仅回归证据）

- `tests/cxx14/` 本模块自有目录：worker 19:30 快照 8 TU / 30 TEST，收尾 lead 全量 **9 TU / 34 TEST**（新增 `umbrella_cxx14_virtual_final_test` 4 TEST；双编译器各一遍）：`cxx14` 2 TU/7 TEST（`umbrella_cxx14_constexpr_test` 4 + `umbrella_cxx14_override_final_test` 3）、`cstdint` 4 TU/14 TEST、`cstddef` 3 TU/13 TEST（含协作 B13 的 `cstddef_cxx14_virtual_final_test`）；全量 `tests/cxx14/` 19:36 快照 89 TU，收尾冻结 **96 TU（96 个 ctest 项）**（1.1.6 基线 76 + 1.1.7 新增 20 个模块 TU，由 lead 全量构建覆盖）。
- `tests/unit/cxx14/`：21 主 TU + 25 辅助 TU / **106 TEST** 全部 PASS（g++ 与 clang++，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests`）。
- `tests/regression/cxx14/`：3 TU / **7 TEST** 全部 PASS（含 `hunt_r1_c9_01_test` 宏白名单回归、`hunt_ex_b13_test`、`regression_infra_smoke_test`）。
- `tests/negative/cxx14/`：**13/13 PASS**（g++ 与 clang++，`tools/run_negative_tests.py --module cxx14 --gate`）。
- 全量 `ctest`、覆盖率门禁、三机严格验证由 lead 合并后执行；本报告不含其它 worker 并发新增用例的结果。

### 4.4 探针与原始输出（`/tmp/w8-117`、`/tmp/cxx14-117-worker8`，不入库）

- `/tmp/w8-117/measure2.py`（宏残留复测脚本）、`/tmp/w8-117/res2_g++.txt`（g++ 残留清单 511 行非空 = 512 项含空行差异）、`/tmp/w8-117/probe_poly.cpp`（6 公开多态类 override/final 编译探针）、`/tmp/cxx14-117-worker8/run_suite.sh`（严格档套件运行脚本）与 `suite_gxx/`、`suite_clangxx/` 测试输出。
- 初始探针与本实现均在本机完成，未写入仓库；仓库内仅落盘契约、3+4 个测试/负向文件与本报告。

## 5. B 类边界与 C 类（登记，不改）

- **B-1（沿用）**：C++98/C++11 无 `override`/`final` 关键字——`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 在 `CXX14_TT_CXX14` 为假时展开为空；C++11 虽支持关键字，本库只承诺 C++14 档的编译期覆盖/终止语义；C++98 严格档与旧编译器（三机 centos6 GCC 4.4/Clang 3.4）以宏空展开与运行期语义验证为准。
- **B-2（沿用）**：GCC<4.7 的 `CXX14_DETAIL_IS_FINAL(_Tp)` 回退为 0（视作非 final；与 `pre47_compat.hpp:32-35` 一致），旧编译器上 EBO 对 final 类型的处理退化为保守路径（无 `__is_final` 能力），已在范围 §4.4 登记；`CXX14_DETAIL_IS_FINAL` 为内部/兼容入口，不构成公开 API 承诺。
- **B-3（更新）**：宏残留白名单 512/513（相对 1.1.6 +4，§2.3）；`cxx14.hpp` F7 注释「内部宏统一收敛到 `CXX14_DETAIL_` 前缀」与实现不符，契约以 `docs/test-contract/cxx14.md` §7 B-8 白名单为准；是否收敛 F7 注释或统一前缀宏归 lead 决定（改公开头注释/宏面超本任务范围）。
- **C 类（维持不提供）**：`cxx14::is_final`（C25；`type_traits` 侧维持 C 类，C++14 模式亦不提供；`tests/negative/cxx14/neg_is_final_not_exported.cpp` 与 `tests/negative/type_traits/neg_is_final_not_provided.cpp` 锁定；`__is_final` 仅经 `CXX14_DETAIL_IS_FINAL` 内部使用）。
- **非差异 B（沿用，不修）**：`detail/container/tree.hpp:1341` `_Rb_tree_impl : public _Node_allocator` 对 final 分配器报错与 GCC 6.4 `stl_tree.h:594` 对齐（计划书 §2，报告注明）。

## 6. P1 / P2 与文档交接

- **P2-1（完成）契约 `docs/test-contract/cxx14.md` 1.1.7 对齐**（+30/−23，175→182 行）：
  - §0：测试目录/负向计数 8→13、自有目录 9 TU/34 TEST（19:36 快照 8 TU/30 TEST）、全量 `tests/cxx14/` 96 TU（96 个 ctest 项）（19:36 快照 89 TU）；完成状态行契约 21 行（A 12 / B 2 / C 4 / D 3）；版本 bump 必改项更新为 1.1.7（`version.hpp:18-19/27/37`、两处硬编码 `EXPECT_EQ(6, ...)` 断言、API 快照重生成）。
  - §1：#4 扩 1.1.7 C++14 `override`/`final` 语义与测试引用；#7 宏残留 508/509→**512/513**（`CXX14_DETAIL_*` 128 = 53 + 75 guard；+4 宏）；**新增 #21** `cxx14::is_final` 不提供（C 类，C25，负向 `neg_is_final_not_exported.cpp`）。
  - §2：快照行更新 512/513、161 头、1.1.7 基线（unit 21+25/106、回归 3/7、自有目录 9/34、全量 96 TU（96 个 ctest 项）、负向 13、严格档 33/33 PASS 双编译器、负向 13/13）。
  - §4：负向清单 8→13 条（新增 #9–#13，含协作 B13 cstddef 1 条，逐条 `NEG-STD`/`NEG-EXPECT`）。
  - §7 B-8：512/513 分类（128+60+143+126+55 / clang 127）、1.1.7 新增 4 宏、1.1.6 基线对照、复测命令保留。
  - §8：核对清单更新并新增 1.1.7 契约对齐条目（指向本报告）。
- **P2-2（共享文档债，已闭环）负向 README / 铁面文档核对**：`docs/铁面测试规范.md:118` 与 `tests/README.md:35` 已由 T1 同步 `NEG-STD: c++14` 口径；`tests/README.md:165` 原引用不存在的 `tests/negative/README.md`，已由 lead 收尾改为指向 `tools/README.md` 与 `docs/铁面测试规范.md` §4（不补建 `tests/negative/README.md`，与 `docs/1.1.7计划书.md:72`「无 `tests/negative/README`」一致）；已复核无残留引用。
- **P2-3（交接）`docs/验证/1.1.7/README.md` 目录索引**：本任务写域允许，但该索引应汇总 20 模块报告结论/计数；落盘时 1.1.7 仅完成 9 份模块报告且并发推进中（19:34 已有 algorithm/container/cstddef/error/smart_ptr/tuple/type_traits/variadic 与本报告），故本任务未创建，建议 lead 在 20/20 收口时统一生成或另派 umbrella 收尾任务。
- **P2-4（计数快照）**：本报告与契约中的 `tests/cxx14/`（19:36 快照 89 TU；收尾冻结 96 TU（96 个 ctest 项））、`tests/negative/cxx14/`（13 条）、`check_test_includes`（1268 条，19:38 快照）为工作树快照；收尾最终计数以 lead 全量构建实测为准（契约 §0 已注明「以 lead 集成实测为准」）。
- **P2-5（报告探针）**：`-Wsuggest-override` 伞头 TU 现 0 告警（1.1.7 起始 37）；如需全库汇总，可引用本报告 §2.4 与各模块报告；该探针不写入全局 flags（计划书 §2、§6）。

## 7. 验证与证据（真实执行，2026-12-21）

统一环境：`g++ 15.2.0`、`clang++ 22.1.2`（Ubuntu 26.04.1 LTS x86_64）；gtest 1.8.1（`-isystem third_party/googletest/include`）；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`。

```bash
# 1) 新增 cxx14 TU（两编译器，严格档）——3/3 PASS ×2
g++     -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include \
        tests/cxx14/cxx14/umbrella_cxx14_override_final_test.cpp /tmp/cxx14-117-worker6/gtest/libgtest.a /tmp/cxx14-117-worker6/gtest/libgtest_main.a -pthread \
        -o /tmp/cxx14-117-worker8/own_umbrella_gxx && /tmp/cxx14-117-worker8/own_umbrella_gxx
clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include \
        tests/cxx14/cxx14/umbrella_cxx14_override_final_test.cpp /tmp/cxx14-117-worker6/gtest/libgtest.a /tmp/cxx14-117-worker6/gtest/libgtest_main.a -pthread \
        -o /tmp/cxx14-117-worker8/own_umbrella_clangxx && /tmp/cxx14-117-worker8/own_umbrella_clangxx
#    -> g++ 3/3 PASS；clang++ 3/3 PASS

# 2) 本模块自有 tests/cxx14/ + unit/cxx14 + regression/cxx14 + 并行前序套件（独立目录 /tmp/cxx14-117-worker8）
bash /tmp/cxx14-117-worker8/run_suite.sh g++     gxx      # -> 32/32 可执行组 PASS：worker 19:36 快照 own 8 组 30 TEST（收尾 9 组 34 TEST）+ unit 21 组 106 TEST + regression 3 组 7 TEST
bash /tmp/cxx14-117-worker8/run_suite.sh clang++ clangxx  # -> 32/32 可执行组 PASS（同上明细）

# 3) 负向 cxx14（含新增 4 条 NEG-STD: c++14；g++ 与 clang++ 各一遍）
python3 tools/run_negative_tests.py --repo . --cxx g++     --module cxx14 --gate   # -> 13 项，FAIL 0（19:38 复跑）
python3 tools/run_negative_tests.py --repo . --cxx clang++ --module cxx14 --gate   # -> 13 项，FAIL 0（19:38 复跑）

# 4) 宏残留独立复测（空 TU 与伞头 TU 的 -std=c++98 -E -dM 差集，过滤 include/cxx14/**.hpp）
python3 /tmp/w8-117/measure2.py include c++98
#    -> g++     residue_all= 512 added= 3963
#    -> clang++ residue_all= 513 added= 3938
#    分类：CXX14_DETAIL_* 128 + 非 detail guard 60 + 公开能力宏 143 + 内部实现宏 126（clang 127）+ B13 55 = 512/513

# 5) -Wsuggest-override 探针（伞头 TU，C++14 严格档；当前 0 告警）
g++ -std=c++14 -O2 -Wall -Wextra -pedantic-errors -Wsuggest-override -Iinclude -fsyntax-only /tmp/w8-117/suggest_after.cpp
#    -> 0 warning；加 -Werror 后 rc=0

# 6) 门禁（19:38 复跑）
python3 tools/test_purity.py --repo . --module cxx14 --gate        # -> 16 项 PASS，FAIL 0
python3 tools/check_test_includes.py --repo .                       # -> PASS（19:38 快照 1268 条 cxx14 include / 21 头 / 0 细粒度）
python3 tools/check_contract_refs.py --repo . --module cxx14       # -> 5 项 PASS，FAIL 0
python3 tools/check_license_headers.py --repo .                    # -> total=983 derived=68 self=915 bad=0
python3 tools/layer_guard.py --repo .                              # -> PASS（头文件 161，include 边 646，违规 0，悬空 0）
python3 tools/platform_guard.py --repo .                           # -> 10 项，FAIL 0
git diff --check                                                   # -> rc=0（全仓无空白告警）
```

- 全量 `cmake --build` / `ctest`、覆盖率门禁、三机（centos6/win11/macos）严格验证与 `docs/验证/1.1.7-three-machine.md` 由 lead 合并后统一执行；本报告未执行也未声称执行这些全量验证。
- `/tmp/cxx14-117-worker8/run_suite.sh` 明细：own 8 组 = `umbrella_cxx14_constexpr_test` 4、`umbrella_cxx14_override_final_test` 3、`cstdint_constexpr_auto_cxx14_test` 6、`cstdint_cxx14_exception_spec_test` 1、`cstdint_macro_cxx14_test` 3、`cstddef_constexpr_auto_cxx14_test` 6、`cstddef_cxx14_a5_nothrow_test` 4、`cstddef_cxx14_virtual_final_test` 3（合计 30 TEST；收尾新增 `umbrella_cxx14_virtual_final_test` 4 TEST → 9 组 34 TEST）；unit 21 组 106 TEST；regression 3 组 7 TEST（`hunt_ex_b13_test` 4、`hunt_r1_c9_01_test` 2、`regression_infra_smoke_test` 1）。

## 8. 跨模块登记（需 lead 处理/知晓）

- **共享文档债（已闭环）**：`tests/README.md:165` 已改指 `tools/README.md` 与 `docs/铁面测试规范.md` §4，不再引用不存在的 `tests/negative/README.md`；`docs/验证/1.1.7/README.md` 目录索引已由 lead 创建。
- **宏残留计数 512/513**：19:33–19:38 工作树实测；集成冻结后需 lead 按契约 §7 B-8 复测命令重跑并刷新契约/快照（若其它 worker 后续再引入顶层宏须重新归类）。
- **版本文档**：`version.hpp` 仍 1.1.6 / 10106；1.1.7 release 时由 lead bump 并同步 `version.hpp:18-19/27/37`、两处 `EXPECT_EQ(6, CXX14_VERSION_PATCH)` 断言与 API 快照（契约 §0 已列必改项）。
- **本任务零触碰共享文件**：未修改 `include/cxx14/cxx14.hpp`、`version.hpp`、`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`、CMake、根文档、计划书、范围文档、`tests/README.md`、`docs/铁面测试规范.md`、其它模块代码/契约/测试/报告；新 TU 依赖既有 GLOB 注册，无需改共享 CMake。
- **1.1.6 历史快照**：`docs/验证/1.1.6/umbrella-version.md` 未回改；1.1.7 计数与结论以本报告为准。
- 未 commit、未切分支、未建 worktree。

## 9. 结论与残余风险

- **结论**：umbrella-version 模块 1.1.7 属性族审查完成——P0=0（本模块无多态/虚函数/override/final 声明，T0/T1 前置由 lead 落地并经本任务只读复核）；P1=0；P2 本任务完成契约对齐与报告，2 项共享文档已闭环；B 边界 3 项登记、C 类 `is_final` 维持不提供；新增 C++14 对拍 3 TEST（覆盖 6 公开多态类用户 `override`、final 用户类型、`throw_with_nested`/`rethrow_if_nested` 与 `is_final` 行为）与 4 条 `NEG-STD: c++14` 负向；契约 `cxx14.md` 刷新至 21 行（A12/B2/C4/D3）、宏残留 512/513、负向 13、测试口径 9 TU/34 TEST（全量 96 TU（96 个 ctest 项））；双编译器严格档与全部门禁通过。
- **残余风险**：
  1. 仅本机 g++ 15.2.0 / clang++ 22.1.2（Linux x86_64）实测；MSVC `/std:c++14` 下 `CXX14_DETAIL_OVERRIDE`/`FINAL` 展开、GCC<4.7 `IS_FINAL` 回退与 C++98 严格档三机（centos6/win11/macos）未在本轮实机验证，需 lead 三机严格验证覆盖。
  2. 宏残留 512/513 随并发改动与集成冻结变化；其它 worker 新增宏或修改 `cxx14.hpp` F7/顶层宏面会使计数漂移，集成冻结后需重新复测并同步契约 #7/B-8 与快照。
  3. 全量 `tests/cxx14/` 计数（收尾冻结 96 TU（96 个 ctest 项）；19:36 快照 89 TU）与 `tests/negative/cxx14/`（13 条）以 lead 集成实测为准；各模块报告采用各自时点快照，口径已注明。
  4. `tests/README.md:165` 负向 README 引用与 `docs/验证/1.1.7/README.md` 索引为本任务未处理的共享文档项，需 lead 收尾确认；不影响代码/测试正确性。
