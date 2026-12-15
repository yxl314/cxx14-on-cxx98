# 1.0.5 B 类处置 · runtime 组（atomic / chrono / concurrency / error / smart_ptr）

> 任务：task-27「1.0.5 B-runtime」；分支 `feat/105-b-runtime`（基线 `main@6dab1abb`，1.0.4 A 已完成）。
> 输入：`docs/API分析/api-surface/classification/runtime.csv`（1202 数据行；其中 **B 503 行**）、
> `classification/runtime.md`、`classification-summary.md` §3/§5.2/§7、`docs/test-contract/`、
> `include/cxx14/{atomic,chrono,concurrency,error,smart_ptr}/`、`tests/`。
> 输出：同目录 `runtime.csv`（**逐 B 行 disposition**，503 数据行，一行一条，列：
> `row_id,module,diff_type,kind,qualname,class_prior,family,disposition,upgrade,reason,
> boundary,cxx98_limit,platform_limit,contract_ref,test_ref,evidence`）+ 本摘要。
> 口径：A=语义等价（含表示差异）；B=有可复现边界的近似；C=C++98 不可诚实模拟且不提供；
> D=废弃/政策不提供。**不得把近似写成 A**；每条 B 必须写清 C++98/platform 限制与可复现测试/契约锚点。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| B 行总数（`runtime.csv` 的 `class=B`） | **503**（atomic 98 / chrono 14 / concurrency 233 / error 87 / smart_ptr 71） |
| 处置：保留 B（边界登记 + 测试/契约锚点） | **502** |
| 处置：升级 A（1.0.5 实现并记录） | **1**（`error-trait`：`is_error_condition_enum<errc>`；见 §3.1） |
| 复核后**不升级**的候选（B-UP2） | **2 行**（chrono `duration::operator%=`；见 §3.2，C++98 语言边界，不冒充 A） |
| 转 C / 转 D | **0**（B→C/D 无新增；1.0.3 分类经独立复核 PASS，本组不擅自改类） |
| 新增/补强测试 | **11 个用例/文件**（6 条负向 + 4 个边界 TEST + 2 处既有边界用例补强；见 §5） |
| 契约更新 | 5 份 runtime 契约各追加「1.0.5 B 类处置」节（边界/限制/测试锚点）；error 契约 §11 同步 trait 升级 |
| 门禁 | 见 §6（tools pytest / 覆盖率 100% / tools_audit / 契约 / 平台 / 层 / 负向 / ctest） |

## 1. 方法与口径

1. **逐行处置**：以 `classification/runtime.csv` 的 503 条 B 行为唯一全集，按
   「module × diff_type × kind × 成因（reason）」归入 20 个边界族（§2）；每个族给出
   **可复现边界、C++98 限制、platform 限制、契约锚点、测试锚点**，CSV 每行都带完整字段。
2. **可复现**：边界必须能由 `tests/` 中真实编译/运行用例复现；不能复现的项不得留在 B
   （应转 C/D）。新增负向用例均以 `-std=c++98 -pedantic-errors` 实测「必须编译失败且原因匹配」。
3. **升级判定**：仅当能在 C++98 范围内**消除可观差异**且不改变既有 A 语义/ABI 时才升级 A；
   需要改公开基类/ABI 或依赖 C++11 语言设施的一律保留 B（不得近似冒充 A）。
4. **平台口径**：并发/原子/chrono 的 platform 限制按契约既有后端矩阵（`__atomic_*` /
   `__sync_*` / 锁池 / MSVC `_Interlocked*`；POSIX / win32 / single 时钟源）登记；
   本机（Linux x86-64，g++ 15.2 / clang++ 22.1，`-std=c++98`）实跑，其它平台由平台门禁/三机矩阵承担。

## 2. 闭合与族分布（503 行）

