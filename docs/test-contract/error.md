# error 模块测试契约（`<cxx14/error/error.hpp>`）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `error`（聚合头 `#include <cxx14/error/error.hpp>`） |
| 公开头文件 | `include/cxx14/error/error.hpp`（40 行）、`include/cxx14/error/exception.hpp`（630 行）、`include/cxx14/error/system_error.hpp`（750 行）；共 **3** 个公开头（排除 `detail/`；合计 1420 行） |
| 标准依据 | `[exception]` 18.8（`exception_ptr`/`nested_exception`：18.8.5/18.8.6）、`[syserr]` 19.5（`error_category`/`error_code`/`error_condition`/`system_error`/`errc`）、`[bad.exception]` 18.8.2、`[new]`/`[stdexcept]`/`[type.info]`（标准异常层级与辅助名，**C++98 inherited / forwarding**：`using` 别名直接转发宿主 C++98 实体，不是重实现）、`[depr.exception]`（C++11/17 废弃项） |
| 参考实现 | GCC 6.4 libstdc++ C++14 分支：`bits/exception_ptr.h`、`bits/nested_exception.h`、`<system_error>`、`src/system_error.cc`（vendored 于 `third_party/gcc-6.4/`；勘误：实际位置为 `src/` 根下，非 `src/c++11/`）；标准异常层级 `using` 名单对应 `<stdexcept>`/`<new>`/`<typeinfo>` 的 C++98 宿主实体 |
| 测试目录 | `tests/unit/error/`（13 个 TU + 1 个共享辅助头 / **112 个 TEST**）；`tests/cxx14/error/`（6 个 TU + 1 个辅助 TU / **35 个 TEST**：既有 noexcept 5 + 1.1.6 constexpr/auto/返回类型 4 + 1.1.7 override/final 9 + 1.1.8 标准属性/对齐/TLS 5 + 1.1.9 声明与链接 5 + 1.1.10 类型/成员/模板属性 7）；`tests/negative/error/`（**28** 条负向用例：既有 23 + 1.1.9 默认实参约束 3 + 1.1.10 P0 约束面 2）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **C++98 inherited / forwarding 交付（using 别名，非重实现）**：契约 53 行（A 39 / B 6 / C 4 / D 4）+ 边界表 B1–B5；`tests/unit/error/` 13 个 TU + 1 辅助头 / **112 TEST**；`tests/cxx14/error/` 6 个 TU + 1 辅助 TU / **35 TEST**；负向 **24** 条（1.1.11 删 4 条 N3 后）。1.1.6 constexpr / auto / 返回类型复核见 §14（P0 1 项已修）；1.1.7 virtual / override / final 复核见 §15（P0 1 项已修）；1.1.8 标准属性 / 对齐 / TLS 复核见 §16（P0 0 项、B 6 项、C 4 项；ctest 17/17 绿）；1.1.9 声明与链接复核见 §17（P0 1 项已修、P1 0 项、P2 3 项、B1–B3；ctest 22/22、负向 26/26）；1.1.10 类型 / 成员 / 模板属性复核见 §18（P0 1 项已修、P1 0 项、P2 3 项、B4/B5 新登记、B1–B3 沿用、C 4 项沿用；ctest 20/20、负向 28/28、契约 5/5、纯度 16/16 实测）；契约对账 `python3 tools/check_contract_refs.py --repo . --module error`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module error --gate` 输出为准 |

**A/B/C/D 计数**：A 类 39 行、B 类 6 行、C 类 4 行、D 类 4 行（共 53 行）。其中 17 行 A 类为 **C++98 inherited / forwarding**：标准异常层级/辅助名是 C++98 宿主既有实体（`using` 别名，直接转发、不重实现）。**1.0.4 A 合计 = 102（65 inherited-forward + 37 C++14 delta：container 23 + concurrency 12 + bit_not 2）**；C 类 2 行（`get_new_handler`、`type_info::hash_code`）、D 类 1 行（`bad_array_new_length`）。

**§1.4 1.1.9/1.1.10 B 类边界**：另登记边界 5 条（B1–B3 为 1.1.9、B4/B5 为 1.1.10；表头含「契约点」，由 `check_contract_refs.py` 计为 B 边界行、不计入 §1 的 53 行 A/B/C/D；逻辑合计 58 行）。

构建/验证命令（均在本 worktree 内，独立构建目录 `build-cov`）：

```bash
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov -j2
ctest --test-dir build-cov -L cxx14_module_error
python3 tools/coverage_report.py --build-dir build-cov --module error --gate
python3 tools/run_negative_tests.py --repo .
python3 tools/test_purity.py --repo .
```

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已测）；C = C++98 不可诚实模拟（显式不提供，负向证明）；D = 标准已废弃/移除（不提供，负向证明）。
> 「测试用例」列的文件均在 `tests/unit/error/`；负向文件在 `tests/negative/error/`。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::exception`（using `::std::exception`） | A | `[exception]` | 标准异常基类，`what()` | 直接 using 宿主类型，不重复定义 | `what() noexcept` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, RethrowPreservesDynamicType)`；`unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, ExceptionAliasIsHostException)` | `[x]` |
| 2 | `cxx14::bad_exception`（using） | A | `[bad.exception]` 18.8.2 | 标准 `bad_exception` 类型 | 直接 using | `what() noexcept` | O(1) | `unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, BadExceptionAliasIsHostBadException)` | `[x]` |
| 3 | `cxx14::terminate_handler` / `cxx14::set_terminate` / `cxx14::terminate`（using） | A | `[exception]` 18.8.1 | 设置/取得 terminate 处理器；调用处理器 | 直接 using 宿主 `::std::`；无 `get_terminate`（C 类，见 #23） | — | O(1) | `unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowNestedWithoutNestedTerminates)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowIfNestedEmptyBaseTerminates)`；`unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, SetTerminateRoundTrip)`；`unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, TerminateInvokesCurrentHandler)` | `[x]` |
| 4 | `cxx14::exception_ptr`（类整体：ABI 委托壳） | B | `[exception_ptr]` 18.8.5 | 持有/传递/重抛任意异常的不透明指针；空值语义 | **B 边界**：所有操作经 `detail/platform` 分派到宿主 ABI（Itanium：宿主 libstdc++ CXXABI_1.3.3 入口；MSVC：vcruntime `__ExceptionPtr*`）；不支持 ABI 的后端（`CXX14_ABI_ITANIUM_EH_AVAILABLE==0 && CXX14_ABI_MSVC_EH_AVAILABLE==0`）整族不提供 | 所有成员 `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, DefaultIsNullAndSafeBool)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)` | `[x]` |
| 5 | `exception_ptr::exception_ptr()` / 拷贝构造 / 拷贝赋值 / 析构 | A | 18.8.5 | 默认=空；拷贝=同一异常对象；析构释放引用 | ABI 引用计数在 detail 层 | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, DefaultIsNullAndSafeBool)`；`unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, CopySemantics)`；`unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, MultipleOwnersSurvive)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)` | `[x]` |
| 6 | `exception_ptr(const cxx14::tag<exception_ptr>&)` / `operator=(const tag&)` | B | —（扩展） | C++14 `exception_ptr(exception_ptr&&)` 语义的 C++98 载体：把源搬空 | **B 边界**：std API 无此重载；C++98 用 `cxx14::move(p)` 调用（`tag<T>` 载体） | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, TagMoveEmptiesSource)` | `[x]` |
| 7 | `exception_ptr(__safe_bool)` / `operator __safe_bool` / `operator!` | B | 18.8.5（`operator bool`） | C++11 `explicit operator bool` → C++98 安全 bool；空=假 | **B 边界**：安全 bool 允许 `bool b = p;` 隐式转 bool（C++11 `explicit operator bool` 的 C++98 载体），与 C++14 explicit 语义有差异；`__safe_bool` 为公开 typedef。**空值比较契约按 std 语义（`HUNT-R1-C7-01` 已修复并随基线合入）**：`p == 0` / `0 == p` / `p != 0` / `0 != p`（以及 **C++14 标准模式**下——`-std=c++14`/MSVC `/std:c++14`，或默认 C++14 模式编译——的 `p == nullptr`；标准由 `operator==(exception_ptr, exception_ptr)` + 空指针常量转换成立）均**可编译且语义为空判断**；回归用例 `tests/regression/error/hunt_r1_c7_01_test.cpp:TEST(ErrorRegression, HuntR1C701ExceptionPtrNullComparison)` 锁定四方向 + `NULL` 形态 | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, DefaultIsNullAndSafeBool)`；`unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, ConstructFromZeroIsNull)`；`unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, SafeBoolDummyCallableThroughPointer)`；`regression/error/hunt_r1_c7_01_test.cpp:TEST(ErrorRegression, HuntR1C701ExceptionPtrNullComparison)` | `[x]` |
| 8 | `exception_ptr::swap` / `cxx14::__exception_ptr::swap`（ADL 自由函数） | A | 18.8.5 | 交换两个指针（含非空↔非空） | 自由 swap 在 `cxx14::__exception_ptr`，经 ADL 可见 | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, SwapKeepsIdentity)` | `[x]` |
| 9 | `operator==` / `operator!=`（exception_ptr） | A | 18.8.5 | 比较是否指向**同一异常对象** | — | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, EqualityComparesExceptionIdentity)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)` | `[x]` |
| 10 | `exception_ptr::CXX14_EXCEPTION_TYPE_CXA()` | B | —（扩展；对应 libstdc++ 私有 `__cxa_exception_type`） | 返回动态类型 `const std::type_info*`；空指针→null | **B 边界**：std C++14 无公开等价物；GNU 宿主委托 `_ZNKSt15__exception_ptr13exception_ptr20__cxa_exception_typeEv`；MSVC 研究回退返回 null（`detail/platform/abi/msvc.hpp` 文档化） | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, MakeExceptionPtrAndType)` | `[x]` |
| 11 | `cxx14::current_exception()` | A | 18.8.5 | catch 内捕获当前异常；无/foreign→空 | 宿主 ABI 委托（B 类整体见 #4）；重抛后 catch 外必须为空（BUG-error-006 回归） | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, CurrentExceptionInsideCatch)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, WorkerExceptionPropagatesThroughFuture)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)` | `[x]` |
| 12 | `cxx14::rethrow_exception(exception_ptr)` | A | 18.8.5 | 重抛所指异常，保留动态类型；**空 `exception_ptr` 属标准前置条件违反（UB），不承诺 terminate**（实测 cxx14 与宿主 std 同为段错误；库不做运行期检查） | 末尾防御性 abort 不可达；空指针 UB 面见 §7.10（`HUNT-R1-C7-L2` 已收口原「空指针→terminate」过度承诺） | `[[noreturn]]` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, RethrowPreservesDynamicType)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, NestedExceptionRoundTripsThroughExceptionPtr)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)` | `[x]` |
| 13 | `cxx14::make_exception_ptr<_Ex>(_Ex)` | B | 18.8.5 | 以副本构造 exception_ptr（不抛） | **B 类旧编译器环境边界**：现代 GCC/libstdc++（实测 5.4/15.2）上实参/内部拷贝抛异常时由内部 catch 包装成 exception_ptr；g++4.4.7/libstdc++4.4.7 上 throw 表达式拷贝构造抛出时按 `[except.throw]` 可能直接 terminate（`terminate called without an active exception`），**不承诺**该路径（库侧 R22 已登记）；空实参类型必须可拷贝 | `throw()` | O(1) | `unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, MakeExceptionPtrAndType)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, MakeExceptionPtrFeedsFutureDirectly)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)` | `[x]` |
| 14 | `cxx14::nested_exception`（类：默认构造捕获 `current_exception`；拷贝/赋值；`virtual ~nested_exception() throw()`；`rethrow_nested()`；`nested_ptr()`） | A | `[except.nested]` 18.8.6 | 默认构造（catch 内）捕获当前异常；`rethrow_nested` 重抛内层，无内层→terminate；`nested_ptr` 返回指针 | BUG-error-003 修复点：`_Nested_exception` 显式 `~_Nested_exception() throw()` | ctor/assign `throw()`；`rethrow_nested` 不返回 | O(1) | `unit/error/error_nested_test.cpp:TEST(ErrorNested, DefaultConstructorOutsideCatchIsEmpty)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, DefaultConstructorCapturesCurrentException)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, CopyAndAssignmentPreserveNestedPointer)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, VirtualDestructorRunsForDerived)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowNestedThrowsCapturedException)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowNestedWithoutNestedTerminates)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, NestedExceptionRoundTripsThroughExceptionPtr)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)` | `[x]` |
| 15 | `cxx14::throw_with_nested<_Tp>(const _Tp&)` | A | 18.8.6/8 | 类类型（非 nested 派生）→抛「同时派生自 T 与 nested_exception」的对象；非类类型 / 已派生 nested → 原样 `throw` | BUG-error-004：非类类型不得实例化 `public int`；BUG-error-003：用户声明析构（无 throw 规范）的类型可包装；**B 边界（继承 type_traits 文档化边界）**：私有派生自 `nested_exception` 的类型仅在**无 `__is_base_of` 内建的旧编译器回退路径**上触发 `is_base_of` 私有基类硬错误（现代 g++/clang/MSVC 走内建探测，行为与 std 一致：原样 throw / 无效果，见 §7 其它边界 1）。**窄 B 边界（签名副作用）**：形参写死 `const _Tp&`，数组实参衰变为 `const T*`（std C++14 转发形参衰变为 `T*`）——`catch (int*)` 捕不到、`catch (const int*)` 可捕获（`HUNT-R1-C7-L1` 登记，见 §7 其它边界 12）；**1.1.10 B4/B5（不修，登记）**：显式删除移动构造的 CopyOnly 负载可编译（本库只按标准要求 CopyConstructible；GCC 6.4/std 额外要求 move 构造而拒绝，§1.4 B4）；析构 `noexcept(false)` 用户负载可编译（`_Nested_exception` 显式 noexcept 析构；GCC 6.4/std 隐式析构更松被拒，§1.4 B5） | `[[noreturn]]` | O(1) | `unit/error/error_nested_test.cpp:TEST(ErrorNested, ThrowWithNestedWrapsClassType)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, ThrowWithNestedNonClassThrowsValue)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, ThrowWithNestedUserDeclaredDestructor)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, ThrowWithNestedDerivedThrowsAsIs)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, NestedExceptionRoundTripsThroughExceptionPtr)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedCopyOnlyPayloadBoundary)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedThrowingDestructorBoundary)` | `[x]` |
| 16 | `cxx14::rethrow_if_nested(const _Ex&)` | A | 18.8.6/9 | 若动态类型派生 `nested_exception` 且可转换→`rethrow_nested()`；否则无效果 | BUG-error-005：非多态/非类类型走 `const void*` 空实现（SFINAE 守卫）；私有派生类型同 #15 的 type_traits 边界 | — | O(1) | `unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowIfNestedRethrowsCaptured)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowIfNestedThroughBaseReference)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowIfNestedNonPolymorphicHasNoEffect)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowIfNestedNonClassHasNoEffect)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowIfNestedPolymorphicNonNestedHasNoEffect)`；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowIfNestedEmptyBaseTerminates)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, NestedExceptionRoundTripsThroughExceptionPtr)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)` | `[x]` |
| 17 | `cxx14::errc`（`struct errc { enum _enum {...}; }` + 78 个 errno 常量） | B | `[syserr.errc]` 19.5.2 | `errc::xxx` 与对应 `errno` 常量同值（条件编译项保留） | **B 边界**：C++98 无 scoped enum，`errc` 是 struct；`errc::xxx` 拼写与 std 一致，但 `errc` 类型自身不可构造/不可作枚举用（负向 `neg_error_errc_scoped_type.cpp`）；**1.1.10 P0 同族**：`errc{}` 值初始化（聚合 0）为合法表达式；补 `make_error_code(errc)`/`make_error_condition(errc)` 重载后 `error_condition ec = errc{};`、`ec = errc{}`、`error_condition(errc{})`、`make_error_condition(errc{})`、`make_error_code(errc{})` 与 GCC 6.4/std 同义（值 0 / generic_category）；类型层仍为 struct 模拟（非 enum、1 字节空聚合，`is_enum<errc>=false`、`is_empty<errc>=true`，负向 #12 继续锁定） | — | — | `unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrcConstantsMatchErrno)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ErrcValueInitAndScopedEnumBoundary)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrcValueInitMakeHelpersCxx98)` | `[x]` |
| 18 | `cxx14::is_error_code_enum<T>` / `is_error_condition_enum<T>`（含 `is_error_condition_enum<errc::_enum>` 特化） | A | `[syserr.errcat]` / `[syserr.syserr]` | 默认 false；用户可特化；errc 仅 condition 侧为 true | C++14 的 `std::is_error_*_enum` 是 `true_type/false_type` 派生，本库等价实现 | — | — | `unit/error/error_code_condition_test.cpp:TEST(ErrorCode, TraitsAndCustomEnumConversion)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, PublicTypeTraitsObservableFacts)`（1.1.10：公开类型实现定义属性/布局/对齐断言与运行期冒烟） | `[x]` |
| 19 | `cxx14::error_category`（类：默认 `constexpr throw()` 构造（C++14；C++98/11 展开为无 `constexpr` 的 `throw()` 构造，1.1.6 恢复 `constexpr`，见 §14）、`virtual ~error_category() throw()`、纯虚 `name()`/`message(int)`、虚 `default_error_condition`/`equivalent(int,cond)`/`equivalent(code,int)`、`operator` `</==/!=`、私有拷贝） | A | `[syserr.errcat]` 19.5.3 | 错误类别抽象基类；默认实现：`default_error_condition(i)=error_condition(i,*this)`；`equivalent(i,c)=default_error_condition(i)==c`；`equivalent(code,i)=*this==code.category() && code.value()==i`；比较按对象地址 | 拷贝构造/赋值私有（`= delete` 的 C++98 等价）；`operator<` 用指针序（标准 unspecified，与宿主实现一致） | 虚函数按条款：`default_error_condition`/`equivalent` `noexcept`；`name()` `noexcept`；`message()` 可抛 | O(1) | `unit/error/error_category_test.cpp:TEST(ErrorCategory, CategoryIdentityAndComparison)`；`unit/error/error_category_test.cpp:TEST(ErrorCategory, CategoryBaseVirtualDefaults)`；`unit/error/error_category_test.cpp:TEST(ErrorCategory, CategoryOverridesDispatched)`；`unit/error/error_category_test.cpp:TEST(ErrorCategory, VirtualDestructorRunsForDerived)`；`cxx14/error/error_cxx14_constexpr_return_test.cpp:TEST(ErrorConstexprReturnCxx14, ConstexprCategoryParityWithStd)` | `[x]` |
| 20 | `cxx14::generic_category()` / `system_category()` | A | `[syserr.errcat.objects]` 19.5.3.5 | 返回静态单例引用：`"generic"`（errno 文本）；`"system"`（系统错误）；system 的 `default_error_condition` 映射到 generic（`errno`→`errc`） | **B 边界**：`message()` 文本由宿主 `strerror`（MSG 文本跨平台/版本实现定义；MSVC 用 `strerror_s`，BUG-error-008）；测试对 `message()` 只做非空/自洽断言，不比对跨平台文本 | `throw()`（message 除外的虚函数） | O(1) | `unit/error/error_category_test.cpp:TEST(ErrorCategory, GenericAndSystemCategorySingletons)`；`unit/error/error_category_test.cpp:TEST(ErrorCategory, SystemCategoryConditionMapping)`；`unit/error/error_category_test.cpp:TEST(ErrorCategory, MessageTextAndStreamOperator)` | `[x]` |
| 21 | `cxx14::make_error_code(errc)` / `cxx14::make_error_code(errc::_enum)` / `cxx14::make_error_condition(errc)` / `cxx14::make_error_condition(errc::_enum)` | A | `[syserr.errcode.nonmembers]` / `[syserr.errcondition.nonmembers]` | `errc`（聚合值 0）或 `errc::_enum` → generic category 的 code/condition（值=实参值）；`errc{}` 与 `errc::_enum(0)` 同义 | GCC 6.4 `<system_error>:131/196/212/270` 同形：`errc` 重载为 **1.1.10 P0 修复**（`system_error.hpp:312/419`、`:438/505`）；修前 `error_condition ec = errc{};`/`error_condition(errc{})`/`make_error_condition(errc{})`/`make_error_code(errc{})` 因缺 `errc` 重载而硬错（比 GCC 6.4/std 严格）。`errc::_enum` 重载保留；均 `noexcept`、返回按值。 | `throw()` | O(1) | `unit/error/error_code_condition_test.cpp:TEST(ErrorCode, MakeErrorCodeAndConditionFromErrc)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrcValueInitMakeHelpersCxx98)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ErrcValueInitAndMakeHelpers)` | `[x]` |
| 22 | `cxx14::error_code`（类：默认=0/system；`(int,const error_category&)`；模板枚举构造（`enable_if<is_error_code_enum>`）；`assign`/`clear`/`operator=(enum)`；`value`/`category`/`default_error_condition`/`message`；安全 bool） | A | `[syserr.errcode]` 19.5.5 | 错误码 = 值 + 类别；`clear()` 归零并置 system；`message()` 委托类别；安全 bool（`value!=0`） | 模板枚举转换只接受 `is_error_code_enum` 为 true 的枚举（负向 `neg_error_code_from_errc.cpp`）；`errc`/`error_condition`→`error_code` 无转换（负向 2 条）；安全 bool B 边界见 #7 同款；**1.1.10 P0 约束面**：`error_code` 不得由 `errc{}` 值初始化（`is_error_code_enum<errc>` 为 false；负向 `neg_error_code_errc_brace.cpp`），`error_code(errc::_enum, 0)` 仍拒（1.1.9 B1 不回退）；实现定义属性（标准布局、平凡可拷贝、非字面/POD、成员与析构 noexcept）按 GCC 6.4 基线锁定 | `throw()` 除 `message()` | O(1) 除 message（类别定义） | `unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrorCodeConstructionAndObservers)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrorCodeAssignClearAndEnum)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, SafeBoolBoundaries)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ComparisonBranchCoverage)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, SystemErrorPropagatesAcrossThreadViaPromise)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ErrorCodeKeepsErrcRejected)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, PublicTypeTraitsObservableFacts)` | `[x]` |
| 23 | `cxx14::error_condition`（类：默认=0/generic；`(int,const error_category&)`；模板枚举构造（`enable_if<is_error_condition_enum>`）；`assign`/`clear`/`operator=(enum)`；`value`/`category`/`message`；安全 bool） | A | `[syserr.errcondition]` 19.5.6 | 可移植错误条件 = 值 + 类别；默认 generic；`clear()` 归零并置 generic | 同 #22 的约束方向；`errc` 直接 `error_condition ec = errc::x` 合法（`is_error_condition_enum` 特化）；**1.1.10 P0 修复**：`error_condition` 接受 `errc{}`（值 0/generic，`is_constructible<error_condition, errc>` 为 true、`is_convertible<errc, error_condition>` 为 true）及 `errc` 模板枚举路径；`error_condition(errc{}, 0)` 等越权第二实参仍拒（负向 `neg_error_condition_errc_brace_arg.cpp`）；实现定义属性同 #22 | 同 #22 | O(1) 除 message | `unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrorConditionConstructionAndObservers)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, SafeBoolBoundaries)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ComparisonBranchCoverage)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ErrorConditionAcceptsErrcValueInit)`；`cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ErrcValueInitAndMakeHelpers)` | `[x]` |
| 24 | 非成员比较 `operator==/!=/`：code↔code、code↔condition、condition↔code、condition↔condition | A | `[syserr.comparison]` 19.5.7 | code↔condition 等价：两侧类别的 `equivalent` 任一为真；同类别比较 = 类别相同且值相同；`operator<` 先类别后值 | **BUG-ERROR-009 已修复（2026-12-07）**：`system_category().equivalent(code,int)` 现为 C++14 `[syserr.errcat.virtuals]/7` 默认实现 `*this == code.category() && code.value() == i`（不再把 generic-category code 误判等价）；回归用例锁定该方向 | `throw()` | O(1) | `unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ComparisonBranchCoverage)`；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, KnownBugSystemCategoryEquivalentCode)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, SystemErrorPropagatesAcrossThreadViaPromise)` | `[x]` |
| 25 | `operator<<(std::basic_ostream&, const error_code&)` | A | `[syserr.errcode.nonmembers]` | 输出 `category().name() + ':' + value` | — | 可抛（ostream 状态） | O(1) | `unit/error/error_category_test.cpp:TEST(ErrorCategory, MessageTextAndStreamOperator)` | `[x]` |
| 26 | `cxx14::system_error`（类：`system_error(error_code=error_code())`；`(error_code,const string&)`；`(error_code,const char*)`；`(int,const error_category&,const string&)`；`(int,const error_category&,const char*)`；`(int,const error_category&)`；`virtual ~system_error() throw()`；`code()`；`what()`） | A | `[syserr.syserr]` 19.5.8 | 异常携带 `error_code`；`what()` = 类别 message，带 what 参数时为 `what + ": " + message`；可被 `std::runtime_error` 捕获 | BUG-error-007 修复：`-fno-exceptions` 下 `__throw_system_error` 退化为 abort（B 类，见 §8）；what 文本依赖 message（B 边界见 #20） | 构造可抛（string 分配）；`what()` `noexcept` | O(1) 除 message | `unit/error/error_system_error_test.cpp:TEST(ErrorSystemError, SystemErrorConstructors)`；`unit/error/error_system_error_test.cpp:TEST(ErrorSystemError, SystemErrorCaughtAsRuntimeError)`；`unit/error/error_system_error_test.cpp:TEST(ErrorSystemError, SystemErrorCodeAccessorAndVirtualDestructor)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, SystemErrorPropagatesAcrossThreadViaPromise)` | `[x]` |
| 27 | `cxx14::__throw_system_error(int)` + `using detail::error::__throw_runtime_error/__throw_invalid_argument/__throw_out_of_range/__throw_logic_error` | A | `[except.throw]` / `[syserr]` 附属 | 抛出对应标准异常（`system_error`/`runtime_error`/`invalid_argument`/`out_of_range`/`logic_error`），`-fno-exceptions` 时退化 abort | B 类平台/编译开关边界见 §8；`__throw_*` 是跨模块共享助手（owner=error，经聚合头导出） | `[[noreturn]]` | O(1) | `unit/error/error_system_error_test.cpp:TEST(ErrorSystemError, ThrowHelpers)`；`unit/error/error_system_error_test.cpp:TEST(ErrorSystemError, ThrowSystemErrorHelper)` | `[x]` |
| 28 | `cxx14::uncaught_exception()` | D | `[depr.exception]`（C++17 废弃/C++20 移除） | 不提供、不转发（库内部直接调 `::std::uncaught_exception`） | — | — | — | 负向 `neg_exception_uncaught_exception.cpp`（NEG-EXPECT `is not a member of\|has not been declared`） | `[x]` |
| 29 | `cxx14::unexpected` / `unexpected_handler` / `set_unexpected` | D | `[depr.exception]`（C++11 废弃/C++17 移除） | 不提供 | — | — | — | 负向 `neg_exception_unexpected.cpp`、`neg_exception_set_unexpected.cpp` | `[x]` |
| 30 | `cxx14::copy_exception` | D | `[depr.exception]`（由 `make_exception_ptr` 取代） | 不提供 | — | — | — | 负向 `neg_exception_copy_exception.cpp` | `[x]` |
| 31 | `cxx14::get_terminate()` | C | `[exception]` 18.8.1（C++11 新增） | 不提供：C++98 的 `set_terminate` 返回值即可实现常规用例，`get_terminate` 无 C++98 宿主等价物（GCC 6.4 的 C++14 分支 `using` 名单同样没有它） | — | — | — | 负向 `neg_exception_get_terminate.cpp` | `[x]` |
| 32 | `hash<error_code>` 特化 | C | `[unord.hash]`/`[syserr]`（C++11 新增，System_error 模块内承诺） | 不提供：C++11 `std::hash<error_code>` 特化跳过（`system_error.hpp` 头注释口径）；`cxx14::hash` 对 error_code 无特化，实例化会因无可用转换而编译失败 | — | — | — | 负向 `neg_hash_error_code.cpp`（`invalid .*static_cast\|static_cast.*size_t`） | `[x]` |
| 33 | 聚合头 `error.hpp` 自足性（两个细头 + `detail/error/throw_helpers.hpp`） | A | —（模块组织） | 只包含聚合头即可使用全部公开面；无宏/ODR 哨兵 | 聚合头本身不计覆盖率分母 | — | — | `unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, AggregationHeaderWorks)` | `[x]` |
| 34 | `cxx14::bad_alloc`（class + `bad_alloc()` + `virtual ~bad_alloc()` + `what()`；using `::std::bad_alloc`） | A | `[new]`/`[bad.alloc]` 18.4.2.1 | 内存分配失败异常；`what()` 描述实现定义 | **A = 同一宿主实体（C++98 inherited / forwarding）**（直接 using；与 `exception`/`bad_exception` 同口径，不重复定义）；可被 `std::bad_alloc`/`std::exception` 捕获 | `what() throw()`（宿主） | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, BadAllocAliasIsHostEntity)` | `[x]` |
| 35 | `cxx14::bad_cast`（class + 构造 + 析构 + `what()`；using） | A | `[type.info]`/`[bad.cast]`（C++11 语义，C++98 宿主已提供） | `dynamic_cast` 引用失败异常 | 同一宿主实体；`what()` 文本实现定义（只断言非空） | `what() throw()`（宿主） | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, BadCastAliasIsHostEntity)` | `[x]` |
| 36 | `cxx14::bad_typeid`（class + 构造 + 析构 + `what()`；using） | A | `[type.info]`/`[bad.typeid]` | 对空指针解引用 `typeid` 抛出的异常 | 同一宿主实体；`what()` 文本实现定义（只断言非空） | `what() throw()`（宿主） | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, BadTypeidAliasIsHostEntity)` | `[x]` |
| 37 | `cxx14::logic_error`（class + `(const ::std::string&)`/`(const char*)`/拷贝构造 + 析构 + `operator=` + `what()`；using） | A | `[stdexcept]`/`[logic.error]` 19.2 | 逻辑错误基类；`what()` 返回构造实参 | 同一宿主实体；拷贝构造/赋值 `throw()` | `what()` 不抛（宿主 `noexcept`） | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, LogicErrorAliasIsHostEntity)` | `[x]` |
| 38 | `cxx14::domain_error`（class + 2 构造 + 析构；using） | A | `[stdexcept]`/`[domain.error]` 19.2 | 定义域错误；派生 `logic_error` | 同一宿主实体；两构造 `explicit` | `what()` 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, DomainErrorAliasIsHostEntity)` | `[x]` |
| 39 | `cxx14::invalid_argument`（class + 2 构造 + 析构；using） | A | `[stdexcept]`/`[invalid.argument]` 19.2 | 非法实参；派生 `logic_error` | 同一宿主实体；两构造 `explicit` | `what()` 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, InvalidArgumentAliasIsHostEntity)` | `[x]` |
| 40 | `cxx14::length_error`（class + 2 构造 + 析构；using） | A | `[stdexcept]`/`[length.error]` 19.2 | 超出可表示长度；派生 `logic_error` | 同一宿主实体；两构造 `explicit` | `what()` 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, LengthErrorAliasIsHostEntity)` | `[x]` |
| 41 | `cxx14::out_of_range`（class + 2 构造 + 析构；using） | A | `[stdexcept]`/`[out.of.range]` 19.2 | 越界访问；派生 `logic_error` | 同一宿主实体；两构造 `explicit` | `what()` 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, OutOfRangeAliasIsHostEntity)` | `[x]` |
| 42 | `cxx14::overflow_error`（class + 2 构造 + 析构；using） | A | `[stdexcept]`/`[overflow.error]` 19.2 | 算术上溢；派生 `runtime_error` | 同一宿主实体；两构造 `explicit` | `what()` 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, OverflowErrorAliasIsHostEntity)` | `[x]` |
| 43 | `cxx14::range_error`（class + 2 构造 + 析构；using） | A | `[stdexcept]`/`[range.error]` 19.2 | 区间错误；派生 `runtime_error` | 同一宿主实体；两构造 `explicit` | `what()` 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, RangeErrorAliasIsHostEntity)` | `[x]` |
| 44 | `cxx14::runtime_error`（class + `(const ::std::string&)`/`(const char*)`/拷贝构造 + 析构 + `operator=` + `what()`；using） | A | `[stdexcept]`/`[runtime.error]` 19.2 | 运行时错误基类；`what()` 返回构造实参 | 同一宿主实体；拷贝构造/赋值 `throw()` | `what()` 不抛（宿主 `noexcept`） | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, RuntimeErrorAliasIsHostEntity)` | `[x]` |
| 45 | `cxx14::underflow_error`（class + 2 构造 + 析构；using） | A | `[stdexcept]`/`[underflow.error]` 19.2 | 算术下溢；派生 `runtime_error` | 同一宿主实体；两构造 `explicit` | `what()` 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, UnderflowErrorAliasIsHostEntity)` | `[x]` |
| 46 | `cxx14::type_info`（class + `virtual ~type_info()` + `name()` + `before()` + `operator==` + `operator!=`；using `::std::type_info`） | A | `[type.info]` 18.7.1 | RTTI 类型描述：`name()` 实现定义 NTBS；`before()` 实现定义 collation；`==`/`!=` 按类型身份 | 同一宿主实体（编译器创建的 `typeid` 对象即 `std::type_info`，保证跨 TU/跨模块 `typeid` 比较一致）；C++11 `hash_code` 不提供（#52） | 全部成员 `noexcept`（宿主） | O(1)/O(len)（宿主实现定义） | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, TypeInfoAliasIsHostEntity)` | `[x]` |
| 47 | `cxx14::nothrow_t`（struct + `explicit nothrow_t()`；using） | A | `[new]`/`[new.delete]` 18.4.1 | `nothrow` 分配重载的标签类型 | 同一宿主实体；默认构造 | 不抛 | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, NothrowTAliasIsHostEntity)` | `[x]` |
| 48 | `cxx14::nothrow`（variable；using `::std::nothrow`） | A | `[new]`/`[new.delete]` 18.4.1 | `nothrow_t` 全局常量 | 同一宿主实体（地址相同） | — | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, NothrowVariableIsHostEntity)` | `[x]` |
| 49 | `cxx14::new_handler`（type_alias `void (*)()`；using） | A | `[new.handler]` 18.6.1 | 分配失败处理器函数指针类型 | 同一宿主实体 | — | — | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, NewHandlerAliasIsHostEntity)` | `[x]` |
| 50 | `cxx14::set_new_handler(new_handler) throw()`（function；using） | A | `[new.handler]` 18.6.1 | 安装分配失败处理器，返回旧处理器 | 同一宿主函数（函数指针同一性） | `throw()`（宿主） | O(1) | `unit/error/error_std_exception_hierarchy_test.cpp:TEST(ErrorStdExceptionHierarchy, SetNewHandlerAliasIsHostEntity)` | `[x]` |
| 51 | `cxx14::get_new_handler()` | C | `[new.handler]` 18.6.1（C++11 新增） | 不提供：C++98 宿主 `<new>` 无查询接口（C++98 可用 `set_new_handler(0)` 往返，但无标准查询入口） | — | — | — | 负向 `neg_error_get_new_handler.cpp` | `[x]` |
| 52 | `cxx14::type_info::hash_code()` | C | `[type.info]` 18.7.1（C++11 新增） | 不提供：C++98 宿主 `std::type_info` 无 `hash_code` 成员（cxx14 是宿主实体 using 别名，故同样没有） | — | — | — | 负向 `neg_error_type_info_hash_code.cpp` | `[x]` |
| 53 | `cxx14::bad_array_new_length` | D | `[new]`/`[bad.array.new.length]`（C++11 新增；政策 D） | 不提供：C++98 可实现但本库按 1.0.3 分类 F3 作为政策 D 项不提供（`error` 模块只 using 宿主 C++98 `<new>` 公开面） | — | — | — | 负向 `neg_error_bad_array_new_length.cpp` | `[x]` |

### 1.4 1.1.9/1.1.10 B 类边界（task-224 / task-244）

> 逐条登记、不判缺陷；不计入 §1 的 53 行 A/B/C/D。表头含「契约点」，由 `check_contract_refs.py` 计为 B 边界行；测试证据列由 `// CONTRACT: error:B1` 等标记回填。B1–B3 为 1.1.9 登记（行号按 1.1.9 基线；1.1.10 P0 在 `system_error.hpp` 前置新增 27 行，当前行号偏移 +27）；B4/B5 为 1.1.10 新登记。

