# utility 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`；TLS `thread_local`） |
| 模块 | utility（公开头 2 个：`include/cxx14/utility/utility.hpp` 319 行、`include/cxx14/utility/index_sequence.hpp` 201 行；`pair` 语义实体 `include/cxx14/detail/container/pair.hpp` 818 行；**库实现文件 0 改动**） |
| 任务 | `task-204`（1.1.8 审查线程池；worker-8b 完成） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0（结构性：标准属性 / 对齐 / TLS 三族在 utility 公开面与 `pair` 实体均无适用/消费点，库实现 0 改动）**；P1 = 0；P2 = 2（新增 C++14 正向证据 TU；新增 2 条 C++14 负向并同步契约 §0/§1.4/§3/§8/§13 与本报告）；**B 类边界新增 3 项**（B1 标准属性零消费、B2 `pair` 自然对齐 + C++14 over-aligned 堆分配、B3 TLS 公开 API 缺口 + K1），原有 A19/B20/C1/D1 41 行与 C/D 结论不变 |
| 测试 | 新增 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（381 行 / 5 TEST / 19 处 `static_assert` / 102 处 `EXPECT_*` / 3 条 `CONTRACT:` 标记 B1–B3）与 2 条 C++14 负向 `tests/negative/utility/neg_utility_not_overaligned.cpp`（28 行）、`neg_utility_thread_local_no_default_ctor.cpp`（29 行，均带 `NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE`）；既有 `tests/cxx14/utility/` 4 TU（16 TEST）、`tests/unit/utility/` 12 TU（68 TEST）未改动并全量重跑通过；负向 18→20 条 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 5/5 PASS；17 个目标 / 89 TEST 双编译器 PASS（cxx14 5 TU/21 TEST + unit 12 TU/68 TEST）、0 告警；负向 20/20 PASS（两编译器）；独立 Ninja 构建 + `ctest -R utility` 21/21 PASS；purity 16/16、contract refs 5/5、includes PASS、license bad=0、layer PASS、platform 10 项 FAIL 0；`git diff --check` rc=0、库实现头 `git diff` 为空 |
| 文件清单 | 新增 1 个 C++14 测试 TU + 2 条 C++14 负向 + 本报告；修改 `docs/test-contract/utility.md`（§0 计数/目录/完成状态/契约维护、§1.4 新增 B1–B3、§3 负向 18→20 与命令行、§8 清单、§13 正文）；**未改** `include/cxx14/utility/**`、`include/cxx14/detail/container/pair.hpp`、既有测试、共享平台头、根文档、CMake、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118b-worker8/`（`gtest/` 自建 `libgtest.a`/`libgtest_main.a`；`utility/` 探针与日志；`run_utility.sh`；`build/` 独立 CMake/Ninja 构建目录；未使用共享 `build-1.1.6-lead`，未与其它 worker 并发全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：公开头 2 个 + `pair` 实体中 `[[noreturn]]`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED`/`alignas`/`alignof`/`__attribute__`/`__declspec`/`thread_local`/`__thread` 均 0 命中；`pair` 仅两数据成员（`_T1 first; _T2 second;`，`pair.hpp:568-569`），自然对齐 == max(元素对齐) == 宿主 `std::pair` 对拍，非 over-aligned；模块无 TLS 公开 API/内部载体（`piecewise_construct` 为命名空间级 `static const`）；修复 0 行 |
| **P1** | **0** | 三族均无既有可观察缺陷；over-aligned 堆 `new`（C++14 无 aligned-new）与 C++98 TLS 为语言/平台边界（B2/B3），不伪造近似 |
| **P2** | **2** | ① 新增 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 `CONTRACT:` 标记）+ 2 条 C++14 负向；② 同步 `docs/test-contract/utility.md`（§1.4 B1–B3、§3 20 条、§0/§8 计数、§13 正文）与本报告；两编译器严格档、负向 runner、契约、纯净度、独立构建/ctest 均真实通过（§7） |
| B 类 | 新增 3 | B1 标准属性零消费（[dcl.attr]）；B2 `pair` 自然对齐与 C++14 over-aligned 堆分配（[basic.align]/[expr.new]）；B3 TLS 公开 API 缺口与 `thread_local pair` 元素默认构造（[basic.stc.thread]/K1）——登记于契约 §1.4，均有正/负向证据 |
| C / D 类 | 不变 | C1（`piecewise_construct_t` C 类受限载体）、D1（#40 `rel_ops` 不提供）沿用既有决定；1.1.7 P0=0/18 负向/`pair` 非多态非 final、1.1.6 属性族与计数结论不回退 |