| 族 | 行数 | 分布（模块） | 处置 | 边界摘要 |
|---|---:|---|---|---|
| `concurrency-arity` | 131 | concurrency 131 | 保留 B | 变参模板 → 0~8 元定长重载；9 元起不提供 |
| `error-errc-枚举值` | 78 | error 78 | 保留 B | `enum class errc` → `struct errc { enum _enum }` 模拟 |
| `concurrency-tag移动` | 71 | concurrency 71 | 保留 B | C++98 无右值引用 → `cxx14::tag<T>` 载体 |
| `atomic-公开基类` | 43 | atomic 43 | 保留 B | `CXX14_ATOMIC_BASE<T>` 公开实现基类 |
| `atomic-宏白名单` | 37 | atomic 37 | 保留 B | `CXX14_ATOMIC_*` 后端/策略宏 |
| `smart_ptr-工厂arity` | 36 | smart_ptr 36 | 保留 B | 变参工厂 → 0~8 元定长重载 |
| `smart_ptr-tag移动` | 31 | smart_ptr 31 | 保留 B | `cxx14::tag<T>` 载体 |
| `concurrency-enum模拟` | 23 | concurrency 23 | 保留 B | `enum class` → `struct + enum _enum` 模拟 |
| `atomic-兼容设施` | 18 | atomic 18 | 保留 B | spinlock / LOCK_GUARD / FLAG_BASE / atomic_contract |
| `chrono-能力宏` | 8 | chrono 8 | 保留 B | `CXX14_CHRONO_HAS_*` / `CXX14_CLOCK_SOURCE_*` |
| `concurrency-安全bool` | 7 | concurrency 7 | 保留 B | 成员函数指针安全 bool（无 explicit operator bool） |
| `smart_ptr-安全bool` | 4 | smart_ptr 4 | 保留 B | 成员函数指针安全 bool |
| `error-安全bool` | 4 | error 4 | 保留 B | 成员函数指针安全 bool |
| `chrono-ratio-alias` | 4 | chrono 4 | 保留 B | alias template 类型身份不可复现 |
| `chrono-mod-assign` | 2 | chrono 2 | 保留 B | 函数模板默认实参（C++11 起）不可用 |
| `error-exception_ptr-ABI` | 2 | error 2 | 保留 B | 平台 ABI 委托宿主 `exception_ptr` |
| `concurrency-线程退出钩子` | 1 | concurrency 1 | 保留 B | `notify_all_at_thread_exit` 以 TSS 析构器等价 |
| `error-throw_with_nested` | 1 | error 1 | 保留 B | `_Tp&&` → `const _Tp&`（数组衰变 cv） |
| `error-trait` | 1 | error 1 | **升级 A** | `is_error_condition_enum` 双特化（§3.1） |
| `error-errc-类型` | 1 | error 1 | 保留 B | errc 类型层为 struct 模拟 |
| **合计** | **503** | — | 502 保留 + 1 升级 | — |

- 闭合：`503 = 保留 B 502 + 升级 A 1`；`row_id` 与 `classification/runtime.csv` 数据行号一一对应，
  无重复/无遗漏（生成时以 `row_id` 唯一性断言）。
- 模块分布与 `classification/runtime.md` §1.1 的 B 列（atomic 98 / chrono 14 / concurrency 233 /
  error 87 / smart_ptr 71）一致。

## 3. 升级 A 与复核结论

### 3.1 已升级 A：`std::is_error_condition_enum` 双特化（1 行）

- 行：`classification/runtime.csv` `row_id=1126`（`error / signature_mismatch / struct /
  std::is_error_condition_enum`）；原判 B 的成因是「trait 挂在 `errc::_enum` 而非 `errc`，
  `is_error_condition_enum<errc>` 与 std 不一致」。
- 实现：`include/cxx14/error/system_error.hpp` 在既有 `is_error_condition_enum<errc::_enum>`
  之外**新增 `is_error_condition_enum<errc>` 特化**（GCC 6.4 只特化 `errc`；本库 errc 是
  struct 模拟，双特化同时满足「libstdc++ trait 可观察值」与「`error_condition ec = errc::x;` 可用」）。
- 证据：`tests/unit/error/error_code_condition_test.cpp:TEST(ErrorCode, TraitsAndCustomEnumConversion)`
  断言 `is_error_condition_enum<errc>` / `<errc::_enum>` 均为 true、`is_error_code_enum<errc>`
  为 false（与 std 一致）。
