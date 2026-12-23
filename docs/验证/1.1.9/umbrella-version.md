# umbrella/version 模块 1.1.9 审查报告（声明 / 链接 / ODR 与平台层异常原语分发）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.9（声明/链接/ODR 审计；伞头 `include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp`、平台层 `include/cxx14/detail/platform/**`；**不新增公开 API/宏**，不改伞头与版本语义） |
| 模块 | umbrella-version（`task-236`；1.1.9 写域：`include/cxx14/cxx14.hpp`、`version.hpp`、`include/cxx14/detail/platform/**`、`tests/unit/cxx14`、`tests/negative/cxx14`、`docs/test-contract/cxx14.md`、本报告；与 `task-229` cstddef、`task-230` cstdint 测试/契约共享） |
| 任务 | `task-236`（1.1.9 线程池；`docs/验证/1.1.9/README.md` 原记「待开始」，本轮领取并完成） |
| 分支 / 基线提交 | `ver119/integration` @ `966ce70c`（1.1.9 工作树；含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-23 |
| 结论 | **P0 = 1**（平台层异常 ABI 原语声明/分发缺陷：`select/exception_ops.hpp` 在平台选择层声明 11 个非 `inline` `exception_ptr_abi_*`，`inline` 定义只在 `abi/eh.hpp` 选入后端后可见 → 跨 TU inline 声明不一致 IFNDR，纯平台 TU odr-use 原语时两编译器复现 `undefined reference`；按 lead 决策以 **B 方案**「分发/特化归位 `abi/eh.hpp`、`exception_ops.hpp` 只保留前置声明模板」修复，公开面零变化）；**P1 = 0**；**P2 = 4**（①契约 `cxx14.md` 新增 #26、B-13/B-14/B-15、合入 cstddef/cstdint 1.1.9 增量与 §14；②新增 2-TU 正测 3 TEST + 2 条 C++14 负向；③Win32 6 个 `static inline`→`inline` 静态修复（未实机，B-15）；④版本 bump 与 README 索引由 lead 收口——契约 §0 已列必改项）；**B 类 3 项**（B-13 cstddef、B-14 cstdint、B-15 umbrella/平台层）+ **C 类 0 新增**（既有 #24/#25 不变）；error 模块回归：`ctest` 19/19、负向 26/26、purity 16/16、契约 5 项全 PASS |
| 关键跨模块事实 | 初版按「给 11 个声明加 `inline`」修复后，`w118b-7` 报告 error 模块回归（新增链接失败），lead 指示紧急撤回并改定 B 方案（m03849）；B 方案落地后 `error` 模块 cxx14/负向/ctest 全部重跑通过，并由 `w118b-6` 做独立只读复核（已收到冻结清单与验证范围） |
| 测试 | 新增 `tests/unit/cxx14/umbrella_linkage_test.cpp`（122 行 / 3 TEST / 3 `CONTRACT: cxx14:26`）+ 2 辅助 TU（`_platform_only.cpp` 45 行、`_error_tu.cpp` 76 行）+ 共享头（48 行）；新增负向 `tests/negative/cxx14/neg_umbrella_abi_primitive_not_exported.cpp`（21 行）、`neg_umbrella_placeholder_not_toplevel.cpp`（20 行），均 `NEG-STD: c++14`；`tests/unit/cxx14` 21 主+25 辅/106 → **24 主+29 辅/116 TEST**；负向 cxx14 14 → **16**；contract 25 → **26 行**；契约标记 **144 → 147**（37 文件）；全量 `tests/cxx14/*_test.cpp` 快照 116 → **134**；协作增量另计（cstddef、cstdint 见 §6/§14 契约） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（x86_64，Ubuntu 26.04.1 LTS / Linux 7.0.0-31-generic，cmake 4.2.3 / ninja 1.13.2）：两编译器严格档 per-TU **76/76**（24 unit 主 TU C++98 + 14 标准模式主 TU C++14，含自动链接辅助 TU 与 `src/libs.cpp`，`PER_TU_TOTAL=76 FAIL=0`）；新 2-TU 测试 C++98 严格档与 `-flto -Wodr` 各 3/3 × 两编译器；`ctest -L 'cxx14_module_(cxx14|cstddef|cstdint|error)'` **60/60**（cxx14 30、cstddef 5、cstdint 6、error 19），独立 Ninja 构建 1014/1014、rc=0、0 warning；负向 cxx14 **16/16**、error **26/26**、cstddef 3/3、cstdint 7/7（均两编译器）；契约 5 项 PASS（147 标记/37 文件）；purity 16/16；includes PASS（1517 条/21 头）；license bad=0（1209 文件）；platform_guard 10 项 FAIL 0；layer_guard 162 头/652 边/0 违规；i386 探针：混合 2-TU `-m32` 链接运行 rc=0（两编译器）、`only_prim` 编译错误（两编译器）；探针：纯平台 TU 0 原语符号、异常使用 TU 预处理 37 个 ABI token、混合 2-TU LTO 4/4 rc=0、`abi/eh.hpp` 直含 2/2 rc=0 |
| 文件清单 | 修改 `include/cxx14/detail/platform/select/exception_ops.hpp`（127→45 行）、`abi/eh.hpp`（+分发与特化）、`abi/itanium.hpp`（+11 inline 前向声明）、`abi/msvc.hpp`（同）、`platform.hpp`（注释）、`os/win32/gthread.hpp`（2 处）、`os/win32/wait_address.hpp`（4 处）、`docs/test-contract/cxx14.md`（201→251 行）；新增 4 个正测文件 + 2 个负向文件 + 本报告。**未改** `include/cxx14/cxx14.hpp`（54 行）、`version.hpp`（51 行）、其它公开/平台头、`tests/regression/**`、`docs/API分析/**`、`docs/验证/1.1.9/README.md`、`docs/1.1.9计划书.md`、CMake、tools、根文档 |
| 独立构建/验证目录 | `/home/wpx/桌面/tmp/cxx14-119-build-w118b-5/`（`gtest_own/` 自建两编译器 gtest 静态库、`cmake/` 独立 CMake/Ninja 构建、`logs/` 构建与 ctest 日志）；`/home/wpx/桌面/tmp/cxx14-119-probe-w118b-5/`（ODR/ABI/符号/`-m32` 探针与 `verify/per_tu.sh`；均不入库） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1** | 平台层异常 ABI 原语声明/分发：`select/exception_ops.hpp` 曾在平台选择层声明 11 个 `exception_ptr_abi_*`（无 `inline`），而 `inline` 定义只在 `abi/eh.hpp` 选入 `itanium.hpp`/`msvc.hpp` 后可见；纯平台 TU（只含 `platform.hpp`）odr-use 原语时两编译器均复现 `undefined reference to cxx14::detail::platform::exception_ptr_abi_create/equal`。按 lead 决策采用 **B 方案**：`exception_ops.hpp` 只保留 `template<platform_id P> struct exception_ptr_ops;` 前置声明与选择注释，`exception_ptr_ops_abi_forward` 与 `id_posix/id_win32/id_single` 特化迁入 `abi/eh.hpp`，`itanium.hpp`/`msvc.hpp` 在 storage typedef 后补 11 个 `inline` 前向声明；公开面/错误模块 ABI 路径零变化 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；Win32 6 个 `static inline`→`inline`（`os/win32/{gthread,wait_address}.hpp` 的 `__gthread_once_lock/cond`、`wait_on_address_api_state/fallback_lock/cond/head`）为保持 C++98 7.1.2/4 函数级静态对象跨 TU 唯一语义的静态修复，Windows 未实机，与 MSVC 路径未实机一并登记 B-15 |
| **P2** | **4** | ①契约 `docs/test-contract/cxx14.md` 新增 #26（A）与 B-13/B-14/B-15，合入 cstddef/cstdint 1.1.9 增量（#18/#19 2-TU 证据、负向 14→16、计数 26 行、§14）；②新增 2-TU 正测 3 TEST（3 个 `CONTRACT: cxx14:26`）与 2 条 C++14 负向；③Win32 6 处 `static inline`→`inline`（未实机）；④版本 bump（`version.hpp` PATCH 8→9、`"1.1.9"`、两处硬编码 `EXPECT_EQ(8, CXX14_VERSION_PATCH)`、API 快照）与 README 索引由 lead 收口（契约 §0 已列必改项） |
| **B 类边界** | **3 项新增** | B-13（cstddef 声明/链接边界）、B-14（cstdint using/宏边界）、B-15（1.1.9 声明/链接/ODR 与平台层异常原语边界，含 Win32/MSVC 未实机、`detail`/`exception_ptr_abi_*` 非公开承诺）；B-10/B-11/B-12 维持不变 |
| **C 类（明确不提供）** | **0 新增** | 既有 #24（TLS 无公开 API）、#25（C++14 `_t` 别名不提供）不变；1.1.9 不新增公开设施、不伪造可选设施 |
| **error 模块回归（B 方案后重跑）** | **全部 PASS** | `ctest` error 19/19（13 unit + 1 regression + 5 cxx14）；负向 error **26/26**（g++ 与 clang++）；purity error 16/16；契约 error 5 项 PASS；`w118b-7` 初版回归已随撤回消失 |
| **契约标记 / 宏** | **147 标记 / 37 文件；宏未增删** | 契约标记 144→147（umbrella +3 标记/+1 文件）；`#7/B-8` 宏残留 512/513 未复测（1.1.9 平台重组不增删宏，待 lead 统一 bump 时复测） |

