# chrono 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.8（标准属性 `[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`；对齐 `alignas` / `alignof` / `CXX14_ALIGNAS` / `CXX14_ALIGNOF` / over-aligned；TLS `thread_local` 公开 API 缺口与内部 TLS 载体） |
| 模块 | `chrono`：公开聚合头 `include/cxx14/chrono/chrono.hpp`（1292 行）、`include/cxx14/chrono/ratio.hpp`（729 行）；**库实现 0 改动** |
| 任务 | `task-189`（1.1.8 审查线程池；本 worker `w118b-7`） |
| worktree / 分支 / 基线 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver118/integration` @ `069fe61a3fb93df681981a213b009b0e8ef3dd27`（工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支） |
| 参考 | `接口属性审查范围.md` §5（1.1.8 行：标准属性 / 对齐 / TLS）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/chrono.md`（B #57–#60、§3 #19–#21、§15）；`docs/验证/1.1.7/chrono.md`（9 节基线）；`docs/验证/1.1.6/chrono.md`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/{chrono,ratio}`（`high_resolution_clock` 别名 `chrono:777`，`is_steady` 常量 `chrono:728/763`） |
| 审查日期 / 编译器 | 2026-12-22；本机 Ubuntu 26.04.1 LTS x86_64（Linux 7.0.0-31-generic），`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`（i386 另加 `-m32`） |
| 结论 | **P0 = 0**（源码未改）；**P1 = 0**；**P2 = 3**（① 新增 C++14 正向证据 TU + 3 条 C++14 负向；② 契约新增 B #57–#60、计数/负向清单/§15 同步；③ 本报告）；**B 类边界 +4（#57 属性零消费点、#58 TLS 载体、#59 布局/对齐、#60 空类型无状态）**；C/D 类 9+1 不变；`include/cxx14/chrono/**` 与 `include/cxx14/detail/platform/**` **未改**（1.1.6 constexpr 与 1.1.7 virtual/final 结论未回退） |
| 测试 | 新增 `tests/cxx14/chrono/chrono_cxx14_attr_align_tls_test.cpp`（248 行、5 TEST、29 处 `static_assert`、61 条 `EXPECT_*`、4 个 `CONTRACT: chrono:57–60` 标记）；新增负向 `tests/negative/chrono/neg_chrono_clock_noexcept_spec.cpp`（24 行）、`neg_chrono_clock_stateless_empty.cpp`（20 行）、`neg_chrono_duration_natural_align.cpp`（20 行），均 `NEG-STD: c++14` + `NEG-EXPECT` + `NEG-LINE`；既有 5 个 cxx14 TU、12 个 unit 主 TU、2 个 integration TU、20 条负向未改动并回归通过 |
| 验证 | 两编译器严格档新 TU 各 **5/5 PASS**、0 告警；独立 CMake/Ninja `/tmp/w118b-7/cmake-build` `ctest -R chrono` **20/20 PASS**（12 unit + 2 integration + 6 cxx14）；负向 **23/23 PASS**（两编译器）；聚合头 C++98/C++11/C++14 × 两编译器 **6/6** 编译运行通过；新正例 `-m32` 两编译器各 **5/5 PASS**；g++ TSan 下新 TU **5/5 PASS** 无报告；`check_contract_refs --module chrono` **5 项 PASS**（A/B 行 49、标记 92 个/12 文件）；`test_purity --module chrono --gate` **16 项 FAIL 0** |
| 文件清单 | 新增：1 个 C++14 测试 TU、3 条 C++14 负向、本报告；修改：`docs/test-contract/chrono.md`；**未改**：`include/cxx14/chrono/**`、`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、tools、既有测试、其它模块 |
| 独立构建/验证目录 | `/tmp/w118b-7/`（`gtest/` 自建 gtest 目标文件、`probe/` 属性/对齐/TLS 探针、`cmake-build/` 独立 CMake/Ninja 构建、`evidence/` 日志、`chrono_attr_*` 直接编译产物） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 无库头硬错误/语义差异；标准属性、对齐、TLS 三族在 chrono 公开面均无缺陷；1.1.6 constexpr 与 1.1.7 virtual/final 结论保持、未回退；库实现 0 改动 |
| **P1 / P1-B** | **0** | 无近似实现项；`duration<int>()` 非 noexcept 为既有 B #11，GCC 6.4 同样未标 `noexcept`，不回退、不重开 |
| **P2** | **3** | ① 证据补强：新增 C++14 属性/对齐/TLS 正例 TU（5 TEST）与 3 条 C++14 负向；② 契约同步：§0 计数与 1.1.8 变更行、§1.6 新增 B #57–#60、§3.2 新增 #19–#21、§6 核对清单、§15 复核节；③ 本报告 |
| **C 类（明确不提供）** | **0 新增** | 无公开 TLS API、无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点——均按标准边界/无消费点登记 B（#57/#58），不伪造、不新增宏 |
| **B 类新增** | **4** | #57 标准属性零消费点；#58 公开 TLS API 缺口与内部 TLS 载体；#59 `duration`/`time_point` 布局与对齐（over-aligned rep、i386 ABI）；#60 时钟/ratio 空类型布局与无状态 |

- **范围对照**：`接口属性审查范围.md` §5 三族——① 标准属性公开/内部声明点与 `noexcept`/`throw()` 交互、`[[deprecated]]`/`[[carries_dependency]]` 无消费点登记；② 对齐（`duration`/`time_point` 布局与 over-aligned rep、时钟/ratio 空类型、i386 ABI、`alignas`/`alignof`）；③ TLS（`thread_local` 公开 API 缺口、内部 TLS 载体，不新增公开 TLS API）。三项均完成，结论为结构性无 P0。
- **与 `docs/1.1.8计划书.md` 的差异**：计划书 chrono 行按「只读审计 + 证据/契约补强」估算；实测源码无需改动（P0=0，P2 为测试/契约/报告），未超出计划书口径。
- **验证概览**：见上表「验证」与 §7；未执行项见 §7 末与 §8。

## 1. 审计口径与范围

### 1.1 P 级与判定口径（1.1.8）

- **P0**：公开接口硬编译错误/静默行为差异、C++14 标准属性/对齐/TLS 语义与标准或 GCC 6.4 基线不符、over-aligned 或布局差异破坏标准可观察语义、宏窗口/平台宏污染用户代码等必须修复项。
- **P1**：非硬错误但语义/契约不完整；**P1-B**：C++98/C++11 语言或实现差异以边界收口。
- **P2**：契约/测试/文档同步与证据补强，不改变库行为。
- 语言基线：chrono 为 C++98 可用的兼容实现；C++14 档 `constexpr`/`noexcept` 拼写由 `include/cxx14/detail/platform/compiler/{constexpr_spec,noexcept_spec}.hpp`（T0/lead 写域，只读）映射。C++14 对拍只断言标准强制且各实现一致的语义/布局（`noexcept`、空类型、自然对齐、`is_standard_layout`/`is_trivially_copyable`），实现定义项一律锁 GCC 6.4 基准。
- 铁面测试规范：新 TU 只经公开聚合头 `#include <cxx14/chrono/chrono.hpp>`，无平台/编译器/标准宏、无条件编译、无 detail include；负向文件 `NEG-STD: c++14`（非 cxx14 负向禁 `std::` oracle，见 §4.2 的 `std::declval` 修正）。