- 残余边界：`errc` 仍是 `struct` 而非 `enum class`（类型层模拟），该部分由 `error-errc-类型`
  家族保留 B；trait 本身语义/可观察值已与 C++14 等价，故本行升级 A。

### 3.2 复核后**不升级**（保留 B）：`duration::operator%=(rep/duration)`（2 行）

- 行：`row_id=1178/1179`（`chrono / kind_mismatch / function_template`）。
- 复核：GCC 6.4 的源码为
  `template<typename _Rep2 = rep> enable_if<!treat_as_floating_point<_Rep2>::value, duration&>::type
  operator%=(const rep&)` / `(const duration&)`——即**依赖 C++11 的函数模板默认实参**在浮点 `rep`
  时制造 SFINAE 软失败。**C++98 禁止函数模板默认实参**（C++11 才允许），因此：
  - 普通成员：浮点 `rep` 调用为函数体硬错误（合法程序行为一致，拒绝形态不同）；
  - 若改成 `template<typename _Rep2> operator%=(const _Rep2&)`：`duration<int> d; d %= 3.7`
    的行为会从 std 的「转 int」变成「无匹配」，**引入新的可观察差异**；
  - 若用类级策略基类承载约束：会改变 `duration` 的**公开基类/API 清单**（`kind` 仍为
    member_function，且 ABI/公开面变化超出边界处置范围），风险高于收益。
- 结论：**保留 B**，边界写清（C++98 无函数模板默认实参；libc++ C++03 同一边界），
  由负向用例 `tests/negative/chrono/neg_duration_mod_float_rep.cpp` 锁定「浮点 rep 调用被拒绝」，
  正向后向 `duration<int> d; d %= 3.7` 的隐式转换语义由
  `unit/chrono/duration_test.cpp:TEST(ChronoDuration, ModAssignRepBoundary)` 锁定。**不冒充 A**。

## 4. 保留 B 的边界（按模块，逐族 C++98 / platform 限制）

### 4.1 atomic（98 行）

- **公开基类（43）**：`CXX14_ATOMIC_BASE<T>` / `CXX14_ATOMIC_FLAG_BASE` 是 `atomic<T>` 的
  **公开**实现基类（GCC `std::__atomic_base` 对位），`atomic_fetch_*` 自由函数以基类形参拼写；
  非标准兼容设施（契约 A2/A21/A28）。C++98 无 `<atomic>`；platform：三后端
  （`__atomic_*` / `__sync_*` / 锁池）与 MSVC `_Interlocked*` 提供同一公开基类名，
  `is_lock_free()` 布局随后端变化（契约 B3/B4/B7）。
- **兼容设施（18）**：`spinlock` / `CXX14_ATOMIC_LOCK_GUARD` / `atomic_contract` 引用计数原语；
  头注释明确「非 C++14 公开面」，被 `smart_ptr` 等下游依赖（契约 A27–A31、B5）。
- **宏白名单（37）**：`CXX14_ATOMIC_*` 后端/平台/策略宏；C++98 无 `std::atomic`，宏是后端
  选择与内建拼写的唯一通道；platform：值随编译器/后端/`-m32` 变化（契约 A9/A21/A23、B3/B4/B7）。
- 测试锚点：`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, PublicBaseClassIsObservable)`
  （新增）、`...SpinlockLockTryLockUnlock`、`...AtomicRefAddAndLoadRelaxed`、
  `unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, SeqCstOnlyFeatureMacro)`、
  `unit/atomic/atomic_lockfree_test.cpp:TEST(AtomicLockFree, MacrosAreLegalAndConsistentWithIsLockFree)`。

### 4.2 chrono（14 行）

- **ratio alias-template（4）**：C++14 的 `ratio_add/subtract/multiply/divide` 是 alias template
  （类型身份 = 归一化 `ratio`）；C++98 只能类模板 → `::type/num/den` 用法等价，但
  `is_same<ratio_add<A,B>, ratio<...>>` 为 false。测试：
  `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, AliasTemplateIdentityBoundary)`（新增）。
  契约 #4–#7 的类列在 1.0.3 分类中判 B（与契约原文 A 的冲突见 `classification-summary.md` §7.1），
  本组按 B 处置并在此登记，文档统一轮（task-8）再改类列。
