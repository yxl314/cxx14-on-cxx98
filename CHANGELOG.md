# Changelog

本文件记录 **cxx14_on_cxx98** 的所有重要变更。

- 格式基于 [Keep a Changelog 1.1.0](https://keepachangelog.com/zh-CN/1.1.0/)。
- 版本号遵循 [Semantic Versioning 2.0.0](https://semver.org/lang/zh-CN/) 的项目定制
  （MAJOR = 既有交付轮次、MINOR = 阶段性任务、PATCH = 阶段内小修），
  规则、tag 纪律与**兼容承诺边界**见 [`docs/VERSIONING.md`](docs/VERSIONING.md)。
- 版本号唯一事实源：`include/cxx14/version.hpp`（`CXX14_VERSION_*`）。
- 条目只写可由 git 历史/验证证据核实的事实；无日期的「待发布」条目统一放在
  `Unreleased` 段。

## [Unreleased]

### Fixed

- **C++11+ 消费方右值引用形态 trait 与 std 不一致**（range-v3 移植发现的 A8）：
  `remove_reference<T&&>`/`decay<T&&>` 仍返回 `T&&`、`is_reference<T&&>`=false、
  `is_lvalue_reference<T&&>`=true 误判、`is_function<T&&>`=true、`add_rvalue_reference<T>`
  返回 `T&` 等。现按 `#if __cplusplus >= 201103L` 守卫补 `T&&` 偏特化 / 正确
  `add_rvalue_reference`（含引用折叠与 abominable function 处理）；C++98 行为不变。
- **`is_nothrow_destructible`/`is_destructible` 对「非平凡但 noexcept/公有」析构误判
  false**（range-v3 移植发现的 A9）：GCC 无 `__is_nothrow_destructible` 内建时原实现
  退化为「仅平凡析构为真」。C++11+ 守卫下改用析构表达式 SFINAE 探针；C++98 行为不变。
- 回归测试：`tests/unit/type_traits/construct_test.cpp` 增加 C++11+ 守卫断言
  （右值引用形态矩阵、非平凡 noexcept 析构）。

- **C++11+ 消费方 `is_nothrow_move_constructible`/`is_nothrow_move_assignable` 误判
  move-only 类型**（range-v3 移植中发现的 A 类缺陷）：原实现按 C++98「移动即拷贝」
  委托拷贝 trait，导致 `cxx14::is_nothrow_move_constructible<std::unique_ptr<int>>`
  为 false（宿主 std 为 true），破坏 `noexcept` 传播链（如 range-v3
  `static_assert(noexcept(iter_move(it)))`）。现按 `#if __cplusplus >= 201103L` 守卫
  改用 `is_nothrow_constructible<T, T&&>` / `is_nothrow_assignable<T&, T&&>`；
  C++98 模式行为不变。
- 回归测试：`tests/unit/type_traits/construct_test.cpp` 增加 C++11+ 守卫断言
  （`std::unique_ptr` 移动 noexcept 为 true、拷贝为 false）。

## [8.3.1] - 2026-12-09

> **真实项目移植验证吸收轮**。依据 `example/port` 移植报告（cpp-sort 1.17.3 /
> moodycamel::ConcurrentQueue v1.0.5，24 个最小复现）逐条核验，吸收其中可无损
> 实施的 A 类缺陷与 C 类缺口，其余按 B/C 边界文档化（不改实现）。

### Fixed

- **A1（消费方言）`is_integral`/`is_unsigned` 等 trait 不覆盖 `char16_t/char32_t`**
  （真实消费方 cpp-sort 3 条断言失败）：`CXX14_LANG_VERSION >= 201103L` 守卫下补
  `is_integral_impl<char16_t/char32_t>`，`is_unsigned`/`is_signed`/`is_arithmetic`
  /`is_fundamental` 推导一致；C++98 交付基线不可见、行为逐字不变。
- **A2（消费方言）`begin/end/cbegin/cend/rbegin/rend/crbegin/crend` 不接受
  「仅成员 begin()」的 range**（cpp-sort 移植 22/125 TU 编译失败）：C++11+ 消费者
  模式下改用 trailing-return `decltype(成员调用)`（12 个重载，与 std
  `[iterator.range]` 一致）；C++98 分支保留嵌套 typedef 语义（B 边界，契约 row
  28/29/30 标注双模式）。
- **A3 伞头在 `-Wconversion` 下 3 条自身告警**：`hashtable_policy` 桶数计算显式
  double 精度路径（n ≤ 2^53 与 libstdc++ 逐位一致）、`shared_ptr_base` 引用计数
  显式 `_Atomic_word` 转换；`tools/umbrella_warning_check.py` 零容忍检查接入 CI。
- **A4 `atomic.hpp` load 包装在 GCC 14/15 `-O2` 的 `-Wstringop-overflow` 误报**：
  canary 最小复现（CQ `enqueue_bulk` 上下文；宿主 libstdc++ 同形态同告警）确认
  为 GCC 中端误报；仅 load 的 return 一行做局部 pragma（
  `CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 12000` 守卫），热路径/语义不变。
- **C2 透明比较器缺默认模板实参（契约违背）**：`docs/test-contract/functional.md`
  #2 已声明 `less<>` 语义，但 `cxx14::less<>`/`greater<>`/`equal_to<>`/
  `not_equal_to<>`/`less_equal<>`/`greater_equal<>` 均不可构造；6 个主模板补
  `= void` 默认实参（C++98 合法），补 `TransparentComparatorsEmptyTemplateArgument`
  回归用例。
- **测试资产 5 处（ASan/TSan 实测）**：`transform` 自追加 UB（heap-use-after-free）、
  `move_to_heap` 调用点未回收堆对象（LSan 泄漏）、`_M_destroy` 臂未先 dispose
  （LSan 泄漏）、spinlock 争用用例固定指令数窗口在 TSan 插桩下超 ctest 300s
  超时（改 200ms 墙钟窗口，任何插桩倍率有界）、lock 后端指针 CAS 竞争矩阵
  8 线程 × 20000 轮 × 6 操作在 TSan 运行时内部锁下 livelock（300s TIMEOUT；
  gdb 线程栈实证），降至 4 线程 × 1000 轮（仍覆盖 CAS 重试/失败路径）。

### Added

- **C++11/14 消费方言测试基础设施**：`tests/CMakeLists.txt` 真实 C++11 能力探测
  （`try_compile`，MSVC 用 `/std:c++14 /Zc:__cplusplus`）条件注册
  `tests/unit/cxx14/consumer_dialect_test.cpp`（6 TEST）；`tools/fake_green_guard.py`
  按同一能力对账跳过（不把「按能力不注册」判假绿）。
- **实例化矩阵 + 行为级契约测试**：8 个新 TU / 43 TEST（iterator、container、
  algorithm、memory、tuple 的类型类别 × 迭代器类别 × 分配器 × 异常路径矩阵；
  algorithm/container/iterator 行为级契约：返回值/顺序/稳定性/异常安全/边界）。
- **真实项目 canary**：`_matrix/run_canary.sh` + `_matrix/canary/`（cpp-sort 1.17.3
  与 ConcurrentQueue v1.0.5 按 pin 只读基线移植构建，`CANARY ... PASS` 摘要行、
  失败非 0、缺环境打印 SKIP 不假 PASS）；`.github/workflows/ci.yml` 增
  `canary`（schedule/workflow_dispatch/release）与 `lint-umbrella-warnings` job。
- **B/C 边界文档化**：`docs/cxx14兼容说明.md` §12.1/§14、
  `docs/cxx14与std的能力对照表.md` §7.1、`docs/test-contract/README.md` 真实项目
  验证小节：B1–B9（tag 移动载体、两套迭代器 tag、swap 标量、exchange 可拷贝、
  declval 左值、unique_ptr tag、reverse/move_iterator 与 pair/tuple 类型身份）
  与明确不吸收的 C4（`make_unique` 返回 `unique_ptr`）、C6（宿主 `std::pair/tuple`
  互操作）、C7（`std::chrono` 转换）登记为边界并给适配建议。

### Changed

- 覆盖率例外锚点随 A4 的 26 行插入整体迁移并逐条重算 sha（371 条）；真实项目
  验证发现的问题文件（atomic/smart_ptr 等）锚点全部重校验。
- 版本 **8.3.1**（`version.hpp` 单一事实源）；`README` 徽章与验收口径同步
  （`run_all` 15/15、`ctest` 376/376）。

### Validation（本机 2026-12-09）

- gcc 15.2 / clang 22.1 Release：**376/376 PASS、0 warning**（320 单元 TU +
  11 集成 + 45 infra）。
- ASan+UBSan **376/376 PASS**；TSan **376/376 PASS**（`halt_on_error=1`）。
- `run_all.py` **15/15 PASS**；`conformance_guard` 973 契约行 PASS；
  `coverage_report.py --gate`：line **13909/13909 = 100%**、决策点分支
  **2276/2276 = 100%**、例外 371 条 sha 锚点逐条校验。
- canary：`CANARY cq: PASS 45/45 warns=0 combos=6/6`、`CANARY a4: PASS gcc15 -O2
  warnings=0`；cpp-sort 需联网拉 Catch2/RapidCheck，网络不可达时打印 SKIP（不假
  PASS；连通环境下实测 1356/1356 PASS，证据见 `_matrix/canary/README.md`）。
- 多机矩阵（win11/ubuntu26/ubuntu16/centos6/macOS）待本轮推送后统一验收，
  结果将回填 `_matrix/接口探针验收报告.md` §5 与 `docs/平台能力矩阵.md`。

## [8.3.0] - 2026-12-08

> **接口一致性探针轮（测试体系结构性修复）**。回答 v8.2.0 复盘问题：「为什么
> 大多数缺陷是接口级，测试却没发现？」根因是**覆盖率只度量执行过的行，不度量
> 承诺的接口是否存在、签名是否正确、模板是否可实例化**；且覆盖率门禁从未接入
> CI（历史数字为自报快照、17 份例外文件行号已全部错位）。本轮为 17 个公开模块
> 的 **973 条接口契约行**建立签名级编译期探针，并把「契约行覆盖」与「覆盖率」
> 双门禁真正接入 `run_all.py` 与 CI。

### Added

- **签名级接口一致性探针体系**（`tests/api_probe/conformance.hpp`）：`CXX14_CONFORMANCE_MEMBER/_MEMBER_T/_FUNC/_FUNC_T/_CTOR/_IMPLICIT/_TYPE/_SAME`
  宏用函数/成员指针精确类型绑定锁定返回类型、参数类型/引用性/常量性与重载存在性；
  类模板用 `sizeof` 强制实例化；每个探针必须真实调用接口一次（与覆盖率互相约束）。
- **`tools/conformance_guard.py` 零容忍门禁**：契约表每个 A/B 行必须有
  `// CONFORMANCE-ROW: <契约>:<行号>` 标记且块内有探针宏（空标记/悬空标记/
  条件编译/C-D 行缺负向证据全部 FAIL）；已进入 `run_all.py` 固定清单（15 项）。
- **18 个模块的 `api_conformance*_test.cpp`**（19 个 TU / 859 个 TEST）：
  typeindex 16、type_traits 89、tuple 39、variadic 32、chrono 46、atomic 30、
  memory 43、smart_ptr 47、iterator 35、algorithm 93、bitset 55、move 30、
  utility 38、cxx14 伞头 14、container 145、functional 52、error 28、concurrency 27
  条 A/B 契约行探针（含历史逃逸面：`bind<void>`、`vector::insert` const_iterator
  返回类型、`inplace_merge` 双向迭代器、tuple 隐式转换构造、`atomic` 12 特化等）。
- **`tools/migrate_coverage_exceptions.py` / `tools/apply_coverage_gaps.py`**：
  覆盖率例外登记迁移到**源码行锚点**格式（`file:line sha=<12hex> [分类] 理由`），
  门禁逐条校验锚点，源码行变化即 FAIL；缺口报告（[EH]/[platform]/[UB]/[C]）
  必须锚定在真实未覆盖行上。
- **CI 新增 `conformance` 与 `coverage` 两个 job**（覆盖率 job 真实跑 `-O0 --coverage`
  + 公开矩阵 + `coverage_report.py --gate`）。

### Changed

- `tools/coverage_report.py`：例外格式锚点化（`--no-exceptions`、JSON 结构化
  未覆盖清单）；修复 `--repo` 自动查找例外文件的路径 bug（`dirname(repo)` →
  repo，历史按文档命令运行时例外根本没被加载）。
- `docs/test-spec.md` §5.1/§5.6、`docs/test-contract/README.md`、`tests/README.md`：
  明确「覆盖率适用边界 = 可达行 100% + 签名级探针」，例外只能登记结构性不可达
  并带锚点；探针规范（标记、宏、先红后绿、老编译器约束）。
- 契约表修正（探针反向核对发现的文档漂移）：bitset #48/#49 自由移位运算符改为
  成员形态（std 无自由移位）；cxx14 伞头 #15/#17 D→B；iterator #38 宿主
  `std::iterator_traits` 五件套回退标注为宿主实现 B 边界（libc++ C++98 无回退）；
  memory #18 / utility #40 / move #26 / functional #49 证据列与负向用例补齐。

### Fixed

- **P1 `container`：`list`/`forward_list` 的 `tag<T>` 移动入口在 scalar 元素下
  无法构造**（`BUG-CONTAINER-TAG-001/002`，`2be2fa1`）——`_M_create_node(tag)`
  直接 `construct(tag<T>)` 无分派；补 `has_tag_ctor` 分派（真→tag 转移、假→
  `tag.get()` 拷贝），公开签名不变；由签名级探针首次抓出并红→绿修复。
- 测试资产/探针老编译器兼容：matrix 暴露的 `const cxx14::tuple<>` 默认初始化
  （clang3.4/3.8）、`bool`/枚举到 gtest 断言宏的隐式转换、受 `enable_if` 约束的
  成员函数模板取址、`typename` 非依上下文、`variadic::construct` 转发成员指针的
  悬垂引用（clang3.4 SEGFAULT）等逐项修复，6 平台编译器实编通过。

### Validation

- `python3 tools/conformance_guard.py --repo . --gate`：**PASS**（18 模块 / 973 条
  契约行 = 探针标记 + C/D 负向证据，0 缺口）。
- `ctest` 全量 **367/367 PASS**（311 单元 TU + 11 集成 + 45 infra，
  `CXX14_ENABLE_INFRA_TESTS=ON`）；本机构建 **0 warning**。
- `run_all.py` **15/15 门禁 PASS**（新增 `conformance_guard`）。
- 覆盖率：`coverage_report.py --gate` → **17 模块 line 100%（13742/13742）、
  决策点 branch 100%（2284/2284）PASS**；结构性不可达（编译器 EH 记账行/UB
  防御/平台 errno/备选锁策略等）**逐条源码行锚点登记**（17 份
  `.coverage-exceptions` 共 **514 条**，门禁逐条校验锚点，无白名单/无静默跳过）；
  调用点 EH 落板臂不计入分支分母（`eh_bookkeeping_branches` 单列，§5.1.2）。
- 6 平台矩阵（gcc 4.4.7/5.4/11/15、clang 3.4/3.8/14/22、MSVC 19.51、AppleClang 17
  × Debug/O2/O3 × 64/32 位）见 `_matrix/` 与 `_matrix/接口探针验收报告.md`。

### 最终验收（2026-12-08 收口，`a755a37`）

- **5 台验收要求机全绿**：win11 MSVC 19.51 4/4（Debug/O2 × x64/Win32，
  365/365，0 warning）、ubuntu26 6/6（Debug/O2/O3 × 64/32，367/367，0 warning）、
  ubuntu16 6/6（343/344，0 warning）、centos6 6/6（CMake 2.8.12 + gcc 4.4.7 /
  clang 3.4.2，327/328，0 warning）、macOS AppleClang 17 3/3（367/367，0 warning）。
- **本机**：10 配置（gcc15/gcc11/clang22 × Debug/O2/O3 × 64/32）367/367、0 warning；
  ASan+UBSan 367/367；TSan 367/367；`run_all.py` 15/15；`ctest` 367/367。
- **覆盖率门禁**：line **13885/13885 = 100%**、决策点分支 **2274/2274 = 100%**
  （371 条源码行锚点例外，`sha` 逐条校验；全库模式改为逐模块应用例外，
  消除 `--module X` PASS / 全库 FAIL 的口径不一致）。
- **centos6 兼容修复**：fake_green_guard 解析 CMake 2.8 大写 `ADD_TEST(`；
  无 C++14 编译器（gcc 4.4.7）上 oracle 参考侧/mixed_std 测试按能力跳过登记对账；
  负向用例补 clang 3.4 措辞与 `NEG-ALLOW-LINE` 行号。

## [8.2.0] - 2026-12-07

> **17 模块 bug 狩猎 + 修复轮**。基于 `4c8587f`（main，含各 `hunt/*`、`fix/*` 合并）。
> 验证依据：`ctest` **343/343 PASS**（287 单元 TU + 11 集成 + 45 infra；含新增
> `tuple_converting_ctor_test` 等回归）、`run_all.py` **14/14 门禁 PASS**、本机构建
> **0 warning**；平台矩阵见 [`docs/平台能力矩阵.md`](docs/平台能力矩阵.md) 与 `_matrix/`
> 报告（本机 19 配置：16 PASS + 3 环境 BLOCKED；centos6 16/16、ubuntu16 16/16、win11 334/334、macOS 335 项 0 failed）。
> 各模块狩猎方法/证据/边界登记见 `_hunt/*-findings.md`（随仓库交付）。

### Fixed

- **P0 `functional`：`bind<R>(...)` 在 `R = void` 时不可用**（`FIND-FUNCTIONAL-001`，
  `a213bed`）。`tag<void>` 可实例化 + `_Bind_result` 对 void 结果特化，补正向用例；
  `bind` 显式结果类型族恢复可用。
- **P0 `bitset`：无 C++14 参考侧时 oracle SKIP 探测漏识别 `bso_std_*` 宏拼接引用**
  （`5514ab9`）。centos6/gcc4.4.7 默认全量构建不再因 35 个 undefined reference 在
  27% 失败；同根因的 `variadic_oracle`（`vstd_*`）一并修复。
- **P1 `algorithm`：`inplace_merge` 对双向迭代器（`std::list` 等）编译失败**
  （`BUG-ALGO-001`，`9e5e767`）。按双向迭代器语义补 `__merge_without_buffer` 路径
  与回归用例；差分/UB/32 位/多编译器矩阵 110 配置全 PASS。
- **P1 `error`：macOS（AppleClang/libc++abi）使用 `rethrow_exception` 链接失败**
  （`__cxa_rethrow_primary_exception` 不在默认链接集，`84b7800`）。Apple 平台改为
  可用的 `__cxa_rethrow` 路径并补回归；Linux/GNU 与 Windows 行为不变。
- **P1 `type_traits`：GCC 5.4 `-std=c++98 -pedantic` 下 11 条 `-Wlong-long`**
  （ubuntu16 告警主源，`f7296d5`）。按 C++98 合法化 64 位常量（`__extension__`/
  平台宏收口），ubuntu16 构建告警 17 → 0。
- **P1 `concurrency`：旧编译器 oracle SKIP 探测缺口导致 3 个 TU 链接失败**
  （`1b1a0ab`）；同时修 1 条测试资产 TSan 数据竞争、1 条 ASan alloc-dealloc-mismatch、
  1 条旧 GCC 告警（均为测试资产缺陷，非库语义）。
- **P1 `atomic`：oracle SKIP 正则漏匹配 `atomic_diff_std_*` → el6 链接失败**
  （main `d67d7f1` 已修，`ff85ff5` 合入）；**32 位 i386 的 SYNC 后端在无 cmpxchg
  目标上需要 libatomic**：CMake 用真实编译/链接探测决定是否链接，clang -m32 8 字节
  原子用例恢复 PASS（L-14/task-55）。clang<4 无 `__is_trivially_destructible` 时
  明确 SKIP 编译期断言并打印原因（`b9db8c4`，centos6 clang3.4 8/8 配置转绿）。
- **P2 `container`：`vector::insert(pos, n, v)` / `insert(pos, first, last)`
  返回 `void` 而非 C++14 要求的 `iterator`**（`F-01`，`5f4d456`）。补返回值断言
  （`n == 0`、空区间、扩容路径）；`deque`/`list`/`vector<bool>` 同口径核对。
- **P2 `move`/`utility`：`swap`/`exchange` 三档分派不完整**（`FIND-MOVE-001/002`，
  `b4889f8`、`f4b7684`）。新增 `has_tag_assign` 探针：tag 移动构造+赋值 → 三交换；
  仅 tag 移动构造 → 临时对象 + 拷贝赋值；否则拷贝三交换。`exchange(T&, tag<T>)`
  对纯拷贝类型/pair 恢复可用（pair 元素逐元素 tag 赋值转发）。
- **P2 `memory`：`allocator_traits<A>::construct` 不保留非 const 左值引用**
  （目标构造形参 `T(int&)`/`T(volatile int&)` 编译失败，`209f5be`）。0~8 元
  `construct` 与 `make_shared`/`allocate_shared` 恢复引用绑定语义。
- **P2 `tuple`：转换构造恒 explicit + `make_tuple` 未解包 `reference_wrapper`**
  （`T-01/T-02/T-03`，`8430b42`）。tuple→tuple 1~8 元与 pair→tuple 转换构造去
  explicit（C++98 近似 C++14 条件 explicit）；`__decay_and_strip` 增
  `reference_wrapper<X> → X&` 特化，`tuple<int&> t = make_tuple(ref(x));` 恢复；
  T-04（仅显式可转换元素）登记 B 类边界并有负向用例。
- **P2 `bitset`：gcc 4.4.7 下 `bitset<0>` 移位/流实例化触发 3 条
  `-Wtype-limits`**（`5514ab9`）。条件/循环改按 `_Nb != 0` 收口，旧 GCC `-Werror`
  探针矩阵转绿。
- **P3 `variadic`：测试 TU 在 GCC ≤11 的 `-Wvariadic-macros`/`-Wpragmas`/
  空宏实参 `-Wpedantic` 告警**（gcc5.4 5 条、gcc4.4.7 5 条、gcc11 6 条）。
  测试宏改固定元数族并版本门控 suppression（不移除告警门禁）；`vtest::storage<T>`
  对超对齐类型的对齐缺口一并修正（`55f71a9`/`ee7b90e`）。
- **P3 `iterator`：`reverse_iterator` 测试越界 UB 与 `BitRef` 拷贝告警**
  （`2a9692a`）；代理 `operator->` 边界登记。`tuple`/`typeindex`/`smart_ptr`/`chrono`
  其余 P3 项按契约与 `_hunt/*-findings.md` 登记，无库语义缺陷。

### Changed

- **平台矩阵交付**：本机（ubuntu26）19 配置（16 PASS + 3 环境 BLOCKED：gcc11 32 位缺 multilib）、centos6 16/16（gcc4.4.7 0 warning /
  clang3.4 门禁转绿）、ubuntu16 16/16（gcc5.4 0 warning）、win11 MSVC 334/334
  （`warning C` = 0）、macOS AppleClang 17 全量 335 项 0 failed；矩阵执行器适配
  CMake 2.8/3.5 旧入口、win11 每配置隔离目录、AppleClang `gcc_tests` 可审计 SKIP、
  慢机门禁超时按实测放宽（`_matrix/*-report.md`）。
- **6 平台门禁收口（task-55）**：win11 10 项 infra 失败与 16 条 `/W4` 告警归零；
  macOS 3 项门禁（`gcc_tests` SKIP、`contract_refs`/`std_deps_guard` 实测超时放宽）；
  ubuntu16 17 条、centos6 22 条告警收敛到 0（均为定点、可审计修法，无 allowlist）。
- **测试资产口径**：`-Wself-assign-overloaded` 按 clang 版本门控（clang3.4 11 条
  告警 → 0）；MSVC 无 `__typeof__` 的测试改用 `decltype` 包装宏；旧编译器
  oracle SKIP 探测统一覆盖 `*_std_*` 宏拼接引用。

### Added

- 新增/补强回归用例：`tuple_converting_ctor_test`（9 用例）、`bind<void>`、
  `inplace_merge` 双向迭代器、`vector::insert` 返回值、`allocator_traits` 引用绑定、
  `swap`/`exchange` 三档分派、macOS `rethrow_exception` 链接、`bitset<0>` 旧 GCC
  告警探针等；负向用例总数 **234**（17 模块，`tests/negative/**`）。
- 文档：各模块契约 A/B/C/D 计数与证据随狩猎/修复更新（`docs/test-contract/`，
  19 份契约）；`docs/平台能力矩阵.md` 同步本轮六机实测与 SKIP/INFRA-N/A 口径；
  README 平台支持表与版本徽章更新。

## [8.1.0] - 2026-12-07

> 基于 `a717231`（标准模块化布局）+ 本轮修复提交；已按 `docs/VERSIONING.md`
> §5 检查清单验证并打 annotated tag `v8.1.0`。验证依据：`ctest` 335/335 PASS、
> `run_all.py` 14/14 门禁 PASS（违规 0）、CMake 2.8.12/3.5.2/3.12.4/3.13.5/4.2
> 五版本 install+find_package 消费者 PASS、安装树 181 头自足矩阵 724 项（16 项
> Windows 平台 C 类预期 FAIL）、g++/clang++ × C++98/11/14/17/20 `-Werror` 消费者
> 全 PASS、example/taskforge 双模式 0 warning。

### Added

- **v8.1 吸收项 API**（2026-12-06，`25cd3f9`）：`CXX14_VERSION_*` 编译期版本宏
  （`MAJOR/MINOR/PATCH/ENCODE/STRING/ATLEAST`，伞头可查，CMake 侧抽取作单一
  事实源）；公开 `cxx14::result_of`（`result_of_t` 为 C++98 alias template 硬限制，
  负向固化，契约 `functional.md` #53 由 C 改 B）；工厂 `ref/cref` 解包
  （`make_shared`/`allocate_shared`/`make_unique` 0~8 元 `ctor(T&)`）；`packaged_task`
  去 `result_type` 依赖；新增测试 version_macros(4)/result_of_public(5)/
  factory_ref_unwrap(8)/no_result_type_dependency(4)。
- **v8.1 吸收项工程化**（2026-12-06，`35de560`）：CMake install/export 包
  （`find_package(cxx14)` → `cxx14::cxx14` + 17 个 `cxx14::<module>` + 兼容
  `cxx14::smart_ptr`）；四道带 `--selftest` 的吸收门禁：`license_guard`、
  `fake_green_guard`、`doc_block_guard`、`install_export_guard`。
- 标准模块化布局（2026-12-07，`a717231`）：`include/ src/ tests/ third_party/
  tools/` 顶层化（原 `src/include` 等迁移），17 个模块目录各自 `CMakeLists.txt`，
  全部测试收敛到唯一 `tests/CMakeLists.txt`（GLOB 自动注册）。
- `docs/VERSIONING.md`（版本策略 + tag 纪律 + 兼容承诺边界 + 发布检查清单，
  取代已删的历史版本策略页）与本 `CHANGELOG.md`。
- `src/libs.cpp` 运行期版本串改为由 `CXX14_VERSION_STRING` 拼接（单一事实源）。

### Added（结构补齐 P1-3/P1-5/P1-6）

- **安装包纯净契约**（P1-3）：`cmake --install` 只装头文件——`include/**` 的
  19 个 `CMakeLists.txt` 与 2 个 `README.md` 显式排除，`install_export_guard`
  逐文件断言（出现非头文件即 FAIL）；新增 `docs/source-distribution.md`
  （源码分发 vs 安装包契约 + vcpkg/Conan/RPM/DEB 打包器指引）。
- **示例接入主构建**（P1-5）：顶层 `-DCXX14_BUILD_EXAMPLES=ON` 时
  `add_subdirectory(example)` 把 taskforge 纳入同一构建/CTest（标签
  `cxx14_examples`），子目录模式链接父工程 `cxx14_smart_ptr`（不重复编译
  `libs.cpp`）；示例内部 `example/` → `demo/` 重命名，删旧布局不可达回退分支。
- **根元数据**（P1-6）：新增 `.gitattributes`（行尾/二进制规则）、
  `.editorconfig`、`.github/workflows/ci.yml`（gcc/clang × 全量 ctest ×
  安装消费者 × 示例双模式）、`CONTRIBUTING.md`、`SECURITY.md`、
  `CODE_OF_CONDUCT.md`。

### Changed

- **版本单一事实源**：运行期 `cxx14::smart_ptr_module_version()` 不再硬编码版本号，
  改为 `"cxx14::smart_ptr " CXX14_VERSION_STRING " (pure C++98, ported from
  GCC 6.4 libstdc++)"`；`umbrella_version_test`/`umbrella_export_test` 断言
  与 `CXX14_VERSION_STRING` 联动，消除「包版本 / 宏 / 运行期串」漂移。
- **CMake 安装归位（P0 修复）**：`install(TARGETS ...)` 移回目标定义目录
  （`src/CMakeLists.txt` 与各模块目录），修复 CMake < 3.13 下跨目录
  `install(TARGETS)` configure 失败；2.8.12 按 `CXX14_OLD_CMAKE` 跳过 install。
- **BUILD_TESTING 惯例**：顶层 `include(CTest)`，测试由 `BUILD_TESTING` 控制；
  保留 `CXX14_BUILD_TESTS` 兼容（显式设置时覆盖并提示）；`add_subdirectory`
  子工程默认不注册测试。
- **C++17/20 消费者兼容**：`std::uncaught_exception` 弃用点按
  `__cplusplus`/`_MSVC_LANG` 守卫改用 `std::uncaught_exceptions()`（C++98 保持旧函数）。
- **MSVC 消费面**：库目标以 INTERFACE 编译选项传播 `/utf-8`（源文件为 UTF-8 注释，
  cl 默认 936 代码页会破坏多字节字符）；`/EHsc`、`/std:c++14` 说明入文档。
- `cmake/cxx14-config.cmake.in` 的兼容承诺注释改指向 `docs/VERSIONING.md`（并明确
  ABI 不承诺），消除对已删历史版本策略页的悬空承诺。

### Fixed

- **include guard 规范化**：137 个 `.hpp` 的 include guard 统一为
  `CXX14_<路径>_HPP` 口径（含清理旧宏），避免同名宏冲突。
- **门禁收口**：`config_check`（26 项数据不一致：181 头/17 模块/旧路径/计数）、
  `workspace_guard` 解析、`api_guard` 平台适用性（非适用平台记 N/A 而非未覆盖）、
  `module_guard`/`module_api_guard` 跨模块 `detail/` 引用迁移、
  `cpd_guard` 结构性重复去重。
- 文档悬空引用清理（`reports/` 引用、`src/` 旧路径、过期计数）、第三方
  vendoring 溯源（`third_party/README.md`、googletest `VENDORING.md`）。

### Verification

- v8.1 吸收项合并时基线：g++15.2 / clang21 0 error 0 warning，**330/330 PASS**
  （2026-12-06，`eba423f`）。
- 本轮结构重构后目标：`ctest -j2` **335/335 PASS**、`run_all` 门禁全 PASS、
  install + `find_package` 消费者 PASS、CMake 2.8.12/3.5/3.12/3.13/4.x 矩阵 PASS。
- 证据落盘：本次重构工作树 `_fix/`（仓库外，不入库）下各修复报告
  （`build-report.md`、`version-report.md`、`docs-report.md`、`gates-report.md`、
  `code-gates-report.md`）。

## [8.0.0] - 2026-12-04

第四轮 Bug 狩猎 **15 条 A 类修复** + 覆盖率 17/17 验证（本地完整验证版；
六机全量验收待安排）。口径来源：历史版本策略页（git 历史提交 `b8273e4`）。

### Fixed

- **容器 allocator 扩展构造 4 条**：2×P0 跨 allocator `deallocate` UB、P1
  `copy + alloc` 忽略 `__a`、P2 `map/multimap` 缺扩展构造。
- **算法 move-only 3 条**：`stable_sort`/`inplace_merge` 数据丢失（P1×2）+
  四算法 move-only 元素搬移。
- **functional 3 条**：`function` 函数左值 decay、volatile PMD INVOKE、
  `bind` 的 `tag<_Func>` 可调用体。
- **concurrency 3 条**：`packaged_task`/`async` tag 调用体、`thread` 丢弃结果路径。
- `memory` [util.dynamic.safety] 6 个名字、`type_traits` `is_convertible`
  访问检查硬错误。
- 契约/文档同步与新增回归测试。

### Verification

- 本地 Release 全量 ctest **308/308 PASS**（public 260 + infra/integration 48）。
- 6 个修复分支红→绿，lead 独立复核 CONFIRMED；门禁全绿
  （platform/layout/contract/purity/scope/workspace）。
- 58 个公开头 × g++15.2 / g++4.4.7 / clang++22 全 PASS。
- 覆盖率权威口径 **17/17 模块 line/branch 100%**（例外 707 条）。

## [7.7.1] - 2026-12-04

六机 B 类测试资产补丁（**不改库代码**）。

### Fixed

- `neg_thread_moveonly` 的 `NEG-ALLOW-LINE` 指向声明处行号。
- `neg_compare_arity_mismatch` 诊断正则补 `"invalid operands"`。
- umbrella oracle hash 数值差分改为跨标准库语义差分。

## [7.7.0] - 2026-12-04

第三轮正式验收版本（六机实测 sha `8eb4b7d`）。

### Verification

- **六机 6/6 PASS**：ubuntu26（g++15.2）/ ubuntu22（g++11.4）/ ubuntu16
  （g++5.4）/ centos6（g++4.4.7，el6_ci 269/269）/ macOS（clang17）/
  win11（MSVC19.51 x64+x86）；A 类探针 12/12（win11 10/10）与 std C++14
  语义一致，无库 A 类失败。
- **覆盖率 17/17**：全库 line 100.00%（12774/12774）/ branch 100.00%
  （4729/4729），例外 16 文件 / 602 行。
- 本地 Release 全量 ctest **299/299 PASS**。
- 验收包 `reports/acceptance-8eb4b7d/`（224 文件）；`FINAL-REPORT-v1.2` 定稿。

## 历史版本（v7 系列，前三轮交付归档）

以下版本号记录于历史版本策略页（已随旧布局删除，可用 git 历史检索）；
tag/合并记录在 honor 仓库。

| 版本 | 提交 | 阶段内容 |
|---|---|---|
| v7.0.0 | `79e493f` | 基线：Round-1/2 全部修复 + 六机验收通过 |
| v7.1.0 | `6182dd5` | 第三轮 Wave-1/2 修复集成（A-001~A-004 主） |
| v7.2.0 | `d93a94a` | 第三轮收口修复（A-004 残/A-005/A-006/A-007）+ atomic CAS 竞争测试 |
| v7.3.0 | `9c9bc65` | 覆盖率与并发覆盖收口（functional 例外重映射、macOS barrier、branch 607/607） |
| v7.4.0 | `c494d48` | 能力缺陷第一批（A-008 thread INVOKE 全形态 + function 编译器门控） |
| v7.4.1 | — | 版本策略文档（不含库/测试语义变更） |
| v7.4.2 | — | 逐版本合并 honor main 收尾（详见 git 历史） |
| v7.5.0 | — | A-011 序列/无序容器 tag 移动 allocator 分派修复（P1） |
| v7.6.0 | — | A-009 packaged_task/async PMD、A-010 `reference_wrapper<PMD>`、A-012 thread move-only |
| v7.6.1 | `bbc0832` | A-010 返工：const 对象 PMD 返回类型 cv 保持；可移植门控 |
| v7.6.2 | `8eb4b7d` | A-012 残缺陷 A-013 补齐 + 覆盖率例外重映射 |

> `r2-final-20261207`（Round-2 收口最终交付）等历史验收 tag 保留不动，
> 作为语义化版本之前的前身证据。