### 1.2 检查面与源码静态证据

- **标准属性**：`[[noreturn]]`、`[[deprecated`、`[[carries_dependency`、`CXX14_NORETURN`、`CXX14_DEPRECATED*`、`CXX14_CARRIES*` 在 `include/cxx14/chrono/**`、`tests/{cxx14,unit}/chrono/**` 的命中；`correct` 的 `noexcept` 拼写由 `CXX14_DETAIL_NOEXCEPT` 承担（`noexcept_spec.hpp`：C++11+ → `noexcept`，C++98 → `throw()`）。
- **对齐**：`CXX14_ALIGNAS`、`CXX14_ALIGNOF`、裸 `alignas`/`alignof`、`aligned_storage`/`aligned_buffer`、over-aligned rep、i386 SysV ABI（`-m32`）在 chrono 头的使用/布局；GCC 6.4 `chrono`/`ratio` 布局基线。
- **TLS**：`thread_local`、`__thread`、`pthread_key`、`FlsAlloc`、`TlsAlloc`、`std::mutex`/同步载体在 chrono 头与 platform 层的引用。
- **源码事实（只读）**：
  - `include/cxx14/chrono/chrono.hpp` 与 `ratio.hpp` 对 `CXX14_NORETURN|CXX14_DEPRECATED|CXX14_CARRIES|CXX14_ALIGNAS|CXX14_ALIGNOF|CXX14_ALIGNED|CXX14_THREAD|thread_local|__thread|pthread_key|FlsAlloc|TlsAlloc` **0 命中**；`tests/cxx14/chrono/` 与 `tests/unit/chrono/` 同样 0 命中（审计时新 TU 尚未创建）。
  - T0 `include/cxx14/detail/platform/compiler/attributes.hpp` 只定义 `CXX14_NORETURN` / `CXX14_ATTRIBUTE_MAY_ALIAS` / `CXX14_ALIGNOF*` / `CXX14_ALIGNAS`；`include/cxx14/detail/platform/` 下无 `DEPRECATED`/`CARRIES_DEPENDENCY` 类宏（无消费点，不新增）。
  - `chrono.hpp:404` `struct duration`：唯一数据成员 `rep __r;`（`:540`）；`chrono.hpp:718` `struct time_point`：唯一数据成员 `duration __d;`（`:770`）；`ratio.hpp:396` `struct ratio`：无数据成员（纯静态常量 + `type`）。→ 对齐由 rep 自然传播、无对齐存储桶。
  - `chrono.hpp:880-886` `__clock_steady_flag<_IsSteady>` 提供 `is_steady` ODR 定义；`chrono.hpp:906/947` system/steady 继承 `__clock_steady_flag<false/true>`；`chrono.hpp:962` `typedef system_clock high_resolution_clock;`（对照 GCC 6.4 `chrono:777` `using high_resolution_clock = system_clock;`、`chrono:728/763` `is_steady = false/true`）。
  - 时钟为无状态空类型：无静态可变数据、无互斥、无 TLS key/缓存；`now()`/`to_time_t`/`from_time_t` 直接转发平台函数。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 标准属性

