# umbrella/version 模块 1.1.6 审查报告

- 模块：umbrella/version（伞头 `include/cxx14/cxx14.hpp`、版本头 `include/cxx14/version.hpp`、版本运行期函数 `src/libs.cpp`；只读核对共享平台层 `include/cxx14/detail/platform/**`、契约 `docs/test-contract/cxx14.md`、API 快照 `docs/API分析/api-surface/target/version.md`）
- 任务：`task-123`（owner worker-3，1.1.6 审查线程池）
- 分支 / 基线提交：`ver116/integration` @ `2874aec40b58312245180798fcce5c66e794d1f5`（只读；工作树含 1.1.6 其它 worker 的并发未提交改动）
- 审查日期：2026-12-21
- 工作树基线：本任务**未修改任何 `include/` 或共享平台头**（`git status` 中 `cxx14.hpp`/`version.hpp`/`detail/platform/**` 均无 worker-3 改动）；worker-3 仅新增以下 2 个文件：
  - `tests/cxx14/cxx14/umbrella_cxx14_constexpr_test.cpp`（新增，306 行 / 4 TEST / 55 条可执行 `static_assert`（源文件 57 处 = 55 条语句 + `:20` 注释 + `:118` 断言消息字符串）/ 44 `EXPECT_*`）
  - `docs/验证/1.1.6/umbrella-version.md`（本报告）
- 结论：**本模块写域 P0 = 0、P1 = 0**。伞头/版本头/平台层无 constexpr / auto / 返回类型缺陷，**无需修改 include**；`auto` 公开面 0 处；返回类型审计无 P0。1.1.5 报告登记（chrono P2-2）、1.1.6 审计确认 P0 的「关键字宏窗口清空 constexpr」根因位于 `chrono/chrono.hpp`、`chrono/ratio.hpp`、`concurrency/thread.hpp`（由对应模块 worker 修复），本轮以伞头跨窗口测试固化「窗口前/窗口后模块经伞头均可常量求值」。**B 类边界 5 项**（§5）；**P2/需 lead 处理 4 项**：版本号仍为 1.1.5 待 lead bump（含 2 处硬编码 `PATCH==5` 测试）、API 快照 `target/version.md` 陈旧、契约 `#7`/B-8 宏残留计数与测试名已由 task-132 同步（当前实测 g++ **508** / clang++ **509**，+6 宏；集成冻结后复测待 lead）、1.1.6 新增宏导致 C++98 宏残留实测数变化需在集成时刷新（§5/§6；task-142 已按 task-132 实测刷新本报告口径）。

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`；g++ 15.2.0 / clang++ 22.1.2）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机执行；跨平台六机矩阵不在本轮 worker 复测范围；本轮结论只基于本机真实执行的命令（验证路径 `/tmp/w3-umb`、`/tmp/w3-iter/gtest98`，未与其它 worker 共用构建目录，未运行全量 `build-1.1.6`/ctest，由 lead 在集成时统一执行）。

## 1. 范围与基线

- 审计对象（行数）：
  - `include/cxx14/cxx14.hpp`（52 行）：纯聚合伞头，仅 `#include` 其它公开聚合头，无宏、无声明、无 `auto`/返回类型；include 顺序：`:22` version → `:28` cstddef → `:29` cstdint → `:30` type_traits → `:31` move → `:32` variadic → `:33` atomic → `:34` error → `:35` tuple → `:36` utility → `:37` functional → `:38` bitset → `:39` typeindex → `:40` chrono → `:41` concurrency → `:46` iterator → `:47` container → `:48` smart_ptr → `:49` memory → `:50` algorithm。
  - `include/cxx14/version.hpp`（51 行）：`CXX14_VERSION_MAJOR/MINOR/PATCH`（`:25`/`:26`/`:27`，当前 1/1/5）、`CXX14_VERSION_ENCODE`/`CXX14_VERSION`（`:30-35`）、`CXX14_VERSION_STRING`（`:37`，当前 `"1.1.5"`）、`CXX14_VERSION_ATLEAST`（`:40-41`）、`smart_ptr_module_version()` 声明（`:47`）。三元组为单一事实来源，无重复硬编码。
  - `src/libs.cpp`（25 行）：仅 include `<cxx14/version.hpp>`；`smart_ptr_module_version()` 返回 `"cxx14::smart_ptr " CXX14_VERSION_STRING " (pure C++98, ported from GCC 6.4 libstdc++)"`，是 `CXX14_VERSION_STRING` 的唯一运行期导出点。
  - 共享平台层只读核对（**不属于本模块写域**，本轮不改）：`detail/platform/compiler/constexpr_spec.hpp`（30 行，新增：guard `:19-20`，include type_traits_language `:22`，`#if CXX14_TT_CXX14` 时 `:25` `#define CXX14_DETAIL_CONSTEXPR constexpr`，否则 `:27` 空）、`type_traits_language.hpp`（104 行，`CXX14_TT_CXX14` 探测 `:59-71`）、`noexcept_spec.hpp`（32 行，`:23-24` include type_traits_language + constexpr_spec）、`platform.hpp`（80 行，`:50` include constexpr_spec）。