## 1. 范围、口径与基线

- 按范围 §5 与 `docs/1.1.8计划书.md`：本任务只审 utility 模块的标准属性 / 对齐 / TLS 三族；写域仅 `include/cxx14/utility/**`、`include/cxx14/utility.hpp`（不存在）、`tests/cxx14/utility/**`、`tests/unit/utility/**`、`tests/negative/utility/**`、`docs/test-contract/utility.md`、`docs/验证/1.1.8/utility.md`；`pair` 实体按范围 §5 归 utility 公开语义，位于 `include/cxx14/detail/container/pair.hpp`，本轮只读审计、0 改动。
- 基准：C++14 参照唯一基准 `third_party/gcc-6.4/`（`include/c++/6/utility` 338 行、`include/c++/6/bits/stl_pair.h` 516 行，源码对照）；宿主 `std`（libstdc++/libc++）仅作标准强制可观察语义补充；实现定义项（对齐数值、类型布局、`max_align_t`、`operator new` 对齐）锁 GCC 6.4 / x86_64 SysV。
- 基线提交 `069fe61a`（`ver118/integration`），审查日期 2026-12-22；不 commit、不切分支、不 push、不碰其它模块写域。
- 铁面测试规范 R1–R16：测试只 include 公开聚合头/标准头/gtest/本地 helper；禁平台/编译器/标准宏、条件编译、`CXX14_DETAIL_*` 与 `cxx14::detail::`、恒真/跳过断言；负向恰 1 条 `NEG-EXPECT` + `NEG-LINE`、`NEG-STD` 仅 `c++98`/`c++14`。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

（1）**头文件消费点 grep**（`include/cxx14/utility/utility.hpp`、`include/cxx14/utility/index_sequence.hpp`、`include/cxx14/detail/container/pair.hpp`）：

- `[[noreturn`、`[[deprecated`、`[[carries_dependency`、`CXX14_NORETURN`、`CXX14_ALIGNAS`、`CXX14_ALIGNOF`、`CXX14_ALIGNED`、`alignas`、`alignof`、`__attribute__`、`__declspec`、`thread_local`、`__thread`：**逐项 0 命中**（3 文件合计 0）。
- `utility.hpp`：`CXX14_DETAIL_NOEXCEPT` 22 处代码（行 71,109,116,123,137,144,151,178,186,194,201,208,215,226,234,242,262,269,276,283,293,302），复用 1.1.5 既有载体，无新增属性；`index_sequence.hpp`：`noexcept`/`throw(` 0；`pair.hpp`：`noexcept`/`throw(` 0，无 `CXX14_NORETURN`/对齐/TLS；`pair.hpp` 仅有两处既有 SFINAE 条件编译（行 205 `CXX14_TT_DIRECT_INIT_EXPR_SFINAE`、行 396 `CXX14_TT_ASSIGNABLE`，属 1.1.3 既有 trait 门控，非 1.1.8 变更）。
- 全仓 `include/cxx14` 的 `[[(noreturn|deprecated|carries_dependency|nodiscard|maybe_unused)` 仅 5 行：`include/cxx14/detail/platform/compiler/attributes.hpp:39,57,61`（T0 定义/注释）、`include/cxx14/error/exception.hpp:17`、`include/cxx14/concurrency/future.hpp:602`（均为注释，非消费点）；本轮未改 T0 共享平台头。
- T0 映射（`attributes.hpp`）：C++14 档 `CXX14_ALIGNAS(n)→alignas(n)`、`CXX14_ALIGNOF(T)/DIRECT(T)→alignof(T)`、`CXX14_NORETURN→[[noreturn]]`（行 36-39 / 58-63）；C++11 档 GNU 扩展（行 58-63）；C++98 档 `__attribute__((aligned(n)))`/`__alignof__`/`__attribute__((noreturn))`（行 102-116）；MSVC `__declspec`（行 41-47）。utility 三文件对上述宏均 0 消费。

