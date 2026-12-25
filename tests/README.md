# tests/ —— 测试铁面规则与测试体系

本目录是 cxx14_on_cxx98 的唯一测试树：**测试只描述公开接口契约，不因编译器、
平台、语言模式或运行时能力差异而改写、裁剪或跳过断言**。测试源码、CMake 与
README 一律遵守 `docs/铁面测试规范.md`；机器门禁为 `gates/test_cross_platform/test_purity.py`
（`--gate` / `--selftest`）。

## 1. 铁面规则（R1–R16，逐条对应门禁）

- **R1 include 白名单**：只许公开聚合头（伞头 `cxx14/cxx14.hpp`、顶层公开头
  `cxx14/{version,cstdint,cstddef}.hpp`、模块聚合头 `cxx14/<m>/<m>.hpp`）、
  标准 C++ 头、gtest 头与 `tests` 内本地 `.hpp` helper；`tests/support/` 只放
  profile 白名单 helper（`timing_handshake.hpp`、`allocator_replacement_spec.hpp`）。
  禁止 detail/细头、裸
  `<bits/*>` 与未知系统头。
- **R2 无条件分支**：任何 `#if/#ifdef/#ifndef/#elif/#else` 一律禁止——唯一
  结构豁免是 `#ifndef X` + 次行 `#define X` + 文件末尾 `#endif` 的 include guard；
  另对 `tests/support/allocator_replacement_spec.hpp` 放行**恰为**
  `#if defined(_MSC_VER)` / `#else` / `#endif` 的三条固定分支（全局 `operator new`
  替换的异常规范：Clang 需 `throw(std::bad_alloc)`，MSVC `/W4` 报 C4290、只能留空；
  多/少/改任一条仍判红）。禁止 `#pragma`；禁止平台/编译器/标准探测标识符
  （`__cplusplus`、`_MSVC_LANG`、`_MSC_VER`、`_WIN32`、`__GNUC__`、`__clang__`、
  `__GLIBCXX__`、`__has_*`、`__linux__`、`__APPLE__`、`__SIZEOF_*` 等）。
- **R3 禁系统/平台头**：`<pthread.h>`、`<windows.h>`、`<unistd.h>`、`<sys/*>` 等。
- **R4 禁相对/绝对路径 quoted include**（`..`、`/` 开头、Windows 盘符）。
- **R5 gtest 纪律**：禁自带 `main()`、`GTEST_SKIP()`、`DISABLED_`、打印跳过
  文案、恒真/恒假断言（`EXPECT_TRUE(true)`、同操作数 `EXPECT_EQ(x, x)` 等）。
- **R6 断言覆盖**：每个 gtest TU 至少 1 个 `TEST()/TEST_F()/TEST_P()`，且
  **每个 TEST 体内至少 1 条 gtest 断言**（空测试/无断言测试 = 假 PASS）；断言
  可直接写在 TEST 体内，也可经本地无条件断言 helper（函数/宏，含 assistant
  辅助生成的 helper）传递——`test_purity.py` 递归收集直接含断言/`static_assert`
  或调用此类符号的函数与宏（`_collect_asserting_symbols`）。
- **R7 负向规格**：`tests/negative/**` 恰 1 条 `// NEG-EXPECT: ...` + 必有
  `// NEG-LINE`；`NEG-EXPECT` 正则只描述语言语义，不得绑定编译器名/诊断文案。
  可选 `// NEG-STD: c++14` 指定 C++14 编译档（仅允许 `c++98`/`c++14`，
  缺省 `c++98`；多条或非法值判 MISCONFIG）；override 错签名、final 派生等
  C++14 专属负向用例须显式声明该行。
- **R8 已删资产**：不得引用 api_probe/oracle/`_stdref`/`CONFORMANCE-ROW` 等
  旧资产；已删支持头不得复活。
- **R9 禁测试侧宏与弱化**：不得引用测试侧注入/能力/配置宏（统一前缀为
  `CXX14_` 且非公开 API，完整清单见 `docs/铁面测试规范.md` §2（R9）与
  `gates/test_cross_platform/test_purity.py` R9）；
  禁常量条件 `if (false/0/true/1)`、`|| true`/`&& false`/`&& true`、`!(...) ||`、
  空断言、空操作宏、在宏内按常量条件/跳过/提前 `return` 弱化断言、TEST 内提前
  `return`。**无条件断言 helper 宏合法**：所有机器展开同一断言集、含真实断言
  且实参实际求值；R9 判红的是借宏隐藏条件执行、跳过或弱化。
- **R10 非 C++14 断言禁 std oracle**：`tests/cxx14/` 之外的测试断言语句（含
  续行）中 `std::` 只允许 profile 的 `std_oracle_allowlist`（数据/异常类型：
  容器/流/时间类型/异常族/`numeric_limits` 等）；`std::is_same`、`std::move`、
  `std::swap`、`std::declval`、`std::less`、`std::distance`、`std::strlen` 等
  算法/trait/工具函数一律禁止。被测语义用 `cxx14::` 直接断言或字面期望值。