- **能力宏（8）**：`CXX14_CHRONO_HAS_*` / `CXX14_CLOCK_SOURCE_*` 白名单；platform：值随
  OS 后端（POSIX gettimeofday/clock_gettime、win32 QPC、single time()）变化（契约 #52/#56）。
- **`operator%=(rep/duration)`（2）**：见 §3.2（C++98 无函数模板默认实参）。
- 测试锚点：`unit/chrono/duration_test.cpp:TEST(ChronoDuration, ModAssignRepBoundary)`（补强
  `%= 3.7` 隐式转换）、`unit/chrono/clock_test.cpp:TEST(ChronoClock, PrecisionAndEpochBoundaries)`、
  `tests/negative/chrono/neg_duration_mod_float_rep.cpp`。

### 4.3 concurrency（233 行）

- **arity（131）**：变参模板/完美转发 → **0~8 元定长重载**；9 元起不提供；2~8 元非 wrapper
  实参按 `const&` 转发；`async` 类函数对象需 `result_type`（C++98 无 `decltype`，契约 #19）。
  负向：`neg_async_nine_args` / `neg_packaged_task_nine_signature_args` / `neg_call_once_nine_args` /
  `neg_thread_nine_args`（新增，`-std=c++98` 实测拒绝）。
- **tag 移动（71）**：C++98 无右值引用 → `cxx14::tag<T>` 载体（O(1) 接管共享状态/所有权、源置空），
  源级需 `cxx14::move`，异常规范 `noexcept`→`throw()`/无规格；`packaged_task` 移动赋值经基类
  `using _Ops::operator=` 提供（契约 #1/#7/#15–#18/#25/#26）。
- **enum 模拟（23）**：`enum class` → `struct X { enum _enum; X(_enum); operator _enum(); }`；
  `X::enumerator` 拼写/值等价、可隐式转 `_enum/int`，但 `X` 是 struct（不可作枚举模板实参/
  无强类型）；`launch` 位运算与 `is_error_code_enum<future_errc::_enum>` 特化为配套（契约 #13/#20–#22、§7.1）。
  测试：`unit/concurrency/future_test.cpp:TEST(FutureStatus, ScopedEnumSimulationBoundary)`（新增）。
- **安全 bool（7）**：`explicit operator bool` → 成员函数指针 `_Bool_type`（可隐式转 bool，
  契约 #7/#25）。
- **线程退出钩子（1）**：`notify_all_at_thread_exit` reference 漏采；以 TSS 析构器等价实现
  （契约 #14）。
- 测试锚点：`unit/concurrency/{async,packaged_task,future,promise,thread,lock,mutex}_test.cpp`
  的 0~8 元/tag 移动/枚举模拟用例 + 4 条新增 9 元负向（§5）。

### 4.4 error（87 行）

- **errc 枚举值（78）+ errc 类型（1）**：`enum class errc` → `struct errc { enum _enum {…}; }`；
  `errc::xxx` 拼写/errno 值等价，类型层为模拟（不可作枚举类型用）；platform：值取
  `<cerrno>` 平台常量（POSIX/Windows 不同）。负向：`neg_error_errc_scoped_type.cpp`。
- **安全 bool（4）**：`error_code`/`error_condition` 的 `explicit operator bool` → 成员函数指针
  `_Bool_type`（契约 #22/#23）。
- **exception_ptr ABI（2）**：整族经平台 ABI 委托宿主（Itanium `__cxxabiv1::__exception_ptr` /
  MSVC）；`make_exception_ptr` 在 g++4.4.7/libstdc++4.4.7 上「拷贝抛出」边界（契约 #4/#13、§9.1）。
- **throw_with_nested（1）**：`_Tp&&` → `const _Tp&`（C++98 无转发引用）；数组实参衰变保留
  元素 cv（catch 类型差异）；非类类型直接 throw（契约 #15）。