| 属性 | chrono 公开面消费点 | 结论 | 证据 |
|---|---|---|---|
| `[[noreturn]]` | 无 | 登记 B（#57）；不引入 | 公开面无永不返回入口（`now`/`to_time_t`/`from_time_t` 均正常返回；`throw` 路径经异常模块 `__throw_*`，不在 chrono 头内声明 `noreturn`）；GCC 6.4 chrono 同样未用 |
| `[[deprecated]]` | 无 | 登记 B（#57）；不引入 | `CXX14_DEPRECATED*` 宏在平台层不存在、chrono 无用点；含 `deprecated` 实体会在用户 `-Werror=deprecated-declarations` 下破坏兼容 |
| `[[carries_dependency]]` | 无 | 登记 B（#57）；不引入 | chrono 无原子操作/consume 依赖链；g++ 在非原子场景对用户 `[[carries_dependency]]` 报 `-Werror=attributes`（attribute ignored），故用户侧仅探针登记、不纳入严格 TU |
| `noexcept` 规格（标准强制，不是 `[[noreturn]]` 消费面） | `system_clock::now()`、`steady_clock::now()`、`to_time_t`、`from_time_t` | A/B 既有 #35/#36；正例 + 负向锁定 | 正例 `ClockNoexceptSpecification` 静态断言/运行期断言 + 宿主 std 对拍；负向 `neg_chrono_clock_noexcept_spec.cpp` 以「四入口 `noexcept` 同时为真」取反锁定规格不可削弱 |

- **`noexcept`/`throw()` 交互**：C++14 严格档 `CXX14_DETAIL_NOEXCEPT` 展开为 `noexcept`；C++98/C++11 模式经聚合头编译运行探针 6/6 通过（§7.6）。`to_time_t` 的异常规格属标准强制（`[time.clock.system]`），但实参临时 `time_point` 的构造并非 `noexcept`，因此探针中 `noexcept(to_time_t(temp))` 为 0 是参数求值所致、不是 `to_time_t` 的规格问题——正例用左值变量（与既有 `noexcept_parity_test` 一致），负向用命名空间级 `const time_point` 对象，均得 `noexcept(to_time_t(lvalue))==true`。
- **用户态属性/宏窗口**：`chrono.hpp` 的 `constexpr`/`noexcept` 宏窗口（`push_macro`/`pop_macro` 成对）在 include 后恢复；新 TU 在 include 之后于全局作用域声明 `[[noreturn]]` 函数、`[[deprecated]]` 函数、`alignas(32)`/`alignas(64)` 变量并静态断言/运行断言，`-Wall -Wextra -Werror -pedantic-errors` 0 告警。`[[deprecated]]` 函数在严格 TU 内只声明/定义不调用（避免 `-Werror=deprecated-declarations` 及 gtest 打印函数类型时的 `sizeof` 问题）；其 `-Wdeprecated-declarations` 诊断在探针 `/tmp/w118b-7/probe/attr_global.cpp` 中单独验证（使用即告警、`rc=0` 非严格档）。
- **内部声明点**：chrono 头无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 内部声明；错误抛出统一在 `include/cxx14/error/` 等其它模块，chrono 无本地重复声明，不存在跨模块属性不一致。