- 1.1.5 关键字宏窗口问题与当前状态：1.1.5 报告已登记（chrono P2-2）「`#define constexpr` 窗口清空 constexpr」，1.1.6 审计确认为 P0，根因位于 `chrono/chrono.hpp`、`chrono/ratio.hpp`、`concurrency/thread.hpp`（1.1.6 对应 worker 已修复；`docs/验证/1.1.6/chrono.md` 记 P0=1 类 2 头）。本轮实测：
  - 基线（`git archive 2874aec4 include` 解到 `/tmp/w3-umb/base/include`）下 `constexpr cxx14::chrono::duration<int> d(7); static_assert(d.count()==7,...)` 在 g++/clang++ 均失败（`not literal` / `cannot have non-literal type`）；当前工作树双编译器 PASS。
  - 当前伞头 C++14 展开 `-dM` 后**无** `#define constexpr` / `#define noexcept` 宏残留（g++/clang++ 均无泄漏）。
  - C++98 用户先 `#define constexpr`/`#define noexcept` 再 include 伞头（`/tmp/w3-umb/user_macro_test.cpp`，含 `#include <cxx14/cxx14.hpp>` 后 `STR(noexcept)` 恢复校验）：g++/clang++ `-std=c++98` 编译+运行 rc=0，窗口内 `#undef` + 末尾恢复，未破坏用户宏（B 类边界见 §5 B-2）。