| # | 契约点 | 类 | 标准条款 | 语义/边界 | 测试证据 |
|---|---|---|---|---|---|
| B1 | 枚举模板构造的默认实参约束载体（P0 已修） | B | `[syserr.errcode.constructors]` 19.5.2.2 / `[syserr.errcondition.constructors]` 19.5.3.2 | GCC 6.4 把约束写在模板默认实参（`<system_error>:145-149`/`:223-227`）；C++98 无模板默认实参，改为 `detail::error::__error_ctor_pass` 类类型默认实参（`system_error.hpp:339-346`（1.1.9 基线 `:312-319`）：无数据成员空类，默认/拷贝构造私有，`friend error_code/error_condition`）。合法单参 `error_condition(errc)` 与 ADL `error_code(user_errc)` 保留；越权第二实参 `(errc, 0)`、`(errc, {})`、`(errc, nullptr)`、`(errc, int/double/bool)`、`(user_errc, 0)` 被拒；`is_constructible`/`is_convertible`/`is_nothrow_constructible` 与 GCC 6.4/std 同值。诊断措辞/内部类型名不同但可观察拒绝性等价；不新增公开设施、不按 `__cplusplus` 分支。 | `cxx14/error/error_cxx14_link_odr_test.cpp:119`（约束矩阵）+ `:409` 同文件 TEST（`DefaultArgumentsAndMakeHelpersFollowGcc64`）；负向 `neg_error_condition_extra_arg.cpp`、`neg_error_condition_brace_arg.cpp`、`neg_error_code_enum_extra_arg.cpp` |
| B2 | `error_category::operator<` 裸指针序（沿用 1.1.7 B③，不重开） | B | `[syserr.errcat.nonvirtuals]` 19.5.2.4 | 本库用裸指针 `this < &__other`（GCC 6.4 `<system_error>:113-115` 用 `less<const error_category*>`）；同类别按 value 序、跨类别按 &category 地址序；跨类别顺序由地址决定、不承诺与 std/其它实现一致；测试只断言同类别 `<` 与 `==`/`!=` 一致性。 | `unit/error/error_linkage_odr_test.cpp:138` + `cxx14/error/error_cxx14_link_odr_test.cpp:452`（`DefaultArgumentsAndMakeHelpersFollowGcc64`） |
| B3 | 声明与链接的 C++98 兼容载体（inline/单例/using/静态成员） | B | `[syserr.errcat.objects]` 19.5.2.5、`[syserr.syserr]` 19.5.6、`[exception]` 18.8 | GCC 6.4 的 category 单例为库 TU 内命名空间作用域 static（`src/system_error.cc`）；本库 header-only 用 inline 函数局部静态（`system_error.hpp:686-691`，1.1.9 基线 `:670-676`；C++98 标准保证跨 TU 同实体）；`using ::std::` 别名 22 处转发宿主实体；`nested_exception` 拷贝构造/赋值与 `_Nested_exception` 仅 `const&` 构造为 C++98 载体（GCC 6.4 `bits/nested_exception.h:61-95` 用 `= default`/右值构造，可观察语义等价）；`CXX14_EXCEPTION_TYPE_CXA()` 为成员函数名（非宏）；`_M_message` 双虚 ABI 不复刻；无 `extern "C"`/`extern template`/显式实例化/匿名命名空间/命名空间 `static`/类外静态数据成员定义/隐藏友元泄漏；`CXX14_TT_CXX11` 存在但公开头不按 `__cplusplus` 分支。 | `unit/error/error_linkage_odr_test.cpp:103` + `cxx14/error/error_cxx14_link_odr_test.cpp:409/579/704/812`（2-TU 各 5 TEST）；既有 `regression/error/hunt_r1_c7_01_test.cpp` |
| B4 | 用户 CopyOnly 类型（显式删除移动构造）经 `throw_with_nested` | B | `[except.nested]` 18.8.6 | `throw_with_nested` 标准只要求 `CopyConstructible`；本库条件仅 `!is_class \|\| is_base_of<nested_exception> \|\| is_final`（`exception.hpp:532-552`），无 `is_move_constructible` 静态断言，可编译并保留 nested 往返（`rethrow_if_nested` 运行期要求负载类型多态）。GCC 6.4/std 额外要求 `is_move_constructible`（`bits/nested_exception.h:124-126`；断言文案仍写 CopyConstructible）而拒绝显式删除移动构造的类型；不修，登记 B4。 | `cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedCopyOnlyPayloadBoundary)`（标记 `// CONTRACT: error:B4`） |
| B5 | 析构 `noexcept(false)` 的用户类型经 `throw_with_nested` | B | `[except.nested]` 18.8.6 | 本库 `_Nested_exception` 显式 `~_Nested_exception() noexcept override`（1.1.7 引入，`exception.hpp:478-507`）；用户基类析构 `noexcept(false)` 时派生析构声明更严 `noexcept` 覆盖仍合法可编译。GCC 6.4/std 的隐式析构异常规范取各基类并集（`noexcept(false)`），覆盖 `nested_exception` 的 `noexcept` 虚析构被判「looser exception specification」而拒绝。1.1.7/1.1.8 既有语义，不修，登记 B5。 | `cxx14/error/error_cxx14_type_member_attrs_test.cpp:TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedThrowingDestructorBoundary)`（标记 `// CONTRACT: error:B5`） |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/error/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module error`）。

## 3. 负向测试清单（C/D 类、被禁止用法与 1.1.8/1.1.9/1.1.10 边界锁定；1.1.10 基线 28 条，1.1.11 删 N3 4 条后 24 条）

| # | 契约点 | 用例文件（`tests/negative/error/`） | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|

> 1.1.11 说明：下表保留 1.1.10 基线 28 条编号；旧 #1/#2/#3/#16 已按 N3 删除（见 §19），其余行号顺延；当前 24 条 = 旧 #4–#15、#17–#28 顺序。分类与删除依据见 `docs/验证/1.1.11/error.md`。
| 1 | `uncaught_exception` 不提供（D） | `neg_exception_uncaught_exception.cpp` | `is not a member of\|has not been declared` | 编译失败 |
| 2 | `unexpected_handler` 不提供（D） | `neg_exception_unexpected.cpp` | 同上 | 编译失败 |
| 3 | `set_unexpected` 不提供（D） | `neg_exception_set_unexpected.cpp` | 同上 | 编译失败 |
| 4 | `copy_exception` 不提供（D） | `neg_exception_copy_exception.cpp` | 同上 | 编译失败 |
| 5 | `get_terminate` 不提供（C） | `neg_exception_get_terminate.cpp` | 同上 | 编译失败 |
| 6 | `hash<error_code>` 特化不提供（C） | `neg_hash_error_code.cpp` | `invalid .*static_cast\|static_cast.*size_t\|no matching` | 编译失败 |
| 7 | condition→code 无隐式转换（A 约束） | `neg_error_condition_to_code.cpp` | `conversion from\|no matching constructor\|cannot convert` | 编译失败 |
| 8 | code→condition 无隐式转换（A 约束） | `neg_error_code_to_condition.cpp` | 同上 | 编译失败 |
| 9 | `errc` 枚举不能构造 `error_code`（A 约束） | `neg_error_code_from_errc.cpp` | 同上 | 编译失败 |
| 10 | `error_category` 不可拷贝（A 约束） | `neg_error_category_copy.cpp` | `is private\|within this context\|cannot be copied` | 编译失败 |
| 11 | `error_category` 抽象不可实例化（A 约束） | `neg_error_category_abstract.cpp` | `abstract type\|cannot declare variable` | 编译失败 |
| 12 | `errc` 是 struct 模拟、非枚举类型（B 边界） | `neg_error_errc_scoped_type.cpp` | `conversion from\|non-scalar type\|cannot convert` | 编译失败 |
| 13 | `get_new_handler` 不提供（C） | `neg_error_get_new_handler.cpp` | `is not a member of\|has not been declared\|no member named` | 编译失败 |
| 14 | `type_info::hash_code` 不提供（C） | `neg_error_type_info_hash_code.cpp` | `no member named\|has no member\|is not a member of` | 编译失败 |
| 15 | `bad_array_new_length` 不提供（D 政策） | `neg_error_bad_array_new_length.cpp` | `is not a member of\|has not been declared\|no member named\|no type named` | 编译失败 |
| 16 | `cxx14::string` 不导出（1.0.3 公开面收缩；A 约束） | `neg_string_not_exported.cpp` | `no member named\|is not a member\|has not been declared\|does not name a type` | 编译失败 |
| 17 | 覆写缺 `const`（C++14 `override` 编译期错误；C 组） | `neg_error_override_missing_const.cpp` | `marked .override\|does not override\|hides virtual member\|did not override` | 编译失败（`NEG-STD: c++14`） |
| 18 | 覆写返回型不一致（C++14 `override` 编译期错误） | `neg_error_override_wrong_return.cpp` | `conflicting return type\|different return type\|not covariant\|return type.*differ` | 编译失败（`NEG-STD: c++14`） |
| 19 | 覆写异常规范更松（C++14 `override` 编译期错误） | `neg_error_override_looser_noexcept.cpp` | `looser exception specification\|exception specification.*more lax\|more lax than base` | 编译失败（`NEG-STD: c++14`） |
| 20 | `final` 用户类型 `throw_with_nested` 不包装、须原样抛出（1.1.7 P0 锁定；若回归成包装路径则报拷贝被删除/派生 final，与 NEG-EXPECT 不符而失败） | `neg_error_throw_with_nested_deleted_copy.cpp` | `use of deleted\|call to deleted\|deleted constructor\|deleted function` | 编译失败（`NEG-STD: c++14`） |
| 21 | `rethrow_exception` 为 `[[noreturn]]` 但**非** `noexcept`（1.1.8 标准属性；不得因 `[[noreturn]]` 误加 `noexcept` 改变异常规范；GCC 6.4 `bits/exception_ptr.h:67`） | `neg_error_noreturn_not_noexcept.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败（`NEG-STD: c++14`） |
| 22 | `error_code` 自然对齐不得弱于指针对齐（1.1.8 对齐；不得改为逐字节/弱对齐存储；GCC 6.4 `<system_error>` 成员 `const error_category*` + `int`） | `neg_error_code_alignment_not_weakened.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败（`NEG-STD: c++14`） |
| 23 | 抽象 `error_category` 不可 `thread_local` 定义（1.1.8 TLS/抽象边界；不得为 TLS 载体伪造可实例化实现；GCC 6.4 `<system_error>` 纯虚 `name`/`message`） | `neg_error_thread_local_abstract_category.cpp` | `abstract type\|abstract class\|cannot declare variable` | 编译失败（`NEG-STD: c++14`） |
| 24 | 枚举模板构造不得以函数默认实参吸收第二实参（1.1.9 默认实参约束；P0 修复锁定） | `neg_error_condition_extra_arg.cpp` | `no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败（`NEG-STD: c++14`） |
| 25 | 空花括号第二实参不得借默认构造绕过（1.1.9 默认实参约束；`__error_ctor_pass` 默认构造私有） | `neg_error_condition_brace_arg.cpp` | `private\|no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败（`NEG-STD: c++14`） |
| 26 | 用户枚举特化 `is_error_code_enum` + ADL `make_error_code` 后仍不得多参构造 `error_code`（1.1.9 默认实参约束） | `neg_error_code_enum_extra_arg.cpp` | `no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败（`NEG-STD: c++14`） |
| 27 | `error_code` 不得借 `errc{}` 值初始化（1.1.10 P0 约束面：`is_error_code_enum<errc>` 为 false，仅 `error_condition` 侧走 errc 重载） | `neg_error_code_errc_brace.cpp` | `conversion from\|no viable conversion\|cannot convert\|no matching constructor` | 编译失败（`NEG-STD: c++14`） |
| 28 | `error_condition(errc{}, 0)` 越权第二实参不得可行（1.1.10 P0 约束面：新增 errc 重载/模板构造不得被 0/空指针常量/默认构造吸收） | `neg_error_condition_errc_brace_arg.cpp` | `no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败（`NEG-STD: c++14`） |

运行结果：`python3 tools/run_negative_tests.py --repo .`（历史全仓 263 项 PASS，其中 `tests/negative/error/` 16 条：PASS 16）；1.1.7 复核 `--module error` 为 **20 条**：g++ 与 clang++ 各 20/20 PASS（见 §15）；1.1.8 复核 `--module error` 为 **23 条**：g++ 与 clang++ 各 **23/23 PASS**、FAIL 0（含新增 3 条 `NEG-STD: c++14`，见 §16）；1.1.9 复核 `--module error` 为 **26 条**：g++ 与 clang++ 各 **26/26 PASS**、FAIL 0（含新增 3 条，见 §17）；1.1.10 复核 `--module error` 为 **28 条**：g++ 与 clang++ 各 **28/28 PASS**、FAIL 0（含新增 2 条，见 §18）；1.1.11 复核 `--module error` 为 **24 条**：g++ 与 clang++ 各 **24/24 PASS**、FAIL 0（删 N3 4 条，见 §19）。

## 4. 覆盖率记录（公开接口口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module error --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 完成核对清单

- [x] 公开头文件逐个列尽（exception.hpp 24 行 / system_error.hpp 10 行 / error.hpp 聚合行 + C++98 inherited-forwarding 的 17 行标准异常层级，共 53 行无遗漏 A/B/C/D）
- [x] A 类全部等价验证；B 类边界与已知差异已登记并测试；C/D 类有负向用例（9 条 D/C + 7 条 A/B 约束）
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include；`test_purity.py` PASS）
- [x] oracle 双标准差分 2 组（13 + 134 用例）；BUG-ERROR-009 修复后独立回归用例已绿（§7）
- [x] `tests/negative/error/` **23 条**，NEG-EXPECT 措辞无关（1.1.8 复核：g++/clang++ 各 23/23 PASS；含 7 条 `NEG-STD: c++14`）
- [x] `coverage_report.py --module error --gate` PASS（using 别名不引入可执行行，覆盖率分母不变）
- [x] 3 条 mutation KILLED 证据（§5），头文件均还原（`git status` 无残留）
- [x] `ctest -L cxx14_module_error`：历史 5 个目标 **5/5 绿**（含 C++98 inherited-forwarding 新 TU，见 §11）；1.1.7 复核以独立构建实测替代：cxx14 3 TU/18 TEST、unit 12 TU/106 TEST、负向 20/20 全 PASS（两编译器）；1.1.8 复核独立构建 `cmake -G Ninja`（`/tmp/cxx14-118b-worker6/cmake_error`）：`ctest -L cxx14_module_error` **17/17 绿**（unit 12 + regression 1 + cxx14 4），cxx14 4 TU/23 TEST、unit 12 TU/106 TEST、负向 23/23 全 PASS（两编译器）
- [x] 报告：`test-rewrite-error.md`（git 历史归档）；新缺陷登记：`test-found-bugs.md`（git 历史归档；BUG-ERROR-009）

- [x] 1.1.9 声明与链接复核（task-224）：新增 C++98/C++14 各一对 2-TU 测试（`error_linkage_odr_test`、`error_cxx14_link_odr_test`）与 3 条默认实参约束负向（负向合计 26 条）；`ctest -L cxx14_module_error` / `ctest -R error` 22/22、负向 26/26、契约/纯度/许可/守卫门禁实测（§17）
- [x] 1.1.10 类型 / 成员 / 模板属性复核（task-244）：新增 C++14 `error_cxx14_type_member_attrs_test.cpp`（7 TEST）+ C++98 单元补 1 TEST + 2 条负向（负向合计 28 条）；`ctest -L cxx14_module_error` 20/20、负向 28/28、契约/纯度/许可/守卫门禁实测（§18）
- [x] 1.1.11 负向测试修订（task-266，lead）：28→24，N1 18/N2 6/N3 4 删；负向 24/24×2、契约 5/5、纯度 16/16、ctest 23/23（§19）

## 7. 已知缺陷与边界（本模块测试暴露）

### BUG-ERROR-009（2026-12-07 已修复并复核通过）

- **位置（已修复）**：`include/cxx14/error/system_error.hpp` 的
  `_System_error_category::equivalent(const error_code&, int)`。
- **缺陷原貌**：原实现多算了一个操作数（`default_error_condition(__i) == __code
  || error_category::equivalent(__code, __i)`），使
  `system_category().equivalent(error_code(ENOENT, generic_category()), ENOENT)`
  返回 true，且 `error_code(generic) == error_condition(system)` 误为 true。
- **标准/参考语义**：C++14 `[syserr.errcat.virtuals]/7` 默认实现为
  `*this == code.category() && code.value() == i`；GCC 6.4 参考源
  `third_party/gcc-6.4/src/system_error.cc` 中 `system_category` 不重写
  `equivalent`。
- **修复**：现实现为 `return *this == __code.category() && __code.value() == __i;`
  （`equivalent(int, condition)` 保持 `default_error_condition(i) == condition`）。
- **复核证据（2026-12-07 M-error 狩猎/修复轮）**：
  1. 回归用例 `ErrorSystemError.KnownBugSystemCategoryEquivalentCode` 已由红转绿；
  2. `ctest -L cxx14_module_error` **4/4 PASS**；
  3. 差分 harness 对 `system_category().equivalent` 四方向显式断言与宿主
     `std::system_category()` 一致（1721 项断言 0 硬失败，含本缺陷方向）；
  4. POSIX 正向映射未回归：`error_code(system, ENOENT) ==
     make_error_condition(errc::no_such_file_or_directory)` 仍为 true。
- **历史记录**：旧版本文档中“保持红色/3 绿 + 1 红”的表述已随修复删除（见 git 历史）。

### HUNT-R1-C7-01（已修复，随基线 `88741a7` 合入；2026-12-11 R2 契约同步）

- **原缺陷**：`exception_ptr` 的 `__safe_bool` 同时是转换来源（`operator __safe_bool`）与转换目标（非 explicit 的 `exception_ptr(__safe_bool)` 构造），`p == 0` 在内建成员指针比较与 `operator==(exception_ptr, exception_ptr)` 之间**重载二义**（编译失败）。
- **标准语义**：C++14 `[exception_ptr]` 18.8.5 由 `operator==(const exception_ptr&, const exception_ptr&)` + 空指针常量到 `exception_ptr` 的转换成立；契约 #7 承诺空值比较可编译且为空判断。
- **修复状态（已合入基线）**：`exception_ptr` 与空指针常量的比较路径已消除二义（实现见 `include/cxx14/error/exception.hpp`）；实测 `g++/clang++ -std=c++98/11/14/17` 下 `p == 0`、`0 == p`、`p != 0`、`0 != p`、`p == nullptr`（C++11+）全部可编译且语义正确。
- **回归证据**：`tests/regression/error/hunt_r1_c7_01_test.cpp`（`// REGRESSION: HUNT-R1-C7-01`）断言四种方向 + `NULL` 形态，并核对与 `!p`、`bool`、`== exception_ptr()` 的既有语义一致；CTest 目标 `cxx14_test_regression_error_hunt_r1_c7_01_test`。
- **契约同步**：#7 的「边界 / 近似说明」与测试用例列已改回「可编译且语义为空判断」，删除旧「修复前该写法不承诺」的过时表述。

