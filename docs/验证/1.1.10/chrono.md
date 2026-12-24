# chrono 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.10（类型 / 成员 / 模板属性：公开类型属性、成员 typedef/常量、默认模板实参与偏特化、构造/转换 SFINAE 边界） |
| 模块 | chrono（公开头 2 个：`chrono.hpp` 1292 行、`ratio.hpp` 729 行；**库改动 0 行**；新增 C++14 正向 1 TU / 6 TEST、C++98 正向 1 主 TU / 5 TEST、`NEG-STD: c++14` 负向 2 条；契约 `docs/test-contract/chrono.md` 59→61 行；新增本报告；共享平台头只读未改） |
| 任务 | `task-245`（1.1.10 模块队列；owner `w118b-4`） |
| 分支 / 基线提交 | `ver1110/integration` @ `c64f4bf7`（工作树含其它 worker 未提交改动；本轮只改 chrono 写域；未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-24 |
| 结论 | **P0 = 0**；**P1 = 0**；**P2 = 3**（①新增正测 2 目标 + 负向 2 条；②契约 §0/#61/#62/§3.1/§3.2/§6/§17 同步；③本报告）；**B 类新增 1 项**（§1.6 #61，B-1..B-3）；C/D 不新增（维持 C 9 / D 1） |
| 测试 | 新增 `tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp`（522 行 / 6 TEST / 173 处 `EXPECT_*` / 6 个 `// CONTRACT:` 标记）、`tests/unit/chrono/type_member_test.cpp`（203 行 / 5 TEST / 76 处 `EXPECT_*` / 5 个标记）；新增 `tests/negative/chrono/neg_chrono_duration_triviality_boundary.cpp`、`neg_chrono_duration_cv_rep_std_boundary.cpp`（`NEG-STD: c++14`，§3.2 #29/#30）；`tests/cxx14/chrono/` 7→8 个 TU / 30→36 TEST；`tests/unit/chrono/` 12+2→13+2 TU / 93→98 TEST；`tests/negative/chrono/` 28→30 条；契约 59→61 行（A 41 / B 10 / C 9 / D 1） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：严格档 C++14 矩阵 **6/6 PASS**（两编译器）；C++98 unit **5/5 PASS**（两编译器）；负向 **30/30 PASS**（两编译器）；类型属性探针 700 项（g++ 30 失配 / clang++ 33 失配，全部落入 #61 边界）；扩展探针 50/50 一致；cv/SFINAE 探针记录于 §2；`-m32` 探针 156 项 0 失配（g++ / clang++）；独立 Ninja 构建 + `ctest -R chrono` **23/23 PASS**；`test_purity` 16/16 PASS；`check_contract_refs` 5/5 PASS（51 A/B 行、113 标记/15 文件）；`check_test_includes` PASS；`check_license_headers` bad=0；`platform_guard` 10 项 FAIL 0；`layer_guard` PASS；`git diff --check` rc=0 |
| 文件清单 | 新增：`tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp`、`tests/unit/chrono/type_member_test.cpp`、`tests/negative/chrono/neg_chrono_duration_triviality_boundary.cpp`、`tests/negative/chrono/neg_chrono_duration_cv_rep_std_boundary.cpp`、本报告；修改：`docs/test-contract/chrono.md`；**未改** `include/cxx14/chrono/**`、`include/cxx14/detail/**`（含 `detail/platform/**`）、`tests/CMakeLists.txt`、其它模块写域、`docs/test-contract/cxx14.md`、根文档、tools、version |
| 独立验证目录 | `/home/wpx/桌面/tmp/cxx14-1110b4/`（`probe_chrono_110.cpp`、`probe_chrono_extra110.cpp`、`probe_cv_sfinae.cpp`、`probe_chrono_attr.cpp`、`probe_m32_chrono.cpp` 等探针；自建 `libgtest*.a`；`build/` 独立 CMake/Ninja 构建目录，`build/build_chrono.sh` 为 23 个 chrono 目标清单；未使用其它 worker 构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 公开头零改动；1.1.10 类型/成员/模板属性审计未发现与 C++14 标准强制可观察面或 GCC 6.4 基准不符的缺陷；与宿主 std 的 3 类差异均为已登记（#11）或本轮新登记（B-1/B-2）边界，不改变公开 API/语义 |
| **P1 / P1-B** | **0** | 无新增 P1 缺陷；新增 B 边界 1 行（§1.6 #61，B-1..B-3 三条子边界，见 §5） |
| **P2** | **3** | ①新增正测 2 目标（cxx14 1 TU/6 TEST + unit 1 主 TU/5 TEST）与负向 2 条（#29/#30）；②契约 §0/§1.6/#61/#62/§3.1/§3.2/§6/§17 同步；③本报告 |
| **B 类边界** | 1 项新增（#61，B-1..B-3） | B-1：cv 限定 rep 的 `duration` 可默认构造（扩展，宿主 std 收紧）；B-2：时钟与 `ratio*` 类非聚合（继承基类；C++14 无 `is_aggregate` 可观察面，仅内置探针）；B-3：`duration` 默认构造用户提供 → 非平凡/非 nothrow（沿用 #11） |
| **C 类（明确不提供）** | 0 项新增 | 维持 9 行（#45–#50、#52–#54）；本轮无新增 |
| **D 类** | 不变 | 1 行（#55）；本轮无新增 |

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §7（1.1.10 专章：类型/成员/模板属性、审计内容、P 级定义与共享基建约束）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/chrono.md`（1.1.9 基线 59 行）。
- **C++14 参照基准**：`third_party/gcc-6.4/`（`include/c++/6/chrono`、`include/c++/6/ratio` 与 `bits/`）为唯一实现定义基准；宿主 `::std`（libstdc++ 15.2 / clang++ 配合 libstdc++ 头，`-std=c++14`）仅作 C++14 标准强制可观察语义补充。实现定义项（聚合性、大小/对齐、`is_steady` 别名等）锁 GCC 6.4。
- **写域**：`include/cxx14/chrono/**`、`tests/{cxx14,unit,negative}/chrono/**`、`docs/test-contract/chrono.md`、`docs/验证/1.1.10/chrono.md`；共享平台头 `include/cxx14/detail/platform/**` **只读未改**，未新增平台宏、未改其它模块写域/根文件/CMake/tools。
- **P 级定义（§7.3）**：P0 = 公开类型的 C++14 强制可观察属性错误（trivial / standard-layout / aggregate / literal 判定与标准/GCC 6.4 不符）；P1/B = C++98/兼容实现下无法精确表达的类型/成员/模板属性（实现定义项、`= default` 平凡性、别名 vs 类模板等）；P2 = 测试/契约/报告缺口。
- **铁面约束**：测试不按平台/编译器/标准宏分支、无 `#if` 条件编译、无 detail include（R14）、`std::` oracle 仅在 `tests/cxx14/` 使用（R10–R12）、每 TEST 有断言（R6）、每负向恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`（R7）；负向文件头 `NEG-STD: c++14`。
- **1.1.6–1.1.9 既有结论不重开**：B #11（`duration` 默认构造用户提供）、B-1（尾随标签模拟 C++14 函数模板默认实参）、`ratio_*` 类模板等价用法（1.0.5 登记）、#57–#60（1.1.8 属性/对齐/TLS）保持不变；本报告只复核其在 1.1.10 口径下的可见性并补矩阵证据。

## 2. 审计：类型 / 成员 / 模板属性与 C++14 规范对照

### 2.1 方法与原始证据（全部本机真实执行）

- **静态面扫描**（`include/cxx14/chrono/chrono.hpp` 1292 行、`ratio.hpp` 729 行）：
  - 公开头零改动（`git diff -- include/cxx14/chrono` 为空）。
  - 无 `extern template`、无变量模板（`_v`）、无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`、无 `thread_local` 变量、无 `alignas`/`operator new`；`inline` 仅 2 处类内/头内自由函数定义（`now()`/`to_time_t` 等，1.1.9 已审）；`::operator new`/`dynamic_cast`/`typeid` 0 处。
  - `duration` 默认构造 `CXX14_DETAIL_CONSTEXPR duration() : __r() { }`（`chrono.hpp:422`）；`time_point` 默认构造 `CXX14_DETAIL_CONSTEXPR time_point() : __d(duration::zero())`（`:725`）；`__clock_steady_flag<_IsSteady>` 内部基类（`:880-886`）；`system_clock : __clock_steady_flag<false>`（`:893`）、`steady_clock : __clock_steady_flag<true>`（`:940`）、`high_resolution_clock` 为 `system_clock` 别名（`:962`）。
  - `ratio` 为类模板（`ratio.hpp:396`）；`ratio_multiply/add/subtract/divide` 为类模板（`:454/651/…`）继承 `__ratio_*`；`ratio_equal/not_equal/less/less_equal/greater/greater_equal` 为类模板（`:486/528/534/…`）继承 `integral_constant<bool, …>`（1.0.5 既有 B 登记，`::type/::num/::den` 等价用法保留）。
- **GCC 6.4 基准要点**（源码对照，未实机运行 GCC 6.4）：`duration` `constexpr duration() = default;`（`chrono:252`）、`~duration() = default;`（`:273`）；`time_point` 用户提供 `constexpr time_point() : __d(duration::zero())`（`:553`）；`struct system_clock`（`:717`）、`struct steady_clock`（`:756`）、`using high_resolution_clock = system_clock;`（`:777`）；`ratio_multiply/divide/add/subtract` 为别名模板（`ratio:313/336/489/510`）；`struct ratio`（`ratio:263`）。
- **探针**（外部程序，不进入 `tests/`）：
  - `probe_chrono_110.cpp`：cxx14 vs 宿主 std，700 项检查（31 类型 × 21 项：17 项标准类型属性 + `sizeof`/`alignof` + 成员类型/默认实参/构造转换边界 + 内置 `__is_aggregate`），g++ 15.2 `-std=c++14` `checks=700 mismatches=30`，clang++ 22.1 `checks=700 mismatches=33`。
  - `probe_chrono_extra110.cpp`：默认模板实参、ratio 归一化/四则、成员 typedef、`is_steady`、`common_type`、convertible/constructible、`sizeof`/`alignof` 共 50 项：两编译器 `checks=50 mismatches=0`。
  - `probe_cv_sfinae.cpp`：cv-rep duration 与 `common_type` SFINAE 边界（见 §2.3）。
  - `probe_chrono_attr.cpp`：808 项属性检查，22 项失配 = 18 项 duration 平凡性/nothew + 4 项时钟/ratio 聚合性（两编译器），与 `probe_chrono_110` 归因一致。
  - `probe_m32_chrono.cpp`：`-m32` 下 156 项（16 类型 × 8 trait + `sizeof`/`alignof` + `is_steady` + rep 宽度 + 默认 duration）：g++/clang++ 均 `checks=156 mismatches=0`（确认 i386 ABI 下 `long`/`long long` 宽度变化不引起属性失配）。
- **失配归因（g++ 30 项）**：① 9 个 duration 族类型（`duration<int>`、`duration<long long>`、`duration<double>`、`seconds`、`milliseconds`、`nanoseconds`、`duration<volatile int>`、`const duration<int>`、`const seconds`）× 3 trait（`is_trivial` / `is_trivially_default_constructible` / `is_nothrow_default_constructible`，cxx14=0、std=1）= 27 项；② 3 个 cv-rep 类型（`duration<const int>`、`duration<const volatile int>`、`duration<const double>`）× `is_default_constructible`（cxx14=1、std=0）= 3 项；合计 30。clang++ 33 项 = 30 项 + 3 项宿主 std 侧 `is_trivial` 差异（`duration<const int>`/`duration<const volatile int>`/`duration<const double>`，clang 下宿主 std 判 true、g++ 下判 false），cxx14 值在两编译器完全一致（均 0）。
- **聚合性观察（仅内置探针，标准 C++14 无 `is_aggregate`）**：g++ 15.2 `-std=c++14` 下宿主 `std::system_clock`/`steady_clock`/`high_resolution_clock`、`std::ratio_add` 等 `__is_aggregate` 为 true；本库对应类型因继承 `__clock_steady_flag` / `integral_constant` / `__ratio_*` 为 false（`probe_agg_check.cpp` 记录）；`duration<int>`、`time_point` 两者皆 false。C++14 标准强制可观察属性（trivial/standard-layout/literal/empty/sizeof/alignof）对拍一致，故归 B 边界（B-2）。

### 2.2 类型属性矩阵（正测 `PublicTypeAttributeMatrix`）

- 32 个公开类型 × 17 项 trait（16 项公共 + `is_default_constructible`）+ 3 个 cv-rep `duration` 只对拍 16 项公共 trait = **592 项运行时 EXPECT 对拍**；cxx14 与宿主 std 逐项一致（除 #61 三类，已移出公共矩阵并在边界 TEST 显式锁定）。
- 类型覆盖：`duration<int/long long/double>`、`seconds`/`milliseconds`/`nanoseconds`、`duration<volatile int>`、`const duration<int>`、`const seconds`、`time_point<system_clock>`、`time_point<steady_clock, milliseconds>`、`time_point<test_clock>`（本地测试夹具）、`system_clock`/`steady_clock`/`high_resolution_clock`、`duration_values<int/double>`、`treat_as_floating_point<int/double>`、`ratio<1,1000>`/`ratio<2,4>`/`ratio<1>`、`ratio_add/subtract/multiply/divide`、`ratio_equal/less/greater/less_equal/greater_equal/not_equal`。
- 对拍项：`is_empty`、`is_trivially_copyable`、`is_trivially_copy_constructible`、`is_trivially_move_constructible`、`is_trivially_destructible`、`is_standard_layout`、`is_polymorphic`、`is_abstract`、`has_virtual_destructor`、`is_copy_constructible`、`is_move_constructible`、`is_nothrow_copy_constructible`、`is_nothrow_destructible`、`is_destructible`、`is_signed`、`is_unsigned`、`is_default_constructible`。
- 零 static_assert 失败 = 矩阵测试中 ctors/dtor 可访问性、`duration` 默认构造约束等在编译期自证；运行期 6/6 TEST 通过（两编译器）。

### 2.3 边界与差异对照（`DurationDefaultCtorTrivialityBoundary` / `CvRepConstructibilityBoundary` / `ClockAndRatioLayoutBoundary`）

- **B-3（沿用 #11）**：`duration` 默认构造为用户提供 → `is_trivial` / `is_trivially_default_constructible` / `is_nothrow_default_constructible` 均为 false；GCC 6.4 `constexpr duration() = default;` 与宿主 std C++14 为 true。`copy` 构造/`dtor` 平凡性仍为 true（`is_trivially_copyable` 对拍一致）。与既有 `special_members_test.cpp`、`noexcept_parity_test.cpp` 及 1.1.8/1.1.9 结论一致。
- **B-1**：`duration<const int>` / `duration<const volatile int>` / `duration<const double>` 于本库 `is_default_constructible` 为 true（rep 仅作成员/算术，未加 cv 约束；GCC 6.4 语义同），宿主 std 为 false；`duration<volatile int>` 两者皆 true。`is_trivial` 等其余属性对拍一致（clang 宿主 std 对其 `is_trivial` 另有差异，属宿主编译器差异，记录不改写）。
- **B-2**：`system_clock`/`steady_clock`/`high_resolution_clock` 继承 `__clock_steady_flag<false/true>`，`ratio_add/subtract/multiply/divide` 继承 `__ratio_*`，`ratio_equal/not_equal/less/…` 继承 `integral_constant`，故非聚合（GCC 6.4 C++14 为聚合）。C++14 标准无 `is_aggregate` trait（C++17 才有；本库不提供，C 类既有口径），无标准可观察面；布局/大小/对齐/trivial/standard-layout/literal/empty 等与 GCC 6.4 及宿主 std 对拍一致。
- **cv-rep 与 SFINAE 探针**（`probe_cv_sfinae.cpp`）：记录 `dur<const int>`/`dur<volatile int>`/`dur<const volatile int>`/`dur<const double>` 的 `is_default_constructible` 与 `is_trivial` 差异（归因 B-1/B-3）；`std::common_type<tp1,tp2>` 跨时钟不完整（`size=0` hack 探针）与 C++14 自身 SFINAE 边界一致；本库 `common_type` 跨时钟不形成类型（既有 #44/#54 边界），标准强制面一致。
- **成员/默认实参/SFINAE**（`DefaultTemplateArgumentsAndMemberTypes`、`SfinaeAndConversionBoundaries`）：默认模板实参 `duration<Rep, ratio<1>>`、`time_point<Clock, typename Clock::duration>`、时钟 `time_point` 默认 duration、`ratio_add` 等四则类型；成员 typedef（`rep`/`period`/`duration`/`duration_type`/`clock`/`type`）与静态成员（`num`/`den` 为 `intmax_t`、`is_steady` 为 `const bool`、`duration_values`/`treat_as_floating_point` 派生关系）；构造/转换/赋值 `is_constructible`/`is_convertible` 边界（非等价 rep、不同 period、跨时钟 time_point、`duration_cast` 显式目标）均与 GCC 6.4/宿主 std 一致；`duration_cast`/`time_point_cast` 与自由运算符的命名空间可见性沿用 1.1.9 结论。

## 3. P0 判定与修复

- **P0 = 0，无需修复**。逐项核对 §2 矩阵：所有 cxx14 与宿主 std 的失配均可映射到 ① 已有 B 边界 #11（duration 默认构造用户提供）；② 本轮新登记 B-1（cv-rep 可默认构造，GCC 6.4 语义同本库）；③ 本轮新登记 B-2（时钟/`ratio*` 非聚合，仅内置探针可观察，C++14 标准无强制 trait）；无一项属于「C++14 强制可观察属性与标准/GCC 6.4 不符」。
- **库文件 0 改动**：`include/cxx14/chrono/chrono.hpp`、`include/cxx14/chrono/ratio.hpp`、`include/cxx14/detail/platform/**` 均未触碰；`git diff --stat -- include/cxx14` 为空。
- 不把宿主 std 的实现差异当标准缺陷：clang++ 下宿主 std 对 cv-rep duration 的 `is_trivial` 判 true（g++ 判 false）属宿主实现差异，本库两编译器 cxx14 值一致（0），不据此改实现。

## 4. 新增测试

| 文件 | 规模 | TEST | 说明 |
|---|---|---|---|
| `tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp` | 522 行 / 173 处 `EXPECT_*` | 6 | `PublicTypeAttributeMatrix`（592 项对拍）、`DurationDefaultCtorTrivialityBoundary`、`CvRepConstructibilityBoundary`、`ClockAndRatioLayoutBoundary`、`DefaultTemplateArgumentsAndMemberTypes`、`SfinaeAndConversionBoundaries`；只 include 公开聚合头 `<cxx14/chrono/chrono.hpp>` 与 `<cxx14/type_traits/type_traits.hpp>`，`std::` 仅作 C++14 对拍 oracle |
| `tests/unit/chrono/type_member_test.cpp` | 203 行 / 76 处 `EXPECT_*` | 5 | C++98 严格档：`DefaultTemplateArguments`、`RatioMembersAndArithmetic`、`DurationTimePointMembers`、`ClockMembersAndSteadyConstants`、`HelperTraitsAndLayout`；只 include `<cxx14/chrono/chrono.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、gtest，不依赖 `decltype`/`long long`/`std::is_base_of` |
| `tests/negative/chrono/neg_chrono_duration_triviality_boundary.cpp` | 20 行 | — | §3.2 #29，`NEG-STD: c++14`、`NEG-EXPECT: static assertion failed\|static_assert failed\|static_assertion<false>`、`NEG-LINE` 单处行尾；tripwire：`duration` 若平凡化则编译通过而 FAIL |
| `tests/negative/chrono/neg_chrono_duration_cv_rep_std_boundary.cpp` | 21 行 | — | §3.2 #30，同上；tripwire：`duration<const int>` 若收紧为不可默认构造（std 语义）则编译通过而 FAIL |

- CONTRACT 标记：`chrono:61` 3 处（cxx14 边界 TEST）、`chrono:62` 8 处（cxx14 矩阵 3 处 + unit 成员 5 处），共 11 处，全部指向 §1.6 真实 A/B 行。
- 合计：cxx14 新增 1 TU / 6 TEST（7→8 TU / 30→36 TEST）；unit 新增 1 主 TU / 5 TEST（12+2→13+2 TU / 93→98 TEST）；负向 28→30 条。

## 5. B 类边界登记（#61，B-1..B-3；C/D 不新增，维持 C 9 / D 1）

| 编号 | 类别 | 边界 | 处置/证据 |
|---|---|---|---|
| B-1 | B（#61） | cv 限定 rep 的 `duration`（`const int` / `const volatile int` / `const double`）在本库 `is_default_constructible` 为 true，宿主 std 为 false（GCC 6.4 语义同本库：rep 仅作成员/算术，未对构造加 cv 约束） | 正测 `CvRepConstructibilityBoundary` 锁定当前行为；负向 #30 作反向 tripwire |
| B-2 | B（#61） | 时钟与 `ratio*` 类因继承 `__clock_steady_flag` / `integral_constant` / `__ratio_*` 基类而非聚合（GCC 6.4 C++14 为聚合）；C++14 无 `is_aggregate` 标准 trait，仅内置 `__is_aggregate` 探针可观察，不影响标准强制属性 | 正测 `ClockAndRatioLayoutBoundary` 锁定布局/属性对拍；探针值记录于 §2.1；不新增公开 API |
| B-3 | B（#61，沿用 #11） | `duration` 默认构造为用户提供 `duration() : __r()`（兼容 C++98 零初始化 rep）→ `is_trivial` / `is_trivially_default_constructible` / `is_nothrow_default_constructible` 为 false，GCC 6.4/宿主 std C++14 为 true | 正测 `DurationDefaultCtorTrivialityBoundary`，与既有 `special_members_test.cpp` / `noexcept_parity_test.cpp` 一致；负向 #29 作 tripwire |

- C 类：无新增（`is_aggregate` 不提供属 C++17 范围，C++14 参照无此 trait，沿用既有 C 类口径记录于 §3.2/§1.6，不另立行）。
- D 类：无新增（#55 不变）。

## 6. P2 与文档交接

- **P2 完成项**：①新增正测 2 目标与负向 2 条（§4）；②`docs/test-contract/chrono.md` 同步：§0 计数与完成状态/契约维护/A-B-C-D 计数、§1.6 #61（B）/ #62（A）、§3.1 `type_member_test.cpp` 行、§3.2 #29/#30 与计数说明、§6 清单、§17 本节；③本报告。
- **共享文档交接（由 T1 task-257 / umbrella task-236 同步，本模块未改）**：
  - `docs/验证/1.1.10/README.md` 索引待加 chrono 行；本模块增量：cxx14 +1 TU/+6 TEST（8 TU/36 TEST）、unit +1 主 TU/+5 TEST（13+2 TU/98 TEST）、负向 +2（30 条）、契约 59→61 行（A41/B10/C9/D1）、B 新增 #61 一行、报告 1 份、无库改动。
  - `docs/test-contract/cxx14.md`：chrono 仅在伞头代表性导出行提及，本轮无共享行增量（计数以 chrono.md 为准）；若 T1 统计 cxx14 标准模式总数，需加 1 TU（`chrono_cxx14_type_attr_matrix_test.cpp`）。
  - 1.1.10 一页纸：P0=0、P1=0、P2=3、B 新增 1 行（#61）、库改动 0、新负向 2 条、契约 +2 行。
- 未改：`include/cxx14/**`（含平台头）、`tests/CMakeLists.txt`（自动 GLOB 已纳入新 TU，实测 `ctest` 23 个目标含新 2 个）、`docs/test-contract/chrono.md` 以外契约、根文件、tools、`docs/验证/1.1.9/**`。

## 7. 验证命令与结果（真实执行，2026-12-24；工作目录 `/home/wpx/桌面/tmp/cxx14-111-base`，除注明外）

| 项 | 命令 | 结果 |
|---|---|---|
| 探针 700 项（g++ 15.2） | `g++ -std=c++14 -O2 -w -Iinclude probe_chrono_110.cpp -o pc110_g++ && ./pc110_g++` | `checks=700 mismatches=30`（全部落入 §2.1 归因：27 平凡性/nothew + 3 cv-rep 默认可构造） |
| 探针 700 项（clang++ 22.1） | 同上换 `clang++` | `checks=700 mismatches=33`（30 + 3 宿主 std cv-rep `is_trivial` 差异；cxx14 值一致） |
| 扩展探针 50 项（两编译器） | `g++/clang++ -std=c++14 -O2 -w -Iinclude probe_chrono_extra110.cpp` | 均 `checks=50 mismatches=0` |
| cv/SFINAE 探针（两编译器） | `g++/clang++ -std=c++14 -O2 -w -Iinclude probe_cv_sfinae.cpp` | g++ 4 失配 / clang++ 5 失配（均为 #61 归因）；`std::common_type<tp1,tp2>` 不完整记录在案 |
| `-m32` 探针（两编译器） | `g++/clang++ -m32 -std=c++14 -O2 -Iinclude probe_m32_chrono.cpp` | 均 `checks=156 mismatches=0` |
| C++14 矩阵严格档（g++ 15.2.0） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp $B/gtest-all.o $B/gtest_main.o -o tattr_gxx && ./tattr_gxx` | 0 告警；**6/6 PASS** |
| C++14 矩阵严格档（clang++ 22.1.2） | 同上换 `clang++` | 0 告警；**6/6 PASS** |
| C++98 unit 严格档（g++ / clang++） | `g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include tests/unit/chrono/type_member_test.cpp $B/gtest-all.o $B/gtest_main.o` + 运行 | 0 告警；两编译器均 **5/5 PASS**（注：`-isystem` 隔离 gtest 1.8.1 自身在 C++98 `-pedantic-errors` 下的告警） |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module chrono --cxx g++` | **30/30 PASS**（FAIL 0，含新增 #29/#30） |
| 负向（clang++） | 同上 `--cxx clang++` | **30/30 PASS**（FAIL 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module chrono` | 5 项 PASS；A/B 接口契约行 51 条；契约标记 113 个 / 15 文件；幽灵标记 0 |
| 纯净度门禁 | `python3 tools/test_purity.py --repo . --module chrono --gate` | 16 项 0 FAIL（R1–R16 计数全 0）；扫描 gtest TU 21、辅助 TU 3、负向 30、helper 头 3，合计 57 文件 |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS：检查 1598 条 cxx14 include，0 条细粒度/detail include，0 个 detail 测试目录 |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1279 derived=68 self=1211 bad=0` |
| 平台/层守卫 | `python3 tools/platform_guard.py --repo . --gate`；`python3 tools/layer_guard.py --repo . --gate` | platform_guard 10 项 FAIL 0；layer_guard PASS（头文件 162，违规 0，悬空 0） |
| 空白检查 | `git diff --check` | rc=0 |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCXX14_ENABLE_INSTALL=OFF -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_INFRA_TESTS=OFF`；`ninja -j2 <23 个 chrono 目标>`；`ctest -R chrono --output-on-failure -j2` | 配置成功（注册 151 个 C++14 模式 TU；unit 290 / integration 17 / regression 41）；构建 47 步成功；**23/23 PASS**（13 unit + 2 integration + 8 cxx14；标签 `cxx14_module_chrono` 21、`cxx14_integration`/`cxx14_timing` 各 1），耗时 0.09 s |

### 未执行声明

- **未执行**：MSVC/Win32 实机、GCC 6.4 实机、GCC 4.4.7/5.4/9.5 实机、macOS/双编译器；全量库构建与其它模块 ctest；`-fno-exceptions`/`-fno-rtti` 组合；`coverage_report.py --module chrono --gate`（未做覆盖率构建）；三机 8 配置（按计划留待 tag 前）。
- 探针为外部临时程序（位于 `/home/wpx/桌面/tmp/cxx14-1110b4/`），不进入仓库 `tests/`；其数值记录仅作归因证据，门禁以仓库测试与 `tests/` 内命令为准。
- 上述未执行项不得视为已通过；本报告结论仅基于本机 g++ 15.2.0 / clang++ 22.1.2 实测。

## 8. 跨模块风险、遗留与未执行事项

- **跨模块观察（只读，不属本模块写域，报 lead / 对应 owner）**：
  1. 工作树含其它 worker（algorithm/concurrency/container/smart_ptr/iterator 等）未提交改动与本轮其它报告；`git status` 中 chrono 写域仅 `docs/test-contract/chrono.md`（改）+ 4 个新文件 + 本报告，其余未触碰。
  2. `docs/验证/1.1.10/README.md` 索引与 `docs/test-contract/cxx14.md` 共享计数由 T1/umbrella-version（task-257/task-236）维护，本轮未改；增量见 §6。
  3. 共享平台头 `include/cxx14/detail/platform/**`（`type_traits_language.hpp`/`type_traits_probe.hpp`/`traits.hpp` 等）只读引用，未改；`CXX14_TT_CXX11`/`CXX14_DETAIL_CONSTEXPR` 等宏沿用既有定义。
- **遗留/待跟进**：
  - GCC 6.4 实机未跑（仅源码对照 `chrono:252/553/717/756/777`、`ratio:263/313/336/489/510`）；GCC 4.x/5.x 经典集未实机。
  - MSVC `-std:c++14` 类型属性/聚合/`__is_trivial` 形态未实机（探针仅 g++/clang++）。
  - clang++ 宿主 std 对 cv-rep duration `is_trivial` 的判真差异属宿主实现，未纳入测试断言（矩阵已把 cv-rep 的 `is_trivial` 移出对拍；由 B-1/B-3 正测方向锁定本库值）。
  - B-2（聚合性）无标准 trait 可断言，仅内置探针记录；若未来引入 C++17 聚合 trait 需重开该边界。
  - `coverage_report.py --gate` 未跑；三机未跑。

## 9. 结论

- **P0 = 0**：公开头 0 改动；`chrono.hpp` / `ratio.hpp` 的类型/成员/模板属性在 C++14 标准强制可观察面与 GCC 6.4 基准一致；700 项外部探针与 592 项仓库矩阵对拍的差异全部落入已登记（#11）或新登记（B-1/B-2）边界。
- **P1 = 0**；**B 新增 1 行**（§1.6 #61，B-1..B-3）；C 9 / D 1 不变。
- **P2 = 3**：cxx14 正向 1 TU / 6 TEST + unit 正向 1 主 TU / 5 TEST + 负向 2 条（#29/#30）；契约 59→61 行（A 41 / B 10 / C 9 / D 1）、§17 同步；本报告。
- **测试与门禁**：严格档两编译器（C++14 6/6、C++98 5/5）、负向 30/30（两编译器）、`-m32` 探针 156/156（两编译器）、独立 ctest 23/23、`test_purity` 16/16、`check_contract_refs` 5/5（51 A/B 行、113 标记/15 文件）、`check_test_includes` PASS、license bad=0、platform_guard 10/10、layer_guard PASS、`git diff --check` rc=0。
- **未执行声明**：见 §7；MSVC/Win32、GCC 6.4、旧 GCC、macOS、全量构建、覆盖率与三机配置未实机，结论以本机实测为限。
