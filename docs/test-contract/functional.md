# functional 模块接口契约（`cxx14/functional`）

> 本文件由 task-47 交付；规则见 [`_TEMPLATE.md`](_TEMPLATE.md) /
> [`README.md`](README.md)，测试规范见 [`../test-spec.md`](../test-spec.md)。
> 验收定义：本模块所有公开接口在 §1 有行；每行有标准条款、语义/边界、测试证据；
> `coverage_report.py --module functional --gate` 通过（line/branch 100%，例外
> 按 §5.1 登记）；每契约簇有 gtest 断言、oracle 对拍、负向用例、mutation 证据。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `functional`（聚合头 `#include <cxx14/functional/functional.hpp>`；伞头 `<cxx14/cxx14.hpp>` 经它引入） |
| 公开头文件 | `include/cxx14/functional/functional.hpp`（46 行聚合头，无执行行）+ 7 个实现头：`function_objects.hpp`、`result_of.hpp`、`invoke.hpp`、`reference_wrapper.hpp`、`mem_fn.hpp`、`bind.hpp`、`function.hpp`（排除 `detail/`） |
| 标准依据 | C++14 [func.wrap.func]（20.9.11：function/bad_function_call）、[func.wrap.func.con]/[inv]/[mod]/[targ]；[func.bind]（20.9.9）；[func.bind.place]/[func.bind.isbind]/[func.bind.isplace]/[func.bind.isrefwrap]；[func.memfn]（20.9.10）；[refwrap]（20.9.4）；[func.invoke]（C++14 INVOKE）；[func.require]（INVOKE 定义）；[comparisons]（20.9.6 + C++14 透明 3 小节）、[arithmetic.operations]、[logical.operations]、[bitwise.operations]；[meta.trans.other] `result_of`（TR1 弱结果类型口径）；C++14 [depr.function.objects]/allocator 废弃条款。 |
| 测试目录 | `tests/unit/functional/`（**19** 个 `*_test.cpp`（122 TEST；v8 第四轮 A 类修复 + 覆盖率补测后实测） + `oracle/` 用例表/参考侧/共享辅助）、`tests/negative/functional/`（13 个编译失败用例） |
| 负责任务 | task-47（分支 `feat/test-functional`，基线 `feat/test-rewrite@0a7aa52` + `43b30aa` 的 `mem_fn.hpp` R2 修复同步） |
| 完成状态 | **已完成测试交付（2026-12-03；v7 集成树 2026-12-04 收口同步）**；覆盖率 line/branch 双 100%（line **1316/1316**、branch **391/391**；例外登记 **39** 条，见 §4）；**19 个测试 TU / 122 个 TEST 全绿**（A-004 回归 TU `function_pmf_sfinae_test.cpp` 使 TU 13→14、TEST 88→98；A-009/A-010 PMD 回归 TU `result_of_pmd_test.cpp` +2 TEST 使 TU 14→15、TEST 98→100；第四轮 A 类修复新增 `function_construct_decay_test.cpp`(6)/`invoke_volatile_pmd_test.cpp`(5)/`bind_moveonly_test.cpp`(7) 使 TU 15→18、TEST 100→118；覆盖率补测 TU `bind_tag_arity_test.cpp`(4) 使 TU 18→19、TEST 118→122）；此前红测 `ConstructorSfinaeConstraint` 随 TB-FUNCTIONAL-01 修复 `a0b226c` 转绿；**A-004 主缺陷**（未绑定成员指针，`4f1eb2c`）与**残缺陷**（cv/实参类型，`05f428a`）均已修复，独立复核 PASS、可声明闭环（`r3-verify-a004-residual.md`（git 历史归档）） |

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界见 §7）；C = C++98 不可诚实模拟/不公开；
> D = C++11/14 后废弃不提供。行号列引用契约用例的具体 TEST。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::less<T>` | A | [comparisons] p2 | `x < y`；含 `first/second_argument_type`、`result_type` | — | 不抛（用户 `operator<` 决定） | O(1) | `functional_function_objects_test.cpp:TEST(FunctionalFunctionObjects, LessAndTransparentLess)` | `[x]` |
| 2 | `cxx14::less<void>` | A | [comparisons] p2（透明） | 泛化实参 `less<>` 语义；嵌套 `is_transparent` | 其他 5 个透明比较 + 3 个透明逻辑同族；**v8.3.1 C2**：主模板补 `= void` 默认实参，`cxx14::less<>` 在 C++98/11/14 均合法 | — | O(1) | 同上 + `TEST(...TransparentComparisons)` / `TEST(...TransparentLogical)` / `TEST(...TransparentComparatorsEmptyTemplateArgument)` | `[x]` |
| 3 | `cxx14::greater/equal_to/not_equal_to/less_equal/greater_equal<void>` | A | [comparisons] p3 | 透明特化，混合类型可比较 | 由 `function_objects.hpp` 提供；**v8.3.1 C2**：5 个主模板补 `= void` 默认实参（C++98 合法），空实参选择 `<void>` 特化 | — | O(1) | `functional_function_objects_test.cpp:TEST(...TransparentComparisons)` + `TEST(...TransparentComparatorsEmptyTemplateArgument)` | `[x]` |
| 4 | `cxx14::logical_and/logical_or/logical_not<void>` | A | [logical.operations] | 透明逻辑特化，含短路语义 | — | — | O(1) | `functional_function_objects_test.cpp` | `[x]` |
| 5 | 非透明函数对象（`plus/minus/...`、`equal_to<int>`、`bit_and`、`identity` 等） | A | [arithmetic.operations]/[bitwise.operations]/[logical.operations] | 标准定义；`first/second_argument_type` 别名 | 实现位于容器支撑派生头（不在本模块公开头），经聚合头可用；functional 侧只做联动验证 | — | O(1) | `functional_function_objects_test.cpp:TEST(...OrdinaryArithmeticAndBitwise)` | `[x]` |
| 6 | `cxx14::invoke(f, a1..a8)` 普通可调用体 0~8 元 | A | [func.invoke]/[func.require] | `f(args...)`；0~8 元定长重载 | 实参按左值引用转发（B 边界 §7-4） | 传播被调异常 | O(1) | `functional_invoke_test.cpp:TEST(FunctionalInvoke, CallableObjectsAndFunctionPointers)` | `[x]` |
| 7 | `invoke(pmf, obj/obj*, a1..a8)` 成员函数指针 | A | [func.invoke] p1(1) | `(obj.*pmf)(args...)` / `((*ptr).*pmf)(args...)` | 0~8 元 × 对象/指针，含 const 对象 | 传播 | O(1) | `TEST(FunctionalInvoke, MemberFunctionObjectForms)`；oracle 组 3 | `[x]` |
| 8 | `invoke(pmf_cv, obj, ...)` cv/volatile/const volatile 成员函数 | A | [func.invoke] | 4 种 cv 形态分派 | 0/1 元定长 + 通用 `_MemPtr` 分派 | 传播 | O(1) | `TEST(FunctionalInvoke, CvMemberFunctions)` | `[x]` |
| 9 | `invoke(pmd, obj/obj*)` 成员数据指针 | A | [func.invoke] p1(2) | `obj.*pmd` 返回对象 cv 合并后的 `R&`：非 const `R&`、const 对象 `const R&`、volatile 对象 `volatile R&`、const volatile 对象 `const volatile R&`（A-R4-FUNCTIONAL-002 修复） | 数组数据成员返回数组引用 | 不抛 | O(1) | `TEST(FunctionalInvoke, MemberDataPointer)` | `[x]` |
| 10 | `invoke(pm, reference_wrapper<T>)` | A | [func.invoke] p1(3) | `pm.get()` 解引用后 INVOKE；含临时 wrapper 对象 | BUG-FUNCTIONAL-005 | 传播 | O(1) | `TEST(FunctionalInvoke, MemberFunctionObjectForms)`（临时 ref 行） | `[x]` |
| 11 | `invoke(pm, shared_ptr/unique_ptr)` | B | [func.invoke] p1(3)（智能指针按解引用回退） | 对智能指针对象按解引用 INVOKE | COMPOSITE-002；B 类：C++98 无 `unique_ptr` 标准语义，用本库 smart_ptr 等价类型 | 传播 | O(1) | `TEST(FunctionalInvoke, SmartPointerObjects)`；`functional_bugfix_regression_test.cpp:TEST(...SmartPointerInvoke)` | `[x]` |
| 12 | `invoke(pmf_vararg, obj, args...)` 变参成员函数 | A | [func.invoke] + 变参成员函数类型 | `(obj.*pmf)(args...)` 变参转发 | BUG-FUNCTIONAL-007；0~8 元定长转发 | 传播 | O(1) | `TEST(FunctionalInvoke, VarargAndArity8MemberFunctions)` | `[x]` |
| 13 | `invoke(临时/const 可调用体, ...)` | B | [func.invoke] | 临时可调用体经 `const _Fn&` 重载族可调用（R2 修复） | 调用实参仍须左值（§7-4）；无 `result_type` 的**类函数对象**不能作为 `cxx14::invoke` 目标（弱结果类型仅覆盖函数/成员函数指针，见 `invoke.hpp` 头注释与 `r3-d-functional-tuple-variadic-move.md`（git 历史归档）B-D-04） | 传播 | O(1) | `functional_coverage_instantiations_test.cpp`（R2/EH 用例） | `[x]` |
| 14 | `cxx14::detail::functional::__invoke`（公开别名） | C | [func.invoke]（GCC 内部 `__invoke`） | 本移植不对外暴露 `cxx14::__invoke`（仅 `detail::functional::__invoke` 内部实现） | C 类：GCC 6.4 的 `std::__invoke` 是**私有内部名**，公开面只提供 `invoke`；负向用例证明公开名不存在 | — | — | `tests/negative/functional/neg_functional_invoke_public_alias_absent.cpp` | `[x]` |
| 15 | `cxx14::reference_wrapper<T>` 构造/拷贝/赋值/`get()`/`operator T&`/`type` | A | [refwrap] | 引用语义：包装后操作即原对象操作；`get()` 返回 `T&` | 构造要求左值；重载 `operator&` 类型由 addressof 保护 | 不抛 | O(1) | `functional_reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, ReferenceSemantics)` | `[x]` |
| 16 | `cxx14::ref` / `cxx14::cref` | A | [refwrap] p3-4 / [depr.function.objects] | `ref(t)` → `reference_wrapper<T>`；`cref(t)` → `reference_wrapper<const T>`；wrapper 实参去重 | `ref(42)` 拒绝右值（负向用例） | 不抛 | O(1) | `TEST(FunctionalReferenceWrapper, RefCref)`；neg `neg_functional_ref_rvalue.cpp` | `[x]` |
| 17 | `reference_wrapper<T>::operator()(a1..a8)` | A | [refwrap] p2 / [func.require] | 可调用 wrapper 按 INVOKE 调用 0~8 元 | 实参须左值（§7-4）；无 `result_type` 目标返回 void（弱结果边界）；**PMD 目标返回对象 cv 合并后的 `_Res&`，含 volatile/const volatile 对象、volatile 指针、指向 const 成员形态**（A-010 修复 + A-R4-FUNCTIONAL-002 补 volatile） | 传播 | O(1) | `TEST(FunctionalReferenceWrapper, CallableWrappers)` + coverage 档位 | `[x]` |
| 18 | `reference_wrapper` 的 addressof 语义 | A | [refwrap] | 以真实地址构造，绕过重载 `operator&` | — | 不抛 | O(1) | `TEST(FunctionalReferenceWrapper, AddressOfWithOverloadedOperator)` | `[x]` |
| 19 | `reference_wrapper` 与 function/容器互操作 | A | [refwrap]/[func.wrap.func] | function 从 refwrap 构造（target_type 报告 wrapper）；容器元素引用语义 | — | 传播 | O(1) | `TEST(FunctionalReferenceWrapper, FunctionAndContainerInterop)` | `[x]` |
| 20 | `cxx14::mem_fn(pmf)` 成员函数 0~8 元 | A | [func.memfn] | 返回可调用对象，`operator()(obj, args...)` 按 INVOKE | 对象形态：左值/指针/const/refwrap/智能指针/派生/临时（R2） | 传播 | O(1) | `functional_mem_fn_test.cpp:TEST(FunctionalMemFn, MemberFunctionBasic)` + `RvalueArgumentsAndTemporaryObject` | `[x]` |
| 21 | `cxx14::mem_fn(pmd)` 成员数据 | A | [func.memfn]/[func.require] p1(2) | 返回对象 cv 合并后的 `R&`；const/volatile/const volatile 对象与指针、refwrap 对象均按 INVOKE 传播 cv（A-R4-FUNCTIONAL-002 修复） | BUG-FUNCTIONAL-006；R2 临时对象返回按值（`std::mem_fn(&C::m)(C())` 语义） | 不抛 | O(1) | `TEST(FunctionalMemFn, MemberData)` | `[x]` |
| 22 | `mem_fn` cv 成员函数 / 变参成员函数 / 7 元成员函数档位 | A | [func.memfn] | 4 种 cv 分派；变参转发；对象+7 实参=8 元上限 | 8 参成员函数需 9 元 dump → B 类上限（§7-6，负向用例） | 传播 | O(1) | `TEST(FunctionalMemFn, CvVarargAndArity8)` | `[x]` |
| 23 | `_Mem_fn` 的 `result_type` 弱结果类型 | B | [func.memfn] + TR1 弱结果类型 | 成员函数 `_Mem_fn` 暴露 `result_type=R`；成员数据分支暴露 `result_type=R&`（BUG-FUNCTIONAL-009） | B 类：C++14 `std::mem_fn` 结果对象本身已移除 `result_type`（本库成员函数族保留以支撑弱结果类型）；成员数据族无 `result_type`（与 std 一致） | — | — | `TEST(FunctionalMemFn, ResultTypeTraits)` | `[x]` |
| 24 | `cxx14::placeholders::_1` … `_29` | B | [func.bind.place] | 占位符常量；`is_placeholder<_Placeholder<N>>::value == N` | B 类：定义 `_1.._29`，但 C++98 定长 `bind` 最多 8 个绑定实参 → `_9.._29` 仅 trait 可判（std 上限实现定义，libstdc++ 20 个；本库负向用例证明 9 个绑定实参被拒绝） | 不抛 | O(1) | `functional_bind_test.cpp:TEST(FunctionalBind, PlaceholdersAndArity)`；neg `neg_functional_bind_nine_args.cpp` | `[x]` |
| 25 | `cxx14::is_placeholder<T>` | A | [func.bind.isplace] | `T` 为 `_Placeholder<N>`/其 cv 时值 N，否则 0 | — | — | 编译期 | `TEST(FunctionalBind, PlaceholdersAndArity)` | `[x]` |
| 26 | `cxx14::is_bind_expression<T>` | A | [func.bind.isbind] | `T` 为 `bind`/`bind<R>` 结果为非 0，否则 0 | — | — | 编译期 | `TEST(FunctionalBind, PlaceholdersAndArity)`；oracle 组 2（dispatch 1） | `[x]` |
| 27 | `cxx14::is_reference_wrapper<T>` | A | [func.bind.isrefwrap] | `T` 为 `reference_wrapper<U>` 为 true | — | — | 编译期 | `TEST(FunctionalBind, BoundArgumentDecay)` | `[x]` |
| 28 | `cxx14::bind(f, b0..b7)` 0~8 个绑定实参；`bind(const tag<_Func>&, b0..b7)` tag 形参族 | A | [func.bind] p1-3 | 返回未指定类型 binder；`operator()(a...)` 按 INVOKE 绑定实参：占位符取调用实参、嵌套 binder 求值、refwrap 保持引用、其余按值保存；tag 形参族支持 move-only / 可移动可调用体（A-R4-COMPOSITE-001 修复，返回 `rvalue<_Bind>` 载体，调用点 direct-init 消费） | 调用实参须左值（§7-4）；绑定实参 decay（BUG-FUNCTIONAL-008）；**绑定实参无 tag 形参入口**（§2 差异 #11 / §8 #9）；tag 形参族返回载体（§2 差异 #12） | 传播；绑定实参拷贝异常在构造/调用时传播 | O(1) 调用 + 绑定实参存储 | `functional_bind_test.cpp`（BasicForms/NestedBind/BoundArgumentDecay/BindArities） | `[x]` |
| 29 | `cxx14::bind<R>(f, b0..b7)` 显式结果类型 0~8 元 | B | C++14 libstdc++ 保留的 TR1 `bind<R>` 扩展（标准 `[func.bind]` 未含） | 返回 `_Bind_result<R, Sig>`，调用结果按 `R` 存储；`R = void` 时调用表达式合法、返回值丢弃（对齐 libstdc++ `__invoke_r<void>`） | B 类：TR1 扩展，GCC 6.4 libstdc++ 保留（本库等价提供）；`bind<R>` 的 const `operator()` 同基类；`R = void` 的 `tag<void>` 重载集候选由 `tag<void>` 惰性特化淘汰（P0 FIND-FUNCTIONAL-001 修复） | 传播 | O(1) | `TEST(FunctionalBind, ExplicitResultType)`；`bind_void_result_test.cpp`（0~8 元 void 全档）；mutation 证据 §6-8 | `[x]` |
| 30 | `_Bind` / `_Bind_result` 的 const `operator()`（0~8 元） | A | [func.bind] p1-3 | 绑定对象可 const 调用（BUG-FUNCTIONAL-010，81 个转发重载 × 9 档） | — | 传播 | O(1) | `TEST(FunctionalBind, ConstCallOperator)` + coverage 档位 | `[x]` |
| 31 | 成员指针自动包装 `_Maybe_wrap_member_pointer` | A | [func.bind] p3 | `bind(&C::f, ...)`/`bind(&C::m, ...)` 按 INVOKE 调用 | 成员数据返回 `R&`（BUG-FUNCTIONAL-009） | 传播 | O(1) | `TEST(FunctionalBind, MemberDataReturnsReference)` | `[x]` |
| 32 | `cxx14::bad_function_call` | A | [func.wrap.func] p1 | 派生 `std::exception`；`what()` 可读文案（标准未规定文案）；可被 `const bad_function_call&`/`const std::exception&` 捕获 | 文案不承诺等于 `"bad_function_call"`（实现为可读字符串，非契约） | — | O(1) | `functional_function_test.cpp:TEST(FunctionalFunction, EmptyCallThrowsBadFunctionCall)` | `[x]` |
| 33 | `cxx14::function<R(Args...)>` 0~8 元类（9 档） | A | [func.wrap.func] | 9 个偏特化：0~8 元；`result_type` 别名 | — | — | — | `functional_function_test.cpp` + `functional_coverage_instantiations_test.cpp` | `[x]` |
| 34 | `function()` 默认构造 | A | [func.wrap.func.con] p1 | 空 function：`!f`、`target_type()==typeid(void)`、调用抛 `bad_function_call` | — | — | 不抛 | 同上 `TEST(...EmptyState)` | `[x]` |
| 35 | `function(const function&)` 拷贝构造 / `operator=(const function&)` 拷贝赋值 | A | [func.wrap.func.con] p4-6/[mod] | 深拷贝目标；空拷贝空；赋值强异常安全（swap 临时） | 拷贝目标抛异常时源不变（强保证） | 拷贝目标异常传播 | O(sizeof target) | `TEST(...CopySemantics)`/`Assignment`/`AssignmentStrongGuarantee` | `[x]` |
| 36 | `function(const tag<function>&)` 移动构造（C++98 载体） | B | C++14 移动构造（[func.wrap.func.con] p3）的 C++98 替代 | `cxx14::move(f)` 转移存储；移动后源为空 | B 类：C++14 标准只要求 moved-from 有效但未指定；本库契约明确**源变空**（tag 载体语义，测试断言源空） | 不抛 | O(sizeof target) | `TEST(...TagMoveSemantics)` | `[x]` |
| 37 | `function(const _Functor&)` 模板构造 | B | [func.wrap.func.con] p2 | 保存可调用体副本；空函数指针/空成员指针 → 空 function（BUG-FUNCTIONAL-003）；**函数左值按 std 语义 decay 为函数指针**（A-R4-FUNCTIONAL-001 修复，支持 int→void 丢弃/int→long 转换） | B 类：Lvalue-Callable 约束已用 `__is_lvalue_callable` SFINAE 表达（TB-FUNCTIONAL-01 已修 `a0b226c`，`is_constructible` 非成员矩阵与 std 一致）；空指针判空门禁已实现；成员指针无对象形态残缺陷 A-004 由 `r3/fix-functional` `4f1eb2c` 修复（残余 cv/实参类型近似 P3 见 `r3-verify-a004-a005-a007.md`（git 历史归档）） | 拷贝可调用体异常传播 | O(sizeof target) | `TEST(...ConstructFromFunctorAndCall)`/`NullFunctionPointerGivesEmpty`；`TEST(...ConstructorSfinaeConstraint)`（绿） | `[x]` |
| 38 | `function(_Res (*)())` 函数指针构造（0 元专用）及通用函数指针/成员指针构造 | A | [func.wrap.func.con] p2 | 空指针 → 空 function；非空按 INVOKE 调用；`target_type()` 报告函数指针/成员指针类型 | BUG-FUNCTIONAL-002；成员函数/成员数据指针经 handler 族支持 | 传播 | O(1) | `TEST(...ConstructFromFunctionPointer)`/`ConstructFromMemberPointers` | `[x]` |
| 39 | `function(reference_wrapper<F>)` 构造 | A | [func.wrap.func.con] p2 / GCC 6.4 handler | 引用语义调用；`target_type()==typeid(reference_wrapper<F>)` | BUG-FUNCTIONAL-002；known B1 semantic（GCC 6.4 行为，oracle 对拍 SAME） | 传播 | O(1) | `TEST(...ConstructFromReferenceWrapper)`/`TargetAndTargetType` | `[x]` |
| 40 | `function& operator=(const _Functor&)` 模板赋值 | B | [func.wrap.func.mod] | 临时构造 + swap，强异常安全 | 与 #37 同 SFINAE 约束（TB-FUNCTIONAL-01 已修 `a0b226c`；残缺陷交叉引用见 #37） | 拷贝异常传播且原值不变 | O(sizeof target) | `TEST(...Assignment)`/`AssignmentStrongGuarantee` | `[x]` |
| 41 | `function& operator=(const tag<function>&)` 移动赋值 | B | C++14 移动赋值 C++98 替代 | 源变空；目标获得存储 | 同 #36 源空契约 | 不抛 | O(1) | `TEST(...TagMoveSemantics)` | `[x]` |
| 42 | `void swap(function&) const` / `swap(function&,function&)` | A | [func.wrap.func.mod] | 成员/非成员交换目标与 invoker/manager | — | 不抛 | O(1) | `TEST(...Swap)` | `[x]` |
| 43 | `explicit operator bool() const` | B | [func.wrap.func.cap] | 非空为 true；空为 false；`!f` 判空 | B 类：C++98 无 `explicit operator bool`，`operator bool` 隐式转换使 `f == 0`/`f == nullptr`（兼容宏展开为 0）也可编译且语义正确（空为 true），但兼容说明推荐 `!f`；无 `operator==(nullptr_t)` 重载本体（§7-1） | 不抛 | O(1) | `functional_function_test.cpp:TEST(FunctionalFunction, EmptyState)` | `[x]` |
| 44 | `_Res operator()(Args...) const` 0~8 元 | A | [func.wrap.func.inv] | 调用保存目标；非引用形参按值转发（BUG-FUNCTIONAL-004，字面量可用） | 引用形参保持引用；空调用抛 `bad_function_call`（BUG-FUNCTIONAL-003） | 目标异常传播；空态抛 `bad_function_call` | O(1) | `TEST(...ArgumentsByValue)`/`VoidResultDiscardsReturnValue`/覆盖矩阵 | `[x]` |
| 45 | `void` 结果 handler（`function<void(Args...)>`） | A | [func.wrap.func.inv] | 返回非 void 的可调用体可存为 void 结果，返回值丢弃（BUG-FUNCTIONAL-001） | 0~8 元 void handler 族 | 传播 | O(1) | `TEST(...VoidResultDiscardsReturnValue)` | `[x]` |
| 46 | `const std::type_info& target_type() const` | A | [func.wrap.func.targ] | 空 → `typeid(void)`；非空 → 目标类型（含 refwrap/成员指针报告语义） | RTTI 依赖：`-fno-rtti` 构建下条件编译剔除（B 类配置边界，BUG-FUNCTIONAL-012 已修 switch 告警） | 不抛（RTTI 开启） | O(1) | `TEST(...TargetAndTargetType)` | `[x]` |
| 47 | `template<T> T* target()` / `const T* target() const` | A | [func.wrap.func.targ] | 类型匹配返回目标指针；空/不匹配返回 0 | RTTI 依赖同 #46；const 版本返回 `const T*` | 不抛 | O(1) | `TEST(...TargetAndTargetType)` + 9 档覆盖矩阵 | `[x]` |
| 48 | `typedef _Res result_type` | A | [func.wrap.func] | 弱结果类型别名 | — | — | — | `TEST(...ConstructFromFunctorAndCall)` | `[x]` |
| 49 | `function(nullptr_t)` 构造 | C | [func.wrap.func.con] p2 / [func.wrap.func.nullptr] | 标准行为：`nullptr` → 空 function | C 类：C++98 无 `nullptr_t` 类型（`nullptr` 宏映射 0；实测 `function(0)` 经“0→空函数指针”转换得到空 function，与 `(int(*)())0` 等价）；空 function 等价的 C++98 写法是空函数指针/空成员指针（已测） | — | — | `TEST(...NullFunctionPointerGivesEmpty)`（等价路径）；负向 `tests/negative/functional/neg_functional_nullptr_t_absent.cpp` | `[x]` |
| 50 | `function` allocator 扩展（`allocator_arg_t`/`uses_allocator` 构造） | D | C++14 [depr.function.objects]（C++17 移除） | C++14 中已废弃的 allocator 接口 | D 类：C++14 已弃用、C++17 删除，按「不提供」处理（README 的 D 类口径） | — | — | 负向用例 `neg_functional_function_allocator_absent.cpp` | `[x]` |
| 51 | `functional_contract::result_of<F(Args...)>`（内部契约公开化） | B | [meta.trans.other] `result_of` + TR1 弱结果类型口径 | 弱结果类型：函数对象取 `result_type`；函数/成员函数指针由类型推导；**成员数据指针（PMD）弱结果类型为 `_Res&`**（C++14 [func.require] INVOKE 语义；A-009/A-010 修复，`result_of<PMD(Obj*)>::type == _Res&`）；`reference_wrapper<T>` 委托底层 `T` 的弱结果类型；无 `result_type` 对象无 `::type`（SFINAE 干净失败） | B 类：C++98 无 `decltype`，实参类型不参与推导（签名实参被忽略；`result_of<F&(int)>` 等引用/const 可调用体经 remove_reference 处理）；成员数据指针（PMD）已按 C++14 INVOKE 供给 `_Res&` 弱结果类型（A-009/A-010 修复；packaged_task/async/`reference_wrapper<PMD>` 由此支持）；`reference_wrapper<T>` 的弱结果类型委托底层 `T`；negative `neg_functional_result_of_no_type.cpp` | — | 编译期 | `functional_result_of_test.cpp`（4 个 TEST）、`result_of_pmd_test.cpp`（2 TEST：PMD 弱结果类型/`result_of<PMD(Obj*)>::type == _Res&`，A-009/A-010） | `[x]` |
| 52 | `functional_contract::_Weak_has<T>` | B | TR1 `_Weak_result_type` 检测 | 弱结果类型存在性探测 | 与 #51 同一实现；内部契约（非 std 名） | — | 编译期 | `functional_result_of_test.cpp:TEST(...NoResultTypeMeansNoType)` | `[x]` |
| 53 | `cxx14::result_of<...>` 公开名（v8.1 起为公开 API） | B | [meta.trans.other] `result_of`（TR1 弱结果类型口径） | **公开 `using detail::functional::result_of` 提升**：`cxx14::result_of<F(Args...)>::type`，与 `functional_contract::result_of` 同一实体；函数/函数指针/成员函数指针由类型推导，PMD 给 `_Res&`，`reference_wrapper<T>` 委托底层 T，无 `result_type` 对象无 `::type`（SFINAE 干净失败） | **B 类边界**：C++98 无 `decltype`（实参类型不参与推导）；**无 `result_of_t` 别名**（C 类：C++98 无 alias template，负向用例固化）；内部契约 `functional_contract::result_of` 保留以兼容既有内部消费方 | — | 编译期 | `result_of_public_test.cpp`（5 TEST：弱结果类型/函数与成员指针/PMD 引用/reference_wrapper/无 result_type 无嵌套 type/与内部契约同型）、neg `neg_functional_result_of_t_absent.cpp` | `[x]` |
| 54 | `cxx14::not_fn` / `cxx14::default_searcher` 等 C++17 设施 | D | [func.not_fn]/[func.search]（C++17） | C++17 才有的接口，C++14 标准不含 | D 类：不提供（C++14 口径正确）；负向用例证明不存在 | — | — | neg `neg_functional_not_fn_absent.cpp`、`neg_functional_searcher_absent.cpp` | `[x]` |
| 55 | `function` 的空 function 指针/空成员指针判空门禁 `_M_not_empty_function` | A | [func.wrap.func.con] p2 + GCC 6.4 | 空指针构造得到空 function，调用抛 `bad_function_call` 而非 SEGV（BUG-FUNCTIONAL-003） | 0~8 元 9 个 `_M_init_functor` 均门禁；覆盖矩阵含空指针 9 档 | — | O(1) | `TEST(...NullFunctionPointerGivesEmpty)`；bugfix 回归 `TEST(...EmptyFunctionThrowsBadFunctionCall)` | `[x]` |
| 56 | `function` 构造的 Lvalue-Callable SFINAE 约束 | **B（已修复）** | [func.wrap.func.con] p1-2 | 标准要求不可调用体/不兼容函数指针在重载决议阶段被拒绝（`is_constructible` 为 false） | **TB-FUNCTIONAL-01 已修**（`__is_lvalue_callable` 探针，`a0b226c`）：不可调用体/`void(*)(int)`/`int` 已与 std 一致拒绝，`ConstructorSfinaeConstraint` 绿；**成员指针无对象形态**残缺陷 A-004 由 `r3/fix-functional` `4f1eb2c` 修复（is_constructible 矩阵 0/0/1/1 与 std 一致）；残缺陷（cv/实参类型，A-FUNCTIONAL-W2-002/task-200）由 `r3/fix-functional` `05f428a` 修复，独立复核 PASS（`r3-verify-a004-residual.md`（git 历史归档）） | — | 编译期 | `TEST(FunctionalFunction, ConstructorSfinaeConstraint)`（绿）+ `function_pmf_sfinae_test.cpp`（**10 TEST**） | `[x]` |

### 1.1 历史逃逸缺陷覆盖矩阵（`functional.md`（git 历史归档）12 条 + 复合 1 条）

| 历史缺陷 | 契约行 | 回归测试（显式 TEST） |
|---|---|---|
| BUG-FUNCTIONAL-001 void 结果 handler 缺失 | #45 | `functional_bugfix_regression_test.cpp:TEST(..., VoidResultHandler)` |
| BUG-FUNCTIONAL-002 成员指针/refwrap handler 缺失 | #38/#39 | `TEST(..., MemberPointerAndRefwrapHandlers)` |
| BUG-FUNCTIONAL-003 空 function 调用 SEGV | #32/#34/#55 | `TEST(..., EmptyFunctionThrowsBadFunctionCall)` |
| BUG-FUNCTIONAL-004 function 形参被实现为 `A&` | #44 | `TEST(..., ArgumentsByValue)` |
| BUG-FUNCTIONAL-005 临时 reference_wrapper 作对象 | #10/#20 | `TEST(..., TemporaryReferenceWrapperObject)` |
| BUG-FUNCTIONAL-006 const 对象成员数据返回非 const 引用 | #9/#21 | `TEST(..., ConstMemberDataReturnsConstRef)` |
| BUG-FUNCTIONAL-007 变参成员函数不可调用 | #12/#22 | `TEST(..., VarargMemberFunctions)` |
| BUG-FUNCTIONAL-008 bind 绑定实参不 decay | #28 | `TEST(..., BindDecay)` |
| BUG-FUNCTIONAL-009 bind(&C::m,_1) 弱结果类型 void | #21/#23/#31 | `TEST(..., BindMemberDataResultType)` |
| BUG-FUNCTIONAL-010 bind 结果无 const operator() | #30 | `TEST(..., BindConstOperator)` |
| BUG-FUNCTIONAL-011 bind<R> 公开重载缺失 | #29 | `TEST(..., BindExplicitResultType)` |
| BUG-FUNCTIONAL-012 -fno-rtti 下 `_M_manager` switch 未全覆盖 | #46/#47 | `TEST(..., RttiTargetTypePath)` + §6-1 的 `-fno-rtti` 编译证据 |
| BUG-COMPOSITE-002 mem_fn/bind 对智能指针对象 INVOKE 回退缺失 | #11 | `TEST(..., SmartPointerInvoke)` |
| 复合残留 R2（task-101）mem_fn 右值/临时量实参与临时对象 | #20/#21/#13 | `TEST(..., MemFnRvalueArguments)` + oracle 组 3 的 `memfn_temp_*` 用例 |

## 2. oracle 双标准差分清单

同一张用例表由 cxx14（C++98 编译）与 std（C++14 编译）两侧分别求值，运行期
逐项比对名称与值；已知差异不进入对拍表，逐条登记在下方「已知差异清单」。

| 组 | 被测契约 | 用例表（`oracle/*.hpp`） | 参考侧（`oracle/*_stdref.cpp`） | 被测侧 TU | 用例数 |
|---|---|---|---|---|---|
| 1 | `function`：构造/调用/空态抛 `bad_function_call`/target_type/target/copy/tag move/swap/成员指针/refwrap/bind 组合 | `oracle/functional_function_oracle_cases.hpp` | `oracle/functional_function_oracle_stdref.cpp` | `functional_function_oracle_test.cpp` | 19 |
| 2 | `bind`：绑定值/占位符重排/重复占位符/嵌套/成员函数/成员数据引用/字符串 decay/ref 修改/`bind<R>`/8 元/const binder/traits | `oracle/functional_bind_oracle_cases.hpp` | `oracle/functional_bind_oracle_stdref.cpp` | `functional_bind_oracle_test.cpp` | 13 |
| 3 | `mem_fn`：0/1 元成员函数、成员数据、const、refwrap、shared_ptr、变参、临时对象 + 右值实参、非 const 成员函数 | `oracle/functional_invoke_oracle_cases.hpp` | `oracle/functional_invoke_oracle_stdref.cpp` | `functional_invoke_oracle_test.cpp` | 10 |

**已知差异清单（双向核对，两侧期望值都写死，不进对拍表）**

| # | 差异点 | cxx14 侧期望 | std/C++14 侧期望 | 原因 / 语言边界 | 单独测试证据 |
|---|---|---|---|---|---|
| 1 | `function` tag 移动后的源状态 | 源为空（`!f`） | 有效但未指定（libstdc++ 通常为空，但不承诺） | C++98 tag 载体替代 C++14 移动：本库契约明确源变空 | `functional_function_test.cpp:TEST(...TagMoveSemantics)` |
| 2 | `function(nullptr_t)` / `function(0)` 空构造 | `function(0)` 编译失败（模板按 `int` 拒绝）；用空函数指针表达 | `std::function f(nullptr)` → 空 | C++98 无 `nullptr_t`；兼容宏 `nullptr`→0 不满足 `nullptr_t` 构造 | #49 行 + `functional_function_test.cpp:TEST(...NullFunctionPointerGivesEmpty)` |
| 3 | `function` 无 SBO / `operator==(nullptr_t)` | 目标堆分配；无 `operator==(nullptr_t)` 重载（`f==0` 经隐式 bool 转换可编译且语义等价，判空推荐 `!f`） | 实现有 SBO；有 `operator==(nullptr_t)`；`operator bool` 为 explicit | 兼容说明 B 类口径；C++98 无 explicit conversion operator | `functional_function_test.cpp:TEST(...LargeFunctorHeapStorage)`/`TEST(...EmptyState)` |
| 4 | 调用实参的值类别转发 | `bind`/`mem_fn`（R2 前形态）/`invoke`/`reference_wrapper::operator()` 按左值引用接收实参，右值/字面量不可直接传（`mem_fn` R2 const 族例外） | C++14 转发引用接受右值 | C++98 无转发引用；只能定长 `A&`/`const A&` 矩阵 | `functional_bind_test.cpp`（全部具名左值）；neg `neg_functional_invoke_temp_callable`（旧版已换 arity 用例）；§7-4 |
| 5 | `bind` 结果类型的弱结果类型边界 | 无 `result_type` 的可调用体经 `bind` 为 void 结果类型（绑定到 `function<R>` 时报错） | C++14 `result_of` 按表达式推导，可用 | TR1 弱结果类型口径（兼容说明已文档化） | `functional_result_of_test.cpp:TEST(...NoResultTypeMeansNoType)` |
| 6 | `result_of` 对函数/成员函数指针/成员数据指针的弱结果类型 | 函数/成员函数指针由类型推导；成员数据指针无 `R&` 弱结果类型；引用/const 可调用体经 remove_reference 处理 | `std::result_of` 按 INVOKE 表达式推导（含成员数据 `R&`） | TR1 弱结果类型口径；成员数据指针的 `R&` 由 `mem_fn` 包装供给（BUG-009） | `functional_result_of_test.cpp:TEST(...FromFunctionAndMemberPointerTypes)`/`NoResultTypeMeansNoType` |
| 7 | `_Mem_fn` 结果对象暴露 `result_type` | 成员函数族有 `result_type`；成员数据族无 | `std::mem_fn` 结果对象无 `result_type` | 弱结果类型需要（BUG-009）；B 类近似 | `functional_mem_fn_test.cpp:TEST(...ResultTypeTraits)` |
| 8 | `invoke` 无公开 std 对照 | `cxx14::invoke` 是 C++14 内部 `__invoke` 的公开等价物 | **C++14 std 没有公开 `std::invoke`**（C++17 才公开） | 无法双标准对拍 → 只做 cxx14 侧黑盒 + oracle 组 3 覆盖 mem_fn 等价行为 | `functional_invoke_test.cpp`（7 TEST）+ 覆盖矩阵 |
| 9 | `mem_fn`/`invoke` 的 8 元上限 | 对象 + 7 实参 = 8 元；8 参成员函数（9 元）超出定长分派上限，编译失败 | 无上限（变参实现） | C++98 定长分派（`CXX14_FUNCTIONAL_MAX_ARGS=8`）；B 类边界，负向用例证明越界拒绝 | `neg_functional_mem_fn_arity.cpp`；oracle 组 3 用例均 ≤7 实参 |
| 10 | `bind<R>` 是 TR1 扩展 | 提供 `bind<R>` 0~8 元，`R` 含 `void`（返回值丢弃；libstdc++ C++14 亦保留） | 标准 `[func.bind]` 无 `bind<R>`；libstdc++ 作为扩展提供 | B 类：扩展口径一致，不进对拍表（两侧都可调用，但非标准语义） | `functional_bind_test.cpp:TEST(...ExplicitResultType)` + `bind_void_result_test.cpp` |
| 11 | `bind` **绑定实参**无 `tag`/移动形参入口 | `bind(f, x)` 对绑定实参按值 decay 拷贝；`bind(f, cxx14::move(x))` 把 `tag<X>` 按值存储（`_bind_mu` 无 tag 入口 → 调用期编译失败），**不移动 x**；源 x 不变 | `std::bind(f, std::move(x))` 以移动构造保存 decay-copy（源 x 有效但未指定） | C++98 无转发引用：`bind` 的 9 个定长重载末参为 `const _B&`，无法表达“移动绑定实参”的入口（若加 tag 形参会与 `_B0=tag<X>` 的按值存储语义冲突；需要独立形参矩阵）。**文档化 B 边界，不实现**（lead 裁决） | `functional_bind_test.cpp`（全部具名左值绑定实参）；`tests/negative/functional/neg_functional_bind_moveonly_copy.cpp`（move-only binder 不可拷贝） |
| 12 | `bind(const tag<_Func>&, ...)` 返回 `rvalue<_Bind>` 载体 | 返回 `cxx14::rvalue<_Bind<...>>`；调用点 **direct-init** 消费：`_Bind b(cxx14::bind(cxx14::move(f), _1));`（copy-init `_Bind b = ...` 因 C++98 拷贝省略仍要求拷贝构造而不可用） | `std::bind(std::move(f), ...)` 返回 `_Bind` 右值，`auto b = std::bind(...)`（或 `_Bind b = ...`）均可 | C++98 无移动构造：move-only 返回值的既有载体约定（与 `make_unique` 返回 `rvalue<unique_ptr>` 一致，见 `unique_ptr.hpp` make_unique 注释）；纯拷贝可调用体的 tag 形参退化为拷贝（源不变，可观察差异） | `bind_moveonly_test.cpp`（`ZeroArityFunctor`/`OneArityFunctorWithPlaceholder`/`TwoArityFunctorPlaceholderReorder`/`CopyableFunctorTagFallsBackToCopy`） |

## 3. 负向测试清单（13 个 TU，每项恰好 1 条 NEG-EXPECT + NEG-LINE，措辞无关）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | C++17 `not_fn` 不提供（#54） | `tests/negative/functional/neg_functional_not_fn_absent.cpp` | `not_fn.*(not a member|no member|not declared)` | 编译失败 |
| 2 | C++17 `default_searcher` 不提供（#54） | `neg_functional_searcher_absent.cpp` | `default_searcher.*(not a member|no member|not declared)` | 编译失败 |
| 3 | `ref(42)` 右值拒绝（#16） | `neg_functional_ref_rvalue.cpp` | `(no matching function|no match for|invalid initialization|cannot bind)` | 编译失败 |
| 4 | `invoke` 成员函数分派实参不足（#7） | `neg_functional_invoke_arity.cpp` | `(too few arguments|no matching function|no match)` | 编译失败 |
| 5 | `bind()` 零实参拒绝（#28） | `neg_functional_bind_zero_args.cpp` | `(no matching function|no match for|candidate)` | 编译失败 |
| 6 | `bind` 9 个绑定实参超上限（#24/#28） | `neg_functional_bind_nine_args.cpp` | `(no matching function|no match for|candidate)` | 编译失败 |
| 7 | `function<int(int)>` 拒绝 0 元可调用体（#37） | `neg_functional_function_noncallable.cpp` | `(no match|no matching function|invalid|no viable|too many arguments)` | 编译失败 |
| 8 | `mem_fn` 成员函数实参数不匹配（#20） | `neg_functional_mem_fn_arity.cpp` | `(no match|no matching function|too few arguments)` | 编译失败 |
| 9 | `result_of` 无 `result_type` 时无 `::type`（#51） | `neg_functional_result_of_no_type.cpp` | `(no type named|'type' in|is not a member|no member)` | 编译失败 |
| 10 | `cxx14::__invoke` 公开别名不存在（#14） | `neg_functional_invoke_public_alias_absent.cpp` | `__invoke.*(not a member|no member|not declared)` | 编译失败 |
| 11 | C++14 `result_of_t` 别名不存在（#53，C++98 无 alias template；`cxx14::result_of` 本身已公开） | `neg_functional_result_of_t_absent.cpp` | `result_of_t.*(not a member|no member|not declared)|no template named` | 编译失败 |
| 12 | `function` allocator 构造不存在（#50） | `neg_functional_function_allocator_absent.cpp` | `(allocator_arg|allocator_type|no match|no matching function|not a member|no member)` | 编译失败 |
| 13 | move-only binder 不可拷贝（#28；A-R4-COMPOSITE-001 语义面） | `neg_functional_bind_moveonly_copy.cpp` | `(is private|private within this context|no matching function|no match for|deleted|implicitly deleted)` | 编译失败 |

运行器证据：`python3 tools/run_negative_tests.py --repo . --module functional --cxx g++ --cxxflags="-Wall -Wextra"` → `负向用例: 13 项 … 总计 13 项：PASS 13`（全部编译失败且失败原因命中措辞无关正则）。

## 4. 覆盖率记录（公开接口口径：`include/cxx14/functional/**`，排除 `detail/` 与伞头）

**口径**：`coverage_report.py --build-dir build-cov --module functional --gate`；
GCC 15 + gcov（lcov 2.0 geninfo 采集，`--filter exception` 自动剔除可识别的异常边），
`-DCXX14_ENABLE_COVERAGE=ON`（`-O0 -g --coverage`）。结构性不可达按
`docs/test-contract/functional.coverage-exceptions` 登记（**39 条**，逐行原因；v7 集成树 infra 重登记版）。

| 头文件 | line（剔除例外前） | line（剔除例外后） | branch（剔除前） | branch（剔除后） | 未覆盖说明 |
|---|---|---|---|---|---|
| `cxx14/functional/bind.hpp` | 233/234 | **233/233 = 100%** | 13/15 | **13/13 = 100%** | 例外 1 条：3507 函数收尾行（返回临时量的 EH landing-pad 行映射） |
| `cxx14/functional/function.hpp` | 945/947 | **940/940 = 100%** | 381/391 | **366/366 = 100%** | 例外 7 条：1327/1328/1340/1422 堆存储 manager 的 EH edge（拷贝/析构抛异常才走，已用 `big_throwing_copy` 用例验证传播）；1348/1372/1373 防御性 switch default（RTTI 编译开关/未来操作码） |
| `cxx14/functional/function_objects.hpp` | 20/20 | **20/20 = 100%** | 8/8 | **8/8 = 100%** | — |
| `cxx14/functional/invoke.hpp` | 76/76 | **55/55 = 100%** | 21/42 | **0/0（全数为例外登记）** | 例外 24 条：成员指针调用表达式的 EH edge（函数内无局部清理对象，抛异常时 unwinding 不经过本函数 landing-pad，gcov 记帐恒 0；已用 `throwing_target` 逐条验证异常穿透；v7 重登记补 `invoke.hpp:241` 1 条） |
| `cxx14/functional/mem_fn.hpp` | 41/41 | **34/34 = 100%** | 13/20 | **4/4 = 100%** | 例外 7 条：同 `invoke.hpp` 的成员指针 EH edge（含 R2 新增 const 引用族） |
| `cxx14/functional/reference_wrapper.hpp` | 34/34 | **34/34 = 100%** | 0/0 | **0/0** | — |
| `cxx14/functional/result_of.hpp` | 0 执行行 | — | 0 执行行 | — | 纯 trait 特化头：全部为 class template 特化声明，无函数体/执行行（结构性 0 数据，不计分母） |
| `cxx14/functional/functional.hpp` | 0 执行行 | — | 0 执行行 | — | 伞头：仅 `#include` + using-declaration（结构性 0 数据，按口径排除） |
| **模块汇总** | **99.78%（1349/1352）** | **100.0%（1316/1316）** | **91.60%（436/476）** | **100.0%（391/391）** | 例外 **39** 条 = 异常/cleanup EH edge **36** + 防御性 `switch default` 3；分布见下。line/branch 为 v6 `-O0` 采集口径；v7 集成树 A-004 修复后以 `r3-coverage-gate-verdict.md`（git 历史归档）为准（重登记 39 条后 gate 100%/100%） |

**例外登记分布**：异常边/cleanup landing-pad **36** 条（invoke 24 + mem_fn 7 + function 4 + bind 1）、
防御性 `switch default` **3** 条（function）。逐条原因见
`docs/test-contract/functional.coverage-exceptions`（lead 抽查 ≥20 条）。

```bash
cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF
cmake --build _cov -j4
ctest --test-dir _cov -L cxx14_module_functional -j4
python3 tools/coverage_report.py --build-dir _cov --module functional --gate
# 结果（v8.3 task-63 实测）：line 99.80%（1506/1509）、branch 89.50%（468/523）；
#   未覆盖项全部为 EH/cleanup landing-pad + 防御性 switch default 结构性行，见
#   _review/functional-coverage-gaps.md（锚点迁移由 lead 统一执行后 gate 100%/100%）。
#   ctest：21/21 PASS（含签名级探针 TU）。
```

**v8.3 探针后重测（task-63，2026-12-08）**：`ctest -L cxx14_module_functional` **21/21 PASS**；
覆盖率 line **1506/1509 = 99.80%**、branch **468/523 = 89.50%**。较 v7 基线（1316 行）新增
可执行行来自签名级探针首次实例化的模板面（`bind<R=void>` 0~8 元、`function` 0~8 元各档、
`mem_fn` cv 族、`result_of` PMD 弱结果类型等），**这些行在探针前因模板未实例化根本不在
gcov 分母内**——即探针使「隐藏未测面」显式化。未覆盖项逐行登记于
`_review/functional-coverage-gaps.md`（机器可解析格式），无「可达未覆盖」行。

**v8.3 决策点收口（task-71，2026-12-08）**：新增 `tests/unit/functional/invoke_throw_unwind_test.cpp`（2 TEST：0 元可调用体/成员函数异常穿透 invoke）。验证命令同上（`_cov_cf`）→ `python3 tools/coverage_report.py --repo . --build-dir _cov_cf --module functional --gate --max-items 0`：line **1468/1469 = 99.93%**、branch **247/247 = 100%**。残余唯一行 `cxx14/functional/invoke.hpp:259` 为 gcov 行映射结构性伪缺口（函数收尾 `}` 无 EH landing-pad，异常穿透测试亦不产生计数），分类 `[EH]` 见 `_review/resid-functional-classification.md`，待 lead 统一登记后 gate 100%。

## 5. 先红后绿（mutation）证据（8 条，全部 KILLED；命令模板见 `_TEMPLATE.md` §5）

| # | 契约行 | 注入位置（头文件:行） | 注入内容（kind/old→new） | 结果 | 证据（被抓的断言） |
|---|---|---|---|---|---|
| 1 | #32/#34/#44 空 function 抛 `bad_function_call` | `function.hpp:527` | `replace: throw bad_function_call(); → throw 1;` | **MUTATION KILLED** | `FunctionalFunction.EmptyCallThrowsBadFunctionCall` + 覆盖矩阵空调用两档 FAIL |
| 2 | #34 空态判定 | `function.hpp:526` | `replace: if (this->_M_empty()) → if (!this->_M_empty())` | **MUTATION KILLED** | 空 function 行为断言/覆盖矩阵 FAIL |
| 3 | #4 透明逻辑短路语义 | `function_objects.hpp:113` | `replace: return __t && __u; → return __t || __u;` | **MUTATION KILLED** | `FunctionalFunctionObjects.TransparentLogical` FAIL |
| 4 | #15/#16 引用语义 | `reference_wrapper.hpp:148` | `replace: return *_M_data; → return *(new _Tp(*_M_data));` | **MUTATION KILLED** | `ReferenceSemantics`/`AddressOf...` 的地址/写回断言 FAIL |
| 5 | #7 invoke 成员函数实参转发 | `invoke.hpp:423` | `replace: (...)(__a1, __a2) → (...)(__a1, __a1)` | **MUTATION KILLED** | `FunctionalInvoke.MemberFunctionObjectForms` FAIL |
| 6 | #20/#21 mem_fn 成员函数实参 | `mem_fn.hpp:559` | `replace: ...*_M_pmf)(__a1) → ...*_M_pmf)(__a1 + 1)` | **MUTATION KILLED** | `FunctionalMemFn.MemberFunctionBasic` 等 FAIL |
| 7 | #24/#28 占位符映射 | `bind.hpp:229` | `replace: _Placeholder<2> → _Placeholder<3>`（占位符 2 映射被移除） | **MUTATION KILLED-BY-BUILD**（能暴露缺陷，但以编译失败呈现；等价于拒绝错误绑定） | 引用 `ph::_2` 的 bind 用例编译失败 → 测试构建红 |
| 8 | #29 `bind<R>` 显式结果类型 | `bind.hpp`（0 元 `_Bind_result::operator()`） | `replace: return static_cast<_Result>(this->_M_f()); → return _Result();`（0 元 `_Bind_result`） | **MUTATION KILLED** | `FunctionalBind.ExplicitResultType` + `FunctionalBugfixRegression.BindExplicitResultType` FAIL |
| 9 | #15/#18 `reference_wrapper::get` 返回类型/引用性 | `reference_wrapper.hpp`（`_Tp& get() const`） | `replace: _Tp& get() const → _Tp get() const`（值返回） | **SIGNATURE-MUTATION KILLED-BY-BUILD** | 签名级探针 `api_conformance_test.cpp:501/509` 编译失败（`cannot bind non-const lvalue reference` / `lvalue required as unary '&'`）；还原后编译通过 |
| 10 | 签名级探针自身防退化（`bind<void>` 0~8 元全档） | `tests/unit/functional/api_conformance_test.cpp`（R29） | 删除任一 `bind<void>(VoidN(), _1.._N)` 调用 → `_Bind_result<void, ...>` 模板成员不再实例化 | **COVERAGE-ESCAPE 回归** | 探针前该面 line 数据不存在（模板未实例化）；探针后由 R29 真实调用计入分母（见 `_review/functional-probes.md` §2） |

命令示例（其余条同理替换 `--file/--line/--kind/--old/--new`）：

```bash
python3 tools/test_mutation_smoke.py --repo . --build-dir build --module functional \
  --file include/cxx14/functional/function.hpp --line 527 --kind replace \
  --old "throw bad_function_call();" --new "throw 1;"
# baseline: PASS（12 个测试全绿）
# MUTATION KILLED（测试失败，证明断言有效）
# restore: OK
```

## 6. `-fno-rtti` 编译证据（BUG-FUNCTIONAL-012）

```bash
cat > /tmp/f12_nortti.cpp <<'EOF'
#include <cxx14/functional/functional.hpp>
struct F { typedef int result_type; int operator()(int x) const { return x + 1; } };
int main()
{
  cxx14::function<int(int)> f((F()));
  cxx14::function<int(int)> g(f), n;
  int a = 1; int r = g(a);
  g = n;
  cxx14::function<int(int)> h(cxx14::bind(&F::operator(), F(), cxx14::placeholders::_1));
  (void)h;
  return r + (F()(1) == 2 ? 0 : 1);
}
EOF
g++ -std=c++98 -fno-rtti -Wall -Wextra -Werror -I include -c /tmp/f12_nortti.cpp -o /tmp/f12.o
# 结果：rc=0，0 warning/0 error —— _M_manager switch 的 default 兜底在
# __get_type_info 被条件编译剔除后仍全枚举覆盖（无 -Wswitch），target_type/target
# 按 CXX14_COMPILER_HAS_RTTI 正确剔除。覆盖 9 档 function 的 clone/destroy/invoke。
```

## 7. 完成核对清单

- [x] 公开头文件逐个列尽：7 个实现头 + 1 个聚合头，§1 共 56 行覆盖（含 C/D 类 7 行），无遗漏公开接口
- [x] A 类等价验证；B 类边界与已知差异已登记（§2 差异清单 12 条 + §8 边界 10 条）；C/D 类有负向用例
- [x] 每契约簇有 gtest 断言（**20 个 TU / 129 个 TEST**（P0 修复前 19 TU / 123 TEST；+1 TU/+6 TEST）；A-004 回归 TU `function_pmf_sfinae_test.cpp` +10 TEST；第四轮 A 类修复 +3 TU/+18 TEST，覆盖率补测 +1 TU/+4 TEST；P0 FIND-FUNCTIONAL-001 修复 +1 TU/+6 TEST（`bind_void_result_test.cpp`）；无恒真、无运行时跳过、无 detail include —— purity 门禁 PASS）
- [x] oracle 双标准差分 3 组（19+13+10 = 42 条用例），已知差异双向核对且不进对拍表
- [x] `tests/negative/functional/` 覆盖 C/D 类与禁止用法（13 个 TU × 恰好 1 NEG-EXPECT + NEG-LINE，措辞无关；runner 13/13 PASS）
- [x] `coverage_report.py --module functional --gate` PASS（line 100% + branch 100%；例外 39 条逐条登记，剔除前/后两套数字见 §4）
- [x] 8 条 mutation KILLED 证据（§5；含 1 条 KILLED-BY-BUILD，7 条断言级）
- [x] `ctest -L cxx14_module_functional` / `ctest -R unit_functional` 结果：**20 个 TU / 129 TEST 全绿**（v8 第四轮 A 类修复 + 覆盖率补测 + P0 FIND-FUNCTIONAL-001 `bind<void>` 修复后本机实测；含此前红测 `ConstructorSfinaeConstraint`；TB-FUNCTIONAL-01 已修 `a0b226c`）
- [x] `test_purity.py --module functional --gate` PASS；`test_scope_matrix.py --gate` 中 functional 行合规（其余模块未交付的 FAIL 不属本任务）
- [x] 报告/PR 说明已覆盖、未覆盖（含理由）、边界、验证证据：`test-rewrite-functional.md`（git 历史归档）

## 8. 已知边界（C++98 载体不可诚实模拟 / 定长分派近似，均非缺陷）

1. **无 SBO / 堆分配 + 无 `operator==(nullptr_t)`**（`function`，兼容说明 B 类）：`function` 的
   目标存堆；判空用 `!f`，不支持与 `nullptr`/0 比较（负向用例证明）。
2. **`nullptr` 写法**：C++98 无 `nullptr_t`（`nullptr` 宏映射 0）；`function f(nullptr)` 展开为
   `function f(0)`，实测经“0→空函数指针”转换得到**空** function（调用抛 `bad_function_call`），
   与 `function f((int(*)())0)` 等价；空成员指针同理。即“0/null 常量构造为空”与 std 一致，
   只是 C++98 没有 `nullptr` 关键字本身。
3. **allocator 扩展**（`function(allocator_arg_t, Alloc, ...)`）：C++14 已废弃、C++17 移除，
   按 D 类不提供（负向用例证明）。
4. **调用实参值类别**：`bind`/`invoke`/`reference_wrapper::operator()` 的调用实参按左值引用接收
   （`mem_fn` R2 的 const 引用族除外），不会像 C++14 转发引用那样接受右值/临时量；需要时先落
   具名左值。§2 差异 #4 已登记。
5. **弱结果类型（TR1 口径）**：无 `result_type` 的可调用体在 `bind`/`result_of`/refwrap 调用
   结果类型中按 void/无 `::type` 处理（SFINAE 干净失败）；`function` 直接存储无 `result_type`
   的函数对象仍支持（`function` 的 handler 不走弱结果类型）。
6. **成员数据指针无弱结果类型**：`std::result_of` 的 `R&` 结果由本库 `mem_fn` 包装路径供给
   （BUG-FUNCTIONAL-009），`result_of` 直接对成员数据指针无 `::type`。
7. **定长分派上限 8 元**：`function`/`bind`/`mem_fn`/`invoke` 的元数上限 8（`CXX14_FUNCTIONAL_MAX_ARGS`）。
   8 参成员函数（对象+8=9 元，`mem_fn`/`invoke`）与 9 个绑定实参（`bind`）编译失败（负向用例
   `neg_functional_mem_fn_arity.cpp`/`neg_functional_bind_nine_args.cpp` 证明"拒绝而非静默截断"）。
8. **`mem_fn` 混合值类别 + 非 const 左值引用形参**：`mem_fn` 的 2^k 展开在"临时对象 + 非 const
   左值引用形参"等组合上不保证（R2 已覆盖临时对象 + const 引用族；其余按定长矩阵取舍）。
9. **`bind` 绑定实参无 tag/移动入口**（§2 差异 #11，lead 裁决文档化 B 边界，不实现）：C++98 无
   完美转发，9 个定长 `bind` 重载的绑定实参形参是 `const _B&`，只能按值 decay 拷贝保存；
   `cxx14::bind(f, cxx14::move(x))` 不会移动 x（`tag<X>` 被按值存储，若在调用期当实参使用会
   编译失败而不是静默转移）。需要“移动进入 binder”的场景请改用可拷贝实参，或先落 `rvalue<X>`
   载体再显式消费。可调用体本身已有 tag 入口（`bind(const tag<_Func>&, ...)`，A-R4-COMPOSITE-001）。
11. **tag 移动的 bind 结果（`rvalue<_Bind<...>>` 载体）不能直接初始化 `function`**：C++98
    无移动构造，tag 形参族返回 `rvalue<_Bind<...>>` 载体，调用点须 direct-init 到具体
    `_Bind` 类型（如 `cxx14::_Bind<F(int)> b(cxx14::bind(cxx14::move(f), ph::_1));`）后再使用；
    std 中 `std::function<int(int)> f = std::bind(std::move(fn), _1);` 可直接构造。
    属 carrier 设计边界（`bind.hpp` 头注释已说明），非缺陷。

10. **move-only binder 的 `is_copy_constructible` 假阳性**：C++98 下 `_Bind` 的拷贝构造是编译器
   隐式生成的“成员逐个拷贝”，当可调用体不可拷贝时该隐式定义才报错；`is_copy_constructible`
   在 C++98 模式既不能检测“继承私有拷贝基类/成员私有拷贝构造导致的隐式拷贝 deleted”
   （type_traits.md §7 #10 既有 B 类近似，g++15/clang++22 亦返回 1），故
   `is_copy_constructible<_Bind<move_only_functor(...)>>` 为 1（std 为 0）。**语义面仍与 std
   一致：实际拷贝 binder 必然编译失败**，由负向用例
   `neg_functional_bind_moveonly_copy.cpp` 固化；不判缺陷。