- **范围对照**：`接口属性审查范围.md` §6（1.1.9 声明/链接/ODR 与伞头/平台层）、§7 写域与分工、§8 红线/验收、§9 B/C 登记；`docs/1.1.9计划书.md`（T0/T1/模块 worker、2-TU 测试 `<stem>_test.cpp` + `<stem>_test_*.cpp` 自动链接、C++14 负向 `NEG-STD`、报告 9 节、不 commit/不写 /tmp）；`docs/铁面测试规范.md`（R1–R16）；`tests/cxx14/README.md`、`docs/test-contract/cxx14.md`、`docs/验证/1.1.8/umbrella-version.md`、`docs/验证/1.1.9/{algorithm,cstddef,cstdint}.md`。
- **协作增量**：`cstddef`（task-229，报告 220 行，B-13，2-TU 8 TEST，负向 3）与 `cstdint`（task-230，报告 229 行，B-14，2-TU 7 TEST，负向 7）已落盘并声明「未直接改契约」；本任务按两份报告 §6 把增量合入 `cxx14.md` 并写 §14。`typeindex`（task-227）、`error`（task-237）等其它 1.1.9 模块不属本任务写域。
- **验证概览**：per-TU 76/76；`ctest` 60/60；负向 cxx14/error/cstddef/cstdint = 16/26/3/7 × 两编译器；契约/purity/includes/license/platform/layer 全 PASS；i386 探针通过。

## 1. 范围、口径与基线