- **trait（1）**：见 §3.1（已升级 A）。
- 测试锚点：`unit/error/error_code_condition_test.cpp`（errc 值对拍 + traits）、
  `unit/error/error_nested_test.cpp`、`unit/error/error_exception_ptr_test.cpp`、
  `tests/negative/error/neg_error_errc_scoped_type.cpp`。

### 4.5 smart_ptr（71 行）

- **工厂 arity（36）**：`make_shared`/`allocate_shared`/`make_unique` 变参工厂 → 0~8 元定长
  重载（9 元起负向拒绝）；单次分配/`ref`/`cref` 解包；2~8 元非 wrapper 实参 `const&` 转发
  （C++98 无完美转发，契约 S14/S15/U16）。负向：`neg_make_shared_nine_args` /
  `neg_make_unique_nine_args`（新增）。
- **tag 移动（31）**：`cxx14::tag<T>` 载体（`unique_ptr`/`shared_ptr` 移动构造/赋值/转换），
  源级需 `cxx14::move`（契约 U4/S4）。
- **安全 bool（4）**：`unique_ptr` 的 `explicit operator bool` → 成员函数指针
  `_UnspecifiedBoolType`（契约 U11）。
- 测试锚点：`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, arities_one_to_eight)`、
  `unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, arities_one_to_eight)` +
  2 条新增 9 元负向（§5）。

## 5. 补测清单（11 个用例/文件）

| # | 类型 | 文件 / 用例 | 覆盖的 B 族 |
|---:|---|---|---|
| 1 | 负向 | `tests/negative/concurrency/neg_async_nine_args.cpp`（新增） | concurrency-arity（async 9 元拒绝） |
| 2 | 负向 | `tests/negative/concurrency/neg_packaged_task_nine_signature_args.cpp`（新增） | concurrency-arity（packaged_task 9 元签名不完整类型） |
| 3 | 负向 | `tests/negative/concurrency/neg_call_once_nine_args.cpp`（新增） | concurrency-arity（call_once 9 元拒绝） |
| 4 | 负向 | `tests/negative/concurrency/neg_thread_nine_args.cpp`（新增） | concurrency-arity（thread 9 元拒绝） |
| 5 | 负向 | `tests/negative/smart_ptr/neg_make_shared_nine_args.cpp`（新增） | smart_ptr-工厂arity |
| 6 | 负向 | `tests/negative/smart_ptr/neg_make_unique_nine_args.cpp`（新增） | smart_ptr-工厂arity |
| 7 | 单元 | `unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, PublicBaseClassIsObservable)`（新增） | atomic-公开基类 |
| 8 | 单元 | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, AliasTemplateIdentityBoundary)`（新增） | chrono-ratio-alias |
| 9 | 单元 | `unit/concurrency/future_test.cpp:TEST(FutureStatus, ScopedEnumSimulationBoundary)`（新增） | concurrency-enum模拟 |
| 10 | 单元补强 | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, ModAssignRepBoundary)`（`%= 3.7` 隐式转换） | chrono-mod-assign |
| 11 | 单元补强 | `unit/error/error_code_condition_test.cpp:TEST(ErrorCode, TraitsAndCustomEnumConversion)`（双特化） | error-trait |

- 新增负向用例均以 `g++ -std=c++98 -pedantic-errors -I include -c` 实测：**必须编译失败**
  且 error 诊断命中 `NEG-EXPECT`（`no matching function|incomplete type|…`），由
  `tools/run_negative_tests.py --gate` 统一复核。

## 6. 门禁与复现