（2）**GCC 6.4 基准对照**：`third_party/gcc-6.4/include/c++/6/utility`（338 行）：属性/对齐/TLS 关键词 0，`noexcept` 15；`include/c++/6/bits/stl_pair.h`（516 行）：属性/对齐/TLS 关键词 0，`noexcept` 3；`struct pair` 位于 `:194`，成员 `_T1 first;`（`:199`）、`_T2 second;`（`:200`），无基类/虚函数/对齐指示符，与本库 `pair.hpp:563,568-569` 结构一致。

（3）**探针：标准属性哨兵**（`/tmp/cxx14-118b-worker8/utility/probe_deprecated_diag.cpp`、`probe_noreturn_diag.cpp`，g++/clang++ 严格档）：

- `[[deprecated("simulated legacy API")]]` 调用：g++ `error: ‘int legacy_api()’ is deprecated: simulated legacy API [-Werror=deprecated-declarations]`；clang++ `error: 'legacy_api' is deprecated: simulated legacy API [-Werror,-Wdeprecated-declarations]`；均 rc=1。即若公开面出现 `[[deprecated]]` 消费点，严格档 `-Werror` 会立即暴露（新 TU TEST 5 以此哨兵 + 正常调用维持零消费）。
- `[[noreturn]]` 函数带 `return`：g++ `error: function declared ‘noreturn’ has a ‘return’ statement [-Werror]` + `error: ‘noreturn’ function does return [-Werror]`；clang++ `error: function 'bad_noreturn' declared 'noreturn' should not return [-Werror,-Winvalid-noreturn]`；均 rc=1。utility 公开面无 `[[noreturn]]` 消费点，亦无需登记误用。

（4）**探针：对齐**（`/tmp/cxx14-118b-worker8/utility/probe_align_new.cpp`，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：

- 布局/对齐实测（两编译器一致）：`pair<int,int>` 对齐 4 == 宿主 `std::pair` 4，`sizeof` 8/8；`max_align_t` 16、`long double` 16；`pair<over32,int>` 栈对齐 32（`first` 对齐 32）；`aligned_storage<sizeof(pair<over32,int>>, 32>` 对齐 32；`alignas(64)` 静态缓冲内 `pair<int,over64>` 对齐 64；普通堆 `new pair<int,int>` 对齐 4；`alignment_of`/`aligned_storage`/`alignas`/`alignof` 行为与宿主一致。
- over-aligned 堆 `new pair<over32,int>`：g++ 严格档 rc=1，诊断 `probe_align_new.cpp:54:80: error: ‘new’ of type ‘cxx14::pair<over32, int>’ with extended alignment 32 [-Werror=aligned-new=]`、`note: uses ‘void* operator new(std::size_t)’, which does not have an alignment parameter`、`note: use ‘-faligned-new’ to enable C++17 over-aligned new support`；g++ 去 `-Werror` 档 rc=0（`warning: ... [-Waligned-new=]`），运行 `heap over32 align32=0`；clang++ 严格/非严格档均 rc=0 无告警（C++14 同样不保证）。→ C++14 无 aligned-new、over-aligned 堆分配不保证（B2 边界；GCC 6.4 亦无 `operator new(size_t, align_val_t)`），栈/静态/`aligned_storage` 路径满足对齐。

（5）**探针：TLS**（`/tmp/cxx14-118b-worker8/utility/probe_tls.cpp`、`probe_tls98.cpp`、`probe_tls98_gnu.cpp`）：