- 依据：`docs/1.1.9计划书.md`、`接口属性审查范围.md` §6/§7/§8、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/cxx14.md`、`docs/验证/1.1.8/umbrella-version.md`、`docs/验证/1.1.9/{algorithm,cstddef,cstdint}.md`。
- 口径：**P0** = 公开面或本模块写域内可观察的链接/ODR/声明缺陷（含平台层错误声明污染纯平台 TU）；**P1** = C++98 可近似未做；**B** = 平台/工具链差异、未实机路径、`detail` 内部边界；**P2** = 测试/契约/报告同步；**C** = 明确不提供。基准：C++14 以 `third_party/gcc-6.4/` 为唯一参照（`include/c++/6/`、`libstdc++-v3/include/bits/`），宿主 `std` 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4；本机 g++/clang++ 为 A 类证据。
- 基线环境：`Linux 7.0.0-31-generic` x86_64、Ubuntu 26.04.1 LTS；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；cmake 4.2.3、ninja 1.13.2、gtest 1.8.1（自建静态库）。严格档：`-std=c++98|c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`。
- 工作树状态（审查时）：`HEAD = 966ce70c`（`ver119/integration`）；共享工作区含 lead 与其它 worker 未提交改动（`git status --short` 显示 60+ 项，含 docs/验证/1.1.9 各模块报告、cstddef/cstdint 新测试、platform 改动等）；`version.hpp` 仍 1.1.8（`PATCH = 8`、`"1.1.8"`、`10108`），`cxx14.hpp` 54 行，未改。
- 写域与落盘：`tests/unit/cxx14`、`tests/negative/cxx14` 为既有约定落点（`tests/cxx14/` 下溢出关键词 C++14 正向，`tests/unit/cxx14` 为 C++98 多 TU 单元测试）；新增文件全部使用 `umbrella_*` 前缀，未改 `cstddef`/`cstdint` 文件。**不写 /tmp**（探针与构建均在 `/home/wpx/桌面/tmp/cxx14-119-*`；构建经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2` 串行）。

## 2. 审计：声明 / 链接 / ODR（平台层与伞头）

### 2.1 审计范围与方法

- 扫描对象：`include/cxx14/detail/platform/**`（53 头，含 `platform.hpp`、`detect.hpp`、`select/**`、`compiler/**`、`support/**`、`os/**`、`arch/**`、`abi/**`）、`include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp`；并与 `error` 模块（`exception_ptr` ABI 路径）交叉验证。
- 方法：源码通读 + grep 普查（`extern "C"`/`extern template`/显式实例化/匿名命名空间/`using`/`friend`/`= default`/`= delete`/`static`/函数级 static/默认实参/别名模板/inline 变量/命名空间级 const）+ 符号扫描（`nm -C` 强符号）+ 探针（只含平台头的 TU、只含错误模块的 TU、混合 2-TU、LTO+`-Wodr`、`-m32`、预处理 token 计数）+ 严格档编译运行矩阵。
- **关键发现（P0）**：`select/exception_ops.hpp`（原 127 行）在 `namespace cxx14::detail::platform` 内声明 11 个 `exception_ptr_abi_*` 原语（create/copy/assign/move/destroy/swap/equal/to_bool/current/rethrow/type，42–52 行），**未带 `inline`**；而 `abi/eh.hpp` 仅在选中 `abi/itanium.hpp`/`abi/msvc.hpp` 后可见，定义处带 `inline`（前向声明 `itanium.hpp:462-472`/`msvc.hpp:274-284`，定义 `itanium.hpp:475-615`/`msvc.hpp:285-362`）。`platform.hpp` 直接 include `select/exception_ops.hpp` 但**不** include `abi/eh.hpp`（`error/exception.hpp:58` 经 `detail/error/abi_eh_include.hpp` 才引入 `abi/eh.hpp`），全库 25 个头直接 include `platform.hpp`。
- **探针复现（改造前）**：`odr_a.cpp`（只含 `platform.hpp`，调 `exception_ptr_abi_equal` 与 `exception_ptr_ops<id_posix>::create`）与 `tu_b2.cpp`（含 `error/exception.hpp` 并使用 `exception_ptr` 拷贝/赋值/比较）在 `g++`/`clang++`、`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -flto -Wodr` 下链接均失败：
  - `undefined reference to cxx14::detail::platform::exception_ptr_abi_create(void*)`
  - `undefined reference to cxx14::detail::platform::exception_ptr_abi_equal(void const*, void const*)`
  - `nm -C` 仅见弱符号 `exception_ptr_abi_assign`（`tu_b2`）；说明 inline 定义只在错误模块路径的 TU 可见，纯平台 TU 只拿到非 inline 声明 → 跨 TU inline 声明不一致（[dcl.inline]/4 IFNDR）且实际触发链接错误。
- **探针复现（B 方案落地后）**：见 §7 证据表——纯平台 TU 预处理 `exception_ptr_abi_` token 数 0；异常使用 TU（`tu_b2.cpp`）预处理 37；`only_prim.cpp`（纯平台 TU odr-use `exception_ptr_abi_create`）两编译器均为**编译期错误** `'exception_ptr_abi_create' is not a member of cxx14::detail::platform`（g++）/`no member named ...`（clang++），不再出现链接期未定义；混合 2-TU（`plat_tu.cpp` 仅 algorithm/version + `err_tu.cpp` error/functional）非 LTO 与 LTO 两编译器 4/4 链接运行 rc=0。

### 2.2 其它扫描结论（无 P0）