### 1.1.8 标准属性 / 对齐 / TLS 边界（task-194，登记 B/C，不改实现）

1. **`[[noreturn]]`（B 边界，经 T0 `attributes.hpp` 映射）**：公开 `CXX14_NORETURN` 声明 12 处
   （`exception.hpp:144` `rethrow_exception`、`:478` `rethrow_nested`、`:531` `throw_with_nested`；
   `system_error.hpp:657` `__throw_system_error`；`detail/error/throw_helpers.hpp:45/49/53/57/61/65/69/75`
   8 个 `__throw_*`）；C++14 档展开 `[[noreturn]]`，C++98/11 档保留 `__attribute__((__noreturn__))`/
   `__declspec(noreturn)`（GCC 6.4 `bits/functexcept.h:48-105`、`bits/nested_exception.h:69/114`、
   `bits/exception_ptr.h:67` 同语义）。`[[noreturn]]` 与 `noexcept` 正交：`rethrow_exception`/
   `rethrow_nested`/`throw_with_nested` 保持**非** `noexcept`（负向 #21 锁定）；仅 `exception_ptr`
   成员/`current_exception`/`nested_exception` 成员为 `noexcept`（`bits/nested_exception.h:61-79`）。
   C++98/11/14 严格档下非 void 探针函数直调 12 处均 0 告警，证明属性在 C++14 档生效且旧档拼写不破。
