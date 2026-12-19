# umbrella / version 模块 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | **1.1.5** / 异常规范（伞头/版本头/平台层异常规范、关键字宏窗口与用户宏恢复） |
| 模块 | `include/cxx14/cxx14.hpp`（伞头，52 行/20 include/0 声明）、`include/cxx14/version.hpp`（8 个 `#define` = 7 个公开版本宏 + include guard；1 个自由函数）、`include/cxx14/detail/platform/**`（平台层 53 处 `CXX14_DETAIL_NOEXCEPT`）；只读核对 `src/libs.cpp`（`smart_ptr_module_version()`）；`tests/unit/cxx14/**`、`tests/regression/cxx14/**`、本报告 |
| 参考 | C++14 N4140 `[except.spec]`、`[res.on.exception.handling]`、`[utility.swap]`；vendored GCC 6.4 `bits/move.h`、`bits/exception_ptr.h`、`src/c++11/eh_*.cc` 语义；宿主 `g++ 13.3.0 -std=c++14`；编译器 `g++ 13.3.0` / `clang++ 18.1.3`（另含 win11 MSVC x64/x86 严格档验证） |
| 结论 | **本模块 P0 = 0 项**（伞头/版本头无公开异常规范缺陷；平台层 53 处无条件不抛原语统一为 `CXX14_DETAIL_NOEXCEPT` 后与 C++14/GCC 6.4 语义一致）。**P1/B = 5 项**（B-1…B-5，登记保留，见 §4）；**扩展边界 1 项**（`smart_ptr_module_version()` 不标规范，P2-2 决策）。**P2 = 3 项（已闭环）**：异常规范专项测试、`version` 决策、契约/文档承载。**宏统一**：全库 56 头/1,664 处（平台层 53 + 定义头 3 + 业务/其他 1,608）统一为 `CXX14_DETAIL_NOEXCEPT`（`compiler/noexcept_spec.hpp`；C++98 展开 `throw()`，C++11+/MSVC≥1900 展开 `noexcept`），C++14 模式下为真实 `noexcept`，C++98 函数类型不变。**测试侧零平台/编译器/配置宏、零能力分档、零 `#if`（include guard 除外）、零跳过/放宽。** |
| 测试 | `tests/unit/cxx14` **21 个测试目标（107 TEST）+ 25 个辅助/自检 TU（共 46 cpp/5,964 行；其中 umbrella 5 TEST TU/17 TEST + 4 顺序辅助 TU）**、`tests/regression/cxx14` **3 TU（7 TEST，276 行）**、`tests/negative/cxx14` **8 项**；其余模块 C++14 对拍统一在 `tests/cxx14/<module>/`（type_traits 13/35、smart_ptr 3/21、move 3/10、typeindex 1/3 等） |
| 验证 | `g++ 13.3.0` / `clang++ 18.1.3` 干净严格档 0 告警；G6 阶段 94/94；集成最终全量 ctest **374/374**；负向全通过；新铁面门禁 15 项 0 FAIL；`check_test_includes`/`platform_guard`/`layer_guard`/`check_license_headers`/`check_contract_refs` PASS；win11 MSVC x64/x86 严格档复验通过（见 §4 B-4） |

## 1. 审计口径与范围

- P0：C++14 无条件 `noexcept` 缺失/错误、`throw()` 体内可抛、条件 noexcept 错写、trait 声明与操作可抛性矛盾。P1/B：C++98 语言不可表达（条件 noexcept）、声明拼写差异、宿主 ABI、平台/编译器分支边界。P2：测试缺口、契约/文档同步。
- 声明书写口径（最终态）：库内所有无条件不抛声明统一 `CXX14_DETAIL_NOEXCEPT`（`detail/platform/compiler/noexcept_spec.hpp`：`(defined(_MSC_VER) && _MSC_VER >= 1900) || (defined(__cplusplus) && __cplusplus >= 201103L)` → `noexcept`；否则 `throw()`）；宏只统一直译拼写，不改变 C++98 函数类型与「不抛承诺 + 违约 terminate」语义。
- 范围：伞头 `cxx14.hpp`（仅聚合 include，0 声明，无 `noexcept` 面）；`version.hpp` 版本宏与 `smart_ptr_module_version()` 声明；平台层 `abi/itanium.hpp`、`abi/msvc.hpp`、`select/exception_ops.hpp`、`support/addressof.hpp` 及 `compiler/noexcept_spec.hpp`；关键字宏窗口 `chrono/chrono.hpp`、`chrono/ratio.hpp`、`concurrency/thread.hpp`；`tests/unit/cxx14`、`tests/regression/cxx14`、`tests/negative/cxx14`。
- 测试分层：C++14 std 对拍统一在 `tests/cxx14/`（各模块目录）；`tests/unit/cxx14` 与 `tests/regression/cxx14` 为纯 C++98（零 std oracle、零能力/平台/配置宏、零 `#if`、零跳过）；伞头/版本/宏窗口/异常规范面由 unit 与 regression 公开面直接断言。