- `extern "C"`：全库平台/伞头仅 `abi/itanium.hpp:98`（`__cxa_allocate_exception`/`__cxa_free_exception`/`__cxa_throw` noreturn/`__cxa_get_globals` const，匹配 GCC 6.4 `cxxabi.h:606/613/617/621`；libcxxabi 扩展仅在对应 backend）与 `:363`（libcxxabi 档 `_ZSt17rethrow_exception...` 的 asm 名）；无新增 C 链接实体。
- `extern template`/显式实例化/匿名命名空间/inline 变量/别名模板/`= default`/`= delete`：平台与伞头均无（`using` 仅 `compiler/msvc_atomic.hpp:63-65` 限定名 using 与 `os/concurrency_backend.hpp:233` 函数体内 `using namespace`；`support/traits_minimal.hpp` 的 `bool_constant<_B>::value` 类外定义与 `pair_traits`/`aligned_buffer` 等均为模板，合法）。
- 函数级 static / 静态数据：`inline` 外部函数内的 static 仅 `os/posix/wait_address.hpp:136`（`inline bucket& bucket_for()` 内 `__buckets[32]`，C++98 7.1.2/4 全程序唯一，合法）；Win32 6 个 `static inline` 内函数级 static（`os/win32/gthread.hpp:362-374` 的 `__lock`/`__cond`，`os/win32/wait_address.hpp:81-138` 的 `__api`/`__resolved`/`__cond`/`__head`）原为每 TU 一份 → 本轮改 `inline` 修复（未实机，B-15）；`os/single/gthread.hpp` 为内部链接空桩/无跨 TU 状态；`abi/msvc.hpp:87-91` 的 `static const unsigned long eh_*` 与 `abi/itanium.hpp:321/336` 的 namespace 级 `const` 异常类常量均为内部链接、按值使用（非 ODR 共享实体），无问题。
- `arch/cache_line.hpp`、`select/{backend,platform_id,traits}`、`compiler/{compiler,version,traits,atomic_backend,atomic_raw,builtins}`、`os/{backend,native_ops,thread_ops,concurrency_backend,clock,wait_address}`：仅枚举/typedef/模板/类内 static 成员函数/inline 转发，无命名空间级非 inline 实体。
- `cxx14.hpp`/`version.hpp`：`cxx14.hpp` 为 20 个公开聚合头按依赖顺序 include + F7 注释（无公开声明/宏）；`version.hpp` 为版本宏与 `smart_ptr_module_version()` 声明（定义在 `src/libs.cpp`，同时定义 `placeholders::_1.._29`）。1.1.9 不改语义/不 bump；bump 必改项见契约 §0。
- **R1–R16 合规**：新增测试仅 include 公开头/gtest/标准头/本地共享头；无平台/编译器/标准条件编译、无 detail include、无内部宏、无 `using namespace std`、无标准 oracle 断言；C++14 负向带 `NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE`。

## 3. P0 判定与修复（含初版 inline 方案撤回经过）

### 3.1 判定

- **P0-1（唯一 P0）**：平台层异常 ABI 原语声明/分发不一致——纯平台 TU odr-use 原语时链接失败（`undefined reference`），根因是 `select/exception_ops.hpp` 在平台选择层声明了非 `inline` 原语且 `platform.hpp` 不引入定义。可观察影响：任何只含 `platform.hpp`（如 algorithm/functional 链）并 odr-use `exception_ptr_ops`/`exception_ptr_abi_*` 的翻译单元与错误模块链混合链接时 IFNDR/链接失败；属声明/链接/ODR 类可修缺陷。
- **初版修复（已撤回）**：先按「给 11 个声明补 `inline`」修复（定义已是 `inline`，零 ABI 影响），探针 `platform_only` 等一度通过；随后 `w118b-7` 报告 error 模块回归（新增 2 个链接错误，见 m03846），lead 指示**立即撤回**并暂停（m03847）。撤回后 `w118b-7` 确认回归消失。
- **最终方案（B 方案，lead 决策 m03849）**：不改公开 API、不改 ABI，也**不**让原语声明对纯平台 TU 可见；改为「分发与特化只存在于 `abi/eh.hpp`（后端选入后）」，`select/exception_ops.hpp` 仅保留 `template<platform_id P> struct exception_ptr_ops;` 前置声明与设计理由注释。理由：①原设计注释即声明 `exception_ops.hpp` 只做平台选择、11 原语由 `abi/eh.hpp` 选中的后端提供 `inline` 定义；②`exception_ptr` 的 ABI 实现不应经 `platform.hpp` 泄漏到纯平台 TU；③给声明加 `inline` 只把「链接失败」变成「仍无定义的合法 odr-use」，与内部 ABI 边界相悖；④error 模块行为与公开面完全不变。

### 3.2 修改内容（B 方案）

| 文件 | 改动 |
|---|---|
| `include/cxx14/detail/platform/select/exception_ops.hpp` | 127 → 45 行：删除 11 个原语声明、`exception_ptr_ops_abi_forward` 与 3 个后端特化；仅保留 `platform_id` include、`template<platform_id P> struct exception_ptr_ops;` 前置声明与选择/原因注释（说明 `exception_ptr_ops` 只在 include `abi/eh.hpp` 后可用） |
| `include/cxx14/detail/platform/abi/eh.hpp` | 在 include 选中 `itanium.hpp`/`msvc.hpp` 之后、`#if CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH` 下定义 `exception_ptr_ops_abi_forward`（转发到 `exception_ptr_abi_*`）与 `id_posix`/`id_win32`/`id_single` 特化；`#else` 路径保持无特化（纯平台 TU 不可见） |
| `include/cxx14/detail/platform/abi/itanium.hpp` | 在 `void *exception_ptr_abi_storage` typedef 后补 11 个 `inline` 前向声明（前向 462–472 行；定义 475–615 行），供 `exception_ptr_ops<...>` 转发与错误模块内联使用；注释说明「声明与定义一致 inline，仅错误模块后端路径可见」 |
| `include/cxx14/detail/platform/abi/msvc.hpp` | 在 `typedef ::std::exception_ptr exception_ptr_abi_storage;` 后补 11 个 `inline` 前向声明（前向 274–284 行；定义 285–362 行）；不引入 host ABI 新依赖（`std::exception_ptr` 为既有） |
| `include/cxx14/detail/platform/platform.hpp` | 注释更新：`select/exception_ops.hpp` 只前置声明 `exception_ptr_ops`，其特化/原语只在 `abi/eh.hpp` 后可见；不改 include 顺序/语义 |
| `include/cxx14/detail/platform/os/win32/gthread.hpp` | 2 处 `static inline`→`inline`：`__gthread_once_lock()`（函数级 static `SRWLOCK __lock`）、`__gthread_once_cond()`（static `CONDITION_VARIABLE __cond`） |
| `include/cxx14/detail/platform/os/win32/wait_address.hpp` | 4 处 `static inline`→`inline`：`wait_on_address_api_state()`（static `__api`/`__resolved`）、`fallback_lock()`、`fallback_cond()`、`fallback_head()` |
| `include/cxx14/detail/platform/os/win32/{gthread,wait_address}.hpp` 影响 | 函数级静态锁/条件/等待链表恢复 C++98 7.1.2/4 的「inline 函数内静态对象全程序唯一」语义；Windows 未实机编译，仅静态审阅+等价 Linux 探针（外部 inline 函数内 static 唯一性），B-15 登记 |