2. **`[[deprecated]]` / `[[carries_dependency]]`（B/C 登记）**：error 公开 API 无消费点——公开/实现头
   `deprecated` 仅 `system_error.hpp:547` 注释提及 MSVC CRT 的 `strerror`，无属性声明；`carries_dependency`
   0 命中；`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 在 error 头 0 命中。不新增无消费点宏/API。
3. **对齐（B 边界）**：公开类自然对齐/大小与宿主 std 一致（实测两编译器：`exception_ptr` 8/8、
   `nested_exception` 8/16、`error_code` 8/16、`error_condition` 8/16、`error_category` 8/8、
   `system_error` 8/32）；`cxx14::errc` 为 struct 模拟（align 1/size 1）而 `std::errc` 为 enum class（4/4），
   属 C++98 模拟既有 B 边界（#17），不构成 ABI 承诺。公开类不加 `alignas`/over-aligned 包装。
   over-aligned 异常对象（`alignof(T) > max_align_t(16)`）：Itanium ABI `__cxa_allocate_exception`
   仅保证 16 字节对齐（GCC 6.4 与本机 g++ 相同），属实现定义边界；库头在 Clang 22
   `-Wunderaligned-exception-object -Werror` 下经 R23 告警窗口（`exception.hpp` 的
   `CXX14_COMPILER_KNOWN` + `__has_warning` 守卫，R5+ 修复）0 告警，用户直接 `throw Over64` 仍在
   用户侧告警（`-Werror` 失败），不承诺 >16 异常对象对齐、不伪造保证。
4. **TLS（B 边界）**：error 公开 API 无 `thread_local` 声明、无内部 TLS 载体、不新增公开 TLS 接口。
   C++14 用户可自行 `thread_local cxx14::error_code`/`exception_ptr` 每线程独立；抽象 `error_category`
   不可 `thread_local` 定义（负向 #23 锁定）；C++98 无 `thread_local` 关键字（负向用 `NEG-STD: c++14`）。
5. **`-fno-exceptions`（1.1.8 回归确认）**：C++98 与 C++14 两编译器下 `<cxx14/error/error.hpp>` 可编译，
   `error_code`/`error_condition`/`system_error` 运行可用（`system_error` 构造/`what()`）；`__throw_*`
   退化为 `abort()`（运行 `SIGABRT` rc=134）；`exception_ptr`/`nested_exception` 族不提供；C++14 档
   `CXX14_NORETURN` 仍映 `[[noreturn]]` 不破坏降级承诺（见 §8）。

### 1.1.9 声明与链接 / 默认实参边界（task-224，登记 B1–B3，P0 1 项已修；不重开旧边界）

1. **`error_code`/`error_condition` 枚举模板构造的 C++98 约束载体（B1，P0 已修）**：1.1.8 基线用 `enable_if<...>::type * = 0` 函数默认实参表达 C++14 模板默认实参约束；C++14 下 `0` 是空指针常量，吸收 `(errc, 0)`、`(errc, {})`、`(user_errc, 0)` 等越权实参（std/GCC 6.4 拒绝）。改为类类型默认实参 `detail::error::__error_ctor_pass`（`system_error.hpp:302-335`，默认/拷贝构造私有、友元 `error_code`/`error_condition`），两构造模板改为 `enable_if<..., __error_ctor_pass>::type = __error_ctor_pass()`（`:345-350`/`:424-429`）；合法单参与 ADL 路径保持，越权路径被拒，`is_constructible`/`is_convertible`/`is_nothrow_constructible` 与 std 同值。与 tuple `__tuple_ctor_pass`、pair `__pair_ctor_pass`、chrono `__chrono_ctor_pass` 同因同治。
2. **`error_category::operator<` 裸指针序（B2，沿用 1.1.7 B③）**：`this < &__other` vs GCC 6.4 `less<const error_category*>`；同类别语义等价、跨类别顺序不承诺；新测试仅同类别断言。
3. **C++98 声明/链接载体（B3，新）**：`using ::std::` 22 处、inline 函数局部静态单例（`system_error.hpp:670-676`）、`nested_exception` 复制/赋值与 `_Nested_exception` 仅 `const&` 构造、`CXX14_EXCEPTION_TYPE_CXA()` 为成员函数名（非宏）、`_M_message` 双虚 ABI 不复刻；`extern "C"`/`extern template`/显式实例化/匿名命名空间/`using namespace`/命名空间 `static`/类外静态数据成员定义均为 0；公开非模板函数/成员均类内定义或 `inline`；无 hidden friend 运算符泄漏（`operator==` 命名空间作用域声明 + inline 定义 + 类内 friend 声明）。
4. **TLS / 标准属性 / 对齐不回退**：1.1.8 B-1..B-6 与 C 4 项沿用（§16）；本轮不改 `CXX14_NORETURN`/`CXX14_DETAIL_NOEXCEPT`/对齐语义；`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 在 error 头仍 0 命中。
5. **负向 3 条**：`neg_error_condition_extra_arg.cpp`（`NEG-LINE` 17）、`neg_error_condition_brace_arg.cpp`（`NEG-LINE` 15）、`neg_error_code_enum_extra_arg.cpp`（`NEG-LINE` 40），均 `NEG-STD: c++14`、NEG-EXPECT 措辞无关。