### 2.2 对齐与布局（B，锁 GCC 6.4）

探针 `/tmp/w118b-7/probe/layout_probe.cpp`（宿主 std 对拍仅作补充，实现定义锁 GCC 6.4）真实输出：

| 类型 | x86_64 g++ (size/align) | i386 `-m32` g++ (size/align) | 说明 |
|---|---|---|---|
| `duration<int>` | 4 / 4 | 4 / 4 | 与宿主 std 同 |
| `duration<long long>` | 8 / 8 | 8 / **4** | i386 `alignof(long long)==4`（SysV ABI）；std 同 |
| `duration<double>` | 8 / 8 | 8 / 4 | std 同 |
| `duration<long double>` | 16 / 16 | 12 / 4 | std 同 |
| `duration<rep32>`（`alignas(32) int`） | 32 / 32 | 32 / 32 | over-aligned rep 自然传播，无桶上限 |
| `duration<rep64>`（`alignas(64) int`） | 64 / 64 | 64 / 64 | 同上（宿主 std 未提供 rep32/64 对拍，仅锁自然传播语义） |
| `time_point<system_clock>` | 8 / 8 | 8 / 4 | 与 `duration<long long>` 同 |
| `time_point<system_clock, duration<rep32>>` | 32 / 32 | 32 / 32 | over-aligned duration 传播 |
| `ratio<1,1>` | 1 / 1 | 1 / 1 | 空类型 |
| `system_clock` / `steady_clock` / `high_resolution_clock` | 1 / 1 | 1 / 1 | 空类型（无数据成员、无同步/TLS 状态） |

- **结论**：`duration`/`time_point` 单成员直存 → `alignof`/`sizeof` 随 rep 自然传播；`duration<rep32/64/128>` 对齐 32/64/128、`sizeof` 32/64/128，不依赖 `aligned_storage`/`aligned_buffer` 一类有桶上限的对齐存储；i386 ABI 与宿主 std 逐项一致；`duration`/`time_point` 为 `is_standard_layout`/`is_trivially_copyable`，时钟/ratio 为 `is_empty`。
- **与 GCC 6.4 / 宿主差异**：标准未规定 `duration`/`time_point` 的布局/对齐细节（仅 `[time.duration]`/`[time.point]` 数据成员语义），布局属实现定义 → B #59；GCC 6.4 的 `duration`/`time_point` 亦为单成员模板、时钟为空类，本库与之一致；宿主 `std::chrono` 仅用于标准强制可观察语义（自然对齐、空类型）对拍。i386 差值由 SysV ABI 决定，`-m32` 探针/正例验证。

### 2.3 TLS

