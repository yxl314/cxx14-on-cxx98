# variadic 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`；TLS `thread_local`） |
| 模块 | variadic（公开头 2 个：`include/cxx14/variadic/variadic.hpp` 928 行、`include/cxx14/variadic/typelist.hpp` 376 行；`include/cxx14/detail/variadic_pp_include.hpp` 11 行非公开转发；**库实现文件 0 改动**） |
| 任务 | `task-205`（1.1.8 审查线程池；worker-8b 完成） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0（结构性：标准属性 / 对齐 / TLS 三族在 variadic 公开面均无适用/消费点，库实现 0 改动）**；P1 = 0；P2 = 2（新增 C++14 正向证据 TU；新增 2 条 C++14 负向并同步契约 §0/§1.4/§3/§8/§10 与本报告）；**B 类边界新增 3 项**（B1 标准属性零消费、B2 元载体自然对齐 + `construct` 目标对齐与 over-aligned 边界、B3 TLS 载体缺口 + 0 元默认构造约束），原有 A10/B22/C2/D0 34 行与 C/D 结论不变 |
| 测试 | 新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`（552 行 / 5 TEST / 77 处 `static_assert` / 93 处 `EXPECT_*` / 3 条 `CONTRACT:` 标记 B1–B3）与 2 条 C++14 负向 `tests/negative/variadic/neg_variadic_not_overaligned.cpp`（29 行）、`neg_variadic_thread_local_no_default_ctor.cpp`（30 行，均带 `NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE`）；既有 `tests/cxx14/variadic/` 3 TU（8 TEST）、`tests/unit/variadic/` 14 TU（79 TEST）未改动并全量重跑通过；负向 9→11 条 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 5/5 PASS（TLS 用例 `--gtest_repeat=20` 20/20）；18 个目标 / 92 TEST 双编译器 PASS（cxx14 4 TU/13 TEST + unit 14 TU/79 TEST）、0 告警；负向 11/11 PASS（两编译器）；独立 Ninja 构建 19 目标 + `ctest -R variadic` 19/19 PASS；purity 16/16、contract refs 5/5、includes PASS、license bad=0、layer PASS、platform 10 项 FAIL 0；`git diff --check` rc=0、库实现头 `git diff` 为空 |
| 文件清单 | 新增 1 个 C++14 测试 TU + 2 条 C++14 负向 + 本报告；修改 `docs/test-contract/variadic.md`（§0 计数/目录/完成状态、§1.4 新增 B1–B3、§3 负向 9→11 与命令行、§8 清单、§10 正文）；**未改** `include/cxx14/variadic/**`、`include/cxx14/typelist/**`、既有测试、共享平台头、根文档、`docs/cxx14.md`、CMake、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118b-worker8/`（`gtest/` 自建 `libgtest.a`/`libgtest_main.a`；`variadic/` 探针与日志；`run_variadic.sh`；`build/` 独立 CMake/Ninja 构建目录；未使用共享 `build-1.1.6-lead`，未与其它 worker 并发全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：公开头 2 个中 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNED`/`alignas`/`alignof`/`__attribute__`/`__declspec`/`thread_local`/`__thread` 均 0 命中；元载体（`null_type`/`typelist`/`tuple_size`/`tuple_element`/`contains`/`index_of`/`push_front`/`push_back`/`concat`/`construct`）均为仅含 typedef/enum/静态函数的空类型（`alignof = 1`）；`construct::in_place` 为 `::new (storage) T(...)`、`apply` 为 `new T(...)`，目标按自身自然对齐落位；模块无公开 TLS API/内部 `thread_local` 载体；修复 0 行 |
| **P1** | **0** | 三族均无既有可观察缺陷；over-aligned 堆 `new`（C++14 无 aligned-new）与 C++98 无 `thread_local` 为语言/平台边界（B2/B3），不以宏/近似伪造 |
| **P2** | **2** | ① 新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 `CONTRACT:` 标记）+ 2 条 C++14 负向；② 同步 `docs/test-contract/variadic.md`（§1.4 B1–B3、§3 11 条、§0/§8 计数、§10 正文）与本报告；两编译器严格档、负向 runner、契约、纯净度、独立构建/ctest 均真实通过（§7） |
| B 类 | 新增 3 | B1 标准属性零消费（[dcl.attr]）；B2 元载体自然对齐 1 + `construct` 目标对齐/over-aligned 堆边界（[basic.align]/[expr.new]）；B3 TLS 公开/内部载体缺口 + `thread_local` 不豁免 0 元默认构造（[dcl.thread]/[basic.start]）——登记于契约 §1.4，均有正/负向证据 |
| C / D 类 | 不变 | C 类 2 项（`constexpr` 构造/`apply` 非 constexpr 等 1.1.6 决定；VARIADIC-001 宏实参裸逗号 C 类边界）、D 类 0 项沿用既有决定；1.1.5/1.1.6/1.1.7 结论（1.1.7 P0=0、final 4 TEST、负向 9 条）不回退 |

## 1. 范围、口径与基线

- 按范围 §5 与 `docs/1.1.8计划书.md`：本任务只审 variadic 模块的标准属性 / 对齐 / TLS 三族；写域仅 `include/cxx14/variadic/**`、`include/cxx14/typelist/**`（本模块目录按仓库布局为 `include/cxx14/variadic/`）、`tests/cxx14/variadic/**`、`tests/unit/variadic/**`、`tests/negative/variadic/**`、`docs/test-contract/variadic.md`、`docs/验证/1.1.8/variadic.md`；不含 `include/cxx14/detail/platform/**` 共享头与其它模块。
- 基准：C++14 参照唯一基准 `third_party/gcc-6.4/`（`include/c++/6/utility`、`tuple`、`type_traits`、`cstddef`、`bits/stl_pair.h`、`bits/nested_exception.h` 等源码对照）；宿主 `std`（libstdc++/libc++）仅作标准强制可观察语义补充；实现定义项（对齐数值、`max_align_t`、over-aligned `operator new`、TLS 支持）锁 GCC 6.4 / x86_64 SysV。
- 基线提交 `069fe61a`（`ver118/integration`），审查日期 2026-12-22；不 commit、不切分支、不 push、不碰其它模块写域。
- 铁面测试规范 R1–R16：测试只 include 公开聚合头/标准头/gtest/本地 helper；禁平台/编译器/标准宏、条件编译、`CXX14_DETAIL_*` 与 `cxx14::detail::`、恒真/跳过断言；负向恰 1 条 `NEG-EXPECT` + `NEG-LINE`、`NEG-STD` 仅 `c++98`/`c++14`。
- 既有 1.1.7 报告口径：`docs/验证/1.1.7/variadic.md`（137 行，4/4 严格档、负向 9/9、基线 `feat/test-rewrite@702d1c4`、独立路径 `/tmp/cxx14-117-worker3`）；本轮为 1.1.8 增量审查，不重做 1.1.7 已结项项目。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

（1）**头文件消费点 grep**（`include/cxx14/variadic/variadic.hpp` 928 行、`include/cxx14/variadic/typelist.hpp` 376 行）：

- `[[noreturn`、`[[deprecated`、`[[carries_dependency`、`CXX14_NORETURN`、`CXX14_ALIGNAS`、`CXX14_ALIGNOF`、`CXX14_ALIGNED`、`alignas`、`alignof`、`__attribute__`、`__declspec`、`thread_local`、`__thread`：**逐项 0 命中**（2 文件合计 0）。
- `variadic.hpp`：`noexcept` 4 命中均为非消费（行 11 include `noexcept_spec.hpp` 路径、行 40/42/43 头注释，其中行 40 注明 `apply`/`in_place` 不写 `noexcept`、行 42 登记 1.1.5 B-1 异常透传边界）；`CXX14_DETAIL_NOEXCEPT` 1 命中同为止述行 40 注释；`typelist.hpp`：上述全部 0 命中，`noexcept`/`throw(` 0。
- 全仓 `include/cxx14` 的 `[[(noreturn|deprecated|carries_dependency|nodiscard|maybe_unused)` 仅 5 行：`include/cxx14/detail/platform/compiler/attributes.hpp:39,57,61`（T0 定义/注释）、`include/cxx14/error/exception.hpp:17`、`include/cxx14/concurrency/future.hpp:602`（注释，非消费点）；本轮未改 T0 共享平台头。
- T0 映射（`attributes.hpp`）：C++14 档 `CXX14_NORETURN→[[noreturn]]`、`CXX14_ALIGNAS(n)→alignas(n)`、`CXX14_ALIGNOF(T)/DIRECT→alignof(T)`（行 36-39 / 58-63）；C++11 档 GNU 扩展（行 58-63）；C++98 档 `__attribute__((noreturn))`/`__attribute__((aligned(n)))`/`__alignof__`（行 102-116）；MSVC `__declspec`（行 41-47）。variadic 两公开头对上述宏均 0 消费。
- 既有测试侧参考：`tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp:480,528`、`variadic_cxx14_final_test.cpp:319,348,394`、`variadic_cxx14_noexcept_test.cpp:92` 用 `alignas(...)` 原始缓冲放置构造目标；`tests/unit/variadic/support_variadic_types.hpp:75` 仅注释（1.1.6 V-02 union 存储修复）；既有测试无标准属性/TLS 消费点。

（2）**GCC 6.4 基准对照**：

- `include/c++/6/utility`（338 行）：`integer_sequence`/`make_integer_sequence`/`index_sequence_for` 在 `:296,304,317,322,326,330`，`__cpp_lib_integer_sequence 201304` 在 `:292`；属性/对齐/TLS 关键词 0。
- `include/c++/6/tuple`（`tuple_element`/`tuple_size` 在 `:1228,1235,1242`）、`include/c++/6/type_traits`（`alignment_of` 用 `__alignof__` 在 `:1477-1478`；`aligned_storage` 用 `__alignof__(__aligned_storage_msa)` 在 `:2052`）、`include/c++/6/cstddef:56`（`using ::max_align_t;`）、`include/c++/6/bits/stl_pair.h`（`struct pair` 在 `:194`，普通成员 `_T1 first;` `_T2 second;` 在 `:199-200`，`noexcept` 3 处、无 alignas/属性/TLS）：均无标准属性/对齐指示符/TLS 设施适用于本模块公开面。
- GCC 6.4 `include/c++/6` 全树：`[[noreturn]]` 仅 `bits/nested_exception.h:69,114`；`[[deprecated`/`carries_dependency` 0；`thread_local` 仅 `experimental/random:45,57` 内部静态引擎；`utility`/`tuple`/`type_traits`/`cstddef` 属性/对齐/TLS 关键词 0。→ 三族在本模块公开面无实现定义差异可锁，亦无标准属性适用项。

（3）**探针：标准属性哨兵**（`/tmp/cxx14-118b-worker8/variadic/probe_attrs.cpp`，g++/clang++ 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：

- `[[noreturn]]` 函数带 `return`：g++ rc=1，`error: function declared ‘noreturn’ has a ‘return’ statement [-Werror]` + `error: ‘noreturn’ function does return [-Werror]`；clang++ rc=1，`error: function 'bad_noreturn' declared 'noreturn' should not return [-Werror,-Winvalid-noreturn]`。
- `[[deprecated("simulated legacy API")]]` 调用：g++ rc=1，`error: ‘int legacy_api()’ is deprecated: simulated legacy API [-Werror=deprecated-declarations]`；clang++ rc=1，`error: 'legacy_api' is deprecated: simulated legacy API [-Werror,-Wdeprecated-declarations]`。
- 即若公开面出现 `[[deprecated]]`/`[[noreturn]]` 消费点，两编译器严格档 `-Werror` 会立即暴露；variadic 公开面 0 消费，新 TU TEST 5 以正常使用覆盖公开面可用性（不定义属性哨兵函数，依赖标准属性诊断的探针不入库）。

（4）**探针：对齐**（`/tmp/cxx14-118b-worker8/variadic/probe_align.cpp`，两编译器严格档）：

- 元载体对齐：`alignof` 逐项为 1——`null_type=1`、`typelist<int>=1`、`typelist<8 元>=1`、`tuple_size<tl8>=1`、`tuple_element<0,tl8>=1`、`contains<tl8,int>=1`、`index_of<tl8,int>=1`、`push_front<tl2,char>=1`、`push_back<tl2,char>=1`、`concat<tl1,tl1>=1`、`construct<int,null_type>=1`、`construct<int,tl1>=1`、`construct<eight_target,tl8>=1`；宿主 `alignof(std::max_align_t)=16`、`alignof(long double)=16`。
- `construct::in_place`：`alignas(over_aligned_32)` 原始缓冲内 `%32=0`（值 7）、`alignas(over_aligned_64)` 缓冲内 `%64=0`（默认构造值 0）、`std::aligned_storage<sizeof oa32, alignof oa32>` 内 `%32=0`（值 9）、`long_double_target` 在 `alignas(long double)` 缓冲内 `%alignof(long double)=0`（值 2.5）。
- `construct::apply`：`int`/`double`/`long double`/`eight_target` 返回地址满足各自自然对齐（`%alignof(T)=0`）。
- over-aligned 堆 `new`：`construct<over_aligned_32, tl1>::apply(7)` 在 g++ 严格档 rc=1，诊断 `include/cxx14/variadic/variadic.hpp:310:24: error: ‘new’ of type ‘over_aligned_32’ with extended alignment 32 [-Werror=aligned-new=]`（并提示 `-faligned-new`、当前走 `void* operator new(std::size_t)`）；g++ 去 `-Werror` 档 rc=0 但 `warning: ... [-Waligned-new=]`，本机运行 `heap_align32_mod=0`；clang++ 严格/非严格档均 rc=0 无告警，本机 `heap_align32_mod=0`。

（5）**探针：TLS**（`/tmp/cxx14-118b-worker8/variadic/probe_tls.cpp`、`probe_tls98.cpp`、`probe_tls98_gnu.cpp`）：

- C++14 两编译器 rc=0，输出 `PROBE-OK tls main_mod=0 w_mod=0 live_main_after=1 live_worker=0 addr_diff=1 val_main=5`：`thread_local` 对齐存储（`alignas(tls_target)`）在本线程与工作线程均按 `alignof(tls_target)` 对齐、两线程地址不同、主线程构造/析构计数在工作线程内独立（0）、主线程对象值不被工作线程改写。
- C++98 `thread_local`：g++ rc=1，`error: identifier ‘thread_local’ is a keyword in C++11 [-Werror=c++11-compat]` + `error: ‘thread_local’ was not declared in this scope`；clang++ rc=1，`error: unknown type name 'thread_local'`。
- C++98 非标准 `__thread` 动态初始化：g++ rc=1，`error: non-local variable ‘value’ declared ‘__thread’ needs dynamic initialization`；clang++ rc=1，`error: initializer for thread-local variable must be a constant expression`。→ C++98 档无可用 TLS 载体（B3），不提供近似/不伪造公开 TLS API。

### 2.2 对齐判定（B2）

- `pair` 不在本模块；本模块载体是元类型与 `construct`。全部元载体为仅含 typedef/enum/静态函数的空类型，`alignof = 1`、无 `alignas`/`aligned_storage`/数据成员包装（§2.1(1)(4)）；新 TU 以 17 处 `static_assert`（`alignof(...) == 1` 与 `std::is_empty`）+ 5 处宿主对齐自检固化。
- 目标侧对齐继承：`construct::in_place` 直接 `::new (storage) T(...)`（`variadic.hpp:292/315/...`），目标地址由其声明 `alignof(T)` 决定——`alignas(32/64)` 目标、`aligned_storage`、`long double` 目标均验证落位；`apply` 为 `new T(...)`（`variadic.hpp:285/310/...`），基本对齐目标满足自然对齐。
- 边界：C++14 无 aligned `operator new`（GCC 6.4 无 `operator new(size_t, align_val_t)`）；over-aligned 目标经 `apply` 堆分配不保证对齐（本机 g++ 严格档 `-Werror=aligned-new=` 编译失败、非 `-Werror` 告警、clang++ 无告警），登记 B2，不伪造对齐分配；负向 `neg_variadic_not_overaligned.cpp` 固化元载体不得 over-aligned（`static_assert(alignof(cxx14::typelist<int>) > alignof(aligned_probe_32))` 必失败，第 28 行）。

### 2.3 TLS 判定（B3）

- 库不提供公开 TLS API，两公开头无 `thread_local`/`__thread` 内部载体（§2.1(1)）；GCC 6.4 基准在本模块相关头亦无 TLS 设施（§2.1(2)）。
- C++11+ 用户自建路径：新 TU TEST 4 以 `inline unsigned char *tls_storage()` 内 `alignas(tls_target) thread_local unsigned char storage[sizeof(tls_target)]` + `construct::in_place` 验证每线程独立值/构造析构计数/对齐/地址；探针 §2.1(5) 佐证。
- 约束与边界：`construct` 0 元 `apply()` 仍执行 `new T()`（`variadic.hpp:285`），要求目标 `T` 可默认构造；`thread_local` 存储/初始化上下文不豁免该要求——负向 `neg_variadic_thread_local_no_default_ctor.cpp`（第 28 行 `thread_local no_default_target *value = cxx14::variadic::construct<no_default_target, cxx14::null_type>::apply();`）固化：g++ `include/cxx14/variadic/variadic.hpp:285:24: error: no matching function for call to ‘no_default_target::no_default_target()’`；clang++ `.../variadic.hpp:285:14: error: no matching constructor for initialization of 'no_default_target'` + 第 28 行实例化回溯。
- C++98 档：`thread_local` 不可用、`__thread` 动态初始化受限（§2.1(5)），属 B 类边界，不提供近似。
- `thread_local` 构造顺序/析构顺序、线程退出销毁时序不在本模块承诺（B3 边界，未新增内部 TLS 载体）。

### 2.4 逐项结论

| 族 | 结论 | 证据 |
|---|---|---|
| 标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` | 公开头 0 消费点；不新增属性、不伪造；GCC 6.4 无适用项；P0=0 | 2.1(1)(2)(3)；新 TU TEST 5；契约 B1 |
| 对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new` | 元载体空类型自然对齐 1、无包装；`construct::in_place` 按目标对齐（含 32/64、`aligned_storage`）；`apply` 基本对齐目标满足；C++14 over-aligned 堆分配不保证（B2） | 2.1(4)；2.2；新 TU TEST 1–3；负向 `neg_variadic_not_overaligned.cpp`；契约 B2 |
| TLS `thread_local` | 无公开 API、无内部载体；C++11+ 用户自建 `thread_local` 载体每线程独立；C++98 无可用 TLS 载体（B3）；TLS 不豁免 0 元默认构造 | 2.1(5)；2.3；新 TU TEST 4；负向 `neg_variadic_thread_local_no_default_ctor.cpp`；契约 B3 |

## 3. P0 判定与修复

- **P0 = 0，修复 0 行**：标准属性在公开面 0 消费；对齐由空载体自然对齐 1 + `construct` 直通 `new`/placement new 保证，无过度对齐承诺；TLS 无公开/内部载体，无违规承诺；无布局/ABI 回归（`variadic.hpp`、`typelist.hpp` 0 改动，`git diff --stat` 为空）。
- `git diff --stat -- include/cxx14/variadic include/cxx14/typelist` 输出为空；未改共享平台头 `attributes.hpp`、`noexcept_spec.hpp`；未新增宏/可选设施；未改 CMake/tools/version。
- P0 判定的范围对照：属性（标准属性非可观察语义、零消费）；对齐（空元类型无对齐指示符 + 目标侧落位实测 + C++14 堆边界登记）；TLS（无公开 API + 用户自建路径 + C++98 边界）；与 1.1.5/1.1.6/1.1.7 结论无冲突。
- 证据中唯一 rc=1 的非负向探针结果为 over-aligned 堆 `new` 的 g++ 严格档：这是 C++14 语言边界（无 aligned-new、GCC 6.4 同）而非库缺陷，登记 B2 并以 `neg_variadic_not_overaligned.cpp` 固定元载体侧不变量。

## 4. 测试变更

- 新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`（552 行，C++14 档；标准许可头；仅 include `cxx14/variadic/variadic.hpp`、`<cstddef>`、`<cstdint>`、`<new>`、`<thread>`、`<type_traits>`、`<gtest/gtest.h>`；不引用 `CXX14_DETAIL_*`/`cxx14::detail::`；`// CONTRACT: variadic:B1/B2/B3` 3 条，行 34–36；77 处 `static_assert`（含命名空间 C++14 档自检、载体值与对齐不变量、`CXX14_PP_NARG` 1/3/8）；93 处 `EXPECT_*`）：
  - `MetaCarriersHaveNaturalAlignmentAndNoOverAlignment`（行 314，B2）：`alignof` 逐项 == 1（`null_type`/`typelist`/`tuple_size`/`tuple_element`/`contains`/`index_of` 结果/`push_front`/`push_back`/`concat`/`construct` 0/1/8 元）+ `std::is_empty`；`max_align_t` 覆盖 `long double`、`long_double_target` 与 `eight_target` 属基本对齐、`over_aligned_32/64` 对齐 32/64、`aligned_storage` 不低于 32、`tls_target` 对齐 `long`。
  - `InPlaceRespectsTargetAlignmentIncludingOverAlignedCarriers`（行 338，B2）：`over_aligned_32` 进 `alignas(32)` 缓冲（值 7）、`over_aligned_64` 进 `alignas(64)` 缓冲（默认值 0）、`std::aligned_storage<..., alignof(over_aligned_32)>`（值 19）、`eight_target` 进 `alignas(eight_target)` 缓冲（8 元全参校验）、`long_double_target` 进 `alignas(long double)` 缓冲（2.5L）；均校验指针回指与地址对齐后显式析构。
  - `ApplyUsesNaturalAlignmentForFundamentalTargets`（行 399，B2）：`construct<int, tl1>::apply(42)`、非 const 左值实参 `apply(source)`（走 `A&` 重载）、`double`、`long_double_target`、`eight_target`（8 元）返回地址满足 `alignof(T)` 并校验值；注明不对 over-aligned 目标做堆 `apply` 对齐断言（B2 边界）。
  - `ThreadLocalStorageCarriesIndependentConstructedTargets`（行 436，B3）：`alignas(tls_target) thread_local` 存储经 `construct::in_place` 构造；主线程计数以基线偏移断言（首轮 0/0，`--gtest_repeat` 同线程重复安全）；工作线程校验存储对齐、地址与主线程不同、TLS 计数从 0/0 起步、构造/改写/析构后计数 1/1；join 后主线程对象值与计数不受影响；主线程显式析构后计数 +1。
  - `PublicSurfaceIsUsableWithoutStandardAttributeConsumption`（行 491，B1）：严格档 `-Werror` 哨兵下完整使用公开面——`tuple_size`（含 cv 转发与 `CXX14_TYPELIST(...)` 统一入口）、`tuple_element`、`contains`/`index_of`（含 `npos` 哨兵 8）、类型表变换、`tag` 前向声明指针、`construct` 0/1/8 元 `apply`/`in_place`。
- 新增负向 2 条（均 `NEG-STD: c++14`、恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`）：
  - `tests/negative/variadic/neg_variadic_not_overaligned.cpp`（29 行，B2）：`static_assert(alignof(cxx14::typelist<int>) > alignof(aligned_probe_32), ...)` 第 28 行；`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`；g++ `error: static assertion failed: typelist must not be over-aligned: empty meta carrier natural alignment only`（`:28:45`）；clang++ `error: static assertion failed due to requirement 'alignof(cxx14::typelist<int, cxx14::null_type>) > alignof(aligned_probe_32)': ...`（`:28:15`）。
  - `tests/negative/variadic/neg_variadic_thread_local_no_default_ctor.cpp`（30 行，B3）：`thread_local no_default_target *value = cxx14::variadic::construct<no_default_target, cxx14::null_type>::apply();` 第 28 行；`NEG-EXPECT: no matching function for call|no matching constructor|no default constructor|use of deleted function`；g++ `include/cxx14/variadic/variadic.hpp:285:24: error: no matching function for call to ‘no_default_target::no_default_target()’`；clang++ `.../variadic.hpp:285:14: error: no matching constructor for initialization of 'no_default_target'`（实例化回溯至第 28 行）→ 错误在库头 `include/`，runner 按同源判定 PASS。
- 既有测试：`tests/cxx14/variadic/` 3 TU（`constexpr_auto` 3 TEST、`final` 4 TEST、`noexcept` 1 TEST；本 TU 加入后合计 4 TU / 13 TEST）、`tests/unit/variadic/` 14 TU（79 TEST）、既有 9 条负向未改；负向合计 11 条。既有 `alignas` 使用未见冲突。
- 验证中修正（非缺陷，测试自身）：新 TU 初稿宏参数带模板逗号未加括号、`index_of<const tl3, char>::value` 误写 3（实为 2）已修；TLS 用例因函数内 `thread_local` 计数在 `--gtest_repeat` 同线程跨轮保留，改为基线偏移断言后 `--gtest_repeat=20` 稳定 20/20（两编译器）；探针 `probe_tls.cpp` 的 `tls_oa32` 补 `explicit tls_oa32(int)` 后可编译运行。
- 合规：新 TU 与 2 负向均带标准许可头，`test_purity --gate` 16/16 PASS（R1–R16 计数全 0）。

## 5. B 类边界与 C 类

- **B1（标准属性零消费，B）**：`variadic.hpp`/`typelist.hpp` 不消费也不新增 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`（及 `CXX14_NORETURN`/对齐宏）；`noexcept` 仅出现在 include 路径与注释；标准属性属实现/标注层，非可观察语义；GCC 6.4 在本模块相关头亦无适用项；若未来公开面新增属性，严格档 `-Werror` 探针与 TEST 5 可暴露（本次探针证实 `[[noreturn]]`/`[[deprecated]]` 诊断在严格档均为 error）。证据：§2.1(1)(3)、新 TU TEST 5、契约 §1.4 B1。
- **B2（元载体自然对齐 1 + `construct` 目标对齐/over-aligned 堆边界，B）**：元载体为空类型（自然对齐 1、无 `alignas`/`aligned_storage` 包装）；`in_place` 直接 placement new 按目标声明对齐、`apply` 直接 `new T(...)` 对基本对齐目标满足自然对齐；`alignas(32/64)` 与 `aligned_storage` 落位已验证；C++14 无 aligned `operator new`，over-aligned 堆 `new` 不保证对齐（g++ 严格档 `-Werror=aligned-new=` 编译失败、去 `-Werror` 告警且本机对齐、clang++ 无告警），锁 GCC 6.4 无 aligned-new 语义，不伪造对齐分配。证据：§2.1(2)(4)、§2.2、新 TU TEST 1–3、负向 #10、契约 §1.4 B2。
- **B3（TLS 载体缺口 + `thread_local` 不豁免 0 元默认构造，B）**：库不提供公开 TLS API、头内无 `thread_local`/`__thread` 内部载体；C++11+ 用户自建 `thread_local` 对齐存储可配合 `construct::in_place` 且每线程独立；C++98 无 `thread_local`（非标准 `__thread` 对动态初始化 pair/target 不可用）；`construct` 0 元 `apply()` 仍执行 `new T()`，要求目标可默认构造，TLS 上下文不改变该要求。证据：§2.1(5)、§2.3、新 TU TEST 4、负向 #11、契约 §1.4 B3。
- **C 类**：C1/C2 沿用 1.1.5–1.1.7（`apply`/`in_place` 非 constexpr、`const A&` 转发/引用折叠等无完美转发），不新增 C 类；VARIADIC-001 宏实参裸逗号 C 类边界与 `neg_variadic_paren_workaround.cpp`/`neg_variadic_bare_template_comma.cpp` 不变。
- **D 类**：0 项不变（无新增 D 类）。
- **B2 与 `noexcept`（1.1.5 B-1）**：`apply`/`in_place` 不写 `noexcept` 的既有边界不在本轮扩展；本模块无 TLS `noexcept` 交互。

## 6. P1/P2 与文档交接

- **P1 = 0**：无既有可观察缺陷；over-aligned 堆 new（C++14 无 aligned-new）与 C++98 TLS 为语言/平台边界（B2/B3），不以宏/近似伪造。
- **P2-1（已做）**：新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 `CONTRACT:` 标记）与 2 条 C++14 负向（§4）；两编译器严格档、重复运行、负向 runner 真实通过（§7）。
- **P2-2（已做）**：`docs/test-contract/variadic.md` 同步：§0 测试目录/完成状态/计数（cxx14 4 TU / 13 TEST、负向 11 条、新增 B1–B3）；§1.4 新增 B1–B3 表（紧邻 §1 接口表后）；§3 负向清单 9→11 条（#10/#11 + `NEG-STD: c++14`）与 runner 命令行更新；§8 清单更新 gtest/负向/ctest 计数并追加 1.1.8 条目；文末追加 §10（§10.1–§10.3，路径/结果均为本次实测 `/tmp/cxx14-118b-worker8/`）。新建 `docs/验证/1.1.8/variadic.md`（本报告）。
- **交接**：`docs/cxx14.md` 中 variadic 相关计数（cxx14 4 TU / 13 TEST、负向 11 条、B 边界 3 项）由 umbrella-version 任务统一同步；本任务未改 `cxx14.md`、根文档、README、`docs/验证/1.1.8/` 其它模块报告。1.1.7 报告 `docs/验证/1.1.7/variadic.md` 为历史存档未改。
- **未执行声明**：GCC 6.4 实机、MSVC/其它平台矩阵、`-m32`、全量 3 机 ctest、覆盖率门禁、ASan/UBSan 矩阵未执行；全量构建/集成 ctest 由 lead/集成统一执行；三机严格验证由 lead 在打 tag 前统一执行（详见 §7 末）。

## 7. 验证与证据

环境：g++ 15.2.0、clang++ 22.1.2（`Linux 7.0.0-31-generic`）；独立路径 `/tmp/cxx14-118b-worker8/`；`libgtest.a`/`libgtest_main.a` 在 `/tmp/cxx14-118b-worker8/gtest/` 自建（`third_party/googletest/src` 源码 g++ `-std=c++98 -O2` 编译）；独立构建目录 `/tmp/cxx14-118b-worker8/build`；未使用共享 `build-1.1.6-lead`。

| 命令 / 项 | 结果 |
|---|---|
| `bash /tmp/cxx14-118b-worker8/run_variadic.sh g++ gcc`（cxx14 4 TU 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` + unit 14 目标 `-std=c++98 ...`） | **SUMMARY gcc total_tests=92 failed_targets=0**：attr_align_tls 5、constexpr_auto 3、final 4、noexcept 1；unit const_volatile 9、conversion 9、hunt_r2_construct 5、hunt_r2_edge 3、hunt_r2_typelist 4、lvalue_forward 11、special_members 6、variadic_construct 5、variadic_exception 5、variadic_forward 5、variadic_macro 5、variadic_tag 3、variadic_typelist_boundary 2、variadic_typelist 7；0 告警（构建日志 0 字节） |
| `bash /tmp/cxx14-118b-worker8/run_variadic.sh clang++ clang` | **SUMMARY clang total_tests=92 failed_targets=0**：同 18 目标 / 同 TEST 数；0 告警 |
| TLS 用例重复运行 `cxx14_test_cxx14_variadic_variadic_cxx14_attr_align_tls_test --gtest_repeat=20 --gtest_filter='*ThreadLocal*'`（两编译器） | 各 **20 轮 OK / 0 FAIL**（基线偏移断言；首轮计数从 0/0 起步） |
| `python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` | **11 项，PASS 11、FAIL 0**（9 既有 + 2 新 1.1.8 全部 PASS） |
| `python3 tools/run_negative_tests.py --repo . --module variadic --cxx clang++` | **11 项，PASS 11、FAIL 0** |
| 新负向独立诊断核对（`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -c`） | 4/4 rc=1，错误命中 `NEG-EXPECT` 且落在 `NEG-LINE` 行（not_overaligned 第 28 行 `static assertion failed`；tls_no_default_ctor 第 28 行触发的 `no matching function for call`/`no matching constructor`，库头 `variadic.hpp:285`） |
| `python3 tools/check_contract_refs.py --repo . --module variadic` | **5 项，FAIL 0**（A/B 接口契约行 32 条；B 边界行 3 条；契约标记 172 个 / 17 个文件；含 §1.4 表头「契约点」边界识别） |
| `python3 tools/test_purity.py --repo . --module variadic --gate` | **16 项，FAIL 0**（R1–R16 计数全 0；扫描 gtest TU 18、辅助 TU 0、负向 11、helper 头 5、合计 34 文件，cxx14 标准模式目录 4） |
| `cmake /home/wpx/桌面/tmp/cxx14-111-base`（重配置 `/tmp/cxx14-118b-worker8/build`，Release/Ninja/AUTO） | configure rc=0（version 1.1.7 事实源；注册 112 个 C++14 标准模式 TU；单元 273/集成 17/回归 41；`ctest -N -R variadic` 19 项 = 14 unit + 1 integration + 4 cxx14） |
| `ninja -j4` 19 个 variadic 目标 | **rc=0、0 warning/error**（38 步）；构建 FLAGS `-O3 -DNDEBUG -std=c++98 -Wall -Wextra -pedantic` |
| `ctest -R variadic --output-on-failure` | **19/19 Passed**（`100% tests passed, 0 tests failed out of 19`；标签 `cxx14_module_variadic`/`cxx14_public`/`cxx14_std14`/`cxx14_integration`） |
| 探针：对齐（`probe_align.cpp`，两编译器严格档） | 2/2 rc=0；载体对齐全 1、`max_align_t=16`/`long double=16`、`in_place` 32/64/aligned_storage/long double 落位、`apply` 基本对齐目标落位（§2.1(4)） |
| 探针：over-aligned 堆 `new`（`probe_overnew.cpp`，两编译器） | g++ 严格档 rc=1（`[-Werror=aligned-new=]`，`variadic.hpp:310`）；g++ 非 `-Werror` rc=0 告警且本机 `%32=0`；clang++ 两档 rc=0 无告警且本机 `%32=0` |
| 探针：标准属性（`probe_attrs.cpp`，两编译器严格档） | 4/4 rc=1；`[[noreturn]]` 返回与 `[[deprecated]]` 调用诊断见 §2.1(3) |
| 探针：TLS（`probe_tls.cpp` 两编译器 C++14 `-pthread`；`probe_tls98.cpp`/`probe_tls98_gnu.cpp` 两编译器 C++98） | C++14 2/2 rc=0 `PROBE-OK tls main_mod=0 w_mod=0 live_main_after=1 live_worker=0 addr_diff=1 val_main=5`；C++98 `thread_local` 2/2 rc=1、`__thread` 动态初始化 2/2 rc=1（§2.1(5)） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（1371 条 cxx14 include，允许 21 头，0 条细粒度/detail include，0 detail 测试目录） |
| `python3 tools/check_license_headers.py --repo .` | **bad=0**（total=1079 derived=68 self=1011；报告写入后终检） |
| `python3 tools/layer_guard.py --repo .` | **PASS**（头文件 161，include 边 648，违规 0，悬空 0；owner 内部委派 7 非白名单） |
| `python3 tools/platform_guard.py --repo .` | **10 项，FAIL 0**（3 条建议为既有 Win32 平台头条件，非本模块） |
| `git diff --check`；`git diff --stat -- include/cxx14/variadic include/cxx14/typelist` | diff --check rc=0；库实现头 diff 为空（0 改动） |
| `git status --porcelain -- <写域>` | `M docs/test-contract/variadic.md`；`??` 1 cxx14 TU + 2 负向 + `docs/验证/1.1.8/variadic.md`（本报告）；未 commit |

> **未执行声明**：三机严格验证（centos6/win11/macos）未执行，由 lead 在打 tag 前统一执行；全量 `ctest` 未执行（仅运行 variadic 相关 19 项，全量留给 lead 集成）；`coverage_report.py --module variadic --gate` 未运行（本轮未改实现，沿用 1.1.6 口径）；GCC 6.4 未实机运行（仅 `third_party/gcc-6.4/` 源码对照）；MSVC / macOS / Windows / `-m32` 未实机；ASan/UBSan 未运行；以上结果均为本次在 `/tmp/cxx14-118b-worker8/` 实际执行。

## 8. 跨模块风险交接

1. **写域**：仅新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`、`tests/negative/variadic/neg_variadic_not_overaligned.cpp`、`tests/negative/variadic/neg_variadic_thread_local_no_default_ctor.cpp`、`docs/验证/1.1.8/variadic.md`；修改 `docs/test-contract/variadic.md`；库实现头（`variadic.hpp`、`typelist.hpp`）0 改动；无共享平台/根文档/CMake/tools/version 改动；未 commit/未切分支/未建 worktree。
2. **与平台 T0 的接口**：`CXX14_TYPELIST_*`/`CXX14_PP_NARG` 经 `detail/variadic_pp_include.hpp` 转发 `detail/platform/support/variadic_pp.hpp`（T0 共享），本轮未改；新 TU 通过公开 `CXX14_TYPELIST_*` 使用（TEST 5 与载体宏 `tl3`/`tl8` 校验），不直接引用平台头。
3. **与 tuple/type_traits/utility 的互操作**：`tuple_size`/`tuple_element`/`aligned_storage`/`is_empty` 仅作标准语义参照（宿主 `std` 对拍）与由本模块公开头组合使用，不改 tuple/type_traits 写域；`utility`（task-204）与 `move`（task-198）审查互不影响。
4. **与 platform/support 的宏依赖**：`CXX14_TYPELIST_1..8` 固定元数宏（不依赖 C99 变参宏）与 `CXX14_TYPELIST(...)` 统一入口本轮均在新 TU 中调用验证；VARIADIC-001 边界（宏实参含裸逗号须 typedef 中转）不变，相关 2 条负向不变。
5. **文档交接**：`docs/cxx14.md` 模块计数（cxx14 4 TU / 13 TEST、负向 11 条、契约 A/B 32 + B 边界 3、逻辑 37 行）由 umbrella-version 任务统一同步；`docs/验证/1.1.8/` 索引若由 lead 统一生成，可直接引用本报告；1.1.7 报告保持历史存档。
6. **残余风险**：（a）C++14 无 aligned-new，over-aligned 目标堆 `new` 不保证对齐（B2 已登记 + 探针/负向固定）；（b）`thread_local` 仅 C++11+ 可用，C++98 档不提供（B3）；（c）TLS 不豁免 `construct` 0 元默认构造要求；（d）TLS 构造/析构跨线程时序不属本模块承诺；（e）`noexcept` 不在 `apply`/`in_place` 上（1.1.5 B-1 既有边界）；（f）GCC 6.4/MSVC/三机矩阵未实机。

## 9. 结论

- **P0 = 0**：variadic 两公开头无标准属性消费、无对齐包装/过度对齐承诺、无 TLS 公开 API/内部载体；元载体自然对齐 1、`construct` 按目标对齐落位；库实现 0 改动。
- **P1 = 0**：无既有可观察缺陷；over-aligned 堆 new 与 C++98 TLS 为语言/平台边界（B2/B3）。
- **P2 = 2（已做）**：新增 `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 CONTRACT 标记 / 77 静态断言 / 93 EXPECT）+ 2 条 `NEG-STD: c++14` 负向；契约 §0/§1.4/§3/§8/§10 与本报告同步。
- **B 类**：新增 B1–B3（登记于 `docs/test-contract/variadic.md` §1.4），均有正/负向或探针证据；**C 类 2 项、D 类 0 项** 沿用；1.1.5/1.1.6/1.1.7 结论不回退。
- **验证**：两编译器严格档 18 目标 / 92 TEST PASS、0 告警；新 TU 5/5、TLS 重复 20/20；负向 11/11 PASS；contract 5/5（A/B 32、B 边界 3、标记 172/17 文件）；purity 16/16；独立 Ninja 构建 0 告警、`ctest -R variadic` 19/19 PASS；includes/license/layer/platform/diff-check 均 PASS；未 commit、未越界。
- **遗留/未执行**：GCC 6.4 实机、MSVC/三机矩阵、`-m32`、全量 ctest、覆盖率门禁、ASan/UBSan 未执行（见 §6/§7 未执行声明）；`cxx14.md` 计数交接 umbrella-version；无阻塞项。