- C++14 两编译器 rc=0，输出 `PROBE tls main=3,4 worker_diff=1 worker=3,4 main_after=3,4`：`thread_local cxx14::pair<int,long>` 在各线程独立地址/独立值；worker 写 9 后主线程仍 3,4。
- C++98 `thread_local`：g++ `error: ‘thread_local’ was not declared in this scope; did you mean ‘pthread_equal’?` + `error: ‘value’ was not declared in this scope`；clang++ `error: use of undeclared identifier 'thread_local'` + `error: expected ';' after expression`（rc=1）。
- C++98 `__thread`：g++ `error: non-local variable ‘value’ declared ‘__thread’ needs dynamic initialization`；clang++ `error: initializer for thread-local variable must be a constant expression`（rc=1）。→ C++98 档无等价 TLS 载体，不提供近似/不伪造公开 TLS API（B3）。

### 2.2 逐项结论

| 族 | 结论 | 证据 |
|---|---|---|
| 标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` | 公开头与 `pair` 实体 **0 消费点**；不新增属性、不伪造属性；宿主/GCC 6.4 无差异可观察项；P0=0 | 2.1(1)(2)(3)；新 TU TEST 5 哨兵；契约 B1 |
| 对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new` | `pair` 自然对齐 = max(元素对齐) = 宿主；无对齐指示符/基类/vptr；`alignas`/`aligned_storage`/普通 `operator new`（自然对齐）满足；C++14 over-aligned 堆分配不保证（B2） | 2.1(2)(4)；新 TU TEST 1–3；负向 `neg_utility_not_overaligned.cpp`；契约 B2 |
| TLS `thread_local` | 本模块无公开 TLS API、无内部 TLS 载体（`piecewise_construct` 非 TLS）；C++11+ 用户可自建 `thread_local cxx14::pair` 且每线程独立；C++98 无 `thread_local`/`__thread`（B3）；TLS 不豁免元素默认构造（K1） | 2.1(5)；新 TU TEST 4；负向 `neg_utility_thread_local_no_default_ctor.cpp`；契约 B3 |

## 3. P0 判定与修复

- **P0 = 0，修复 0 行**：三族在 utility 公开面（`utility.hpp`、`index_sequence.hpp`）与 `pair` 实体均无适用项/消费点/对齐指示符/内部 TLS 载体；无布局回归（`pair` 对拍宿主与 GCC 6.4）、无 `[[noreturn]]` 误用、无 `[[deprecated]]` 遗漏、无 over-aligned 误承诺、无 TLS 违规。
- 库实现头 `git diff --stat -- include/cxx14/utility include/cxx14/detail/container/pair.hpp` 为空；未改共享平台头 `attributes.hpp`、`noexcept_spec.hpp`；未新增宏/可选设施。
- P0 判定的范围对照：属性（标准属性非可观察语义、零消费）；对齐（自然布局对拍 + 显式对齐存储 + C++14 堆边界登记）；TLS（无公开 API + 用户自建路径 + C++98 边界）；与 1.1.6/1.1.7 结论无冲突。

## 4. 测试变更