- **公开 TLS API 缺口**：C++14 `[time]`（20.11）未要求任何 TLS 公开接口（无 `thread_local` 时钟/缓存/每线程对象），GCC 6.4 chrono 同样不提供 → 本库不提供公开 TLS API、不新增 `thread_local` 声明，登记 B（#58）。
- **内部 TLS 载体**：`chrono.hpp`/`ratio.hpp` 零 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc` 引用；时钟为无状态空类型（§2.2），不持有互斥、key 或每线程缓存；`now()` 每次直接调用平台时钟源，无 TLS 状态可泄漏；平台层（`detail/platform`）的时钟实现仅调用系统 API，无 chrono 自建 TLS 载体。→ 无内部 TLS 载体需审计/登记为缺陷。
- **用户 TLS 可用性**：公开类型可正常用于用户 `thread_local`：新 TU `ThreadLocalChronoObjectsArePerThread` 以 `thread_local duration<long long>` / `time_point` / `const duration<int>` / `system_clock` 验证子线程写入不泄漏回主线程、初值保持、TLS 内 `sizeof(system_clock)==1` 布局不变；g++ TSan 下 5/5 通过无报告。

### 2.4 GCC 6.4 / 宿主差异（登记 B，不冒充 A）

- `high_resolution_clock` 别名：本库 `typedef system_clock`（`chrono.hpp:962`）；GCC 6.4 `using high_resolution_clock = system_clock;`（`chrono:777`）；实现定义（标准允许为 system 或 steady）→ #56/#60 既有/新增 B。
- `is_steady` 常量：`system_clock=false`、`steady_clock=true`（GCC 6.4 `chrono:728/763`；本库 `chrono.hpp:880-886` 基类方案）；1.1.6/ODR 结论未回退（`cxx14_steady_contract_test` 通过）。
- `duration<int>()` 非 `noexcept`：GCC 6.4 同样未对默认构造标 `noexcept`（探针：`std default=1` 仅宿主较新 stdlib 的实现细节；本库与 GCC 6.4 一致=0）→ 既有 B #11，不回退、不重开。
- `system_clock` 精度/epoch、`steady_clock` epoch：既有 B #56，本次未改。

## 3. P0 判定与修复

- **P0 = 0**。`include/cxx14/chrono/chrono.hpp`、`include/cxx14/chrono/ratio.hpp` 无任何改动（`git diff --stat` 无 chrono 头）。
- 未发现需要修复的标准属性/对齐/TLS 缺陷：`noexcept` 规格正确；布局/对齐自然且无桶上限；无内部 TLS 载体；无宏污染。
- 1.1.6 constexpr 交付与 1.1.7 virtual/override/final 结论保持：`tests/cxx14/chrono/` 既有 5 TU（constexpr、noexcept_parity、steady_contract、traits、virtual_final）在独立构建 6/6 通过；`const_test`/`clock_test` 等 unit 测试全通过。
- 1.1.6 B#31 等 concurrency 历史项与 chrono 无关，本模块未触碰。

## 4. 测试变更

### 4.1 新增正例 `tests/cxx14/chrono/chrono_cxx14_attr_align_tls_test.cpp`（248 行 / 5 TEST / 29 处 `static_assert` / 61 条 `EXPECT_*`）

- 只经 `#include <cxx14/chrono/chrono.hpp>`；无平台/编译器/标准宏、无条件编译、无 detail include。
- TEST 位置与契约标记：
  - `:117` `// CONTRACT: chrono:57` → `:118` `TEST(ChronoAttrAlignTlsCxx14, ClockNoexceptSpecification)`：四入口 `noexcept` 静态/运行断言 + 宿主 std 对拍；
  - `:133` `TEST(..., UserStandardAttributesAfterInclude)`：用户 `[[noreturn]]`（try/catch 调用，异常即不返回）、`[[deprecated]]` 声明可编译、`alignas(32/64)` 变量 `alignof`/`sizeof`；
  - `:155` `// CONTRACT: chrono:59` → `:156` `TEST(..., DurationTimePointAlignmentPropagation)`：`duration`/`time_point` 对齐/尺寸（`int`/`long long`/`double`/`long double`/rep32/64/128）、over-aligned 传播、standard-layout/trivially-copyable、宿主 std 自然对齐对拍；
  - `:191` `// CONTRACT: chrono:60` → `:192` `TEST(..., StatelessEmptyClocksAndRatio)`：三时钟 + ratio 的 `is_empty`、size/align=1、`high_resolution_clock` 别名、空类型 trait；
  - `:216` `// CONTRACT: chrono:58` → `:217` `TEST(..., ThreadLocalChronoObjectsArePerThread)`：`thread_local` 承载 chrono 对象，`std::thread` 写入隔离、主线程初值保持、TLS 内时钟 `sizeof==1`。
- 源文件头说明含 1.1.8 三族审计点与 GCC 6.4 基准注释。

### 4.2 新增负向 3 条（`tests/negative/chrono/`，`NEG-STD: c++14`）

| 文件 | 行数 | `NEG-EXPECT` | 锁定内容 |
|---|---|---|---|
| `neg_chrono_clock_noexcept_spec.cpp` | 24 | `static assertion failed\|static_assert failed\|static_assertion<false>` | 四入口 `noexcept` 规格不可削弱（#35/#36/#57） |
| `neg_chrono_clock_stateless_empty.cpp` | 20 | 同上 | 时钟必须为空类型（size=1/align=1），不得携带数据/TLS/同步载体（#58/#60） |
| `neg_chrono_duration_natural_align.cpp` | 20 | 同上 | `duration`/`time_point` 自然对齐传播、无隐藏过度对齐（#59） |