## 2. 平台层异常规范清单（53 处 `CXX14_DETAIL_NOEXCEPT`）

| 文件 | 数量 | 现行号 | 性质 |
|---|---|---|---|
| `detail/platform/abi/itanium.hpp` | 21 | 101,104,114,119,120,128,283,289,298,304,313,460,469,483,495,503,518,526,533,540,599 | Itanium ABI 异常运行时原语（`exception_ptr_abi_*`、`current/rethrow` 配套、类型读取、异常对象操作）与宿主 sret 适配 |
| `detail/platform/abi/msvc.hpp` | 11 | 188,271,277,284,296,307,313,320,327,334,347 | MSVC EH 运行时原语（`exception_type_of` + `exception_ptr_abi_*`） |
| `detail/platform/select/exception_ops.hpp` | 20 | 42,43,44,45,46,47,48,49,50,52,67,70,73,76,79,82,85,88,91,97 | 异常操作归一化入口（类型/取值/创建/复制/销毁/比较等） |
| `detail/platform/support/addressof.hpp` | 1 | 36 | `addressof(T&)`（GCC 6.4 `move.h:135` 同口径） |
| `detail/platform/compiler/noexcept_spec.hpp` | 3（2 处宏定义/展开 + 1 行注释） | 9,25,27 | `CXX14_DETAIL_NOEXCEPT` 唯一定义（C++11+/MSVC≥1900 → `noexcept`；C++98 → `throw()`） |
| **合计** | **56 头/1,664 处**（平台层 53 + 定义头 3 + 业务/其他 1,608） | — | 全库 56 头/1,664 处统一，无字面 `throw()` 规范残留（注释除外） |

- 逐类「体内不抛」结论：
  - `itanium.hpp`：原语仅清零布局、引用计数、指针/`type_info*` 读取、转发宿主 `exception_ptr`/`__cxa_*` 操作；`__cxa_allocate_exception` 在 OOM 时返回 null；`rethrow` 不带规范（失败路径 `::std::abort()`，与 GCC 6.4 同）；`__host_*` 转发声明不带规范（宿主 ABI，B-3）。
  - `msvc.hpp`：`exception_type_of` 只读 `_Exception`/`_ThrowInfo`/`_CatchableTypeArray` 运行时布局；原语只做清零/拷贝/宿主操作；`rethrow` 无规范；全部按 MSVC STL/EH 语义静态对齐并在 win11 实测（B-4）。
  - `exception_ops.hpp`：转发平台原语/`std::exception_ptr` 公开操作，均有标准不抛依据。
  - `addressof.hpp`：只做取址（绕 `operator&`），与 GCC 6.4 一致。
- 与 C++14 对照：线程/未来等异常原语无标准 `noexcept` 面时保持无规范；仅 ABI 原语/不抛操作标 `CXX14_DETAIL_NOEXCEPT`（C++14 真实 `noexcept`）。

## 3. 关键字宏窗口与用户宏恢复（A）

| 头 | 窗口 | 最终实现（`CXX14_DETAIL_NOEXCEPT` 统一后） | 恢复 |
|---|---|---|---|
| `chrono/chrono.hpp` | `constexpr`/`noexcept` 兼容 | `#if CXX14_COMPILER_KNOWN` push `constexpr`、`noexcept`（`:93-96`）→ `#undef` 两宏 → `#define constexpr`（空）/`#define noexcept CXX14_DETAIL_NOEXCEPT`（`:98-100`） | `:1266-1274`：`#if CXX14_COMPILER_KNOWN` pop 两宏；`#else` `#undef noexcept`/`#undef constexpr` |
| `chrono/ratio.hpp` | 仅 `constexpr` | `#if CXX14_COMPILER_KNOWN` push `constexpr`（`:85-87`）→ `#undef constexpr`/`#define constexpr const`（`:88-89`） | `:719-723`：pop `constexpr`；`#else` `#undef constexpr` |
| `concurrency/thread.hpp` | `noexcept` | `#if CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA` push `noexcept` + 记 `CXX14_THREAD_NOEXCEPT_MACRO_PUSHED`（`:115-120`）→ `#undef noexcept` → `#define noexcept CXX14_DETAIL_NOEXCEPT`（`:122`） | `:682-688`：尾部 `#undef noexcept`；有 push 时 `#pragma pop_macro("noexcept")` 并清标记 |