- 新增 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（381 行，C++14 档；标准许可头；仅 include `cxx14/utility/utility.hpp`、gtest、`<cstddef>`、`<cstdint>`、`<new>`、`<thread>`、`<type_traits>`、`<utility>`；不引用 `CXX14_DETAIL_*`/`cxx14::detail::`；`// CONTRACT: utility:B1/B2/B3` 3 条；19 处 `static_assert`（含命名空间自检与 TEST 内断言）、102 处 `EXPECT_*`）：
  - `PairNaturalAlignmentMatchesElementAndHostLayout`：`pair<int,int>`/`pair<double,int>` 对齐与 `sizeof` 对拍宿主 `std::pair`；`pair<over_aligned_32,int>` 对齐 32；空元素 `pair<empty_element_a,empty_element_b>` 对齐 1；`piecewise_construct_t` 与 `make_integer_sequence`/`make_index_sequence`/`index_sequence_for` 载体对齐 1；`offsetof(first)==0`。
  - `AlignedStorageAlignasAndOperatorNewRespectAlignment`：`alignas(32)` 缓冲放置 new、`std::aligned_storage<sizeof, alignof>`、普通 `operator new` 自然对齐 pair、`alignas(pair_ii)` 缓冲。
  - `OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage`：栈上/函数局部静态 `pair<over_aligned_32,int>`、栈上/静态 `alignas(64)` 缓冲内 `pair<int,over_aligned_64>`；显式注明不做 over-aligned 堆 new 断言（B2 边界，另由探针/契约登记）。
  - `ThreadLocalStorageCarriesIndependentPairPerThread`：`thread_local cxx14::pair<int,long>` 主线程 3,4；worker 线程初值 3,4、独立地址、写 11,12；`thread_local` 计数器主 7 / worker 0→5；`&piecewise_construct` 跨线程同址；worker 内只记录 bool/值，join 后主线程断言。
  - `PublicSurfaceIsUsableWithoutStandardAttributeConsumption`：`-Werror` 哨兵；pair 构造/拷贝/tag move、六比较、`get<I>`/`get<T>`（含 const）、`make_pair`、`cxx14::swap`/成员 swap、`cxx14::exchange`、`make_integer_sequence<int,3>::type`/`make_index_sequence<3>::type`/`index_sequence_for<typelist<...>>::type`/`seq_at` 取值、`piecewise_construct` tag。