- 三文件均单行 `static_assert` + 行尾 `NEG-LINE`，按 `run_negative_tests.py --module chrono` 两编译器 PASS。
- **修正记录**：`neg_chrono_clock_noexcept_spec.cpp` 初版在非 cxx14 负向中用 `std::declval` 取左值，被 `test_purity` R10（非 cxx14 测试禁 std 对拍/oracle）判违规；改为匿名命名空间级 `const cxx14::chrono::system_clock::time_point g_probe_time_point;` 后 purity 16/16 通过、负向 PASS。教训：非 cxx14 负向文件不得用 `std::` 设施，需要左值时用命名空间级 const 对象或函数参数。

### 4.3 既有测试回归（未改动）

- `tests/cxx14/chrono/` 既有 5 TU：constexpr、noexcept_parity、steady_contract、traits、virtual_final 在独立构建全部通过（6/6 含新 TU）。
- `tests/unit/chrono/` 12 主 TU（93 TEST）、`tests/integration/` 2 TU（6 TEST）全通过（ctest 20/20）。
- 负向既有 20 条 + 新增 3 条 = 23 条全 PASS（两编译器）。
- 聚合头 C++98/C++11/C++14 模式探针 6/6 编译运行（C++98 下 `constexpr`/`noexcept` 经平台宏退化，未触碰）。

### 4.4 探针与原始输出（`/tmp/w118b-7/probe`，不入库）

- `layout_probe.cpp`：x86_64 与 `-m32` 布局/尺寸/trait/noexcept 表（见 §2.2/§2.4）。
- `attr_tls_probe.cpp`：用户 `[[noreturn]]`、`alignas(32/64)`、TLS chrono 对象双线程隔离 + `static_assert` 链，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 编译运行 `rc=0`。
- `attr_global.cpp`：`[[deprecated]]` 使用告警验证（非严格档，`rc=0`）；`attr_unused.cpp`：clang `-Wunused-function` 教训（匿名 namespace inline 未用函数）。
- `std_modes.cpp`：聚合头 C++98/C++11/C++14 × g++/clang++ 编译运行 6/6。
- `layout_g++_m32` / `layout_clang++_m32`：i386 探针（宿主 std 对拍）。

## 5. B 类边界与 C 类（登记，不改）

- **B #57**：标准属性消费点零消费（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）——无适用公开/内部声明，不新增属性；`noexcept` 为标准强制，不属于此列。
- **B #58**：chrono 公开 TLS API 缺口与内部 TLS 载体——标准无 TLS 要求、本库不提供、无内部载体；用户 `thread_local` 可用且逐线程隔离。
- **B #59**：`duration`/`time_point` 布局与对齐（含 over-aligned rep、i386 ABI）——实现定义锁 GCC 6.4 + 宿主 std 自然对齐对拍。
- **B #60**：`system_clock`/`steady_clock`/`high_resolution_clock`/`ratio` 空类型布局与无状态——`high_resolution_clock` 别名锁 GCC 6.4。
- **C 类不变**：`chrono_literals`（#53）、无单调源平台 `steady_clock`（#52）、无公共 rep/9 元 `common_type`（#54）、C++17 特性（#55）等均不提供，未新增 C 类。
- **不新增宏/不伪造**：未新增 `CXX14_DEPRECATED*`/`CXX14_CARRIES*`/`CXX14_THREAD*` 等无消费点宏；未新增公开 TLS 接口；未改 `attributes.hpp`。

## 6. P1 / P2 与文档交接