### 3.3 修复后回归验证（含 error 模块）

- 探针：纯平台 TU（platform.hpp）`exception_ptr_abi_` token 0、强符号 0；异常使用 TU（error/exception.hpp）预处理 token 37、`exception_ptr_ops` 转发正常；混合 2-TU（只含 platform/algorithm/version 的 TU + 含 error/functional 的 TU）非 LTO 与 LTO（`-flto -Wodr`）两编译器 4/4 链接运行 rc=0；`abi/eh.hpp` 直含 2/2 rc=0；`only_prim` 两编译器编译期报错（预期）。
- 测试：新 2-TU 测试 `umbrella_linkage_test` 3/3 PASS（C++98 严格档与 LTO，两编译器）；两编译器 per-TU 76/76；独立构建 1014/1014、0 warning。
- error 模块：`ctest` error 19/19（13 unit + 1 regression + 5 cxx14）、负向 error 26/26（g++/clang++）、purity error 16/16、契约 error 5 项 PASS——B 方案后全部重跑通过，w118b-7 初版回归已消除。

## 4. 测试变更

### 4.1 新增 `tests/unit/cxx14/umbrella_linkage_test.cpp`（C++98，3 TEST / 3 `CONTRACT: cxx14:26`）+ 辅助 TU

- 仅经公开头（`<cxx14/cxx14.hpp>`、`<cxx14/version.hpp>`、`<cxx14/error/error.hpp>`、`<cxx14/functional/functional.hpp>`、`<cxx14/algorithm/algorithm.hpp>`）+ gtest + 标准头；无 detail include/内部宏/平台条件编译；`std::string` 仅作字符串比较（R10 白名单允许）；`namespace cxx14_test_umbrella_linkage` 辅助函数。
- 结构（利用 `tests/CMakeLists.txt` 的 `<stem>_test_*.cpp` 自动链接规则；也为手写编译提供 3 TU 列表）：
  - `umbrella_linkage_test_shared.hpp`（48 行）：声明跨 TU 接口（`version_fn_type`、`platform_only_*`、`error_tu_*`），仅 include `<cxx14/error/error.hpp>` 供共享异常类型。
  - `umbrella_linkage_test_platform_only.cpp`（45 行）：仅 include `version.hpp` 与 `algorithm/algorithm.hpp`（纯平台链，不含 error/异常后端）；导出 `smart_ptr_module_version` 函数指针、`CXX14_VERSION_STRING`、`reverse({1,2,3})` 结果。
  - `umbrella_linkage_test_error_tu.cpp`（75 行）：include 错误/函数式模块；导出 version 函数指针、`placeholders::_1`/`_29` 地址、`make_exception_ptr` 构造、`current_exception` 捕获、`rethrow_exception` 重抛值。
  - 主 TU 3 个 TEST：`UmbrellaLinkage.VersionFunctionHasSingleExternalAddressAcrossTUs`（两 TU 取 `&smart_ptr_module_version` 相等且调用返回 `"cxx14::smart_ptr 1.1.8 (pure C++98, ported from GCC 6.4 libstdc++)"`）、`UmbrellaLinkage.PlaceholdersAndExceptionPtrAreConsistentAcrossTUs`（`_1`/`_29` 跨 TU 地址唯一、`exception_ptr` 制造/复制/比较/重抛往返）、`UmbrellaLinkage.PlatformOnlyAndBackendTranslationUnitsLinkTogether`（纯平台 TU 与后端 TU 共同链接运行）。
- 结果：g++/clang++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 均 3/3 PASS；`-flto -Wodr` 均 3/3 PASS、0 告警；`ctest` 目标 `cxx14_test_unit_cxx14_umbrella_linkage_test` PASS。

### 4.2 新增 2 条 C++14 负向（`tests/negative/cxx14/`，`NEG-STD: c++14`）

- `neg_umbrella_abi_primitive_not_exported.cpp`（21 行）：`(void)&::cxx14::exception_ptr_abi_create; // NEG-LINE: ...`；`NEG-EXPECT: is not a member|no member named|has not been declared|does not name`。锁异常 ABI 原语不属公开面（§1 #26 / B-15）。
- `neg_umbrella_placeholder_not_toplevel.cpp`（20 行）：`(void)&::cxx14::_1; // NEG-LINE: ...`；锁占位符只在 `cxx14::placeholders`、顶层 `cxx14::_1` 不导出（§1 #8/#26）。
- 结果：`run_negative_tests.py --repo . --cxx {g++,clang++} --module cxx14 --gate` 均 **16/16 PASS**（原 14 + 新 2；NEG-LINE 行号与 `NEG-EXPECT` 均由工具校验）。

### 4.3 协作模块与既有测试重跑

- 协作负向：`--module cstddef` 3/3、`--module cstdint` 7/7（两编译器）；`--module error` 26/26（两编译器）。
- `ctest -L 'cxx14_module_(cxx14|cstddef|cstdint|error)' -j2`：**60/60 PASS**（cxx14 30、cstddef 5、cstdint 6、error 19），含 `cxx14_test_unit_cxx14_umbrella_linkage_test` 与 error 全部 19 项。
- 逐 TU 严格档：unit `tests/unit/cxx14/*_test.cpp` 24 主 TU（C++98）+ `tests/cxx14/{cxx14,cstddef,cstdint}/*_test.cpp` 14 主 TU（C++14），自动带 `<stem>_*.cpp` 辅助 TU、链接 `src/libs.cpp` + 自建 gtest 静态库，g++/clang++ 各 38 个主 TU → `PER_TU_TOTAL=76 FAIL=0`（`verify/per_tu.log`）。
- `tests/unit/cxx14` 计数：21 主 + 25 辅 / 106 → **24 主 + 29 辅 / 116 TEST**；`tests/cxx14/` 合计 12/50 → **14/58**；全量 `tests/cxx14/*_test.cpp` 134（11:05 快照）；负向 cxx14 16、cstddef 3、cstdint 7。