- 新增负向 2 条（均 `NEG-STD: c++14`、恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`）：
  - `tests/negative/utility/neg_utility_not_overaligned.cpp`（28 行，B2）：`static_assert(alignof(cxx14::pair<int, int>) > alignof(aligned_probe_32), ...)` 第 27 行；`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`；g++ `static assertion failed: pair<int,int> must not be over-aligned: natural element alignment only`（`:27:46`）、clang++ `static assertion failed due to requirement 'alignof(cxx14::pair<int, int>) > alignof(aligned_probe_32)': ...`（`:27:15`）。
  - `tests/negative/utility/neg_utility_thread_local_no_default_ctor.cpp`（29 行，B3/K1）：`thread_local cxx14::pair<no_default_element, int> value;` 第 27 行；`NEG-EXPECT: no matching function for call|no matching constructor|no default constructor|use of deleted function`；g++ `include/cxx14/detail/container/pair.hpp:575:37: error: no matching function for call to ‘no_default_element::no_default_element()’`（`required from here` 用例 `:27:53`）、clang++ `.../pair.hpp:575:37: error: no matching constructor for initialization of 'no_default_element'`（实例化请求 `:27:53`）→ 错误在库头 `include/`，runner 判定同源 PASS。
- 既有测试：`tests/cxx14/utility/` 4 TU（16 TEST）、`tests/unit/utility/` 12 TU（68 TEST）、既有 18 条负向未改；合计 `tests/cxx14/utility/` 5 TU / 21 TEST，负向 20 条。

## 5. B 类边界与 C 类

- **B1（标准属性零消费，B）**：utility 的 `pair`/序列/trait 载体不消费也不新增 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；属性属实现/标注层，非可观察语义；若未来公开面新增属性，TEST 5 的 `-Werror` 哨兵与探针的 strict 诊断可暴露。证据：2.1(1)(3)、新 TU TEST 5、契约 §1.4 B1。
- **B2（`pair` 自然对齐 + C++14 over-aligned 堆分配，B）**：`pair` 仅两数据成员、无基类/vptr/对齐指示符，自然对齐 = max(元素对齐) 且与宿主 `std::pair` 对拍；`alignas`/`aligned_storage`/普通 `operator new`（自然对齐）满足；C++14 无 aligned-new，over-aligned 元素 `pair` 的堆 `new` 不保证对齐（GCC 6.4 无 `operator new(size_t, align_val_t)`，不伪造）。证据：2.1(2)(4)、新 TU TEST 1–3、负向 #19、契约 §1.4 B2。
- **B3（TLS 公开 API 缺口 + `thread_local pair` 元素默认构造，B）**：本模块不新增公开 TLS API；头文件无内部 TLS 载体（`piecewise_construct` 为命名空间级 `static const`，`utility.hpp:73`）；C++11+ 用户可自建 `thread_local cxx14::pair`，各线程独立；C++98 无 `thread_local`/`__thread` 不提供；`thread_local` 不豁免 pair 元素默认构造要求（K1：C++98 档默认构造无条件声明，C++14 档也仅在实例化时暴露元素约束；负向 #20 锁定）。证据：2.1(5)、新 TU TEST 4、负向 #20、契约 §1.4 B3。
- **C 类**：C1 `piecewise_construct_t`（`pair.hpp` 内部 `piecewise_construct` 载体，C 类现有约束）沿用；不新增 C 类。
- **D 类**：#40 `cxx14::rel_ops` 显式不提供（负向 `rel_ops_not_provided.cpp` 固定）沿用。
- **K1**：默认构造的元素约束差异（C++98 档无条件声明）沿用，B3 负向按 C++14 档元素约束实测。

## 6. P1/P2 与文档交接

- **P1 = 0**：无既有可观察缺陷；over-aligned 堆 new（C++14 无 aligned-new）与 C++98 TLS 为语言/平台边界（B2/B3），不以宏/近似伪造。
- **P2-1（已做）**：新增 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 `CONTRACT:` 标记）与 2 条 C++14 负向（§4）；两编译器严格档与负向 runner 真实通过（§7）。
- **P2-2（已做）**：`docs/test-contract/utility.md` 同步：§0 测试目录/契约维护/完成状态/计数（cxx14 5 TU / 21 TEST、负向 20 条、新增 B1–B3）；§1.4 新增 B1–B3 表（紧邻 §2 前）；§3 负向清单 18→20 条（#19/#20 + `NEG-STD: c++14` 说明）与命令行更新；§8 清单更新 gtest/负向/ctest 计数并追加 1.1.8 条目；文末新增 §13 1.1.8 章节（§13.1–§13.6，路径/结果均为本次实测 `/tmp/cxx14-118b-worker8/`）。新建 `docs/验证/1.1.8/utility.md`（本报告）。
- **交接**：`cxx14.md` 中 utility 相关计数（cxx14 5 TU / 21 TEST、负向 20 条）由 umbrella-version 任务统一同步；本任务未改 `cxx14.md`、根文档、README、`docs/验证/1.1.8/` 其它模块报告。
- **未执行声明**：GCC 6.4 实机、MSVC/其它平台矩阵、`-m32`、全量 3 机 ctest、覆盖率门禁（本轮未改实现，沿用 1.1.6 口径）、ASan/UBSan 矩阵未执行；全量构建/集成 ctest 由 lead/集成统一执行。

## 7. 验证与证据

环境：g++ 15.2.0、clang++ 22.1.2（`Linux 7.0.0-31-generic`）；独立路径 `/tmp/cxx14-118b-worker8/`；`libgtest.a`/`libgtest_main.a` 在 `/tmp/cxx14-118b-worker8/gtest/` 自建（`third_party/googletest/src` 源码 g++ `-std=c++98 -O2` 编译）；独立构建目录 `/tmp/cxx14-118b-worker8/build`；未使用共享 `build-1.1.6-lead`。

| 命令 / 项 | 结果 |
|---|---|
| `bash /tmp/cxx14-118b-worker8/run_utility.sh g++ gcc`（cxx14 5 TU 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` + unit 12 目标严格档 `-std=c++98 ...`） | **SUMMARY gcc total_tests=89 failed_targets=0**：attr_align_tls 5、constexpr 4、noexcept 6、trait_parity 1、virtual_final 5、const_volatile_mutable 7、conversion_safety 6、exchange 7、get 6、index_sequence_large 3、index_sequence 6、make_pair 2、pair_tag 5、pair 7、ref_value 6、special_members 6、utility_noexcept 7；0 告警（无 WARN-STDERR） |
| `bash /tmp/cxx14-118b-worker8/run_utility.sh clang++ clang` | **SUMMARY clang total_tests=89 failed_targets=0**：同 17 目标同 TEST 数；0 告警 |
| `python3 tools/run_negative_tests.py --repo . --module utility --cxx g++` | **20 项，FAIL 0**（18 既有 + 2 新 1.1.8 全部 PASS） |
| `python3 tools/run_negative_tests.py --repo . --module utility --cxx clang++` | **20 项，FAIL 0** |
| 新负向独立诊断核对（`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -c`） | 4/4 rc=1，错误命中 `NEG-EXPECT` 且落在 `NEG-LINE` 行（not_overaligned 第 27 行 `static assertion failed`；tls_no_default_ctor 第 27 行 `no matching function for call`/`no matching constructor`，库头 `pair.hpp:575`） |
| `python3 tools/check_contract_refs.py --repo . --module utility` | **5 项，FAIL 0**（契约文件 1 个；A/B 接口契约行 39 条；B 边界行 3 条；契约标记 175 个 / 19 个文件） |
| `python3 tools/test_purity.py --repo . --module utility --gate` | **16 项，FAIL 0**（R1–R16 规则计数全 0；扫描含新 TU 与 2 负向） |
| `cmake -S . -B /tmp/cxx14-118b-worker8/build -G Ninja -DCMAKE_BUILD_TYPE=Release`（重配置） | configure rc=0（version 1.1.7 事实源；注册 104 个 C++14 标准模式 TU；单元 273/集成 17/回归 41） |
| `ninja -j4` 21 个 utility 目标（5 cxx14 + 12 unit + 3 regression + 1 integration） | **BUILD_RC=0、0 warning/error**；构建 FLAGS `-O3 -DNDEBUG -std=c++98 -Wall -Wextra -pedantic` |
| `ctest --test-dir /tmp/cxx14-118b-worker8/build -R utility --output-on-failure` | **21/21 Passed**（`100% tests passed, 0 tests failed out of 21`；标签 `cxx14_module_utility`/`cxx14_public`/`cxx14_std14`/`cxx14_regression`） |
| 探针：对齐/over-aligned new（`probe_align_new.cpp`，两编译器） | 见 §2.1(4)：clang++ 严格档 rc=0；g++ 严格档 rc=1（仅 over-aligned 堆 new，`[-Werror=aligned-new=]`）；g++ 非 `-Werror` rc=0 告警；栈/静态/`aligned_storage` 对齐满足 |
| 探针：标准属性哨兵/`noreturn`（`probe_deprecated_diag.cpp`、`probe_noreturn_diag.cpp`，两编译器） | 4/4 rc=1，诊断见 §2.1(3) |
| 探针：TLS（`probe_tls.cpp` 两编译器 C++14 `-pthread`；`probe_tls98*.cpp` 两编译器 C++98） | C++14 2/2 rc=0，`PROBE tls main=3,4 worker_diff=1 worker=3,4 main_after=3,4`；C++98 4/4 rc=1，诊断见 §2.1(5) |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（1333 条 cxx14 include，允许 21 头，0 条细粒度/detail include，0 detail 测试目录） |
| `python3 tools/check_license_headers.py --repo .` | **bad=0**（total=1043 derived=68 self=975） |
| `python3 tools/layer_guard.py --repo .` | **PASS**（头文件 161、include 边 647、违规 0、悬空 0） |
| `python3 tools/platform_guard.py --repo .` | **10 项，FAIL 0**（3 条建议为既有平台头复合条件，非本模块） |
| `git diff --check`；`git diff --stat -- include/cxx14/utility include/cxx14/detail/container/pair.hpp` | diff --check rc=0；库实现头 diff 为空（0 改动） |
| `git status --porcelain -- <写域>` | `M docs/test-contract/utility.md`；`??` 1 cxx14 TU + 2 负向 + `docs/验证/1.1.8/utility.md`（本报告） |