- **P1 = 0**：无近似实现/语义不完整项。`duration<int>()` 非 `noexcept`（B #11）锁 GCC 6.4、不回退；`high_resolution_clock` 别名与时钟精度/epoch 属既有 B #56。
- **P2-1（测试）**：新增正例 TU + 3 条负向（§4）。
- **P2-2（契约）**：`docs/test-contract/chrono.md` 更新——§0「测试目录」（cxx14 6 TU / 26 TEST、负向 23 条）、「契约维护」（+1.1.8 变更行/报告链接）、「完成状态」、A/B/C/D 计数（59 行：A40/B9/C9/D1）、§1.6 新增 B #57–#60 行与尾注、§3.2 新增 #19–#21 与计数说明、§6 核对清单（59 行、A/B 行 49、负向 23、ctest 20 = 12+2+6）、文末 §15（1.1.8 复核节）。
- **P2-3（报告）**：本文件 `docs/验证/1.1.8/chrono.md`。
- **交接 lead**：建议在 `docs/1.1.8计划书.md` chrono 行备注「审计完成：源码未改，B #57–#60 登记，P2 测试/契约补强（task-189）」；1.1.8 三机/六机与覆盖率未重跑。

## 7. 验证与证据（真实执行）

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（分支 `ver118/integration` @ `069fe61a`），本机 g++ 15.2.0 / clang++ 22.1.2。以下命令均本轮真实运行；日志在 `/tmp/w118b-7/evidence/`、构建在 `/tmp/w118b-7/cmake-build`。

```text
# 0) 基线
git rev-parse HEAD -> 069fe61a3fb93df681981a213b009b0e8ef3dd27
g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0 ; Ubuntu clang version 22.1.2
git diff --stat -- include/cxx14/chrono -> （空，库实现 0 改动）

# 1) 新 TU 严格档直接编译+运行（两编译器）
g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
  -Iinclude -Itests -Ithird_party/googletest/include \
  tests/cxx14/chrono/chrono_cxx14_attr_align_tls_test.cpp \
  /tmp/w118b-7/gtest/gtest-all-g++.o /tmp/w118b-7/gtest/gtest_main-g++.o \
  -o /tmp/w118b-7/chrono_attr_g++
-> rc=0；[==========] 5 tests from 1 test case ran. [  PASSED  ] 5 tests.
clang++ 同命令（clang++ 目标文件）-> rc=0；[  PASSED  ] 5 tests.

# 2) 独立 CMake/Ninja 构建 + chrono 全量 ctest
cmake -G Ninja -S . -B /tmp/w118b-7/cmake-build -DCMAKE_BUILD_TYPE=Release -> rc=0
ninja <20 个 chrono 目标> -> 全部链接成功
ctest --test-dir /tmp/w118b-7/cmake-build -R chrono
-> 100% tests passed, 0 tests failed out of 20
   标签：cxx14_module_chrono 18、cxx14_std14 6、cxx14_integration 2、cxx14_timing 1
   （12 unit + 2 integration + 6 cxx14；新 TU 为 #348）

# 3) 负向（两编译器）
python3 tools/run_negative_tests.py --repo . --module chrono --cxx g++
-> 小结：23 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
python3 tools/run_negative_tests.py --repo . --module chrono --cxx clang++
-> 小结：23 项，FAIL 0 项（同上）

# 4) 门禁
python3 tools/check_contract_refs.py --repo . --module chrono
-> 契约文件：1 个；A/B 接口契约行：49 条；B 边界行：0 条；契约标记：92 个（12 个文件）
   5 项全 PASS，FAIL 0
python3 tools/test_purity.py --repo . --module chrono --gate
-> 16 项，FAIL 0；R1..R16 规则计数全 0

# 5) i386（SysV ABI 验证）
g++/clang++ -m32 重编 gtest + 新 TU -> 各 [  PASSED  ] 5 tests.
layout 探针 -m32：duration<long long> 8/4、time_point 8/4、rep32 32/32、rep64 64/64、时钟 1/1（与宿主 std 一致）

# 6) 聚合头三模式 × 两编译器
g++/clang++ -std=c++98|c++11|c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
  -Iinclude std_modes.cpp -> 6/6 编译运行通过，输出 "chrono ok: 1 ..."

# 7) TSan（g++，O1 -g；gtest 非 TSan 目标文件）
g++ -std=c++14 -O1 -g -fsanitize=thread -Wall -Wextra -Werror -pedantic-errors -pthread \
  ... chrono_cxx14_attr_align_tls_test.cpp ... -o /tmp/w118b-7/chrono_attr_tsan
TSAN_OPTIONS=halt_on_error=1 /tmp/w118b-7/chrono_attr_tsan
-> [  PASSED  ] 5 tests.；无 ThreadSanitizer 报告

# 8) 探针
/tmp/w118b-7/probe/attr_tls_g++ -> rc=0（严格档编译运行）
/tmp/w118b-7/probe/attr_global_g++ -> rc=0（deprecated 用户态诊断探针，非严格档）
/tmp/w118b-7/probe/layout_g++ / layout_g++_m32 -> 输出见 §2.2
```