### 4.4 探针与原始输出（`/home/wpx/桌面/tmp/cxx14-119-probe-w118b-5/`，不入库）

- 符号/预处理：`platform_only.cpp` 强符号非 std 计数 0（g++/clang++ × c++98/c++14）；`tu_b2.cpp` 预处理 `exception_ptr_abi_` token = 37（两编译器 c++14）；`only_prim.cpp` 编译错误（两编译器 x64 与 `-m32`）。
- 混合链接：`tu_platform.cpp` + `tu_error.cpp` 两编译器 × {c++98,c++14} 非 LTO 与 `-flto -Wodr` 均 rc=0（4+4 组）；`-m32` 混合（`plat_tu.cpp`+`err_tu.cpp`）两编译器 rc=0。
- `eh_direct.cpp`（直含 `abi/eh.hpp` + `error/exception.hpp`）两编译器 rc=0。
- 旧探针（改造前证据）：`odr_a.cpp`+`tu_b2.cpp` LTO 两编译器 `undefined reference to ...exception_ptr_abi_create/equal`；`nm -C b2_g++.o` 见弱符号 `exception_ptr_abi_assign`。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **B-13（cstddef，协作）**：`max_align_t` 实体为 `cxx14::detail::max_align_t`（using 转发）、`offsetof` 仅全局宏不进 `cxx14`、公开面无函数/变量/模板/静态成员/占位符/默认实参/隐藏友元/`extern "C"`/匿名命名空间/`extern template`/显式实例化；GNU/Clang `aligned` 16（x64/i386）、MSVC 8 仅文档口径；MSVC/Win32/GCC 6.4/4.4-5.4/macOS 未实机；负向 cstddef 3 条；2-TU 8 TEST。
- **B-14（cstdint，协作）**：28 类型 `using detail::X`→宿主 typedef 链（不引入新实体，`user_anchor(long*, long)`）、55 宏仅全局、fast 族/`*_C` 字面量类型宿主定义、C++98+i386 `LL` 常量不改宿主拼写；MSVC/Win32/mingw/GCC 6.4/4.4-5.4/旧 glibc 2.12/macOS 未实机；负向 cstdint 7 条；2-TU 7 TEST。
- **B-15（umbrella/平台层）**：`platform.hpp` 不声明/不转发 11 个异常原语；`select/exception_ops.hpp` 仅前置声明模板，`exception_ptr_ops_abi_forward` 与后端特化仅在 `abi/eh.hpp` 选入后端后可见；`exception_ptr_abi_*`/`cxx14::detail::*` 非公开承诺（负向锁）；`exception_ptr` ABI 实现仅错误模块后端路径可见；纯平台 TU odr-use 原语应为编译期错误（现行为，探针验证）；Win32 6 处 `static inline`→`inline` 修复仅静态审阅+等价探针，Windows 未实机；MSVC 路径仅静态审阅未实机；libcxxabi 分支未实机。
- **C 类（不改）**：既有 #24（`cxx14::thread_local`/TLS 公开 API 不提供；内部 TLS 载体仅 `detail/platform/os/*`，唯一公开消费路径 `notify_all_at_thread_exit`）与 #25（C++14 `_t` 别名不提供）不变；1.1.9 不新增公开属性/TLS/宏/设施。
- **不写成 A 的项**：Windows `call_once`/`wait_on_address` 跨 TU 行为（未实机）、MSVC `exception_ptr` ABI、libcxxabi 变体、GCC 6.4/旧 glibc 实机兼容性。

## 6. P2 与契约/报告同步

- `docs/test-contract/cxx14.md`（201 → 251 行；`git diff --stat` 78 行改动）：
  - §0：目录计数行（`tests/unit/cxx14` 24 主+29 辅/116 TEST、负向 16、标准模式 14 TU/58 TEST、全量快照 134）、维护记录、完成状态（契约 26 行 A14/B3/C6/D3）、A/B/C/D 计数、1.1.9 bump 待办段（`version.hpp` PATCH 8→9/`"1.1.9"`/`10109`、两处硬编码 `EXPECT_EQ(8,...)`、API 快照；`cxx14.hpp`/`version.hpp` 未改，行数 54/51）。
  - §1：#16 增补 `umbrella_linkage_test_*.cpp` 自动链接与 `PlatformOnlyAndBackendTranslationUnitsLinkTogether`；#18 增补 cstdint 7 个 ODR TEST 与 B-14；#19 增补 cstddef 8 个 ODR TEST 与 B-13；新增 **#26**（A：声明/链接/ODR 与异常 ABI 分发归位，3 个正测 + 2 负向 + 边界说明）。
  - §2：多 TU 行（in-tree `umbrella_order` + `umbrella_linkage` × 两编译器 LTO）与全库公开测试行（1.1.9 基线：24+29/116、16 负向、14/58、ctest 60/60、负向 16/16）。
  - §4：标题 16 条；新增 #15/#16 两行（NEG-EXPECT 与 `NEG-STD: c++14`）；表后 1.1.9 说明（本目录 16 条、cstddef 3、cstdint 7）。
  - §7：B-12 后新增 B-13、B-14、B-15（边界/证据/契约指向，B-10/B-11/B-12 不变）。
  - §8：公开面列尽（26 行含 #26）；负向 16/16；多 TU；unit 计数与 1.1.9 实测证据；新增 1.1.9 核对项。
  - 新增 **§14**：1.1.9 声明与链接（14.1 cstddef、14.2 cstdint、14.3 umbrella/平台层异常原语分发，含 B 方案理由、改动文件、测试/负向/契约标记与验证；未改清单）。