### 1.1.10 类型 / 成员 / 模板属性边界（task-244，登记 B4/B5，P0 1 项已修；不重开旧边界）

1. **`errc` 兼容重载缺失（P0 已修）**：GCC 6.4 `<system_error>:131/196` 与 `:212/270` 分别提供 `make_error_code(errc)`/`make_error_condition(errc)`；C++14 std 下 `error_code ec = errc{};`、`error_condition ec = errc{};`、`ec = errc{};`、`error_condition(errc{})`、`make_error_code(errc{})`、`make_error_condition(errc{})` 均可编译。1.1.9 基线仅定义 `make_error_code(errc::_enum)`/`make_error_condition(errc::_enum)`（`system_error.hpp:300/413/435/499`），上述路径硬错（比 GCC 6.4/std 严格，P0）。修复：`system_error.hpp:312`/`:419-420` 与 `:438`/`:505-506` 增同形 `errc` 重载，返回 `error_code(0, generic_category())`/`error_condition(0, generic_category())`；`_enum` 版本、模板构造/赋值约束与 `is_error_condition_enum<errc>`（真）/`is_error_code_enum<errc>`（假）不变。`error_code ec = errc{};`、`error_code(errc{})`、`error_condition(errc{}, 0)`、`(errc{}, {})` 等越权路径仍拒（负向 #27/#28 与既有 #12/#24/#25/#26）。
2. **`CopyOnly` 无移动构造负载（B4，新）**：`throw_with_nested` 的 `is_copy_constructible && is_move_constructible` 守卫（GCC 6.4 `bits/nested_exception.h:124-126`）；仅可拷贝（删移动构造）负载在 cxx14 可编译运行（多态负载下 `rethrow_if_nested` 正常回抛），C++14 std 静态断言拒绝（宿主 `bits/nested_exception.h` "throw_with_nested argument must be CopyConstructible"），GCC 6.4 同理；属继承的宽松面，不判缺陷。
3. **析构抛出负载的异常规范（B5，新）**：`_Nested_exception` 显式 `~_Nested_exception() noexcept override {}`（`exception.hpp:491`）；析构 `noexcept(false)` 的多态负载在 cxx14 可编译运行，C++14 std 报 "looser exception specification on overriding virtual function"（`nested_exception::~nested_exception() noexcept` 受覆盖）；C++98 无该约束，GCC 6.4 `bits/nested_exception.h:55-135` 未显式声明 `_Nested_exception` 析构；属继承的宽松面，登记 B5、留待 1.1.11+ 评估。
4. **标准属性/对齐/TLS 不回退**：1.1.8 B4–B6 与 C4 沿用（无新增适用公开属性面、无公开 TLS API）；对齐同 1.1.8（errc struct 1/1 沿用 §12 B-1）；`[[noreturn]]`/`override`/`noexcept` 等约束标记不变。
5. **负向 2 条**：`neg_error_code_errc_brace.cpp`（`NEG-LINE` 16）、`neg_error_condition_errc_brace_arg.cpp`（`NEG-LINE` 16），均 `NEG-STD: c++14`、NEG-EXPECT 措辞无关。

### 其它已文档化边界（非本模块缺陷）

1. **私有派生自 `nested_exception` 的类型**：`throw_with_nested`/`rethrow_if_nested` 的 SFINAE 守卫需要 `is_base_of`/`is_convertible`；cxx14 的 `is_base_of` 对「私有/歧义基类」是**回退路径的已文档化硬错误边界**（实现注释见 `include/cxx14/type_traits/type_traits.hpp` 的 `is_base_of`「已知局限」；契约边界见 `type_traits.md` §7 #4）。有 `__is_base_of` 内建的现代编译器（实测 g++ 15.2 / clang 22.1 / MSVC）走精确路径、**不硬错误**，私有派生类型的 `throw_with_nested`/`rethrow_if_nested` 与 std 一致（原样 throw / 无效果；`HUNT-R1-C7-M2` 复核并更新了旧「一律硬错误」的过时陈述）。`is_convertible` 自第四轮 A-R4-TRAITS-001 起对同一形态改为**假阳性优先、绝不硬错误**（有内建精确、无内建判真；契约 `type_traits.md` §2.2 #3/#4）。本模块继承该边界，不重复登记。
2. **`errc` 的 scoped-enum 模拟**：见 #17，负向 #12 锁定。
3. **安全 bool**：见 #7/#22，`bool b = ec;` / `bool b = p;` 可编译属 B 类边界（C++98 无 explicit operator bool）；`exception_ptr` 与空指针常量比较的旧二义缺陷（`HUNT-R1-C7-01`）**已修复并随基线合入**，回归用例 `tests/regression/error/hunt_r1_c7_01_test.cpp` 锁定（详见 §7「HUNT-R1-C7-01（已修复）」）。
4. **`message()` 文本**：宿主 `strerror` 实现定义（Linux glibc / MSVC `strerror_s` 的文本表不同），oracle 只做非空/自洽断言。
5. **`exception_ptr` 扩展**：`tag` 移动、`CXX14_EXCEPTION_TYPE_CXA`、`__safe_bool` 构造均为 B 类扩展（#6/#7/#10）。
6. **`system_category().default_error_condition` 的域映射**（平台/参考实现定义）：
   cxx14 固定返回 `error_condition(i, generic_category())`（errno 值不变）。
   **归因修正（`HUNT-R1-C7-M1`）**：这不是 vendored GCC 6.4 参考语义——参考源
   `third_party/gcc-6.4/src/system_error.cc` 的 `system_error_category` 未重写
   `default_error_condition`，基类实现返回 `error_condition(i, *this)`（system 类别）；
   现代 libstdc++ 仅对 POSIX errno 域做 generic 映射、越界值返回 system；旧 libstdc++（如 5.4）
   全部返回 system；MSVC 把 errno 重映射成 `errc` 值（如 EPERM=1→40）。本库的「恒 generic」
   属自身实现定义选择，**不承诺**与宿主 std 逐值一致；oracle 对“旧宿主无映射”行用
   `err_se_std_has_posix_system_mapping` 显式放行（仅 4 行，其余严格等值）。
7. **`exception_ptr` 相等/移动语义的平台边界**：cxx14 在 MSVC 委托宿主 `std::exception_ptr`，
   因此继承 MSVC 的平台语义——同一 catch 内两次 `current_exception()` 不相等、重抛后新捕获
   也不相等（libstdc++/libc++ 为相等）；MSVC/libc++ 的 `std::move(exception_ptr)` 后源是否置空
   未指定。库自身 `cxx14::exception_ptr` 的 tag 移动语义（源置空）不受影响；oracle 组 1 的
   `ep_caught_current_equal` 以“cxx14 与宿主 std 双侧一致”方式断言，故在平台语义下天然通过。
8. **`ostream << error_condition`**：标准只定义 `operator<<(ostream&, const error_code&)`；
   cxx14 的 `error_condition` 因 C++98 安全 bool（#23）可隐式转 bool，`ostream << condition`
   会走 bool 重载打印 `0/1`（std 下为编译错误）。属安全 bool B 类边界的衍生，契约不承诺该
   形态有语义；需要流输出时请先显式转 `error_code`。
9. **`make_error_code(errc)` 额外重载**：cxx14 提供 `make_error_code(errc::_enum)`
   （std 只有 `make_error_condition`），属 B 类扩展；`error_code(errc::x)` 仍按标准不可编译
   （`is_error_code_enum` 正确为 false）。
10. **`rethrow_exception(空 exception_ptr)`**：标准前置条件违反（UB，不要求 terminate）；
    cxx14 与宿主 std 实测同为段错误。库不提供运行期检查（契约不承诺可诊断）。
11. **`make_exception_ptr` 的旧编译器环境边界（契约 #13 由 A 改 B）**：g++4.4.7 /
    libstdc++4.4.7 上「throw 表达式拷贝构造抛出」会按 `[except.throw]` 走 terminate
    （`terminate called without an active exception`），现代 GCC/libstdc++（实测
    5.4/15.2）正常把该异常包装成 exception_ptr；库侧 R22 已在
    `include/cxx14/error/exception.hpp` 的 `make_exception_ptr` 注释登记，测试侧
    不再承诺该路径（原 `ErrorExceptionPtr.MakeExceptionPtrSwallowsThrowCopyIntoPtr`
    用例已删除）。