复现命令（仓库根，串行、每条 ≤2 核；本机 g++ 15.2 / clang++ 22.1 / Python 3.14）：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build -j2
ctest --test-dir build -j2 -LE cxx14_timing          # 默认并行（时序用例单独 -j1 -L cxx14_timing）
ctest --test-dir build -j2 -L cxx14_infra            # 负向/契约/平台/层/覆盖率门禁
python3 -m pytest tools/tests -q                     # tools 全量 pytest
python3 tools/tools_audit.py --repo . --gate         # tools 质量（CPD/PMD-lite）
python3 tools/check_contract_refs.py --repo .        # 契约覆盖对账
python3 tools/platform_guard.py --repo . --gate      # 平台层
python3 tools/layer_guard.py --repo . --gate         # 头文件分层
python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --gate   # 负向用例
python3 tools/coverage_report.py --build-dir build-cov --gate            # 覆盖率 100%（见下）
```

覆盖率（公开接口 100% 行/分支，0 失效例外）构建：

```bash
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON
cmake --build build-cov -j2
ctest --test-dir build-cov -j2 -L cxx14_public
python3 tools/coverage_report.py --build-dir build-cov --gate
```

> 实测结果见下方「门禁记录」（2026-12-15 本分支实测）；`SKIP` 不计 PASS。

### 6.1 门禁记录（本分支实测，2026-12-15）

| 门禁 | 命令 | 结果 |
|---|---|---|
| 默认 ctest | `ctest --test-dir build -j2 -LE cxx14_timing` | **250/250 PASS**（0 failed） |
| 时序 ctest | `ctest --test-dir build -j1 -L cxx14_timing` | **4/4 PASS** |
| infra 门禁 | `ctest --test-dir build -j2 -L cxx14_infra` | **13/13 PASS**（负向/布局/包含/纯净度/契约/fake-green/平台/层/标准依赖/安装导出/tools 审计/api 清单） |
| 负向用例 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --gate` | **272 项 PASS，FAIL 0**（含本次新增 6 条 9 元负向） |
| tools pytest | `python3 -m pytest tools/tests -q` | **1309 passed** |
| tools_audit | `python3 tools/tools_audit.py --repo . --gate [--profile tests]` | **PASS**（PMD-lite 0 违规、CPD 0 重复块、例外 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo .` | PASS（新增契约标记均指向真实 A/B 行） |
| 平台/层/布局 | `platform_guard` / `layer_guard` / `check_layout` / `check_test_includes` / `test_purity` | 全 PASS（平台 10 项、头文件 158 违规 0、测试包含 824 条 0 细粒度） |
| 覆盖率 | `cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON` + `ctest -L cxx14_public`（224/224 PASS）+ `ctest -L cxx14_coverage` | **PASS：行 14485/14485（100.0%）、分支 2599/2599（100.0%）**；17 模块全 100%，聚合头模块 `memory`（0 可执行行）已登记 |
| 覆盖率例外锚点 | `docs/test-contract/error.coverage-exceptions` | **重映射 1 条**：`system_error.hpp:503 → :515`（`is_error_condition_enum<errc>` 特化插入 12 行导致行号漂移；规范化 sha 不变 `c2b7df6201fd`，人工复核后重新登记） |

- 覆盖率门禁明细：以 `coverage_gate` 的 CTest 结果为准（`build-cov` 的 `ctest -L cxx14_coverage`）；
  `SKIP` 不计 PASS。
- 1.0.4 A 未破坏：error std 异常层级（§11）与 concurrency allocator-aware（§7.4）用例在 250/250 中全 PASS。

## 7. 纪律与未决

- 仅修改 runtime 相关 `include/{atomic,chrono,concurrency,error,smart_ptr}`、`tests/`、
  `docs/test-contract/` 与 `docs/API分析/api-surface/b-actions/`；未改动其它模块源码/契约。
- 不破坏 1.0.4 A：`error` 的 A 实现（std 异常层级 alias）与 concurrency allocator-aware 未动；
  新增 trait 特化不改变既有 `error_condition` 构造/赋值语义（仅新增 `is_error_condition_enum<errc>`
  可观察值）。
- 未决（交 lead/1.0.6 文档统一轮）：
  1. chrono 契约 #4–#7 类列（A→B）与 concurrency #1/#7/#9/#16/#17/#21/#25/#26 类列
     （A→B）的文字同步——本组已在 §4.2/§4.3 登记分类结论，改表列留待 task-8 统一；
  2. `CXX14_ATOMIC_BASE`/`CXX14_ATOMIC_FLAG_BASE` 是否彻底 detail 化（影响自由函数形参拼写/
     布局观测）——1.0.3 已交 lead 裁决，本组按 B 保留。
- 1.0.5 B-UP2（chrono `%=`）复核结论：**不升级**，理由见 §3.2。