- 窗口内出现的不抛关键字均按 `CXX14_DETAIL_NOEXCEPT` 展开：C++98 为 `throw()`、C++11+/MSVC 为 `noexcept`，与库内声明口径一致；`CXX14_DETAIL_NOEXCEPT` 自身在窗口内展开为 `noexcept`/`throw()` 关键字，不递归。
- 恢复语义：GNU/Clang 经 `push_macro`/`pop_macro` 保存/恢复用户预定义同名宏；`CXX14_COMPILER_KNOWN==0`（未知编译器）回退为文件末 `#undef`（可能丢失用户宏，登记 B-2）；MSVC 无 `push_macro`/`pop_macro` pragma（`CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA=0`），`thread.hpp` 不 push，用户自带 `noexcept` 宏在包含本头后被清除（B-4 残留边界）。
- 测试实证：`umbrella_macro_test.cpp`（4 TEST）验证用户宏在伞头前后保持、宿主宏环境不变、公开宏语义可编译；`umbrella_order_test` + 4 辅助 TU（3 TEST）验证 4 种包含顺序/幂等/跨 TU 身份稳定；`hunt_r1_c9_01_test.cpp`（2 TEST）与 `hunt_ex_b13_test.cpp`（4 TEST）回归公开宏可用与临时宏恢复。

## 4. P1 / B 登记（保留，不伪造）

| 编号 | 形态 | 当前表现/依据 | 处置 |
|---|---|---|---|
| B-1 | C++14 条件 `noexcept(expr)` 不可在 C++98 表达 | 通用 `std::swap` 对 `exception_ptr` 的 `noexcept` 与本体差异（`std::swap(ep,ep)`：ours=1 vs std=0，GCC 6.4 同；本库自由 `swap(ep,ep)` 无规范、成员 `swap` 有 `CXX14_DETAIL_NOEXCEPT`）；对拍 34 项中 1 项此信息性 DIFF | 各模块条件 noexcept 省略/登记 B；本模块无自有此类 API |
| B-2 | 纯 C++98 模式声明拼写为 `throw()`；未知编译器宏窗口回退 | C++14 模式下 `CXX14_DETAIL_NOEXCEPT` 直译为 `noexcept`，`noexcept(expr)` 与 std 一致（34 项对拍 32 一致）；纯 C++98 无 `noexcept` 表达式可观察，函数类型与 C++11 `noexcept` 等价；`CXX14_COMPILER_KNOWN==0` 的 chrono/ratio 窗口尾部用 `#undef`，可能丢失用户预定义 `constexpr`/`noexcept` 宏（`thread.hpp` 由 `CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA` 判定） | 语义等价边界登记；GNU/Clang/MSVC 已知编译器均走 push/pop 或专用分支 |
| B-3 | 宿主 ABI 转发与兼容路径 | `itanium.hpp` 的 `__host_*` 转发声明不带规范（仅转发宿主 libstdc++/libc++abi 不抛操作）；macOS libc++abi 符号兼容路径属宿主 ABI；C++98 无法表达宿主 `noexcept` 属性 | 宿主 ABI 边界，不影响本库可观察语义；登记保留 |
| B-4 | MSVC/win32 分支 | win11 MSVC x64/x86 严格档已复验：`CXX14_DETAIL_NOEXCEPT` 在 MSVC≥1900 展开 `noexcept`（消除 C4290 风险）；平台层 11 处 MSVC EH 原语实测通过；`msvc_atomic.hpp` 指针原子 ops 的 `atomic<const T*>` 转换问题已由 lead 修复（`_to_void_ptr`/`_from_void_ptr`/`_as_void_ptr_to_ptr`，GCC/Clang 路径不变）并复验。**残留**：MSVC 无 push/pop 宏 pragma，`thread.hpp` 不保存/恢复用户预定义 `noexcept` 宏（C++98 用户复用 C++11 源码的少见组合）；`__host_*` 转发仍属 B-3 | 实测风险关闭；残留宏恢复边界登记 |
| B-5 | `-fno-exceptions` 伞头 | 仅 `error/error.hpp` 承诺 `-fno-exceptions` 单头可编译（不抛路径可用、`__throw_*` 退化 abort）；伞头在 `-fno-exceptions` 下因平台层异常运行时声明/error try-catch/concurrency/container 不可整体编译 | 非异常规范缺陷，按契约登记；不改伞头/平台层 |
| 扩展边界 | `smart_ptr_module_version()` 不标规范 | `version.hpp:47` 声明与 `src/libs.cpp:19-26` 定义无异常规范，函数体只返回字面量指针；`noexcept(cxx14::smart_ptr_module_version())==false`；无 C++14 对应 API，无 trait 误判 | P2-2 决策：保持无规范（发布前不做签名变更），非 P0/B |