12. **`throw_with_nested` 数组实参的 constness 窄边界（`HUNT-R1-C7-L1`）**：契约 #15
    形参为 `const _Tp&`（C++98 无转发引用），数组实参 `int arr[3]` 实例化
    `_Tp = int[3]` 后 `throw __t` 的数组→指针衰变保留元素 cv → 抛出 `const int*`；
    std C++14 的 `throw_with_nested(_Tp&&)` 衰变为 `int*`。因此 `catch (int*)`
    在 cxx14 捕不到、需 `catch (const int*)`。属签名替代的已知副作用，登记为
    B 类窄边界（不承诺与 std 同型）；非数组的非类类型（如 `int`）不受影响。
13. **`system_error::what()` 对零值的拼接策略（`HUNT-R2-F-S4`，跨平台文本边界，非缺陷）**：
    `what()` 文案标准未规定（实现定义 NTBS）。libc++（macOS）对 `value()==0` 的
    `system_error::what()` **不拼接** `message()`（`"ctx"`），本库按 libstdc++ 结构
    **恒拼接**（`"ctx: " + message()`；0 值的 message 文本来自宿主 `strerror(0)`，
    macOS 上为 `"Undefined error: 0"`）；Linux/libstdc++ 两侧一致（`"ctx: Success"`）。
    该差异只在**零值**（非 errno 域）出现，且同一程序在 macOS 上
    `generic_category().message(0)` 文本两侧相同 —— 差异在 `what()` 的拼接结构而非
    message 文本。契约 #26 只承诺 `what = what 参数 + ": " + message`（按本库结构），
    不承诺跨实现逐字节等于宿主 std；平台矩阵见 §9.2/§9.3。

## 8. `-fno-exceptions` 降级证据（B 类编译开关边界）

`docs/cxx14兼容说明.md:50` 承诺：`-fno-exceptions` 下 `<cxx14/error/error.hpp>` 可编译，`error_code`/`error_condition`/`system_error` 等不抛路径可用；`__throw_*` 助手退化为 `abort()`（BUG-ERROR-007 修复）；`exception_ptr`/`nested_exception` 族不提供。

实测（Linux x86_64, GCC 15.2, `-std=c++98 -fno-exceptions`）：

```text
$ g++ -std=c++98 -fno-exceptions -I include -Wall -Wextra /tmp/noexc_err.cpp -o /tmp/noexc_err
# 编译 rc=0（零告警）
$ /tmp/noexc_err
# 运行 rc=0（error_code/error_condition/system_error 构造 + value/code/what 全可用）
$ g++ -std=c++98 -fno-exceptions -I include -fsyntax-only /tmp/noexc_ep.cpp
# error: 'exception_ptr' is not a member of 'cxx14'   ← 承诺的“不提供”边界
```

> 本证据是手工编译取证（临时 TU 在 `/tmp`，不是交付物）；Phase 0 的 CTest 骨架没有 `-fno-exceptions` 变体目标，故未提交为 ctest 用例（见 `docs/test-spec.md` §5「平台/编译开关用条件编译 + 注释说明」纪律）。

## 9. 平台实现定义边界与 macOS 链接修复（2026-12-07）

### 9.1 libc++/libc++abi：rethrow_exception 的链接边界（P1，已修复）

- **症状**：macOS（AppleClang 17 / macOS 15.7.7, libc++ 19）上任何使用
  `cxx14::rethrow_exception`/`rethrow_if_nested` 的消费者在链接期失败：
  `Undefined symbols: ___cxa_rethrow_primary_exception`。
- **根因**：`__cxa_rethrow_primary_exception` 虽在 `libc++abi` 运行时与 SDK 桩中，
  但**不在 Apple clang++ 的默认链接集**（`libc++.tbd` re-export 表不含它；`-lc++abi`
  显式链接才可解析）。libc++ 17+ 的 `std::exception_ptr` 还切换到了新 ABI
  （`std::exception_ptr` 直接在 `std`，旧版为 `std::__exception_ptr::exception_ptr`）。
- **修复**：libc++abi 分支的 `rethrow` 改为调用宿主 `std::rethrow_exception` 的
  稳定 ABI 入口（与本库 GNU 托管模式同构：按值 non-trivial 形参传对象地址，
  storage 单指针即 libc++ `exception_ptr::__ptr_`），并**弱导入**新/旧两代 ABI
  符号（Apple 用 `weak_import`），运行期取可用者；`__cxa_rethrow_primary_exception`
  仅作最后兜底（同样弱导入）。
- **验证**：macOS 实机 `clang++ -std=c++11 -O2 -Wall -Wextra -pedantic -Werror` 编译
  差分 harness（718 断言，0 失败）与 error_code 差分（1721 断言，0 失败）；
  `ctest` 全量在 macOS 上 PASS（见修复报告矩阵）。

### 9.2 errno/消息/等价矩阵（6 平台摘录）

| 平台/编译器 | errno 域消息 vs 宿主 std | `default_error_condition` 域 | exception_ptr 相等语义 |
|---|---|---|---|
| Linux gcc 15 / 11 | 全部相等 | errno 域→generic 同值；越界值 std→system（实现定义） | libstdc++：多次捕获相等 |
| Linux gcc 5.4（ubuntu16） | 全部相等 | 全部→system（旧 libstdc++ 无 POSIX 映射） | 相等 |
| Linux gcc 4.4.7（centos6） | cxx98 模式无 std oracle（无 C++11 `<system_error>`） | cxx14 固定 generic 同值 | —（无 C++11 exception_ptr oracle） |
| macOS AppleClang 17（libc++） | errno 域消息全部相等；**零值 `system_error::what()` 拼接差异见 §9.3** | errno 域→generic 同值 | libc++：多次捕获相等 |
| Windows MSVC 19.51 x64/Win32 | **26/34 不等**（cxx14=strerror 文本，std=Win32 FormatMessage 文本） | MSVC 重映射 errno→errc 值（12/34） | MSVC：多次捕获**不等**（平台语义，见 §7.7） |

### 9.3 libc++ 零值 `system_error::what()` 文本边界（`HUNT-R2-F-S4`）

- **现象**（macOS AppleClang/libc++ 实测，2026-12-11 R2 簇 F）：
  - 宿主 std（libc++）：`std::system_error(std::error_code(0, std::generic_category()), "ctx").what()`
    为 **`"ctx"`** —— libc++ 对 `value()==0` **不拼接** `message()`；
  - 本库：`cxx14::system_error(cxx14::error_code(0, cxx14::generic_category()), "ctx").what()`
    为 **`"ctx: Undefined error: 0"`** —— 按 libstdc++ 结构**恒拼接** `message()`，
    0 值文本取自宿主 `strerror(0)`；
  - 同一程序在 Linux（libstdc++）上两侧一致（`"ctx: Success"`）；macOS 上
    `generic_category().message(0)` 文本两侧相同（`strerror(0)`），差异只在
    `system_error::what()` 对零值的拼接策略。
- **判定**：`what()` 文案标准未规定（实现定义 NTBS），不构成代码缺陷；属跨平台文本边界。
- **契约口径**：#26 的 `what()` 承诺为「带 what 参数时 `what + ": " + message`（按本库
  结构恒拼接）」，**不承诺**逐字节等于宿主 std；#20 的 message 文本仍是 B 类宿主
  `strerror` 边界。即 §9.2 的「errno 域消息全部相等」只描述 `message()` 文本，
  不得外推为 `what()` 逐字节相等（尤其 0 值/非 errno 域）。
- **最小核对**：macOS 上分别用 `-std=c++14`（std）与 `-std=c++98 -I include`（cxx14）
  编译同一段 `printf("%s", system_error(error_code(0, generic_category()), "ctx").what())` 对比。
- **影响面**：仅在 macOS/libc++ 上对**零值** `system_error` 的 `what()` 文本观察；
  错误码语义（`code()`/比较/`default_error_condition`）不受影响。测试侧不断言该文本
  （避免把实现定义文案写死）。

---

## 10. 1.0.3 公开面收缩（task-4）

- 删除 `using ::std::string;`：`cxx14::string` 不再是公开名（本库没有 `<string>` 模块）；`error_category::message` / `system_error` 构造与 `future` 的类别签名改为 `::std::string`（同一宿主类型，ABI 不变）。
- 负向锁定：`tests/negative/error/neg_string_not_exported.cpp`；既有 `neg_error_category_copy.cpp` 的签名拼写同步为 `::std::string`（仍按私有拷贝构造拒绝）。
- 对账：`docs/API分析/api-surface/prune-report.md`。

---

## 11. C++98 inherited / forwarding：标准异常层级 / 辅助名（task-18；using 别名转发，非重实现）

- **范围与口径（lead 裁决）**：1.0.3 分类 `classification-summary.md` §4.2「A-4 runtime / error 65 行」——`runtime.csv` 中 `module=error`、`class=A`、`action` 以「1.0.4 补 using 别名」开头的 **65 行**。用户/lead 裁决：本仓是 C++98 基线 + C++14 补丁（不是完整 C++14），C++98 已有部分直接转发、无需重复实现；这 65 行归 **C++98 inherited / forwarding**（`using` 别名，不是重实现），保留实现与测试。**1.0.4 A 合计 = 102（65 inherited-forward + 37 C++14 delta：container 23 + concurrency 12 + bit_not 2）**。（13 class + 24 构造 + 13 析构 + 11 成员函数 + 1 function + 1 struct + 1 type_alias + 1 variable）。
- **实现口径**：A = 语义等价，即**同一宿主实体**；按既有 `exception`/`bad_exception` 同款直接 `using` 宿主 C++98 标准库，不重复定义。落点 `include/cxx14/error/exception.hpp` 的 `using` 名单（`<stdexcept>` 全族、`<new>` 的 `bad_alloc`/`nothrow_t`/`nothrow`/`new_handler`/`set_new_handler`、`<typeinfo>` 的 `bad_cast`/`bad_typeid`/`type_info`），经模块聚合头 `<cxx14/error/error.hpp>` 与伞头可达。
- **A 证据（差分对拍）**：`tests/unit/error/error_std_exception_hierarchy_test.cpp` 17 个 TEST 逐条断言「`cxx14::X` 与 `std::X` 类型同一」（`cxx14::is_same`），并覆盖两种标准构造来源（`const char*`/`std::string`）、拷贝构造/赋值、`what()` 文本、`std::exception`/`logic_error`/`runtime_error` 可捕获性；`type_info` 覆盖 `name`/`before`/`==`/`!=` 与 `typeid` 实体同一；`nothrow` 覆盖地址同一；`set_new_handler` 覆盖函数指针同一与往返。
- **type_info 跨 ABI 结论**：不引入 ABI 风险——`using ::std::type_info` 保证编译器创建的 `typeid` 对象与 `cxx14::type_info` 是同一类型，跨 TU/跨模块比较一致；未重实现 RTTI 布局。C++11 的 `hash_code` 在 C++98 宿主不存在，保持 C 类（#52 负向）；`bad_array_new_length` 保持 D 政策（#53 负向）。
- **门禁**：`ctest -L cxx14_module_error` 5/5；`contract_refs` PASS（#34–#50 每行均有 `// CONTRACT:` 标记）；`run_negative_tests.py` 16/16 PASS；`test_purity.py`/`check_test_includes.py`/`layout_guard` PASS；`api_inventory_guard` 的生成物 `docs/API分析/api-inventory-report.md` 已按新公开面重新生成（error target 64→81，仅新增 using 别名；顶层 missing 仍为 0）。

## 12. 1.0.5 B 类处置（task-27，runtime 组）

> 输入：`docs/API分析/api-surface/classification/runtime.csv` 的 error **B 87 行**；逐行 disposition
> 见 `docs/API分析/api-surface/b-actions/runtime.csv`（`family=error-*`），摘要见
> `b-actions/runtime.md` §2/§3.1/§4.4。处置口径：**保留 B 86 行 / 升级 A 1 行**。

| 族 | 行数 | 处置 | 可复现边界（C++98 / platform） | 契约/测试锚点 |
|---|---:|---|---|---|
| errc 枚举值 + `errc` 类型 | 79 | 保留 B | C++11 `enum class errc` → `struct errc { enum _enum {…}; }`：`errc::xxx` 拼写/`errno` 值等价，类型层为模拟（不可作枚举类型用）；`errno` 值随 OS（POSIX/Windows） | #17；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrcConstantsMatchErrno)`；负向 `tests/negative/error/neg_error_errc_scoped_type.cpp` |
| 安全 bool（`error_code`/`error_condition::operator bool`） | 4 | 保留 B | C++98 无 `explicit operator bool` → 成员函数指针 `_Bool_type`（可隐式转 `bool`） | #22/#23；`unit/error/error_smoke_test.cpp`、`unit/error/error_code_condition_test.cpp` |
| `exception_ptr` / `make_exception_ptr` | 2 | 保留 B | 整族经平台 ABI 委托宿主（Itanium `__cxxabiv1::__exception_ptr` / MSVC）；不支持 ABI 的后端整族不提供；`make_exception_ptr` 在 g++4.4.7/libstdc++4.4.7 上「拷贝抛出」边界 | #4/#13、§9.1；`unit/error/error_exception_ptr_test.cpp` |
| `throw_with_nested` | 1 | 保留 B | `_Tp&&`→`const _Tp&`：C++98 无转发引用；数组实参衰变保留元素 cv（catch 类型差异）；非类类型直接 `throw`（不实例化 `_Nested_exception<T>`） | #15；`unit/error/error_nested_test.cpp` |
| `is_error_condition_enum` | 1 | **升级 A（1.0.5 实现）** | 1.0.5 在既有 `is_error_condition_enum<errc::_enum>` 之外**新增 `is_error_condition_enum<errc>` 特化**（GCC 6.4 只特化 `errc`；本库 errc 为 struct 模拟，双特化同时满足 libstdc++ trait 可观察值与 `error_condition ec = errc::x;` 可用）。trait 语义/可观察值与 C++14 等价；`errc` 仍是 struct（类型层模拟由 errc 族保留 B） | #18；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, TraitsAndCustomEnumConversion)`（断言 `is_error_condition_enum<errc>`/`<errc::_enum>` 为 true、`is_error_code_enum<errc>` 为 false） |