- 标准/参考：C++14 N4140 对伞头/版本宏无直接条款（版本宏为库自有接口，与 1.1.5 契约一致）；各被聚合模块的 constexpr 依据沿用对应 1.1.6 报告（[pairs.pair]/[ratio]/[time]/[iterator.range]/[array]/[alg.min.max]/[unique.ptr] 等）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/` 作为 constexpr 对照基线（经各模块 1.1.6 报告逐行核对）。
- 构建/验证环境：g++ 15.2.0、clang++ 22.1.2；严格档 `-Wall -Wextra -Werror -pedantic-errors`；C++14 测试用独立 gtest 目标文件（`/tmp/w3-iter/gtest98/gtest-all.o`、`gtest_main.o`）与 `-Ithird_party/googletest/include`，不触碰仓库 `build-1.1.6`。

## 2. 审计表（constexpr / auto / 返回类型）

| 对象 | 位置（修后/当前） | 期望（标准 / 1.1.5 契约 / GCC 6.4） | 现状 | 判定 |
|---|---|---|---|---|
| 伞头聚合面 | `include/cxx14/cxx14.hpp:22-50` | 仅聚合公开聚合头；可重复 include；不引入宏 | 仅 `#include`；无宏/无声明/无 `auto`；重复 include 幂等（新测试同 TU 两次 include） | 通过（P0=0） |
| 版本三元组 | `include/cxx14/version.hpp:25-27` | 1.1.6 应 bump 为 1.1.6 | 当前仍 1/1/5（1.1.5） | **P2（需 lead bump）** |
| 版本编码/比较 | `version.hpp:30-35`、`:40-41` | `CXX14_VERSION_ATLEAST` 正确比较且为整型常量表达式 | 宏实现为纯整型运算，新测试 static_assert 覆盖当前版本与边界 | 通过 |
| 版本字符串 | `version.hpp:37`；`src/libs.cpp:18-23` | 单一来源；`smart_ptr_module_version()` 返回含版本串 | `CXX14_VERSION_STRING "1.1.5"`，运行期函数拼接同一宏；无第二处硬编码 | 通过（值随 bump 自动更新） |
| 伞头导出 | `src/libs.cpp:18-23` | 运行期函数签名/返回值与 1.1.5 一致 | 未改；umbrella 单元测试 `umbrella_version_test` 2/2 PASS | 通过 |
| 平台 constexpr 宏 | `detail/platform/compiler/constexpr_spec.hpp:19-27` | C++14 档展开为 `constexpr`，C++98/C++11 档为空（B）；有 guard | 新文件，guard 完整；依赖 `CXX14_TT_CXX14`；`platform.hpp:50` 先于业务头引入 | 通过（共享层，只读核对） |
| 标准版本探测 | `detail/platform/compiler/type_traits_language.hpp:38-71` | C++14 档 `CXX14_TT_CXX14==1`，C++98/C++11 为 0 | 宏按 `_MSVC_LANG`/`__cplusplus` 判定；本机 C++14 实测 `CXX14_DETAIL_CONSTEXPR` 生效 | 通过 |
| 伞头跨窗口 constexpr | 经 `cxx14.hpp` 聚合的 pre-window（pair/get/make_pair、ratio、chrono duration、less\<void\>、move/forward）与 post-window（iterator 数组 range access、array 成员/get、default_delete、min/max） | 全部可常量求值并与 `std::` 对拍；窗口无泄漏 | 新测试 55 条可执行 `static_assert`（源文件 57 处 = 55 条语句 + `:20` 注释 + `:118` 断言消息字符串）全过（g++/clang++ C++14 严格档）；`-dM` 无关键字宏泄漏 | 通过（P0=0） |
| 公开面 `auto` | `cxx14.hpp`、`version.hpp`、`src/libs.cpp`、平台层 | 0 处公开 `auto`（版本头/伞头无函数） | 0 处 | 通过 |
| 返回类型 | 同上 | 无返回类型缺陷 | 仅 `const char* smart_ptr_module_version()`，与 1.1.5 契约一致 | 通过 |
| 宏残留与契约 | `docs/test-contract/cxx14.md:51`、`:157` | 新增宏族须同步计数/白名单与快照 | 契约 #7/B-8 已由 task-132（worker-7，2026-12-21）同步为 g++ **508** / clang++ **509**（+6 宏，基线 502/503；五类 124+60+143+126+55，见 §5 P2-3）；本报告按 task-142 口径刷新实测一致 | 通过（契约已同步；集成冻结后复测待 lead） |
| API 快照 | `docs/API分析/api-surface/target/version.md` | 反映 1.1.5/1.1.6 公开面 | 仍 1.0.1、行号 19-34、缺 `smart_ptr_module_version` | **P2（需 lead 重新生成）** |

## 3. 改动清单