**未执行/限制**：

- 三机（`centos6` / `win11` / `macos`）与历史六机矩阵**未重跑**；本机仅 x86_64 Linux（i386 为宿主 `-m32` 模拟，非实机）；GCC 6.4 仅仓库源码对照、未实机运行。
- MSVC/Windows、macOS、32 位 Windows 上的 `long double`/对齐细节未实测，按 B 登记（不以宿主 std 冒充跨平台 A 类）。
- `coverage_report.py --module chrono --gate` 未重跑（既有历史基线，以 lead 集成门禁为准）。
- `[[deprecated]]` 用户诊断未纳入严格 TU（仅探针）；`[[carries_dependency]]` 用户侧在 g++ 非原子场景被 `-Werror=attributes` 拒绝，仅作审计登记（chrono 无消费点）。
- 1.1.6/1.1.7 三机报告所述结论未回退，但本轮未重跑三机。

## 8. 跨模块、风险与交接

- **共享平台头（只读，归 T0/lead）**：`include/cxx14/detail/platform/compiler/attributes.hpp` 工作区有 lead/T0 的 1.1.8 未提交改动；chrono 头**未消费**其中属性宏，故其 diff 对 chrono 无影响；chrono 仅经 `platform.hpp` 聚合间接包含，未改共享头。`constexpr_spec.hpp`/`noexcept_spec.hpp` 同样只读。
- **跨模块**：无。chrono 不依赖 atomic/concurrency；错误抛出经异常模块，与 chrono 属性无交叉。`docs/test-contract/chrono.md` 为唯一契约改动；未改 `docs/1.1.8计划书.md`（建议 lead 备注）。
- **残余风险**：
  1. 实现定义项（时钟精度/epoch、`high_resolution_clock` 别名、布局细节）以 GCC 6.4 + 宿主 std 可观察语义为基准，跨 ABI（i386/win/mac）依赖平台 ABI 自然对齐，已在 B #56/#59/#60 登记；三机未重跑。
  2. `[[deprecated]]`/`[[noreturn]]` 用户属性仅作为「include 后仍可用」证据；chrono 自身不使用任何标准属性（除标准强制 `noexcept` 规格），若后续新增永不返回入口需重新审计 #57。
  3. 新增负向 `neg_chrono_clock_noexcept_spec.cpp` 的 `NEG-EXPECT` 依赖两编译器 `static_assert` 诊断文本；g++/clang++ 已实测命中，若未来编译器更改诊断措辞需同步更新正则。
- **交接**：`task-189` 已交付正/负测试、契约、报告；1.1.8 后继其它模块任务按队列领取；`task-206`（concurrency 覆盖率基线）另见 lead 安排。

## 9. 结论

- **标准属性**：chrono 公开面与内部均无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点 → B #57 登记、不新增属性；`noexcept` 规格（`now`/`to_time_t`/`from_time_t`）为标准强制并与 GCC 6.4 一致，正例 + 负向锁定；用户属性在 include 后仍可用。
- **对齐（B，锁 GCC 6.4）**：`duration`/`time_point` 单成员直存，对齐/尺寸随 rep 自然传播；over-aligned rep（32/64/128）无桶上限；时钟/ratio 为 size=1/align=1 空类型；i386 与宿主 std 逐项一致（`alignof(long long)==4`）；`duration`/`time_point` 标准布局且可平凡复制。
- **TLS**：无公开 TLS API、无内部 TLS 载体（零 `thread_local`/pthread key/FlsAlloc/同步状态）；用户 `thread_local` 可承载 chrono 对象且逐线程隔离 → B #58。
- **总评**：**P0 = 0、P1 = 0、P2 = 3**；库实现 0 改动；1.1.6 constexpr 与 1.1.7 virtual/final 结论未回退；新增 1 个 C++14 TU（5 TEST）、3 条 C++14 负向、契约 B #57–#60 与 §15、本报告；两编译器严格档、独立 ctest 20/20、负向 23/23、i386、TSan、三模式聚合头与门禁全部真实通过。GCC 6.4 仅源码对照、三机/六机与覆盖率未重跑（见 §7 末、§8）。