- 闭合：error B `87 = 79 + 4 + 2 + 1 + 1`；其中 1 行升级 A，其余 86 行保留 B。
- 1.0.5 不动 1.0.4 A 的 std 异常层级 alias（§11）；新增特化不改变既有 `error_condition` 构造/赋值语义。

## 1.0.7 A 类复审（runtime 组，task-33）

- 复审范围：`classification/runtime.csv` error 模块 A 行 90 条 + 1.0.5 升级行（runtime.csv row 1126 `is_error_condition_enum`）= 91 条；逐条核对命名/用法/参数/返回/异常语义与 C++14 std 一致。
- 结论：91 条全部 **PASS**（A 等价）；
  - 65 条 std 异常层级/辅助名：确认为 `using ::std::<name>` 转发的**同一宿主 C++98 实体**（C++98 inherited，无重复实现），`catch`/`typeid`/`what()` 可观察语义与 std 同实体；
  - row 1126：1.0.5 双特化（`is_error_condition_enum<errc>` + `<errc::_enum>`）复核通过——`is_error_condition_enum<errc>::value=true`、`is_error_code_enum<errc>::value=false` 与 GCC 6.4 一致；
  - `current_exception`/`rethrow_exception`（target_only，C++11 族 C++98 移植）与 `nested_exception` 族经对拍 PASS。
- 对拍证据（探针 `/home/wpx/桌面/tmp/107a-probes/`，不入库）：
  - `p_error_diff.cpp`：同一 TU 内 `std` vs `cxx14` 对拍——78 个 `errc` 枚举值/`make_error_code` 值/`generic_category` 消息串、`default_error_condition`/code↔condition 等价/`operator<` 1..39、`exception_ptr` 布尔与重抛：**全部一致 PASS**；
  - `p_error_tmpl.cpp`（C++98/C++14 双编译，输出 diff 为空）：catch/what/type_info name-before-==-!=/set_new_handler/nothrow/nested_exception/exception_ptr 往返。
- 既有测试：`tests/unit/error/` 7 TU、`tests/integration/{error_future,daily_error_chain,xintegration_error_future}_test.cpp` 全绿；负向 15 条全 PASS。
- **无代码改动**（未发现实现 bug）。

## 13. 1.0.8 B 类收口（runtime 组，task-36）

> 输入：1.0.5 `b-actions/runtime.csv` error B 87 行（含 1.0.5 升级 A 的 row 1126 之外的 86 行）；
> 逐行处置见 `docs/API分析/api-surface/b-review/runtime.csv`（runtime 组 516 行）与 `b-review/runtime.md`。

| 族 | 行数 | 1.0.8 处置 | 可复现边界 / 证据 |
|---|---:|---|---|
| `error-errc-枚举值`（78）+ `error-errc-类型`（1） | 79 | **保留 B** | `enum class errc` → `struct errc { enum _enum }` 模拟：拼写/errno 值等价，类型层为模拟（不可作枚举模板实参/无强类型）；platform：值取 `<cerrno>`（POSIX/Windows 不同）；`unit/error/error_code_condition_test.cpp` + 负向 `neg_error_errc_scoped_type.cpp` |
| `error-安全bool` | 4 | **保留 B** | `explicit operator bool` → 成员函数指针 `_Bool_type`（可隐式转 bool） |
| `error-exception_ptr-ABI` | 2 | **保留 B** | 整族经平台 ABI 委托宿主（Itanium `__cxxabiv1::__exception_ptr` / MSVC） |
| `error-throw_with_nested` | 1 | **保留 B** | `_Tp&&` → `const _Tp&`（C++98 无转发引用）；数组实参衰变保留元素 cv |

- 闭合：error B（1.0.7 口径）= **87 − 1（1.0.5 已升级 A 的 row 1126 `is_error_condition_enum`）= 86 = 0 升级 + 86 保留 B**。
- 1.0.8 无 error 代码/测试改动（逐行复核无新 bug）；1.0.5 升级 A 的 trait 语义未动（`error.md` §11）。

---

## 14. 1.1.6 constexpr / auto / 返回类型复核（worker-2，task-120）

> 范围：`include/cxx14/error/{error,exception,system_error}.hpp` 与 `include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`；判定口径与逐项证据见 `docs/验证/1.1.6/error.md`。

- **P0（1 项，已修）**：`error_category()` 默认构造缺 `constexpr`（`include/cxx14/error/system_error.hpp:258`）。C++14 `[syserr.errcat.overview]/1` 与参考实现（GCC 6.4 `system_error:69`、宿主 libstdc++ `system_error:111`）均为 `constexpr error_category() noexcept`；缺 `constexpr` 使「派生自定义类别 + `constexpr` 构造」在 `-std=c++14` 编译失败（g++：`error: call to non-'constexpr' function 'cxx14::error_category::error_category()'`；clang++：`error: constexpr constructor never produces a constant expression`）。修复：`CXX14_DETAIL_CONSTEXPR error_category() CXX14_DETAIL_NOEXCEPT { }`（C++14+ 展开 `constexpr`，C++98/11 为空；新增 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`，`system_error.hpp:60`）。1.1.5 报告 §2.1 已记录参考签名 `constexpr noexcept`，但当时只核 noexcept 维度；1.1.6 按 constexpr 维度复核判 P0。
- **返回类型 / auto / decltype 审计**：`error` 模块实现 0 处 `auto`/`decltype(auto)`/尾置返回类型；返回类型全部与 C++14 标准一致（`error_code`/`error_condition`/`system_error::code()`/`exception_ptr`/`nested_exception::nested_ptr()` 按值；`error_category&`、`const error_category&` 返回引用；`__throw_*`/`rethrow_exception`/`rethrow_nested`/`throw_with_nested` 为 `[[noreturn]]` void）。
- **constexpr 维度**：除 `error_category()` 默认构造外，C++14 `<system_error>`/`<exception>` 无其它 `constexpr` 成员（`error_code`/`error_condition`/`system_error`/`exception_ptr` 均非字面类型）；`is_error_code_enum`/`is_error_condition_enum` 在 C++14 为 `true_type`/`false_type` 派生（非 C++17 `_v` 变量），本库一致。
- **测试新增**：`tests/cxx14/error/error_cxx14_constexpr_return_test.cpp`（1080 行 / 4 TEST / 120 处 `static_assert`），只 include 公开聚合头 + 标准头；对拍 `std::error_category` 的 constexpr 构造、trait 值、`errc` 常量、返回类型/调用表达式（`decltype`/尾置/`decltype(auto)`）与运行期行为；24 个 `// CONTRACT: error:` 标记指向 §1 行 #11–#16、#18–#27。
- **验证**：g++ 15.2.0 与 clang++ 22.1.2 `-std=c++14 -Wall -Wextra -Werror -pedantic-errors` 编译 0 告警、运行 **4/4 PASS**；既有 `tests/cxx14/error/error_exception_spec_cxx14_test.cpp` 5/5 PASS；`tests/unit/error/` 11 TU 全部编译通过并运行 **101/101 PASS**；`-std=c++98`/`-std=c++11` 头自足编译（g++/clang++）通过且 C++98 运行通过；负向 **16/16 PASS**；门禁 `test_purity.py` 16/16、`check_contract_refs.py --module error` 5/5（204 标记/16 文件）、`check_test_includes.py` PASS、`check_license_headers.py` bad=0。未执行全量 `ctest`（由 lead 合并后统一跑）。

---

## 15. 1.1.7 virtual / override / final 复核（worker-7，task-170）

> 范围：`include/cxx14/error/{error,exception,system_error}.hpp` 与 `include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`；判定口径 `接口属性审查范围.md` §4、`docs/1.1.7计划书.md` §P0；逐项证据见 `docs/验证/1.1.7/error.md`。

- **P0（1 项，已修）**：`throw_with_nested` 对用户 `final` 类型触发库头硬错误（`include/cxx14/error/exception.hpp:459` 的 `_Nested_exception` 与 `throw_with_nested` 条件分支 `:499`–`:518`）。C++14 `[except.nested]` 要求 `final` 类型仍原样抛出（GCC 6.4 `bits/nested_exception.h` 以 `!__is_final(_Up)` 守卫）；修复前 `final F final` 编译报 `cannot derive from 'final' base`（g++）/`base class ... is marked 'final'`（clang++）。修复：条件加入 `CXX14_DETAIL_IS_FINAL(_Tp)`（C++14 下经 T0 `override_spec.hpp:41` 展开 `__is_final`，C++98/C++11 为编译器内建，GCC<4.7 回退 0），命中的 `final` 类型走原样 `throw __t;` 分支。修复后 `final` 类、`final : nested_exception` 类、标量三类编译/运行正确，非 final 包装与 `rethrow_if_nested` 语义不变。
- **override 标注（10 处）**：`system_error::what()`（`system_error.hpp:536`）与 `_Generic_error_category`/`_System_error_category` 的 8 个覆写（`:567`、`:571`、`:575`、`:583`、`:587`、`:591`、`:596`、`:606`）补 `CXX14_DETAIL_OVERRIDE`，`_Nested_exception::~_Nested_exception()`（`exception.hpp:475`）补 `CXX14_DETAIL_OVERRIDE`；C++14 由编译器校验覆盖签名/返回型/异常规范（C++98/11 宏空）。`system_error::what()` 为库显式覆写（MSVC STL `runtime_error::what()` 异常规范差异），非 std 必需声明；`-Wsuggest-override` C++14 严格探针由 g++/clang++ 各 9 条 warning 降为 **0**。
- **多态面/访问控制审计**：公开多态类 3 个（`nested_exception`、`error_category`、`system_error`）虚析构均 public `virtual` 且 `CXX14_DETAIL_NOEXCEPT`（`exception.hpp:443`、`system_error.hpp:261`、`:525`）；`error_category` 纯虚 `name`/`message` 保持抽象、拷贝私有、虚函数 public；`_Nested_exception` 为私有实现（不进公开面）；`rethrow_if_nested` 的 `is_polymorphic`/`is_convertible` 条件与 GCC 6.4 等价；C++98 严格档无 `override`/`final` 泄漏。
- **B 边界（登记，未改）**：①`throw_with_nested` 的 `_Tp&&`→`const _Tp&`（C++98 无转发引用，§12/§13）；②`CXX14_DETAIL_IS_FINAL` 在 GCC<4.7 恒 0（回退包装，旧编译器边界）；③`error_category::operator<` 为原始指针 `<`（GCC 6.4 用 `std::less<const error_category*>`，C++14 strict total order 语义差异，既有 B 边界，1.1.7 范围外）；④`system_error` 析构未显式 `final`（为派生保留）；⑤C++98/C++11 无 `override`/`final` 编译期检查（宏空，B 类）。
- **新增测试**：`tests/cxx14/error/error_cxx14_override_final_test.cpp`（9 TEST：trait 对拍、`override` 关键字直接覆写 `error_category` 5 虚函数、`final` 派生类别/异常类/`nested_exception`、纯虚抽象性、虚析构与多态删除、`what()` 经 `std::runtime_error&`/`std::exception&` 派发、final 类型 `throw_with_nested` 原样抛/非 final 包装/`rethrow_if_nested`）；`tests/unit/error/error_polymorphism_test.cpp`（5 TEST，C++98）；负向 4 条 `NEG-STD: c++14`（§3 #17–#20）。
- **验证**：g++ 15.2.0 / clang++ 22.1.2 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude`：cxx14/error 3 TU **18/18 PASS**（5+4+9）；unit/error 12 TU **106/106 PASS**（C++98）；negative error **20/20 PASS**（两编译器）；`<cxx14/error/error.hpp>` 聚合头 c++98/c++11/c++14 自足编译通过；`-Wsuggest-override` 两编译器 0 warning；本模块 `git diff --check` 无输出。门禁：`test_purity.py --module error --gate` 16/16、`check_contract_refs.py --module error` 5/5、`check_test_includes.py` PASS（1238 条）、`check_license_headers.py` bad=0、`layer_guard.py` PASS、`platform_guard.py` 10/10。未执行全量 `ctest`/`coverage_report`（由 lead 合并后统一跑）；仓内 `shared_ptr_base.hpp:289` 的 `git diff --check` 尾空格属 smart_ptr 写域，已报 lead。

---

## 16. 1.1.8 标准属性 / 对齐 / TLS 审查（worker-w118b-6，task-194）

> 范围：`include/cxx14/error/{error,exception,system_error}.hpp`、`include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`、`tests/{cxx14,unit,negative}/error/`；口径 `接口属性审查范围.md` §5、`docs/1.1.8计划书.md`；逐项证据与命令输出见 `docs/验证/1.1.8/error.md`。

- **结论**：**P0 0 项**（模块内无标准属性/对齐/TLS 错误或静默忽略）；P1/B 6 项登记（见 §7 的 1.1.8 边界与 `docs/验证/1.1.8/error.md` §5）；C 类 4 项（C1 `[[deprecated]]`、C2 `[[carries_dependency]]` 无公开消费点、不新增宏/API；C3 公开 TLS API 不提供；C4 aligned `operator new`/over-aligned 分配设施不提供）；P2 测试补充 + 契约/报告同步；1.1.5/1.1.6/1.1.7 结论不回退。
- **标准属性**：公开 `CXX14_NORETURN` 声明 12 处（`exception.hpp:144/478/531`、`system_error.hpp:657`、`detail/error/throw_helpers.hpp:45/49/53/57/61/65/69/75`），C++14 档经 T0 `attributes.hpp` 展开 `[[noreturn]]`，C++98/11 档保留 `__attribute__((__noreturn__))`/`__declspec(noreturn)`；非 void 探针函数直调 12 处，C++14 与 C++98 两编译器严格档 0 告警（属性生效）；`noexcept` 交互对拍仅在宿主 `swap(exception_ptr&, exception_ptr&)` 非 `noexcept` 一项与 libstdc++/GCC 6.4 一致；`rethrow_exception`/`rethrow_nested`/`throw_with_nested` 保持非 `noexcept`；`[[deprecated]]`/`[[carries_dependency]]` 无公开消费点（grep 0；`system_error.hpp:547` 仅注释），不新增无消费点宏。
- **对齐**：公开类自然对齐/大小 == 宿主 std（`exception_ptr` 8/8、`nested_exception` 8/16、`error_code` 8/16、`error_condition` 8/16、`error_category` 8/8、`system_error` 8/32）；`cxx14::errc` struct 1/1 属既有 C++98 B 边界；不提供 over-aligned 内部存储；over-aligned 异常对象（>16）属 Itanium ABI 实现定义边界，库头在 Clang 22 `-Wunderaligned-exception-object -Werror` 下经 R23 窗口（`CXX14_COMPILER_KNOWN`+`__has_warning`，R5+ 修复）0 告警、用户直接 `throw Over64` 仍在用户侧告警，不承诺 >16 异常对象对齐。
- **TLS**：公开 API 无 `thread_local` 声明、无内部 TLS 载体、不新增公开 TLS 接口（`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 在 error 头 grep 0）；C++14 用户 `thread_local` 承载 `error_code`/`exception_ptr` 每线程独立；抽象 `error_category` 不可 `thread_local` 定义；C++98 无 `thread_local`。
- **`-fno-exceptions`**：C++98/C++14 × g++/clang++ 编译运行 rc=0 语义可用；`__throw_*` 退化 `abort()`（SIGABRT，rc=134）；`exception_ptr`/`nested_exception` 族不提供（既有 §8 承诺不回退）。
- **新增测试**：`tests/cxx14/error/error_cxx14_attr_align_tls_test.cpp`（640 行 / 5 TEST / 19 `static_assert` / 79 gtest 断言 / 5 `// CONTRACT:` 标记，只 include `<cxx14/error/error.hpp>`+gtest+std）；负向 3 条 `neg_error_noreturn_not_noexcept.cpp`、`neg_error_code_alignment_not_weakened.cpp`、`neg_error_thread_local_abstract_category.cpp`（均 `NEG-STD: c++14`，见 §3 #21–#23）。
- **验证**：g++ 15.2.0 / clang++ 22.1.2 严格档：cxx14/error 4 TU **23/23 PASS**（5+4+9+5）；unit/error 12 TU **106/106 PASS**（C++98）；negative error **23/23 PASS**（两编译器）；`check_contract_refs.py --module error` 5/5 PASS；`test_purity.py --module error --gate` 16/16 PASS；`platform_guard.py` 10/10 PASS；`ctest -L cxx14_module_error` **17/17 PASS**（独立 Ninja 构建，含新 TU）。