| 文件 | 改动 | 说明 |
|---|---|---|
| `tests/cxx14/cxx14/umbrella_cxx14_constexpr_test.cpp` | **新增**（306 行 / 4 TEST / 55 条可执行 `static_assert`（源文件 57 处 = 55 条语句 + `:20` 注释 + `:118` 断言消息字符串）/ 44 `EXPECT_*`） | C++14 伞头跨窗口 constexpr 对拍测试（唯一改动面） |
| `docs/验证/1.1.6/umbrella-version.md` | **新增**（本报告） | 审查记录 |
| `include/**`、`src/**`、共享平台头、契约、API 快照 | **未改**（0 文件） | 无 P0 需修复；版本 bump 与 API 快照刷新登记为 lead 处理项；契约 #7/B-8 随后由 task-132 同步（见 §6） |

新增测试结构（`tests/cxx14/cxx14/`，`_test.cpp` 命名，符合 `tests/cxx14/README.md` 与 CMake `GLOB_RECURSE` 自动注册规则；仅 include 公开伞头 + std + gtest；无 `#if`、无平台宏、无 `cxx14::detail::`、无 `using namespace std`）：

- `TEST(UmbrellaConstexpr, PreWindowModulesConstantEvaluable)`：pair 构造/拷贝/`get`/`make_pair`、`ratio<2,4>`、`chrono::duration<int>`、`less<void>`、`move`/`forward(const P&)`、版本宏 `CXX14_VERSION_ATLEAST`/`ENCODE`/三元组，全部 `static_assert` + `EXPECT_EQ` 与 `std::` 对拍。
- `TEST(UmbrellaConstexpr, IteratorRangeAccessConstantEvaluable)`：C 数组 `cxx14::begin/end/cbegin/cend` 与 `std::begin/end/cbegin/cend` 逐指针/逐型对拍；`constexpr` 上下文中取首尾元素；`reverse_iterator` 运行期基本可用性。
- `TEST(UmbrellaConstexpr, ContainerArrayConstantEvaluable)`：`cxx14::array` 成员 `size/max_size/empty/operator[] const/at const/front const/back const` 与 `get(array&)`/`get(const array&)` 常量求值并与 `std::array` 对拍；非 const 访问运行期验证。
- `TEST(UmbrellaConstexpr, SmartPtrAndAlgorithmConstantEvaluable)`：`default_delete<int>` 在 `unique_ptr` 析构中运行期生效（不构造 `constexpr unique_ptr` 变量，B-3）；`cxx14::min`/`max` 四载与 `std::min/max` 对拍（constexpr + 运行期）。

## 4. 验证记录（全部真实执行）