- 契约对账：`--module cxx14` 5 项 PASS（147 标记/37 文件；`A/B 接口契约行 17 条；B 边界行 0 条`为工具口径），`--module error` 5 项 PASS。
- 本报告 `docs/验证/1.1.9/umbrella-version.md`（9 节）；`docs/验证/1.1.9/README.md`、`docs/1.1.9计划书.md`、`docs/API分析/**`、`tests/regression/**`、CMake、tools、根文档未改（README 索引/版本 bump/API 快照归 lead）。
- 测试计数说明：报告与契约采用同名口径——unit cxx14 24+29/116（含 cstddef +1/+1/+4、cstdint +1/+1/+3、umbrella +1/+2/+3）；标准模式 14 TU/58 TEST（cxx14 3/13、cstdint 6 主+1 辅/23、cstddef 5 主+1 辅/22）；负向 cxx14 16、cstddef 3、cstdint 7；`tests/cxx14/` 全量快照 134 个 `*_test.cpp`。

## 7. 验证命令与结果（真实执行，2026-12-23）

| 验证项 | 命令 | 结果 |
|---|---|---|
| 新 2-TU 正测（C++98 严格档） | `g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest tests/unit/cxx14/umbrella_linkage_test.cpp tests/unit/cxx14/umbrella_linkage_test_platform_only.cpp tests/unit/cxx14/umbrella_linkage_test_error_tu.cpp src/libs.cpp <gtest_own 库> -o ...` | g++ 与 clang++ 各 3/3 PASS、0 warning；`-flto -Wodr` 亦各 3/3 PASS、0 告警 |
| per-TU 严格档（全模块两编译器） | `bash verify/per_tu.sh`（24 unit 主 TU C++98 + 14 标准模式主 TU C++14，各带辅助 TU 与 `src/libs.cpp`，g++/clang++ 各一遍） | `PER_TU_TOTAL=76 FAIL=0`、rc=0（日志 `verify/per_tu.log`） |
| 独立构建 + ctest | `flock /home/wpx/桌面/tmp/cxx14-build.lock cmake -S . -B .../cmake -G Ninja -DCMAKE_BUILD_TYPE=Release && ninja -j2`；`ctest -L 'cxx14_module_(cxx14|cstddef|cstdint|error)' -j2 --output-on-failure` | 构建 `build_rc=0`（1014/1014，0 warning/0 error，日志 `logs/umbrella_ninja_build.log`）；ctest **60/60 PASS**（`100% tests passed, 0 tests failed out of 60`；cxx14 30、cstddef 5、cstdint 6、error 19；日志 `logs/umbrella_ctest.log`） |
| 负向 cxx14（两编译器） | `python3 tools/run_negative_tests.py --repo . --cxx {g++,clang++} --module cxx14 --gate` | `16 项，FAIL 0 项` × 2 |
| 负向 error（两编译器） | 同上 `--module error` | `26 项，FAIL 0 项` × 2 |
| 负向 cstddef/cstdint | 同上 `--module cstddef` / `--module cstdint` | 3/3、7/7 × 两编译器，FAIL 0 |
| 契约引用 | `python3 tools/check_contract_refs.py --repo . --module cxx14`（及 `--module error`） | 5 项 PASS；契约标记 147 个（37 文件）；A/B 行 17、B 边界行 0（工具口径）；error 5 项 PASS |
| 铁面纯净度 | `python3 tools/test_purity.py --repo . --module cxx14 --gate`（及 `--module error`） | 16 项，FAIL 0（R1–R16=0）× 2 |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1517 条 cxx14 include / 21 头；0 细粒度/detail include） |
| 许可证头 | `python3 tools/check_license_headers.py --repo .` | `total=1209 derived=68 self=1141 bad=0` |
| 平台守卫 | `python3 tools/platform_guard.py --repo .` | 10 项，FAIL 0（R9 建议 3 文件 `!defined(_WIN32)||defined(__CYGWIN__)` 为警告级，非本轮改动） |
| 分层守卫 | `python3 tools/layer_guard.py --repo .` | PASS（162 头，652 边，违规 0，悬空 0） |
| 探针：纯平台 TU 符号 | `nm -C platform_only.cpp.o`（g++/clang++ × c++98/c++14） | 非 std 强符号 0；预处理 `exception_ptr_abi_` token 0（旧版探针 `odr_a+tu_b2` 改造前 LTO 链接失败两编译器） |
| 探针：异常使用 TU | `tu_b2.cpp` 预处理/`nm` | 预处理 `exception_ptr_abi_` token 37（两编译器 c++14）；`nm` 不依赖外部未定义原语 |
| 探针：混合 2-TU | `plat_tu.cpp`+`err_tu.cpp` `-std=c++14` 两编译器非 LTO 与 `-flto -Wodr`；`-m32` 混合 | 4/4 非 LTO rc=0；4/4 LTO rc=0；`-m32` 两编译器 rc=0 |
| 探针：`only_prim` | `g++/clang++ -std=c++14 ... -c only_prim.cpp`（x64 与 `-m32`） | 两编译器均编译失败：`'exception_ptr_abi_create' is not a member of cxx14::detail::platform` / `no member named ...`（预期） |
| 探针：`abi/eh.hpp` 直含 | `eh_direct.cpp` 两编译器 | 2/2 编译运行 rc=0 |

## 8. 跨模块风险与遗留