- **R11 非 C++14 禁 oracle 标准头**：非 `tests/cxx14/` 不得 include
  `algorithm/functional/type_traits/numeric/chrono/thread/mutex/atomic/future/
  condition_variable/shared_mutex/tuple/bitset/memory` 等 oracle 头。
- **R12 using 规则**：任何文件禁 `using namespace std`；非 `tests/cxx14/`
  禁 `using std::X`（`X` 不在数据/异常白名单）。
- **R13 README**：本文件与 `tests/cxx14/README.md` 不得残留旧规则词（见 profile
  `stale_doc_tokens`），须与新口径同步。
- **R14 禁内部实现**：tests 不得引用 `CXX14_DETAIL_*` 宏或 `cxx14::detail::`
  命名空间（含新 `CXX14_DETAIL_NOEXCEPT` 等库内部宏）；测试只用公开 API。
- **R15 CMake/profile**：`tests/CMakeLists.txt` 只登记 GLOB/目标/标签/语言模式
  与门禁（语言能力探测、源文件级 C++14 标准旗标调用构建层 helper）；禁止
  编译器/平台条件（`MSVC`、`CMAKE_CXX_COMPILER_ID/VERSION`）、测试专用告警
  抑制/优化关闭/位宽/诊断屏蔽旗标、测试侧宏注入、探测辅助命令与已废裁剪开关；
  profile 不得含已废能力守卫键。
- **R16 构建层测试参数**：`cmake/cxx14_cmake_compat.cmake` 不得为测试目标施加
  任何按编译器/版本的告警抑制、优化关闭、位宽、测试侧宏注入或 `apply_test_baseline`
  基线钩子；测试 CMake、测试源码与 helper 零编译器/平台条件与旗标。

## 2. 测试资产与命名

| 目录 | 作用 | 注册与标签 |
| --- | --- | --- |
| `tests/unit/<module>/<topic>_test.cpp` | 单元测试（gtest，C++98） | 自动 GLOB；`cxx14_public;cxx14_module_<module>` |
| `tests/integration/<topic>_test.cpp` | 跨模块集成（gtest，C++98） | 自动 GLOB；`cxx14_integration` |
| `tests/regression/<module>/hunt_r*_<bugid>_test.cpp` | 已修缺陷回归 | 自动 GLOB；`cxx14_public;cxx14_regression;cxx14_module_<module>` |
| `tests/cxx14/<module>/<topic>_test.cpp` | C++14 标准模式对拍 | 自动 GLOB；`cxx14_public;cxx14_std14;cxx14_module_<module>` |
| `tests/negative/<module>/*.cpp` | 必须编译失败的负向用例 | `gates/test_cross_platform/run_negative_tests.py` 驱动 |
| `tests/support/` | 共享 helper 头（白名单） | `timing_handshake.hpp`、`allocator_replacement_spec.hpp` |

- 辅助 TU：`<stem>_<xxx>.cpp`（不匹配 `*_test.cpp`）自动链接进同目录
  `<stem>_test.cpp` 目标；**必须**有同目录同名 `*_test.cpp`，否则视为孤立源
  （`fake_green_guard` 判 FAIL）。
- 新增 `.cpp` 后重新 `cmake` 即可，无需改 `tests/CMakeLists.txt`。
- 断言直接写在 `TEST` 体内，或经本地**无条件断言 helper**（函数/宏，含
  assistant 生成的 helper）传递；helper 必须在 `tests/**` 内并同受 R1–R16
  约束：所有机器无条件执行同一断言集，无平台/编译器/标准条件、无
  `GTEST_SKIP`/`DISABLED_`/空操作/弱化布尔、无 `if(常量)`/提前 `return`；
  含断言的宏须为函数式并实际求值实参；每个 TEST 至少一条直接或经 helper 的
  断言（R6 传递分析，R9 反弱化）。不得借 helper/宏隐藏条件执行或弱化断言。
- `EXPECT_*` 参数含模板逗号时用额外括号包裹。
- 跨 TU 共享类型放本地 `.hpp` helper 并加 include guard。