## 17. 1.1.9 声明与链接审查（worker w118b-8，task-224）

> 范围：`include/cxx14/error/{error,exception,system_error}.hpp`、`include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`、`tests/{unit,cxx14,negative}/error/`、`tests/regression/error/`；口径 `接口属性审查范围.md` §6、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`；逐项证据与命令输出见 `docs/验证/1.1.9/error.md`。

- **结论**：**P0 1 项（已修：库头净 +38 行，`system_error.hpp` 681→723 行）**、P1 0 项、P2 3 项；B 边界 3 项（B1 新、B2 沿用 1.1.7 B③ 不重开、B3 新）；C 4 项沿用 1.1.8；TLS 0 新增；1.1.6/1.1.7/1.1.8 结论不回退。
- **声明/链接审计**：`extern "C"` 0、`extern template` 0、显式实例化 0、匿名命名空间 0、`using namespace` 0、命名空间作用域 `static` 0、`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 0；公开非模板函数/成员均类内定义或 `inline`；无未定义类外静态数据成员/数据成员；`using ::std::` 22 处；`friend` 仅 `operator==`（命名空间作用域声明 + inline 定义 + 类内 friend）与 `detail::error::__error_ctor_pass` 两友元；无 hidden friend 运算符泄漏；默认实参仅 `system_error(error_code __ec = error_code())`（同 GCC 6.4 `<system_error>:339`）与已修约束载体；`CXX14_EXCEPTION_TYPE_CXA()` 为成员函数名而非宏；GCC 6.4 的 ABI 私有 `_M_message` 双虚不复刻、`hash<error_code>` 不提供（C 类）。
- **P0（已修）**：`error_code`（`system_error.hpp:311-315`→`:345-350`）与 `error_condition`（`:390-394`→`:424-429`）枚举模板构造在 C++14 下经 `enable_if<...>::type * = 0` 吸收多参/花括号；改 `detail::error::__error_ctor_pass` 类类型默认实参（`:302-335`），合法单参/ADL 路径保持，越权二参/花括号被拒；C++14 `is_constructible`/`is_convertible`/`is_nothrow_constructible` 与 std 同值。
- **新增测试**：C++98 `tests/unit/error/error_linkage_odr_test.cpp`（439 行 / 5 TEST / 111 gtest 断言 / 2 标记）+ `_tu2.cpp`（187 行）；C++14 `tests/cxx14/error/error_cxx14_link_odr_test.cpp`（877 行 / 5 TEST / 87 `static_assert` / 134 断言 / 6 标记）+ `_tu2.cpp`（220 行）；负向 3 条（§3 #24–#26）；既有测试 0 改动。1.1.9 复核（w118b-5 AppleClang/libc++）：删除 `std::is_default_constructible<std::system_error>` 断言与 `std::system_error` 默认对拍（libc++ 无默认构造，仅锁 GCC 6.4），保留 `cxx14::system_error` 默认构造 `code()==0`/`system_category` 断言与 `what()==code().message()` 自洽断言；`std_se_int`/`std_se_what` 对拍保留（§17 复核补记）。
- **验证**（本机 g++ 15.2.0 / clang++ 22.1.2 严格档；独立目录见报告 §7）：C++98 unit+regression **112/112 PASS**、C++14 cxx14 **28/28 PASS**、integration **9/9 PASS**（两编译器）；负向 **26/26 PASS**（两编译器）；独立 Ninja `ctest -R error` **22/22 PASS**；`check_contract_refs --module error` 5/5 PASS（A/B 45 条、B 边界 3 条、标记 228 个/20 文件）；`test_purity --module error --gate` 16/16 PASS；`check_test_includes` error 0 违规；许可 bad=0；`layer_guard`/`platform_guard`/`git diff --check` PASS。
- **未执行**：全仓全量 ctest、三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）、GCC 6.4 实机、`-fno-exceptions` 重跑、覆盖率门禁、链接期 ODR 冲突负向（负向仅 `-c`）、ASan/UBSan/valgrind、`-m32`（沿用 1.1.8 结论/由 lead 收口）。
- **交接口径**：本轮不改 `functional/bind.hpp`、`src/libs.cpp`、`function_objects.hpp`、`detail/container/functional.hpp`；不改 `docs/验证/1.1.9/README.md`（索引由 lead 收口）；GCC 6.4 源路径勘误已同步 §0/§17。

---

## 18. 1.1.10 类型 / 成员 / 模板属性复核（worker w118b-8，task-244）

> 范围：`include/cxx14/error/{error,exception,system_error}.hpp`、`include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`、`tests/{unit,cxx14,negative}/error/`、`docs/test-contract/error.md`、`docs/验证/1.1.10/error.md`；口径 `接口属性审查范围.md` §7（1.1.10 维度）、`docs/1.1.10计划书.md`、`docs/铁面测试规范.md`；逐项证据与命令输出见 `docs/验证/1.1.10/error.md`。

- **结论**：**P0 1 项（已修：`system_error.hpp` 723→750 行，+27 行/2 对重载）**、P1 0 项、P2 3 项（新 C++14 测试、契约、报告）；B 边界 B4/B5 新登记、B1–B3 沿用；C 4 项沿用 1.1.8；1.1.6/1.1.7/1.1.8/1.1.9 结论不回退。标准属性/对齐/TLS 无新增可适用公开面（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` grep 审计同 1.1.8，不新增无消费点宏）。
- **P0（已修）**：GCC 6.4 `bits/system_error` 的 `make_error_code(errc)`（`:131/196`）与 `make_error_condition(errc)`（`:212/270`）缺失；C++14 中 `error_code ec = errc{};`、`error_condition ec = errc{};`、`ec = errc{};`、`error_condition(errc{})`、`make_error_code(errc{})`、`make_error_condition(errc{})` 在 cxx14 硬错而 std 可编译（探针 `errc_brace_cxx14.cpp` rc=1 / `errc_brace_std.cpp` rc=0；`system_error.hpp` 旧行 `:300/413/435/499`）。修复为同形 `errc` 重载（`system_error.hpp:312/419-420`、`:438/505-506`），返回 `error_code(0, generic_category())`/`error_condition(0, generic_category())`；与 `_enum` 重载/模板构造/`assign` 并存无二义；`errc{}`→`error_condition` 四路径探针（1–8）修复后与 std 一致（rc=0，`error_code ec = errc{};`/`error_code(errc{})` 仍 rc=1）。
- **B 边界（登记）**：B4 `CopyOnly`（删移动构造）负载可用：cxx14 编译/运行 rc=0，std 静态断言拒（GCC 6.4 同）；B5 析构 `noexcept(false)` 负载：cxx14 rc=0，std 报 "looser exception specification on overriding virtual function"；B1–B3 沿用（§17）；`errc` struct（1/1 vs std 4/4、非 enum、`==` 为 `_enum` 形参）沿用 §12/§17，负向 #12 锁定；`hash<errc>` 不提供/`hash<error_code>` 不提供沿用 C 类。
- **类型/成员/模板属性锁定**：`error_code`/`error_condition` ABI size=16/align=8、`error_category` 8/8、`system_error` 32/8、`exception_ptr` 8/8、`nested_exception` 16/8（g++/clang++ 24 TU 对拍）；公开 trait 与 std/GCC 6.4 一致（`is_default_constructible`、`is_copy/move_constructible`、`is_assignable`、`is_nothrow_*`、`is_polymorphic`/`is_abstract`、`is_base_of`、`is_convertible` 除既有安全 bool B 边界面）；`operator==/!=/<` 符号与成员形态、`make_error_code`/`make_error_condition` 返回类型、`system_error` 成员/异常规范锁基线。
- **新增测试**：`tests/cxx14/error/error_cxx14_type_member_attrs_test.cpp`（614 行 / 7 TEST / 137 `static_assert` / 58 gtest 断言 / 9 `// CONTRACT:` 标记，仅 `#include <cxx14/error/error.hpp>` + gtest/std；7 个 TEST 覆盖 #21/#17/#18/#22/#23/#15+B4/B5）；`tests/unit/error/error_code_condition_test.cpp` 增 `ErrcValueInitMakeHelpersCxx98`（1 TEST，C++98）；负向 2 条（§3 #27/#28）。
- **验证**（本机 g++ 15.2.0 / clang++ 22.1.2 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`；构建/运行目录 `/home/wpx/桌面/tmp/cxx14-110b-8`、`/home/wpx/桌面/tmp/cxx14-110b-cmake-error`，全部经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`）：新 C++14 测试 **7/7 PASS**（两编译器）；C++98 unit 13 TU **112/112 PASS**、C++14 cxx14 6 TU **35/35 PASS**、regression **1/1 PASS**（两编译器，合计 148）；integration 3 TU **9/9 PASS**；负向 **28/28 PASS**（两编译器，含新 2 条）；独立 Ninja 构建 23 个 error 目标、`ctest -L cxx14_module_error` **20/20 PASS（100%）**；`check_contract_refs.py --module error` **5/5 PASS**（A/B 45 条、B 边界 5 条、标记 238 个/21 文件）；`test_purity.py --module error --gate` **16/16 PASS**；`check_test_includes.py` PASS（1557 条 include，0 违规）；`check_license_headers.py` total=1250 derived=68 self=1182 bad=0；`layer_guard.py` PASS（162 头/654 边/0 违规）；`platform_guard.py` 10/10 PASS；`git diff --check` rc=0。
- **未执行**：全仓全量 ctest、三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）、GCC 6.4 实机、`-fno-exceptions` 重跑、覆盖率门禁、ASan/UBSan/valgrind、`-m32`、链接期 ODR 冲突负向（负向仅 `-c`）；沿用 1.1.8/1.1.9 声明由 lead 统一收口/三机执行。
- **交接口径**：仅改 error 写域（`system_error.hpp`、3 个测试文件、`docs/test-contract/error.md`、`docs/验证/1.1.10/error.md`）；未改其它模块、未 commit/切分支/推远程。

## 19. 1.1.11 负向测试修订（task-266，lead）

> 输入：`docs/1.1.11计划书.md` §2/§3、`接口属性审查范围.md` §8、1.1.10 基线 28 条。详细分类/依据/验证见 `docs/验证/1.1.11/error.md`。

- **结论**：28 条 → **24 条**；分类 **N1 18 / N2 6 / N3 4（删除）**；N3 清零。库源码、正测、CMake 0 改动。
- **N3 删除 4 条**：
  - `neg_exception_uncaught_exception.cpp`（C++98 已有 `std::uncaught_exception`；本库 D 政策不提供，非 C++14 禁止 → 释放测试，D 行保留）;
  - `neg_exception_unexpected.cpp`、`neg_exception_set_unexpected.cpp`（C++14 仍提供 `unexpected_handler`/`set_unexpected`，本库 D 政策不提供）;
  - `neg_string_not_exported.cpp`（`cxx14::string` 是公开面收缩政策，非标准名/非 C++14 要求）。
- **N2 6 条**（C++11+ 标准设施、C++98 不可表达，C/D 类不提供并写替代）：`neg_exception_copy_exception.cpp`、`neg_exception_get_terminate.cpp`、`neg_hash_error_code.cpp`、`neg_error_get_new_handler.cpp`、`neg_error_type_info_hash_code.cpp`、`neg_error_bad_array_new_length.cpp`。
- **N1 18 条**：`error_category` 抽象/不可拷贝、`error_code`/`error_condition` 转换与构造约束（含 1.1.9/1.1.10 P0 默认实参/errc 约束）、`errc` struct 边界（B）、`override` 三条、`rethrow_exception` 非 noexcept、`error_code` 自然对齐、`thread_local` 抽象 category、`throw_with_nested` final 原样抛出。
- **验证**：`run_negative_tests.py --module error --cxx g++` **24/24 PASS**、clang++ **24/24 PASS**；`check_contract_refs.py --module error` 5/5 PASS；`test_purity.py --module error --gate` 16/16 PASS；`ctest -R error` **23/23 PASS**；`git diff --check` rc=0。
- **未执行**：独立三机（发布口径统一）；1.1.0–1.1.10 历史轮次；库源码/正测/CMake 零改动。