- **发布前 MSVC 测试可移植性修订（仅测试，不改库）**：MSVC x64 `/W4 /WX` 对 `umbrella_linkage_test_error_tu.cpp:73` 的 `return -2;` 报 `C4702`（`rethrow_exception` 为 `CXX14_NORETURN`，其后不可达）；已删除该不可达 return（各 catch 分支均返回；GCC/Clang 严格 C++98 编译通过）。同时 `typeindex_odr_link_test.cpp` 的 `hasher` 改值初始化、`error_linkage_odr_test.cpp` 的 `same_type::value` 改 `enum` 并在 `EXPECT_TRUE` 中显式 `!= 0`，以兼容 GCC 4.4.7/Clang 3.4.2；均为测试侧修订，契约 A/B 计数不变。

- **error 模块（task-237 写域）**：B 方案后已重跑：`ctest` error 19/19、负向 error 26/26、purity 16/16、契约 5 项 PASS；error 模块的 `docs/test-contract/error.md` / 报告若需记录「平台层不再声明原语、ABI 只经 `abi/eh.hpp`」的边界，请 error worker/lead 按需引用本报告 B-15（本任务未改 error 写域文件）。
- **w118b-6 独立复核（已完成，无阻断缺陷）**：独立复核（`/home/wpx/桌面/tmp/w118b6-review` + `cxx14-119-build-w118b6-review`）结论为 P0 修复通过：冻结 mtime 一致；旧头 `odr_a` 探针 plain/LTO 两编译器均失败 `undefined reference`、新头编译期报错；`include/` 中异常原语消费者仅 `error/exception.hpp`；3-TU 正测、LTO、ctest、负向 16/16、purity/includes/license/contract/platform/layer/error 回归（28 TEST、负向 26/26）与其本地 60/60、per-TU 76/76 一致。复核发现的报告文字问题（原语名单与 ABI 行号）已在本报告回修。
- **in-tree 测试判别力边界（复核确认，R14 限制）**：R14 禁止测试 include 或引用 `cxx14::detail::`，故 in-tree 3-TU 正测对旧平台头同样 3/3 PASS、两条新负向对旧头同样失败（只锁顶层不导出），无法单独锁定平台层回归；真正判别器是外部 `odr_a`/`tu_b2` 探针（旧头链接失败、新头编译失败）。回归锁 = 外部探针 + 负向锁顶层不导出，in-tree 测试只锁公开面 2-TU 链接/顶层不导出与行为一致性。
- **Win32/MSVC 路径**：`os/win32/{gthread,wait_address}.hpp` 6 处 `static inline`→`inline` 未在 Windows 实机编译（本机 Linux 无法编译 Win32 头）；`abi/msvc.hpp` 11 个 inline 前向声明仅静态审阅；libcxxabi 分支未实机。均记 B-15。
- **版本 bump 待 lead**：`version.hpp` 仍 1.1.8（PATCH 8）；`tests/unit/cxx14/umbrella_macro_test.cpp:122` 与 `tests/regression/cxx14/hunt_r1_c9_01_test.cpp:73` 硬编码 `EXPECT_EQ(8, CXX14_VERSION_PATCH)` 属 unit/regression 写域，本任务未改；`docs/API分析/api-surface/target/version.md` 待重生成；`docs/验证/1.1.9/README.md` 索引由 lead 收口（当前已被其它 worker/lead 改动）。
- **宏残留 512/513**：本轮未复测（1.1.9 平台重组不增删宏；#7/B-8 白名单口径维持），待 lead 集成交付前统一复测。
- **cstddef/cstdint 协作**：两份报告 §6 增量已合入契约；若 cstddef/cstdint worker 后续再改测试计数/负向，需以本报告 §6 口径为准做最终对账。
- **平台守卫既有建议**：`platform_guard` R9 报 3 个 Win32 头 `!defined(_WIN32)||defined(__CYGWIN__)` 条件重复（警告级，非本轮引入），未改。
- **全量 ctest/覆盖率/三机**：本任务只跑 `cxx14_module_(cxx14|cstddef|cstdint|error)` 60 项与 per-TU 76 次编译运行；全量 ctest、`coverage_report.py --gate`、三机验证由 lead 集成时统一跑（见 §9）。

## 9. 未执行声明与结论

- **未执行**：MSVC 实机；Windows/Win32 实机（含 `os/win32/*` 6 处 `inline` 改动与 `call_once`/`wait_on_address` 行为）；libcxxabi 后端实机；GCC 6.4 实机（仅 `third_party/gcc-6.4` 源码对照 `cxxabi.h`/`functional`/`stl_algo.h` 等）；macOS/ARM；三机实机（仅本机 `-m64`/`-m32` 探针）；全量 ctest（C++ 全量 + infra）与覆盖率门禁；`tools/api_surface.py` 快照重生成（lead）；版本 bump（lead）；`#7/B-8` 宏残留复测（待 lead bump 时）。
- **结论**：umbrella-version 1.1.9 的声明/链接/ODR 审计发现并修复 **1 个 P0**（平台层异常 ABI 原语声明/分发不一致），按 lead 决策采用 B 方案（分发/特化归位 `abi/eh.hpp`，公开面零变化），并完成 error 模块回归重跑（19/19、26/26、16/16、契约 5 项）与 Win32 6 处 `static inline`→`inline` 静态修复（B-15）；新增 2-TU 正测 3 TEST、C++14 负向 2 条，契约新增 #26 与 B-13/B-14/B-15、合入 cstddef/cstdint 1.1.9 增量并新增 §14；per-TU 76/76、ctest 60/60、负向 16/26/3/7、契约/purity/includes/license/platform/layer 全 PASS；独立复核（w118b-6）通过，in-tree 测试仅锁公开面 2-TU 链接与顶层不导出，对旧平台头的回归判别由外部 `odr_a`/`tu_b2` 探针锁定（R14 边界见 §8）；遗留项均为 lead 收口的版本 bump/README/API 快照、Windows/MSVC/libcxxabi 未实机（B-15）与全量集成验证。