## 5. P2 与测试体系（最终态）

- **P2-1 异常规范专项测试（已补）**：
  - `tests/unit/cxx14/umbrella_exception_spec_test.cpp`（311 行、4 TEST）：`ExceptionPtrNonThrowingSurfaceRoundTrips`（`exception_ptr`/`current_exception`/`rethrow_exception`/`make_exception_ptr`/嵌套异常/`nested_exception` 的异常规范面与运行期往返）、`ThrowingOperationsPropagateAsDeclared`（可抛操作按声明传播）、`NestedExceptionPreservesInnerException`、`AggregatedModulesKeepThrowContract`（伞头聚合模块不抛/可抛契约）；纯 C++98，零平台/编译器/配置宏、无 std oracle。
  - `tests/unit/cxx14/umbrella_version_test.cpp`（86 行、2 TEST）：`CompileTimeVersionMacrosAreConsistent`（`MAJOR=1/MINOR=1/PATCH=5`、`VERSION==10105`、`STRING=="1.1.5"`、`ATLEAST` 单调）、`RuntimeVersionFunctionReflectsCompileTimeVersion`（运行时串含版本串与模块标识，精确匹配 `"cxx14::smart_ptr " CXX14_VERSION_STRING " (pure C++98, ported from GCC 6.4 libstdc++)"`）。
  - `umbrella_macro_test.cpp`（123 行、4 TEST）、`umbrella_order_test.cpp`（+4 辅助 TU，3 TEST）、`umbrella_export_test.cpp`（243 行、4 TEST）：宏恢复、包含顺序、导出面。
  - `tests/regression/cxx14/` 3 TU/7 TEST/276 行：`hunt_ex_b13_test.cpp`（171 行/4 TEST，定宽宏/临时宏恢复/伞头下 min-max）、`hunt_r1_c9_01_test.cpp`（76 行/2 TEST，公开宏/伞头幂等）、`regression_infra_smoke_test.cpp`（29 行/1 TEST）。
  - `tests/negative/cxx14/` 8 项（`neg_module_head_cross_export`、`neg_apply_not_provided`、`neg_cxx17_names_not_exported`、`neg_detail_name_not_exported`、`neg_gnu_namespace_not_exported`、`neg_initializer_list_not_provided`、`neg_cstddef_byte_not_exported`、`neg_cstddef_nullptr_t_not_exported`）全通过。
- **P2-2 `version` 决策（已闭环）**：`smart_ptr_module_version()` 保持无异常规范（扩展接口，无 C++14/std 对应；不引入 trait 误判/terminate 风险）；`version.hpp`/`src/**` 归 lead，本模块不改。
- **P2-3 契约/文档（已闭环）**：平台层 `CXX14_DETAIL_NOEXCEPT` 清单、关键字宏窗口与恢复、`_Nested_exception` 显式规范、`-fno-exceptions` 边界等由本报告承载；`docs/test-contract/cxx14.md` 只引用公开约束，未在模块报告轮擅改。
- **C++14 对拍与最终计数**：`tests/unit/cxx14` 21 个测试目标（107 TEST）+ 25 个辅助/自检 TU（共 46 cpp/5,964 行；umbrella 归属 5 TEST TU = 17 TEST + 4 顺序辅助 TU）；`tests/regression/cxx14` 3 TU/7 TEST/276 行；`tests/cxx14/<module>/` 承载各模块严格 std 对拍（`type_traits` 13 TU/35 TEST/4,398 行 + 49 行 helper、`smart_ptr` 3 TU/21 TEST/1,024 行、`move` 3 TU/10 TEST/701 行、`typeindex` 1 TU/3 TEST/292 行）；`tests/negative/cxx14` 8 项。unit/regression 侧无测试侧平台/编译器/配置宏引用、无 `#if`（include guard 除外）、零跳过/放宽。

## 6. 验证与证据