| 验证项 | 命令（要点） | 结果 |
|---|---|---|
| 新增 C++14 测试 | `g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include tests/cxx14/cxx14/umbrella_cxx14_constexpr_test.cpp /tmp/w3-iter/gtest98/gtest-all.o /tmp/w3-iter/gtest98/gtest_main.o -pthread` → 运行 | g++ **4/4 PASS**、clang++ **4/4 PASS**，0 告警 |
| 伞头关键字宏泄漏 | `g++/clang++ -std=c++14 -Iinclude -E -dM /tmp/w3-umb/umb.cpp`（TU 仅 `#include <cxx14/cxx14.hpp>`） | 无 `#define constexpr` / `#define noexcept` 残留 |
| 多标准伞头编译 | `g++/clang++ -std=c++98/11/14/17/20 -fsyntax-only -Wall -Wextra -Werror -pedantic-errors -Wundef -Iinclude /tmp/w3-umb/umb.cpp` | **10/10 OK**（含 `-Wundef`） |
| C++11 冒烟 | `/tmp/w3-umb/smoke11.cpp`（`*cxx14::begin(arr)`）`g++/clang++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` 编译+运行 | 双编译器编译+运行 rc=0 |
| C++98 用户关键字宏 | `/tmp/w3-umb/user_macro_test.cpp`（先 `#define constexpr`/`#define noexcept` 再 include 伞头，校验恢复）`-std=c++98` 编译+运行 | 双编译器编译+运行 rc=0 |
| 基线 vs 当前窗口探针 | `/tmp/w3-umb/winprobe.cpp`（`constexpr duration`）对 `/tmp/w3-umb/base/include` 与 `include` | 基线 g++/clang++ 均失败（非字面类型）；当前双编译器 PASS |
| 公开头自包含 | 60 个公开 `include/cxx14/*.hpp`（非 detail）逐一以包装 TU `#include <...>`，`g++/clang++ -std=c++14` 与 `-std=c++98` 严格档 `-fsyntax-only` | **240/240 编译通过**（0 失败） |
| 伞头/版本 C++98 单元测试 | 6 个目标（`umbrella_macro`、`umbrella_version`、`umbrella_export`、`umbrella_exception_spec`、`explicit_conversion`、`umbrella_order` + 辅助 TU + `src/libs.cpp`）`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include` + gtest98 → 运行 | 双编译器 **27/27 TEST PASS**（4+2+4+4+10+3） |
| 测试纯度门禁 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` | **16/16 规则 PASS，0 违规**（扫描含 `tests/cxx14/cxx14/umbrella_cxx14_constexpr_test.cpp`） |
| 契约引用门禁 | `python3 tools/check_contract_refs.py --repo .` | **23 项，FAIL 0** |
| 许可证门禁 | `python3 tools/check_license_headers.py --repo .` | `total=935 derived=68 self=867 bad=0`（task-123 时 `total=934 derived=68 self=866`；task-142 复核更新） |
| 目录布局门禁 | `python3 tools/check_layout.py --repo .` | 通过（`L7 160 个头文件`，两级公开面完整） |
| 平台守卫 | `python3 tools/platform_guard.py --repo .` | 10 项，FAIL 0（A 真实违规 0、C 客观未验证 0、B 已收口 0） |
| 空白/补丁卫生 | `git diff --check`（含新增文件 `git diff --no-index --check` 或 `git add -N` 后检查） | rc=0，无空白错误 |
| 宏残留实测 | `/tmp/w3-umb/residue.py`：空 TU vs 伞头 TU 的 `-dM` 差集，按 `include/**` 中出现过的 `#define` 名称过滤，`-std=c++98`（task-142 复核用 `/tmp/cxx14-132/m/measure.py` 同法复测，2026-12-21） | 基线 g++ 502 / clang++ 503；当前 g++ **508** / clang++ **509**（+6：`CXX14_DETAIL_CONSTEXPR`、`CXX14_DETAIL_PLATFORM_COMPILER_CONSTEXPR_SPEC_HPP`、`CXX14_TT_CXX14`、`CXX14_TT_CXX11_NOEXCEPT`、`CXX14_GTHREAD_MUTEX_INIT`、`CXX14_GTHREAD_COND_INIT`；见 §5 P2-3；`include/` 160 头 / 145 guard） |

说明：未运行全量 `build-1.1.6`/ctest；未做跨平台六机矩阵；`tests/cxx14` 全量目录在本轮未重编（其它 worker 并发修改中），由 lead 集成时统一执行。

## 5. B 类边界、历史遗留与 P2 登记

### B 类边界（非 P0，保持/登记）

- **B-1（C++11 档 constexpr 不可用）**：`CXX14_DETAIL_CONSTEXPR` 仅 C++14+ 展开为 `constexpr`（`constexpr_spec.hpp:25-27`，`CXX14_TT_CXX14` 判定），C++11/C++98 档为空；1.1.6 只承诺 C++14 标准模式，C++11 的 constexpr 能力不在契约内。C++11 档伞头语法/运行期可用性已冒烟（§4）。
- **B-2（C++98 关键字宏窗口）**：C++98 下关键字 `constexpr`/`noexcept` 不是保留字，伞头各模块为 C++98 兼容可能临时 `#define constexpr`/`#define noexcept` 再 `#undef` 并恢复；用户在 include 前自定义同名宏的场景实测 rc=0（`user_macro_test.cpp`），但这是实现定义行为，不承诺任意宏内容组合。新测试不做关键字宏探针。
- **B-3（`unique_ptr` 非字面类型）**：`unique_ptr` 有用户提供的析构函数（`unique_ptr.hpp:578`；task-123 时记 `:562`，smart_ptr 1.1.6 P0 修复后行号漂移），宿主 `std::unique_ptr<int>` 同样不是字面类型，故不能声明 `constexpr unique_ptr` 变量；新测试只验证 `default_delete` 与 `unique_ptr` 运行期析构，不宣称 `constexpr unique_ptr` 能力。
- **B-4（伞头不保证 constexpr 的传递性）**：伞头只负责聚合；某模块若在 C++14 下仍不可常量求值，属该模块 1.1.6 范围而非伞头缺陷。本轮 `-dM` 无关键字宏泄漏 + 跨窗口探针通过，说明 1.1.5 登记的窗口根因已由 chrono/ratio/thread 修复；后续新增模块若引入关键字宏窗口，应各自登记。
- **B-5（C++14 下 `array` 成员 `begin/end` 非 constexpr）**：`array::begin/end`（`array.hpp:165/171/177/183`）按 C++14 [array] 与 GCC 6.4 不加 constexpr（C++17 才要求），数组 `begin/end` 由自由函数提供；新测试仅对自由函数与 `array` 的 const 成员（`size/empty/operator[]/at/front/back`）做常量求值。

### 历史遗留（1.1.5，未在本轮改变）

- 1.1.5 的 `noexcept` 契约（含 `istream_iterator` 默认构造 `noexcept` 为 false、容器 `cbegin/cend` 条件 `noexcept` 等）由 1.1.5 测试锁定，本任务不改；仅确认伞头聚合不破坏它们（umbrella 单元测试 27/27 PASS）。
- 1.1.5 报告与契约中与 `version` 相关的内容（版本宏、`smart_ptr_module_version`）未变。

### P2 / 需 lead 处理（不在 worker-3 写域）

- **P2-1（版本号仍 1.1.5，需 lead bump）**：`include/cxx14/version.hpp:27` 与 `:37` 当前为 `5`/`"1.1.5"`；按 1.1.6 发布流程应 bump 为 1.1.6。bump 时需同步两处硬编码测试：`tests/unit/cxx14/umbrella_macro_test.cpp:122`（`EXPECT_EQ(5, CXX14_VERSION_PATCH)`）与 `tests/regression/cxx14/hunt_r1_c9_01_test.cpp:73`（同为 `EXPECT_EQ(5, CXX14_VERSION_PATCH)`），以及 `version.hpp:18-19` 注释中的 `10105`/`1.1.5`（1.1.5 历史提交 `4cbfaa6b` 的 bump 模式：version.hpp + 两处测试 + README + CHANGELOG；本轮按 brief 禁止 worker 改版本/根文档）。
- **P2-2（API 快照陈旧）**：`docs/API分析/api-surface/target/version.md` 仍为 1.0.1（行号 19-34、仅 7 宏、缺 `smart_ptr_module_version`）；需 lead 在版本 bump 后用 `tools/api_surface.py` 重新生成（`tools/api_inventory.py`/`api_diff.py` 配套）。
- **P2-3（契约 #7/B-8 宏残留计数与测试名，已由 task-132 同步；集成冻结后复测待 lead）**：`docs/test-contract/cxx14.md:44`（#7）与 `:148`（B-8）原记 C++98 宏残留 488（g++ 15.2）/487（clang 21.1.8）/488/489/486 且测试名陈旧；**2026-12-21 由 task-132（worker-7）同步**：现 #7 在 `:51`、B-8 在 `:157`，记 g++ 15.2.0 **508** / clang++ 22.1.2 **509**（五类 124+60+143+126+55，clang 内部 127）、相对本工作树 HEAD 基线 502/503 新增 6 宏 = `CXX14_DETAIL_CONSTEXPR`、`CXX14_DETAIL_PLATFORM_COMPILER_CONSTEXPR_SPEC_HPP`、`CXX14_TT_CXX14`、`CXX14_TT_CXX11_NOEXCEPT`、`CXX14_GTHREAD_MUTEX_INIT`、`CXX14_GTHREAD_COND_INIT`；测试名已更新为 `TEST(UmbrellaMacro, DocumentedPublicMacrosRemainUsable)` / `TEST(Cxx14Regression, HuntR1C901DocumentedPublicMacrosRemainUsable)`（旧名已不存在）。本报告 task-142 复核按该口径刷新为 **508/509**（+6，基线 502/503）。若冻结前其它 worker 再增删宏，按 B-8 由 lead 复测并同步 #7/B-8 与回归快照（复测方法：空 TU vs 伞头 TU 的 `-dM` 差集，按 `include/**` 的 `#define` 名称过滤，`-std=c++98`）。
- **P2-4（可选）**：`tests/regression/cxx14/` 的 `hunt_r1_c9_01_test.cpp` 等 C++98 回归快照与 `docs/test-contract/cxx14.md` 同属契约维护面；若 lead bump 版本并刷新计数，建议一并在同一次提交中更新快照。

## 6. 共享改动与通知

- worker-3 未改任何共享文件（`detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、契约、API 快照均未触碰）。
- 依赖的共享层现状（只读核对，均 PASS）：`constexpr_spec.hpp`/`type_traits_language.hpp`/`noexcept_spec.hpp`/`platform.hpp` 的 `CXX14_DETAIL_CONSTEXPR`、`CXX14_TT_CXX14` 定义与 include 顺序；chrono/ratio/thread 窗口修复；container `min/max`（`detail/container/algorithm.hpp:378-403`）、array、iterator、smart_ptr 的 constexpr 修复。
- 需 lead 处理的共享改动：P2-1（version bump + 2 处硬编码测试 + 注释）、P2-2（API 快照重生成）、P2-3（契约 #7/B-8 已由 task-132 同步为 508/509 与新测试名；集成冻结后按 §5/B-8 复测 + 回归快照），见 §5。
- 报告口径刷新（task-142，worker-7，2026-12-21）：按 task-132 实测把本报告 §2/§4/§5 P2-3/§6/§7 的宏残留口径由 506/507（+4）更新为 **508/509（+6）**，并核对测试计数（unit 21 主 TU+25 辅/106 TEST、回归 3/7、标准模式 6/24、负向 8）、公开头 60（全库 160）、契约行号 `:51`/`:157` 与 `docs/test-contract/cxx14.md` 一致；同步修正 2 处行号漂移（`unique_ptr.hpp:562→:578`、`algorithm.hpp:378-405→:378-403`）；未改 include/测试/契约。

## 7. 结论

1. umbrella/version 模块自身在 1.1.6 属性族（constexpr / auto / 返回类型）下 **P0=0、P1=0**，无需修改 `include/`；伞头聚合、版本宏单一来源、运行期导出均正确。
2. 1.1.5 报告登记、1.1.6 审计确认的关键字宏窗口 P0 根因在 chrono/ratio/thread 且已修复；本轮以新测试固化「窗口前/窗口后模块经伞头可常量求值 + 与 `std::` 对拍」，并实测无关键字宏泄漏、C++98 用户关键字宏安全、多标准伞头 10/10 编译、60 公开头自包含 240/240 编译。
3. 遗留均为需 lead 在版本 bump/集成阶段处理的 P2：版本号 1.1.5→1.1.6（含 2 处硬编码测试）、API 快照重生成、契约 #7/B-8 宏残留与测试名已由 task-132 同步（508/509、+6 宏）但集成冻结后需复测；B 类边界 5 项已登记。
4. 验证全部真实执行：新测试双编译器 4/4 PASS；伞头/版本 C++98 单元测试双编译器 27/27 PASS；purity/contract/license/layout/platform 五门禁 PASS；未运行全量 ctest/跨平台矩阵（由 lead 集成执行）。