> **未执行声明**：三机严格验证（centos6/win11/macos）未执行，由 lead 在打 tag 前统一执行；全量 `ctest` 未执行（仅运行 utility 相关 21 项，全量留给 lead 集成）；`coverage_report.py --module utility --gate` 未运行（本轮未改实现）；GCC 6.4 未实机运行（仅 `third_party/gcc-6.4/` 源码对照）；MSVC / macOS / Windows / `-m32` 未实机；以上结果均为本次在 `/tmp/cxx14-118b-worker8/` 实际执行。

## 8. 跨模块风险交接

1. **写域**：仅新增/修改 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`、`tests/negative/utility/neg_utility_not_overaligned.cpp`、`tests/negative/utility/neg_utility_thread_local_no_default_ctor.cpp`、`docs/test-contract/utility.md`、`docs/验证/1.1.8/utility.md`；库实现头（含 `pair.hpp`）0 改动；无共享平台/根文档/CMake/tools/version 改动；未 commit/未切分支/未建 worktree。
2. **与 container 的写域**：`pair` 实体在 `include/cxx14/detail/container/pair.hpp`（1.1.6 起 utility 公开语义；范围 §5 列 utility 拥有 pair 语义）；本轮 0 改动，无冲突；若后续改 `pair` 成员/对齐/异常规格，需同步本契约 B2 与 `neg_utility_not_overaligned.cpp`。
3. **与 move 的接口**：`cxx14::exchange` 载体在 `include/cxx14/detail/move/`，本轮只在 B1 测试调用公开 `cxx14::exchange` 验证，不改 move 写域；move 模块 1.1.8（task-198）另有审查。
4. **与 tuple 的互操作**：`pair` 与 `tuple` 的 tag 构造/`tuple_size` 对拍在既有 1.1.7 用例与 B1 测试中只读调用，未改 tuple 写域。
5. **文档交接**：`cxx14.md` 模块计数（cxx14 5 TU / 21 TEST、负向 20 条）由 umbrella-version 任务统一同步；`docs/验证/1.1.8/` 索引/README 若由 lead 统一生成，可直接引用本报告。
6. **残余风险**：（a）C++14 无 aligned-new，over-aligned 元素 `pair` 的堆分配不保证对齐（B2 已登记 + 负向/探针固定）；（b）`thread_local` 仅 C++11+ 可用，C++98 档不提供（B3）；（c）TLS 不豁免元素默认构造（K1）为 C++98 能力限制；（d）GCC 6.4/MSVC/三机矩阵未实机；（e）`pair.hpp` 两处既有 SFINAE 条件编译（`:205`/`:396`）属 1.1.3 载体，非 1.1.8 引入，未改。

## 9. 结论

- **P0 = 0**：utility 公开头 2 个 + `pair` 实体无标准属性消费、无对齐指示符/over-aligned 承诺、无 TLS 公开 API/内部载体，库实现 0 改动。
- **P1 = 0**：无既有可观察缺陷。
- **P2 = 2（已做）**：新增 `tests/cxx14/utility/utility_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 CONTRACT 标记）+ 2 条 `NEG-STD: c++14` 负向；契约 §0/§1.4/§3/§8/§13 与本报告同步。
- **B 类**：新增 B1–B3（登记于 `docs/test-contract/utility.md` §1.4），均有正/负向或探针证据；**C 类 1 项、D 类 1 项** 沿用；1.1.6/1.1.7 结论不回退。
- **验证**：两编译器严格档 17 目标 / 89 TEST PASS、0 告警；负向 20/20 PASS；contract 5/5（A/B 39、B 边界 3、标记 175/19 文件）；purity 16/16；独立 Ninja 构建 0 告警、`ctest -R utility` 21/21 PASS；includes/license/layer/platform/diff-check 均 PASS；未 commit、未越界。
- **遗留/未执行**：GCC 6.4 实机、MSVC/三机矩阵、`-m32`、全量 ctest、覆盖率门禁、ASan/UBSan 未执行（见 §6/§7 未执行声明）；`cxx14.md` 计数交接 umbrella-version；无阻塞项。