## 3. 构建与运行

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build -j2
ctest --test-dir build -j2 --output-on-failure -LE cxx14_timing
ctest --test-dir build -j1 --output-on-failure -L cxx14_timing
```

- `-DCXX14_ENABLE_CXX14_TESTS=AUTO|ON|OFF`：`tests/cxx14/` 只按构建层 C++14
  语言能力门（`cmake/cxx14_cmake_compat.cmake` 的 `cxx14_detect_cxx14_language()`）
  注册（`AUTO` 默认）；`ON` 强制注册（探测失败即配置错误）；`OFF` 不注册。
  不向测试源码注入任何能力宏、标准版本号或编译器版本信息。
- 严格告警验证只通过构建层传入标准旗标（`-DCMAKE_CXX_FLAGS=...`），测试
  CMake 与测试源码不感知编译器身份；`tests/CMakeLists.txt` 无编译器/平台
  条件、无测试侧旗标与宏注入。
- **无构建层测试基线旗标（R16）**：测试目标不施加任何按编译器/版本的告警
  抑制、优化关闭、位宽或基线钩子；严格档告警由测试源码自身消除，语言标准/
  能力探测只留在构建层 helper。
- 时序敏感用例打 `cxx14_timing` 标签，默认并行排除、单独 `-j1` 串行运行。

## 4. 断言与 oracle 口径

- **C++98 测试（unit/integration/regression）**：`std::` 只作输入数据/异常
  类型（白名单见 profile）与 `EXPECT_THROW(..., std::out_of_range)` 等异常
  断言；被测语义（trait、noexcept、算法结果、容器行为）必须用 `cxx14::`
  直接断言或字面期望值，**不得把宿主 std 当参考实现**。
- **C++14 对拍（`tests/cxx14/`）**：可直接写 `static_assert(std::is_same<...>)`、
  `EXPECT_TRUE(noexcept(cxx14::...))`、`using std::swap;` 等标准对照；仍禁
  条件分支、探测宏、测试侧宏与内部实现引用。
- 不写实现定义/未指定行为断言（如 `type_index` 的 `operator<` 顺序、
  `error_category::operator<` 指针序：只断言契约规定的等价/自反/严格弱序性质；
  hash 值只断言稳定性/相等性，不断言具体数值）。
- 期望值不随平台/编译器变化；出现平台差异说明测试假设错误或库缺陷，应改
  被测语义或登记契约，而不是加条件。
- **全矩阵（历史五机 / 当前三机）同源同断言**：同一测试源在任何注册/编译它的机器上使用同一
  源码、同一断言集，不按平台/编译器/语言模式裁剪、跳过或改写断言。C++98 测试
  （unit/integration/regression）在历史五机（Ubuntu26/macOS/win11/pad/centos6）与当前三机（centos6/win11/macos）全部注册；`tests/cxx14/**`
  由构建层语言能力门决定是否注册——支持 C++14 标准模式的机器注册并执行同一
  源码同一断言集，不支持 C++14 的机器不注册（不是跳过或弱化）。
- **helper 与 assistant 规则**：本地 helper 函数/宏（含 assistant 生成的）与
  直接断言同受 R1–R16；允许无条件断言 helper，禁止用 helper 隐藏平台/能力分支、
  跳过、空操作或弱化；宏在 `tests/**` 内定义并受扫描（见 §2）。

## 5. 门禁（`CXX14_ENABLE_INFRA_TESTS=ON`）

| 门禁 | 作用 |
| --- | --- |
| `negative_tests` | `tests/negative/**` 必须编译失败 + NEG-EXPECT/NEG-LINE |
| `test_purity_guard` | 本 README 的铁面规则 R1–R16（`gates/test_cross_platform/test_purity.py --gate`） |
| `contract_refs` | `docs/test-contract/*.md` A/B 行 ↔ `// CONTRACT:` 标记（unit/integration/cxx14；回归/负向/辅助 TU 不纳入覆盖） |
| `fake_green_guard` | CTest 登记 ↔ 测试源对账；源全归属；无测试侧注入变量 |
| `test_include_guard` | 只许公开聚合头 |
| `layout_guard` / `layer_guard` / `platform_guard` | 布局/层叠/平台隔离 |
| `std_deps_guard` | 库仅依赖 C++98 标准库 |
| `install_export_guard` | 安装包下游 `find_package` 端到端 |
| `tools_audit_guard` / `tools_tests_audit_guard` | 工具与工具测试质量审计 |

工具自检：`pytest gates/common/tests -q`（含 `test_test_purity.py`、
`test_fake_green_guard.py`、`test_check_contract_refs.py` 的 `--selftest` 正反例）。

## 6. 契约驱动与新增用例

- 契约来源：`docs/test-contract/<module>.md` 的 §1 A/B 契约行；测试文件在
  `TEST` 上方写 `// CONTRACT: <stem>:<row>`，`gates/test_cross_platform/check_contract_refs.py`
  校验覆盖与幽灵标记（回归/负向文件不承接契约覆盖）。C++14 对拍标记可放
  `tests/cxx14/**`（须贴在含 `TEST()` 的文件上）。
- 零 allowlist：违规只能改测试/文档，不得在门禁里加豁免；数据/异常类型
  白名单与旧规则词表集中在 `gates/common/gate/profiles/cxx14.json`（变更需评审）。
- 负向用例：只验证标准/契约明确禁止的用法编译失败；诊断措辞用语义正则
  （`NEG-EXPECT`/`NEG-STD` 语义见 `gates/README.md` 与 `docs/铁面测试规范.md` §4）。
- 回归用例：针对真实修复的 P0（`hunt_r*_<bugid>_test.cpp`）或契约锁定；
  独立运行 `ctest -L cxx14_regression`。