- 编译器/环境：`Ubuntu 24.04.5 LTS` aarch64，`g++ 13.3.0`、`clang++ 18.1.3`；另 win11 MSVC x64/x86 严格档（B-4）。
- 34 项公开 `noexcept(expr)` 对拍：**32 一致 + 2 信息性 DIFF**（`std::swap(ep,ep)` B-1；`cv.wait` 宿主漂移跨模块观察）；修后伞头/版本/平台层相关项与 std/标准一致。
- 宏窗口/关键字兼容：C++98、C++14 严格档两编译器编译通过；`umbrella_macro_test` 4/4、`umbrella_order` 3/3、`umbrella_export` 4/4、`umbrella_exception_spec` 4/4、`umbrella_version` 2/2、`hunt_ex_b13` 4/4、`hunt_r1_c9_01` 2/2、`regression_infra_smoke` 1/1；负向 8/8；`-fno-exceptions` 伞头失败但 `error/error.hpp` 单头契约成立（B-5）。
- 严格档：`-std=c++98|c++14 -Wall -Wextra -Werror -pedantic-errors` 0 告警（含 Clang `-Wkeyword-macro` 处理与 `#pragma GCC system_header` 等既有机制）。
- 最终集成：`g++ 13.3.0` 与 `clang++ 18.1.3` 干净严格档全量 ctest **374/374**；负向全通过；门禁 15 项 0 FAIL；`check_test_includes`/`platform_guard`/`layer_guard`/`check_license_headers`/`check_contract_refs` PASS；win11 MSVC 四配置严格档复验 PASS。
- 变更文件：**`include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp`、`src/libs.cpp` 无改动**；`include/cxx14/detail/platform/noexcept_spec.hpp` 为新增宏定义头（`compiler/noexcept_spec.hpp`），平台层 4 文件 53 处 `throw()` → `CXX14_DETAIL_NOEXCEPT`（行号见 §2）；`chrono/chrono.hpp`、`chrono/ratio.hpp`、`concurrency/thread.hpp` 宏窗口同步（`noexcept` 映射统一为 `CXX14_DETAIL_NOEXCEPT`，见 §3）；测试：`tests/unit/cxx14/umbrella_exception_spec_test.cpp`（新 311 行 4 TEST）、`tests/unit/cxx14/umbrella_macro_test.cpp`（123 行 4 TEST，G6 整改）、`tests/regression/cxx14/hunt_ex_b13_test.cpp`（171 行 4 TEST，G6 整改）、`tests/regression/cxx14/hunt_r1_c9_01_test.cpp`（76 行 2 TEST，G6 整改）、`tests/unit/cxx14/umbrella_*` 其余与 cxx14/move 等见各模块报告。全库宏统一提交由 lead 集成（`c35c77914`，58 文件；当前树复核 56 头/1,664 处，含定义头 3 处）。

## 7. 跨模块观察与合并注意

1. 条件 `noexcept` 省略（`swap`、容器/智能指针条件移动等）归各模块 B 登记；本模块只核对伞头聚合后的可观察面。
2. 异常传播面：`rethrow`/`rethrow_exception` 可抛；`current_exception`、`exception_ptr` 拷贝/赋值/析构、嵌套异常访问按标准不抛；`error` 模块行为见 `error.md`。
3. 合并注意：`compiler/noexcept_spec.hpp` 必须先于平台层/业务头可用（`cxx14.hpp` 经 `version.hpp`→平台层自动先包含）；平台层 53 处与宏窗口不可回退为字面 `throw()`/`noexcept`；`thread.hpp` 宏窗口尾部的 `#undef noexcept` 与 MSVC 无 push/pop 的残留边界（B-4）保持登记；`smart_ptr_module_version()` 保持无规范（P2-2 决策）。

## 8. 整改历史（已废止）

- 1.1.5 早期报告中的「53 处 `throw()` 口径/行号（85,268…）」「`CXX14_COMPILER_KNOWN` 旧窗口行号」「旧「五机汇总轮补充（2026-12-19）」段（含 `msvc_atomic` 修复过程、P2-2 决策过程、B-4 待验证）」「旧「铁面测试整改（G6）」段」「旧 worktree/基线/探针目录/构建目录」「旧计数（1049/1050/853/328/339 行等）」「手工 `-DCXX14_TT_*` 能力档旗标/平台宏宏窗口旧验证命令」等过程记录均已废止，不作为结论依据。
- 最终口径以正文为准：平台层 53 处统一 `CXX14_DETAIL_NOEXCEPT`（C++98 `throw()` / C++11+/MSVC `noexcept`）；chrono/ratio/thread 宏窗口按最终实现恢复用户宏；`smart_ptr_module_version()` 保持无规范；B-1…B-5 与扩展边界保留；测试侧零能力/平台/配置宏、零 `#if`（include guard 除外）、零跳过/放宽；C++14 std 对拍统一 `tests/cxx14/<module>/`；最终验证以两编译器 G6 94/94、集成 374/374 与 win11 MSVC 五机复验为准。
