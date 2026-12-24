# functional 模块接口契约（`cxx14/functional`）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `functional`（聚合头 `#include <cxx14/functional/functional.hpp>`；伞头 `<cxx14/cxx14.hpp>` 经它引入） |
| 公开头文件 | `include/cxx14/functional/functional.hpp`（49 行）、`include/cxx14/functional/bind.hpp`（8786 行）、`include/cxx14/functional/function.hpp`（5776 行）、`include/cxx14/functional/function_objects.hpp`（68 行）、`include/cxx14/functional/invoke.hpp`（1425 行）、`include/cxx14/functional/mem_fn.hpp`（1898 行）、`include/cxx14/functional/reference_wrapper.hpp`（690 行）、`include/cxx14/functional/result_of.hpp`（872 行）；共 **8** 个公开头（排除 `detail/`；合计 **19564** 行；1.1.10 复核实测，含 P0-1..P0-3 修复后 `function.hpp`/`mem_fn.hpp`/`reference_wrapper.hpp` 增量）。内部支撑头：`include/cxx14/detail/container/functional_hash.hpp`（299 行，functional 写域）、`include/cxx14/detail/container/functional.hpp`（530 行，归 container；1.1.10 起承载全部函数对象与 9 个透明 `<void>` 特化） |
| 标准依据 | C++14 [func.wrap.func]（20.9.11：function/bad_function_call）、[func.wrap.func.con]/[inv]/[mod]/[targ]；[func.bind]（20.9.9）；[func.bind.place]/[func.bind.isbind]/[func.bind.isplace]（C++14 公开 trait 仅此两个；**无 `[func.bind.isrefwrap]` 条款**——`is_reference_wrapper` 是实现内部辅助名，见 #27）；[func.memfn]（20.9.10）；[refwrap]（20.9.4）；[func.invoke]（C++14 INVOKE）；[func.require]（INVOKE 定义）；[comparisons]（20.9.6 + C++14 透明 3 小节）、[arithmetic.operations]、[logical.operations]、[bitwise.operations]；[meta.trans.other] `result_of`（TR1 弱结果类型口径）；C++14 [depr.function.objects]/allocator 废弃条款。 |
| 测试目录 | `tests/unit/functional/`（16 个 TU / 118 个 TEST；含 T0 `placeholders_odr_test.cpp` + `placeholders_odr_test_tu2.cpp` 2-TU ODR 对、1.1.10 `member_typedefs_test.cpp` C++98 载体回归）；`tests/cxx14/functional/`（10 个 TU / 50 个 TEST；含 5-TU `decl_link` 族、1.1.10 `type_member_attrs` 对拍）；`tests/regression/functional/`（4 个 TU / 13 个 TEST，A5 等回归）；`tests/negative/functional/`（**28** 条负向用例；1.1.11 删除 6 条 N3，见 §15）；`tests/integration/`（2 个 TU / 4 个 TEST：`tuple_invoke_test.cpp`、`xintegration_functional_tuple_test.cpp`）；`check_test_includes.py` 禁测试包含细粒度头，`<cxx14/container/map.hpp>` 单头路径、独立头自足性由 out-of-tree 探针验证（§8 #17/#19、§14） |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（task-110）+ 1.1.7 属性族复核（task-169）+ 1.1.8 属性族复核（task-195）+ 1.1.9 声明与链接复核（task-223）+ 1.1.10 类型/成员/模板属性复核（task-243）+ 1.1.11 负向测试修订（task-265）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核报告见 `docs/验证/1.1.6/functional.md`；1.1.7 复核报告见 `docs/验证/1.1.7/functional.md`；1.1.8 复核报告见 `docs/验证/1.1.8/functional.md`；1.1.9 复核报告见 `docs/验证/1.1.9/functional.md`；1.1.10 复核报告见 `docs/验证/1.1.10/functional.md`；1.1.10 测试集成说明（C++98 Debug 类外定义）见 §14.2 与报告 §8；1.1.11 负向修订报告见 `docs/验证/1.1.11/functional.md` |
| 完成状态 | **本轮测试重写交付 + 1.0.4 A-impl 增补 + 1.0.5 B 复核 + 1.0.8 B 收口 + 1.1.6 属性族复核（task-110）+ 1.1.7 属性族复核（task-169）+ 1.1.8 属性族复核（task-195）+ 1.1.9 声明与链接复核（task-223）+ 1.1.10 类型/成员/模板属性复核（task-243）+ 1.1.11 负向测试修订（task-265）**：契约 66 行（A 44 / B 17 / C 2 / D 2 / R 1；R2 起 #27 由 A 改 B；1.0.5 B 复核 #33 由 A 改 B〔0~8 元定长上限，#17/#28/#44 保留 A 并显式标注 B 边界〕；A5 修复新增 #57；1.0.4 A-impl 新增 #58 `bit_not<T>`；1.1.9 新增 #59 `hash<T>` 启用面、#60 `hash<T>` 禁用主模板声明面；1.1.10 新增 #61 `function` 成员 typedef、#62 `reference_wrapper` 成员 typedef/嵌套探测、#63 `mem_fn(pmf)` 成员 typedef、#64 B 透明算术/位运算缺席、#65 B 成员 typedef 已知边界）；`tests/unit/functional/` 16 个 TU / 118 TEST；`tests/cxx14/functional/` 10 个 TU / 50 TEST；负向 28 条（1.1.10 基线 34 条，1.1.11 删除 6 条 N3，见 §15）；契约对账 `python3 tools/check_contract_refs.py --repo . --module functional`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module functional --gate` 输出为准；1.1.11 负向修订（task-265）：N3 清零（删除旧 #16/#25/#26/#27/#33/#34 共 6 条），#64 由 B 拆分为 A（透明比较/逻辑属性）+ 新增 #66 R（透明算术/位运算/`bit_not<void>` 释放条目，P0 候选待 1.1.12），#58/#60 同步，见 §15 |

**A/B/C/D/R 计数**：A 类 44 行、B 类 17 行、C 类 2 行、D 类 2 行、R 类 1 行（共 66 行）。R 类 = 1.1.11 负向修订复核为「本应支持（C++14 标准要求）但现行实现未提供」的释放条目（P0 候选移交 1.1.12 实现），不计入 A/B/C/D。

**1.0.5 B 复核（meta-extensions B 组，130 行 diff）**：逐边界组复现结论见
`docs/API分析/api-surface/b-actions/meta-extensions.md` §3。核心口径：
（a）**0~8 元定长展开**是 C++98 无变参模板的语言边界（function 9 个偏特化、
bind/reference_wrapper::operator() 定长重载），>8 元不可用由负向用例
`neg_functional_function_nine_arguments.cpp`、`neg_functional_refwrap_nine_args.cpp`、
`neg_functional_bind_nine_args.cpp` 锁定；
（b）`reference_wrapper::operator()` 的实参以左值引用形参转发（**实参须左值**，§7-4），
右值实参在重载决议期被拒绝；
（c）`function` 的 Lvalue-Callable 约束以 `__is_lvalue_callable` SFINAE 近似（#37/#40/#56），
不可调用体/不兼容函数指针 `is_constructible` 与 std 一致为 false；
（d）tag 载体移动构造/赋值（#36/#41）源变空，C++14 仅要求有效未指定；
（e）placeholders `_1.._29` 已全部提供（target.csv 变量行漏采属抽取口径），
但 C++98 定长 bind 的调用元数上限 8 使 `_9.._29` 仅 trait 可判（#24）；
（f）`explicit operator bool`（#43）以隐式 `operator bool` 近似，判空语义正确。

**1.0.8 B 收口（meta-extensions B 组，functional 130 行）**：验收输入与逐行处置见
`docs/API分析/api-surface/b-review/meta-extensions.md` §2/§3。130 行 **保留 B 121 +
fix 9 + upgrade 0**（fix 行 = `reference_wrapper::operator()` 9 行；其中 8 行
`target_only` 定长展开 + 1 行 `signature_mismatch` 同族，分类仍为 B）。
（a）**BUG-108-META-01（弱结果类型调用路径硬错误，已修复）**：无 `result_type`
的类可调用体在 `cxx14::invoke` / `reference_wrapper::operator()` 上按契约应
"调用执行、按 void 丢弃返回值"（§7-5/#13/#17），实际是 invoke 模板体内
`return 非 void 调用` 在 void 返回函数里的硬错误（0~8 元全档不可用，且
refwrap/bind 的弱结果路径连带不可用）。修复：`invoke.hpp` 新增
`_Invoke_weak_return<bool _Void, _Res>` 分派（void 档只调用、非 void 档原样返回），
18 个非成员指针 invoke 重载统一经其返回；`reference_wrapper::operator()` 经
invoke 自动修复。边界不变（仍是弱结果类型近似，B）。
（b）**bind 弱结果边界补登记（保留 B，无源码改动）**：`bind` 的结果类型由
`_Bind_result_of` 直接声明为 `_Weak_result_type_or_void<_Functor>::type`，无
`decltype` 的 C++98 无法表达"调用后才知道的结果类型"，故无 `result_type` 的
非 void 类可调用体**不能直接 `bind`**（调用点编译错误；`bind<R>` 显式结果类型
或为可调用体补 `result_type` 可用）。该限制此前未写入契约，本轮登记为 B 边界，
不冒充 A、不静默返回错误值。
（c）**定长/调用实参边界复核**：0~8 元全部逐档真实调用（function 9 档、
bind 0~8 个绑定实参、reference_wrapper::operator() 0~8 元、placeholders
`_1.._29` trait 面）通过；>8 元仍由 3 条负向用例锁定"拒绝而非静默截断"。
（d）**构造 SFINAE 近似收敛证据**：`function` 模板构造/赋值对
376 例可调用体×签名矩阵（含 cv/ref 形参、转换构造、成员指针/refwrap、
templated operator()、私有/删除拷贝、抽象/不可调用体）的
`is_constructible`/`is_assignable` 与 std 逐值一致（0 差异），残余 cv/实参近似
未观察到反例；因约束形态仍是 `__is_lvalue_callable` SFINAE 近似、非 std 同形
变参约束，保守保留 B（不升级）。

**1.1.9 声明与链接复核（task-223）**：逐项见 §13 与 `docs/验证/1.1.9/functional.md`。P0 5 处（均模块内修复；无公开签名破坏）：① `hash` 主模板泄漏 `result_type`/`argument_type`（1.1.8 注释误判 GCC `__hash_enum` 非枚举基类形态）；② `hash<const int>` 等 cv 限定整型误入启用面；③ 禁用 `hash<T>` 声明面偏离 GCC 6.4 `__hash_enum<T,false>`（可默认构造/可拷贝/可析构 → 私有移动构造 + 私有析构）；④ `<cxx14/functional/result_of.hpp>` 单独包含不暴露 `cxx14::result_of`（仅聚合头提升）；⑤ 缺 GCC 6.4 `functional:483/486` 的 deleted 右值重载，C++11+ 档 `cref(42)` 绑定临时量。T0（task-215）落盘的 placeholders 外部链接（`bind.hpp` `extern const _Placeholder<N>` + `src/libs.cpp` 29 个定义）复核通过、无遗漏（不计入本任务 P0）。新增契约行 #59/#60（A 类）；B 类计数不变（16）；C/D 不变；负向 23→29（6 条均 `NEG-STD: c++14`）；`tests/cxx14/functional/` 8 TU/40 TEST→9 TU/45 TEST（新增 `decl_link` 5 TEST，含 2-TU 地址/类型同一锁）；`tests/unit/functional/` 14 TU/111→15 TU/113（T0 新增 2-TU `placeholders_odr_test`）。

**1.1.10 类型/成员/模板属性复核（task-243）**：逐项见 §14 与 `docs/验证/1.1.10/functional.md`。P0 3 处（均模块内修复，公开签名不破坏，C++98/11/14 同源）：
① **P0-1 `function<R(Args...)>` 成员 typedef 缺失**——9 档偏特化只有 `result_type`；GCC 6.4 `functional:1835` 经 `_Maybe_unary_or_binary_function` 使 1 元带 `argument_type`、2 元带 `first_argument_type`/`second_argument_type`（std 同，C++14 [func.wrap.func]）；`function.hpp` 1 元/2 元偏特化补 3 个别名（+9 行），0 元/≥3 元不泄漏。
② **P0-2 `reference_wrapper<T>` 成员 typedef 与类嵌套 typedef 探测缺失**——旧 `_Reference_wrapper_base<Tp> : _Weak_result_type<Tp>` 对 1/2 元函数/函数指针/PMF 形态缺 argument/first/second，且不探测类嵌套 typedef（GCC 6.4 `functional:425-515` `_Reference_wrapper_base_impl` + 函数/指针/PMF×cv 显式特化；[refwrap] p2–p4）；`reference_wrapper.hpp` 增 `_Refwrap_has_{argument,first_argument,second_argument}_type`（C++98 sizeof 语法探测）、`_Reference_wrapper_base_impl<_Unary,_Binary,_Tp>`（4 形态）、条件继承 `_Weak_result_type` 及显式特化（+244/-4），不再继承空 `unary_function`/`binary_function`。
③ **P0-3 `mem_fn(pmf)` 结果对象成员 typedef 缺失**——旧仅 `result_type`；GCC 6.4 `_Mem_fn_traits` + `_Maybe_unary_or_binary_function` 仅 0 元给 `argument_type= cv T*`、1 元给 `first_argument_type=cv T*`+`second_argument_type=T1`、≥2 元仅 `result_type`（[func.memfn] p2–p3）；`mem_fn.hpp` 增 `_Memfn_class_pointer`、`_Memfn_public_typedefs<_Class,arity,cv,_Args...>`、`_Memfn_typedefs_holder<_MemFunPtr>`（+74/-1）；PMD 仍无 argument 族。
**跨模块 P0（容器单头可达性，lead 协调 w118b-1）**：`<cxx14/container/map.hpp>` 单头下 `cxx14::less<>` 不可见（9 个透明 `<void>` 特化原只在 `function_objects.hpp`；GCC 6.4 `<map>` 单头可用 `std::less<>`）——w118b-1 将 9 个透明特化等迁入 `detail/container/functional.hpp`（行 381-507），本任务删除 `function_objects.hpp` 对应定义（206→68 行，保留 include 与空 `namespace cxx14` 兼容入口）；契约 #1/#2/#3 已同步 1.1.10 迁移注；探针验证 `<map>`/`<functional>`/`<cxx14>`/`function_objects.hpp` 四路径 C++98/11/14 × 两编译器 24/24 且 2-TU 无重复定义。
**B 新增 2 行**（C/D 不变）：#64 透明算术/位运算 `<void>` 特化与 `= void` 默认实参缺席（1.1.6 P1-B-2 契约化，负向 2 条锁定“缺失而非错误结果”）；#65 成员 typedef 已知边界（`reference_wrapper<PMD>`/`mem_fn(PMD)` 本库暴露 `result_type=R&` 而 GCC 6.4/std 无——BUG-FUNCTIONAL-009 弱结果类型扩展；`function` 移动非 `noexcept`——1.1.5 B-1 子面；`result_of<PMD(Obj*)>` 与 std 一致为 `R&`，旧 §8 #6 文字更正）。
**计数与测试**：契约 60→65 行（A 40→43、B 16→18、C 2、D 2）；负向 29→34（5 条均 `NEG-STD: c++14`）；`tests/cxx14/functional/` 9 TU/45→10 TU/50（新增 `functional_cxx14_type_member_attrs_test.cpp` 5 TEST，883 行，含 B-64/B-65 对拍锁定与 5 个 CONTRACT 标记）；`tests/unit/functional/` 15 TU/113→16 TU/118（新增 `member_typedefs_test.cpp` 5 TEST，C++98 严格档）。验证：新测试两编译器严格档 5/5 + 5/5；functional 全套 cxx14 10/10 TU、unit 16/16、regression 4/4、integration 2/2 两编译器 PASS；负向 34/34 × 两编译器 PASS；purity/includes 检查 PASS；报告见 `docs/验证/1.1.10/functional.md`。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界见 §7）；C = C++98 不可诚实模拟/不公开；
> D = C++11/14 后废弃不提供。行号列引用契约用例的具体 TEST。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::less<T>` | A | [comparisons] p2 | `x < y`；含 `first/second_argument_type`、`result_type` | **1.1.9 less 统一**：主模板（含 `= void` 默认实参）位于共享支撑头 `detail/container/functional.hpp`（`cxx14::less`），容器侧 `using ::cxx14::less`，与 functional 同一定义；本模块经 `function_objects.hpp`/聚合头引入。**1.1.10 容器单头可达性**：同族全部函数对象与透明特化统一由 `detail/container/functional.hpp` 提供（GCC 6.4 置于 `bits/stl_function.h`），`function_objects.hpp` 保留为兼容引入入口（空 `namespace cxx14`，不重复定义） | 不抛（用户 `operator<` 决定） | O(1) | `unit/functional/function_objects_test.cpp:TEST(FunctionalFunctionObjects, OrderedLess)` | `[x]` |
| 2 | `cxx14::less<void>` | A | [comparisons] p2（透明） | 泛化实参 `less<>` 语义；嵌套 `is_transparent` | 其他 5 个透明比较 + 3 个透明逻辑同族；**v8.3.1 C2**：主模板补 `= void` 默认实参，`cxx14::less<>` 在 C++98/11/14 均合法；**1.1.9**：`less` 主模板统一至 `detail/container/functional.hpp`（`cxx14::less`）。**1.1.10 P0**：`less<void>` 透明特化迁至 `detail/container/functional.hpp`（`cxx14::less<void>`，GCC 6.4 同处 `bits/stl_function.h`），使仅 `<cxx14/container/map.hpp>` 的 `cxx14::less<>`/`std::less<>` 对照成立；`functional/function_objects.hpp` 不再定义，仅 `#include <cxx14/container/container.hpp>` 兼容引入 | — | O(1) | `unit/functional/function_objects_test.cpp:TEST(FunctionalFunctionObjects, TransparentLess)` | `[x]` |
| 3 | `cxx14::greater/equal_to/not_equal_to/less_equal/greater_equal<void>` | A | [comparisons] p3 | 透明特化，混合类型可比较 | **v8.3.1 C2**：5 个主模板补 `= void` 默认实参（C++98 合法），空实参选择 `<void>` 特化；**1.1.10 P0**：5 个透明比较特化（连同 `greater<void>` 等 8 个）迁至 `detail/container/functional.hpp`，由容器单头与 `function_objects.hpp` 同源可达，不重复定义 | — | O(1) | `unit/functional/function_objects_test.cpp:TEST(FunctionalFunctionObjects, TransparentComparisons)` | `[x]` |
| 4 | `cxx14::logical_and/logical_or/logical_not<void>` | A | [logical.operations] | 透明逻辑特化，含短路语义；**1.0.7 A 复审修正**：三个主模板补 `= void` 默认实参（C++14 [logical.operations] 的 `template<class T = void>` 形态），使 `cxx14::logical_and<>` 等空实参拼写在 C++98/11/14 全档合法（此前只能写 `<void>`，与 std 公开面不一致） | — | — | O(1) | `unit/functional/function_objects_test.cpp:TEST(FunctionalFunctionObjects, TransparentLogicalAndShortCircuit)`；`tests/cxx14/functional/functional_cxx14_a_review_test.cpp:TEST(FunctionalCxx14AReview, TransparentSpecializationsMatchStd)` | `[x]` |
| 5 | 非透明函数对象（`plus/minus/...`、`equal_to<int>`、`bit_and`、`identity` 等） | A | [arithmetic.operations]/[bitwise.operations]/[logical.operations] | 标准定义；`first/second_argument_type` 别名 | 实现位于容器支撑派生头（不在本模块公开头），经聚合头可用；functional 侧只做联动验证 | — | O(1) | `unit/functional/function_objects_test.cpp:TEST(FunctionalFunctionObjects, OrdinaryArithmeticAndBitwise)` | `[x]` |
| 6 | `cxx14::invoke(f, a1..a8)` 普通可调用体 0~8 元 | A | [func.invoke]/[func.require] | `f(args...)`；0~8 元定长重载 | 实参按左值引用转发（B 边界 §7-4） | 传播被调异常 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, CallableObjectsAndFunctionPointers)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 7 | `invoke(pmf, obj/obj*, a1..a8)` 成员函数指针 | A | [func.invoke] p1(1) | `(obj.*pmf)(args...)` / `((*ptr).*pmf)(args...)` | 0~8 元 × 对象/指针，含 const 对象 | 传播 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, MemberFunctionObjectForms)`；`unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, PlainMemberFunctionArities)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 8 | `invoke(pmf_cv, obj, ...)` cv/volatile/const volatile 成员函数 | A | [func.invoke] | 4 种 cv 形态分派 | 0/1 元定长 + 通用 `_MemPtr` 分派 | 传播 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, CvMemberFunctions)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 9 | `invoke(pmd, obj/obj*)` 成员数据指针 | A | [func.invoke] p1(2) | `obj.*pmd` 返回对象 cv 合并后的 `R&`：非 const `R&`、const 对象 `const R&`、volatile 对象 `volatile R&`、const volatile 对象 `const volatile R&`（A-R4-FUNCTIONAL-002 修复） | 数组数据成员返回数组引用 | 不抛 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, MemberDataPointer)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 10 | `invoke(pm, reference_wrapper<T>)` | A | [func.invoke] p1(3) | `pm.get()` 解引用后 INVOKE；含临时 wrapper 对象 | BUG-FUNCTIONAL-005 | 传播 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, MemberPointerWithReferenceWrapperObject)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 11 | `invoke(pm, shared_ptr/unique_ptr)` | B | [func.invoke] p1(3)（智能指针按解引用回退） | 对智能指针对象按解引用 INVOKE | COMPOSITE-002；B 类：C++98 无 `unique_ptr` 标准语义，用本库 smart_ptr 等价类型 | 传播 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, SmartPointerObjects)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 12 | `invoke(pmf_vararg, obj, args...)` 变参成员函数 | A | [func.invoke] + 变参成员函数类型 | `(obj.*pmf)(args...)` 变参转发 | BUG-FUNCTIONAL-007；0~8 元定长转发 | 传播 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, VarargAndArity8MemberFunctions)` | `[x]` |
| 13 | `invoke(临时/const 可调用体, ...)` | B | [func.invoke] | 临时可调用体经 `const _Fn&` 重载族可调用（R2 修复） | 调用实参仍须左值（§7-4）；无 `result_type` 的**类函数对象**按弱结果类型**返回 void**（调用执行、结果丢弃；**1.0.8 修复**：此前模板体 `return 非 void 值` 在 void 返回函数里是硬错误，0~8 元全档不可调用）；精确结果类型仅覆盖函数/成员函数指针（见 `invoke.hpp` 头注释与 `r3-d-functional-tuple-variadic-move.md`（git 历史归档）B-D-04） | 传播 | O(1) | `unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, TemporaryAndConstCallables)`；`unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, WeakResultVoidTargetInvokesAndDiscards)`（1.0.8 B 收口） | `[x]` |
| 14 | `cxx14::detail::functional::__invoke`（公开别名） | C | [func.invoke]（GCC 内部 `__invoke`） | 本移植不对外暴露 `cxx14::__invoke`（仅 `detail::functional::__invoke` 内部实现） | C 类：GCC 6.4 的 `std::__invoke` 是**私有内部名**，公开面只提供 `invoke`；负向用例证明公开名不存在 | — | — | `tests/negative/functional/neg_functional_invoke_public_alias_absent.cpp` | `[x]` |
| 15 | `cxx14::reference_wrapper<T>` 构造/拷贝/赋值/`get()`/`operator T&`/`type` | A | [refwrap] | 引用语义：包装后操作即原对象操作；`get()` 返回 `T&` | 构造要求左值；重载 `operator&` 类型由 addressof 保护 | 不抛 | O(1) | `unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, ReferenceSemantics)` | `[x]` |
| 16 | `cxx14::ref` / `cxx14::cref` | A | [refwrap] p3-4 / [depr.function.objects] | `ref(t)` → `reference_wrapper<T>`；`cref(t)` → `reference_wrapper<const T>`；wrapper 实参去重 | `ref(42)` 拒绝右值（负向用例）；**1.1.9 P0-5**：C++11+ 档补 GCC 6.4 `functional:483/486` 的 deleted 右值重载 `void ref(const _Tp&&) = delete;` / `void cref(const _Tp&&) = delete;`（此前 `cref(42)` 经 `cref(const _Tp&)` 被接受并绑定临时量）；C++98 无右值引用，`ref(42)` 仍拒绝、`cref(42)` 仍接受（§8 #15 边界）；负向 `neg_functional_ref_rvalue_deleted.cpp`/`neg_functional_cref_rvalue_deleted.cpp`（C++14 锁 deleted） | 不抛 | O(1) | `unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, RefCref)`；`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:TEST(FunctionalCxx14DeclLink, RefCrefLvalueAndWrapperOverloadsUsable)` | `[x]` |
| 17 | `reference_wrapper<T>::operator()(a1..a8)` | A（B：0~8 元定长重载；>8 元不可用；实参须左值） | [refwrap] p2 / [func.require] | 可调用 wrapper 按 INVOKE 调用 0~8 元 | 实参须左值（§7-4）；无 `result_type` 目标返回 void（弱结果边界；**1.0.8 修复** BUG-108-META-01：此前 invoke 的 void 返回路径是硬错误，0~8 元全档不可调用；现调用执行、结果丢弃）；**PMD 目标返回对象 cv 合并后的 `_Res&`，含 volatile/const volatile 对象、volatile 指针、指向 const 成员形态**（A-010 修复 + A-R4-FUNCTIONAL-002 补 volatile） | 传播 | O(1) | `unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, CallableWrappers)`；`unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, MemberDataPointerTargets)`；`unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, WeakResultVoidTargetOperatorCall)`（1.0.8 B 收口） | `[x]` |
| 18 | `reference_wrapper` 的 addressof 语义 | A | [refwrap] | 以真实地址构造，绕过重载 `operator&` | — | 不抛 | O(1) | `unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, AddressOfWithOverloadedOperator)` | `[x]` |
| 19 | `reference_wrapper` 与 function/容器互操作 | A | [refwrap]/[func.wrap.func] | function 从 refwrap 构造（target_type 报告 wrapper）；容器元素引用语义 | — | 传播 | O(1) | `unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, FunctionAndContainerInterop)` | `[x]` |
| 20 | `cxx14::mem_fn(pmf)` 成员函数 0~8 元 | A | [func.memfn] | 返回可调用对象，`operator()(obj, args...)` 按 INVOKE | 对象形态：左值/指针/const/refwrap/智能指针/派生/临时（R2） | 传播 | O(1) | `unit/functional/mem_fn_test.cpp:TEST(FunctionalMemFn, MemberFunctionBasic)`；`unit/functional/mem_fn_test.cpp:TEST(FunctionalMemFn, ReferenceWrapperAndSmartPointerObjects)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 21 | `cxx14::mem_fn(pmd)` 成员数据 | A | [func.memfn]/[func.require] p1(2) | 返回对象 cv 合并后的 `R&`；const/volatile/const volatile 对象与指针、refwrap 对象均按 INVOKE 传播 cv（A-R4-FUNCTIONAL-002 修复） | BUG-FUNCTIONAL-006；R2 临时对象返回 cv 合并后的 `const R&`（C++98 无右值引用，std 为 `R&&`，见 B-3 / §8 #14） | 不抛 | O(1) | `unit/functional/mem_fn_test.cpp:TEST(FunctionalMemFn, MemberData)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 22 | `mem_fn` cv 成员函数 / 变参成员函数 / 7 元成员函数档位 | A | [func.memfn] | 4 种 cv 分派；变参转发；对象+7 实参=8 元上限 | 8 参成员函数需 9 元 dump → B 类上限（§7-6，负向用例） | 传播 | O(1) | `unit/functional/mem_fn_test.cpp:TEST(FunctionalMemFn, CvVarargAndArity8)` | `[x]` |
| 23 | `_Mem_fn` 的 `result_type` 弱结果类型 | B | [func.memfn] + TR1 弱结果类型 | 成员函数 `_Mem_fn` 暴露 `result_type=R`；成员数据分支暴露 `result_type=R&`（BUG-FUNCTIONAL-009） | B 类：C++14 `std::mem_fn` 结果对象本身已移除 `result_type`（本库成员函数族保留以支撑弱结果类型）；成员数据分支本库暴露 `result_type=R&`（弱结果类型扩展；GCC 6.4/host std 无——**1.1.10 更正旧注“成员数据族无 result_type”并登记 #65**） | — | — | `unit/functional/mem_fn_test.cpp:TEST(FunctionalMemFn, ResultTypeTraits)`；`tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp:TEST(FunctionalCxx14TypeMemberAttrs, KnownBoundariesLocked)` | `[x]` |
| 24 | `cxx14::placeholders::_1` … `_29` | B | [func.bind.place] | 占位符常量；`is_placeholder<_Placeholder<N>>::value == N` | B 类：定义 `_1.._29`，但 C++98 定长 `bind` 最多 8 个绑定实参 → `_9.._29` 仅 trait 可判（std 上限实现定义，libstdc++ 20 个；本库负向用例证明 9 个绑定实参被拒绝）；**1.1.9 / T0（task-215）**：`_1.._29` 改为外部链接（`bind.hpp` 约 113–142 行 `extern const _Placeholder<N>` 声明，`src/libs.cpp` 29 个唯一定义；消费方须链接库目标/`src/libs.cpp`，跨 TU 地址唯一——此前头内定义每 TU 一份内部链接副本） | 不抛 | O(1) | `unit/functional/bind_test.cpp:TEST(FunctionalBind, PlaceholdersAndArity)`；`unit/functional/placeholders_odr_test.cpp:TEST(FunctionalPlaceholdersOdr, AllTwentyNineAddressesMatchAcrossTus)`；`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:TEST(FunctionalCxx14DeclLink, PlaceholdersAndInlineValuesStableAcrossTus)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 25 | `cxx14::is_placeholder<T>` | A | [func.bind.isplace] | `T` 为 `_Placeholder<N>`/其 cv 时值 N，否则 0 | — | — | 编译期 | `unit/functional/bind_test.cpp:TEST(FunctionalBind, IsPlaceholderTrait)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 26 | `cxx14::is_bind_expression<T>` | A | [func.bind.isbind] | `T` 为 `bind`/`bind<R>` 结果为非 0，否则 0 | — | — | 编译期 | `unit/functional/bind_test.cpp:TEST(FunctionalBind, IsBindExpressionTrait)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 27 | `cxx14::is_reference_wrapper<T>` | **B（实现内部辅助名，R2 由 A 改 B）** | —（**无 std 对应**：C++14 [func.bind] 公开 trait 只有 [func.bind.isbind] `is_bind_expression` 与 [func.bind.isplace] `is_placeholder`，不存在 `[func.bind.isrefwrap]`/公开 `is_reference_wrapper`） | `T` 为 `reference_wrapper<U>`（含 cv 形态）为 true，否则 false | **B 类**：本名源自 GCC 6.4 libstdc++ functional 的内部 traits（`bind.hpp` 的 `_Mu` 分派需要，头注释已注明），本库在 `cxx14` 命名空间公开可见但**不承诺与 std 等价**——libstdc++ 15 与 libc++（macOS）的 C++14/17 模式均**无**公开 `std::is_reference_wrapper`（libc++ 仅有内部 `std::__is_reference_wrapper`），消费者不得据此写可移植代码；语义判定与内部实现一致（`reference_wrapper<U>` 及其 cv 为 true） | — | 编译期 | `unit/functional/bind_test.cpp:TEST(FunctionalBind, IsReferenceWrapperTrait)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 28 | `cxx14::bind(f, b0..b7)` 0~8 个绑定实参；`bind(const tag<_Func>&, b0..b7)` tag 形参族 | A（B：0~8 元定长展开；调用实参须左值） | [func.bind] p1-3 | 返回未指定类型 binder；`operator()(a...)` 按 INVOKE 绑定实参：占位符取调用实参、嵌套 binder 求值、refwrap 保持引用、其余按值保存；tag 形参族支持 move-only / 可移动可调用体（A-R4-COMPOSITE-001 修复，返回 `rvalue<_Bind>` 载体，调用点 direct-init 消费） | 调用实参须左值（§7-4）；绑定实参 decay（BUG-FUNCTIONAL-008）；**绑定实参无 tag 形参入口**（§2 差异 #11 / §8 #9）；tag 形参族返回载体（§2 差异 #12）；**无 `result_type` 的非 void 类可调用体不可 bind**（C++98 无 decltype，结果类型无法表达；用 `bind<R>` 显式结果类型或为可调用体补 `result_type`——1.0.8 B 收口登记） | 传播；绑定实参拷贝异常在构造/调用时传播；**1.1.8**：含 over-aligned 绑定实参的 bind 结果（`alignof(_Bind) > alignof(long double)`）经 `function` 堆存储时按 64 对齐（`__aligned_alloc`，P0-2） | O(1) 调用 + 绑定实参存储 | `unit/functional/bind_test.cpp:TEST(FunctionalBind, BasicFormsAndArity)`；`unit/functional/bind_test.cpp:TEST(FunctionalBind, BoundArgumentDecayAndReference)`；`unit/functional/bind_test.cpp:TEST(FunctionalBind, TagMoveFamily)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedBindResultStoredAligned)` | `[x]` |
| 29 | `cxx14::bind<R>(f, b0..b7)` 显式结果类型 0~8 元 | B | C++14 libstdc++ 保留的 TR1 `bind<R>` 扩展（标准 `[func.bind]` 未含） | 返回 `_Bind_result<R, Sig>`，调用结果按 `R` 存储；`R = void` 时调用表达式合法、返回值丢弃（对齐 libstdc++ `__invoke_r<void>`） | B 类：TR1 扩展，GCC 6.4 libstdc++ 保留（本库等价提供）；`bind<R>` 的 const `operator()` 同基类；`R = void` 的 `tag<void>` 重载集候选由 `tag<void>` 惰性特化淘汰（P0 FIND-FUNCTIONAL-001 修复）；无 `result_type` 的非 void 类可调用体用 `bind<R>` 显式结果类型（1.0.8 B 收口登记） | 传播 | O(1) | `unit/functional/bind_test.cpp:TEST(FunctionalBind, ExplicitResultType)` | `[x]` |
| 30 | `_Bind` / `_Bind_result` 的 const `operator()`（0~8 元） | A | [func.bind] p1-3 | 绑定对象可 const 调用（BUG-FUNCTIONAL-010，81 个转发重载 × 9 档） | — | 传播 | O(1) | `unit/functional/bind_test.cpp:TEST(FunctionalBind, ConstCallOperator)` | `[x]` |
| 31 | 成员指针自动包装 `_Maybe_wrap_member_pointer` | A | [func.bind] p3 | `bind(&C::f, ...)`/`bind(&C::m, ...)` 按 INVOKE 调用 | 成员数据返回 `R&`（BUG-FUNCTIONAL-009） | 传播 | O(1) | `unit/functional/bind_test.cpp:TEST(FunctionalBind, MemberPointerAutoWrapping)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 32 | `cxx14::bad_function_call` | A | [func.wrap.func] p1 | 派生 `std::exception`；`what()` 可读文案（标准未规定文案）；可被 `const bad_function_call&`/`const std::exception&` 捕获 | 文案不承诺等于 `"bad_function_call"`（实现为可读字符串，非契约）；**1.1.8**：空调用统一经内部 `cxx14::__throw_bad_function_call()` 抛出（`CXX14_NORETURN`；异常档 `throw bad_function_call()`，`-fno-exceptions` 档 `CXX14_BUILTIN_ABORT()`；对齐 GCC 6.4 `bits/functexcept.h:105`） | — | O(1) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, EmptyCallThrowsBadFunctionCall)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, EmptyCallThrowsBadFunctionCall)` | `[x]` |
| 33 | `cxx14::function<R(Args...)>` 0~8 元类（9 档） | **B** | [func.wrap.func] | 9 个偏特化：0~8 元；`result_type` 别名 | **B 类边界**：C++14 变参类模板 `function<R(Args...)>` vs C++98 的 0~8 元 9 个偏特化；>8 元不完整类型不可用（负向 `neg_functional_function_nine_arguments.cpp`）；0~8 元内签名/语义与 std 一致；**1.1.8**：over-aligned 目标（`alignof > alignof(long double)`，覆盖 64/128）经 `__aligned_alloc`/`__aligned_free` 按 `alignof(_Functor)` 对齐分配（`_M_init_functor`/`_M_clone`/`_M_destroy` 的 `false_type` 路径；P0-2）；无 SBO（`_Local_storage` 恒 `false_type`）不变 | — | — | — | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AritiesAndResultTypeAlias)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AllAritiesLifecycleMatrix)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedFunctorStoredAndCopiedAligned)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedLifecyclePairsAllocationAndRelease)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedCopyThrowPropagates)` | `[x]` |
| 34 | `function()` 默认构造 | A | [func.wrap.func.con] p1 | 空 function：`!f`、`target_type()==typeid(void)`、调用抛 `bad_function_call` | — | — | 不抛 | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, DefaultConstructionIsEmpty)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 35 | `function(const function&)` 拷贝构造 / `operator=(const function&)` 拷贝赋值 | A | [func.wrap.func.con] p4-6/[mod] | 深拷贝目标；空拷贝空；赋值强异常安全（swap 临时） | 拷贝目标抛异常时源不变（强保证）；**1.1.8**：over-aligned 目标经 `_M_clone(false_type)` 深拷贝按 `alignof(_Functor)` 对齐，目标拷贝抛异常时先 `__aligned_free` 原始块再重抛，源不变、失败克隆无泄漏（P0-2；ASan/LSan 验证） | 拷贝目标异常传播 | O(sizeof target) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, CopyConstructionAndAssignmentAreDeep)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, CopyThrowingTargetPropagates)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, EmptyCopyAndConstTargetMatrix)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedFunctorStoredAndCopiedAligned)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedCopyThrowPropagates)` | `[x]` |
| 36 | `function(const tag<function>&)` 移动构造（C++98 载体） | B | C++14 移动构造（[func.wrap.func.con] p3）的 C++98 替代 | `cxx14::move(f)` 转移存储；移动后源为空 | B 类：C++14 标准只要求 moved-from 有效但未指定；本库契约明确**源变空**（tag 载体语义，测试断言源空） | 不抛 | O(sizeof target) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, TagMoveConstruction)` | `[x]` |
| 37 | `function(const _Functor&)` 模板构造 | B | [func.wrap.func.con] p2 | 保存可调用体副本；空函数指针/空成员指针 → 空 function（BUG-FUNCTIONAL-003）；**函数左值按 std 语义 decay 为函数指针**（A-R4-FUNCTIONAL-001 修复，支持 int→void 丢弃/int→long 转换） | B 类：Lvalue-Callable 约束已用 `__is_lvalue_callable` SFINAE 表达（TB-FUNCTIONAL-01 已修 `a0b226c`，`is_constructible` 非成员矩阵与 std 一致）；空指针判空门禁已实现；成员指针无对象形态残缺陷 A-004 由 `r3/fix-functional` `4f1eb2c` 修复（残余 cv/实参类型近似 P3 见 `r3-verify-a004-a005-a007.md`（git 历史归档）；**1.1.8**：over-aligned 可调用体（`alignof > alignof(long double)`）经 `_M_init_functor(false_type)` 按 `alignof(_Functor)` 对齐（P0-2）；基础对齐仍走原生 `new`；`-fno-exceptions` 下 over-aligned `function` 构造/调用仍可用 | 拷贝可调用体异常传播 | O(sizeof target) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, ConstructFromFunctorAndCall)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedFunctorStoredAndCopiedAligned)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedCopyThrowPropagates)` | `[x]` |
| 38 | `function(_Res (*)())` 函数指针构造（0 元专用）及通用函数指针/成员指针构造 | A | [func.wrap.func.con] p2 | 空指针 → 空 function；非空按 INVOKE 调用；`target_type()` 报告函数指针/成员指针类型 | BUG-FUNCTIONAL-002；成员函数/成员数据指针经 handler 族支持 | 传播 | O(1) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, ConstructFromFunctionAndMemberPointers)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AllAritiesLifecycleMatrix)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, EmptyCopyAndConstTargetMatrix)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, MemberFunctionPointerArities)` | `[x]` |
| 39 | `function(reference_wrapper<F>)` 构造 | A | [func.wrap.func.con] p2 / GCC 6.4 handler | 引用语义调用；`target_type()==typeid(reference_wrapper<F>)` | BUG-FUNCTIONAL-002；known B1 semantic（GCC 6.4 行为） | 传播 | O(1) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, ConstructFromReferenceWrapper)` | `[x]` |
| 40 | `function& operator=(const _Functor&)` 模板赋值 | B | [func.wrap.func.mod] | 临时构造 + swap，强异常安全 | 与 #37 同 SFINAE 约束（TB-FUNCTIONAL-01 已修 `a0b226c`；残缺陷交叉引用见 #37）；**1.1.8**：over-aligned 目标模板赋值经临时构造 + swap，对齐/释放配对（P0-2） | 拷贝异常传播且原值不变 | O(sizeof target) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, TemplateAssignment)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedFunctorStoredAndCopiedAligned)` | `[x]` |
| 41 | `function& operator=(const tag<function>&)` 移动赋值 | B | C++14 移动赋值 C++98 替代 | 源变空；目标获得存储 | 同 #36 源空契约 | 不抛 | O(1) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, TagMoveAssignment)` | `[x]` |
| 42 | `void swap(function&) const` / `swap(function&,function&)` | A | [func.wrap.func.mod] | 成员/非成员交换目标与 invoker/manager；**1.1.8**：over-aligned 目标 swap 生命周期配对（P0-2） | — | 不抛 | O(1) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, Swap)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, OverAlignedLifecyclePairsAllocationAndRelease)` | `[x]` |
| 43 | `explicit operator bool() const` | B | [func.wrap.func.cap] | 非空为 true；空为 false；`!f` 判空 | B 类：C++98 无 `explicit operator bool`，`operator bool` 隐式转换使 `f == 0`/`f == nullptr`（兼容宏展开为 0）也可编译且语义正确（空为 true），但兼容说明推荐 `!f`；无 `operator==(nullptr_t)` 重载本体（§7-1） | 不抛 | O(1) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, BoolConversion)` | `[x]` |
| 44 | `_Res operator()(Args...) const` 0~8 元 | A（B：0~8 元定长；>8 元随 #33 上限） | [func.wrap.func.inv] | 调用保存目标；非引用形参按值转发（BUG-FUNCTIONAL-004，字面量可用） | 引用形参保持引用；空调用抛 `bad_function_call`（BUG-FUNCTIONAL-003）；**1.1.8**：9 档空调用统一经内部 `cxx14::__throw_bad_function_call()`（`CXX14_NORETURN`；异常档 `throw bad_function_call()`，`-fno-exceptions` 档 `CXX14_BUILTIN_ABORT()`），使 `-fno-exceptions` 下空调用为运行期 abort 而非编译硬错（P0-1） | 目标异常传播；空态抛 `bad_function_call` | O(1) | `unit/functional/function_call_test.cpp:TEST(FunctionalFunctionCall, ArgumentsByValueAndArities)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, EmptyCallThrowsBadFunctionCall)`；`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp:TEST(FunctionalCxx14AlignTls, ThreadLocalFunctionAndOverAlignedTlsIsolated)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AllAritiesLifecycleMatrix)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)` | `[x]` |
| 45 | `void` 结果 handler（`function<void(Args...)>`） | A | [func.wrap.func.inv] | 返回非 void 的可调用体可存为 void 结果，返回值丢弃（BUG-FUNCTIONAL-001） | 0~8 元 void handler 族 | 传播 | O(1) | `unit/functional/function_call_test.cpp:TEST(FunctionalFunctionCall, VoidResultDiscardsReturnValue)` | `[x]` |
| 46 | `const std::type_info& target_type() const` | A | [func.wrap.func.targ] | 空 → `typeid(void)`；非空 → 目标类型（含 refwrap/成员指针报告语义） | RTTI 依赖：`-fno-rtti` 构建下条件编译剔除（B 类配置边界，BUG-FUNCTIONAL-012 已修 switch 告警） | 不抛（RTTI 开启） | O(1) | `unit/functional/function_call_test.cpp:TEST(FunctionalFunctionCall, TargetType)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AllAritiesLifecycleMatrix)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, EmptyCopyAndConstTargetMatrix)` | `[x]` |
| 47 | `template<T> T* target()` / `const T* target() const` | A | [func.wrap.func.targ] | 类型匹配返回目标指针；空/不匹配返回 0 | RTTI 依赖同 #46；const 版本返回 `const T*` | 不抛 | O(1) | `unit/functional/function_call_test.cpp:TEST(FunctionalFunctionCall, Target)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AllAritiesLifecycleMatrix)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, EmptyCopyAndConstTargetMatrix)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, EmptyConstTargetMatrix)` | `[x]` |
| 48 | `typedef _Res result_type` | A | [func.wrap.func] | 弱结果类型别名 | — | — | — | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AritiesAndResultTypeAlias)` | `[x]` |
| 49 | `function(nullptr_t)` 构造 | C | [func.wrap.func.con] p2 / [func.wrap.func.nullptr] | 标准行为：`nullptr` → 空 function | C 类：C++98 无 `nullptr_t` 类型（`nullptr` 宏映射 0；实测 `function(0)` 经“0→空函数指针”转换得到空 function，与 `(int(*)())0` 等价）；空 function 等价的 C++98 写法是空函数指针/空成员指针（已测） | — | — | `TEST(...NullFunctionPointerGivesEmpty)`（等价路径）；负向 `tests/negative/functional/neg_functional_nullptr_t_absent.cpp` | `[x]` |
| 50 | `function` allocator 扩展（`allocator_arg_t`/`uses_allocator` 构造） | D | C++14 [depr.function.objects]（C++17 移除） | C++14 中已废弃的 allocator 接口 | D 类：C++14 已弃用、C++17 删除，按「不提供」处理（README 的 D 类口径） | — | — | 负向用例 `neg_functional_function_allocator_absent.cpp` | `[x]` |
| 51 | `functional_contract::result_of<F(Args...)>`（内部契约公开化） | B | [meta.trans.other] `result_of` + TR1 弱结果类型口径 | 弱结果类型：函数对象取 `result_type`；函数/成员函数指针由类型推导；**成员数据指针（PMD）弱结果类型为 `_Res&`**（C++14 [func.require] INVOKE 语义；A-009/A-010 修复，`result_of<PMD(Obj*)>::type == _Res&`）；`reference_wrapper<T>` 委托底层 `T` 的弱结果类型；无 `result_type` 对象无 `::type`（SFINAE 干净失败） | B 类：C++98 无 `decltype`，实参类型不参与推导（签名实参被忽略；`result_of<F&(int)>` 等引用/const 可调用体经 remove_reference 处理）；成员数据指针（PMD）已按 C++14 INVOKE 供给 `_Res&` 弱结果类型（A-009/A-010 修复；packaged_task/async/`reference_wrapper<PMD>` 由此支持）；`reference_wrapper<T>` 的弱结果类型委托底层 `T`；negative `neg_functional_result_of_no_type.cpp` | — | 编译期 | `unit/functional/result_of_test.cpp:TEST(FunctionalResultOf, InternalContractIsSameEntity)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 52 | `functional_contract::_Weak_has<T>` | B | TR1 `_Weak_result_type` 检测 | 弱结果类型存在性探测 | 与 #51 同一实现；内部契约（非 std 名） | — | 编译期 | `unit/functional/result_of_test.cpp:TEST(FunctionalResultOf, WeakHasExistenceProbe)` | `[x]` |
| 53 | `cxx14::result_of<...>` 公开名（v8.1 起为公开 API） | B | [meta.trans.other] `result_of`（TR1 弱结果类型口径） | **公开 `using detail::functional::result_of` 提升**：`cxx14::result_of<F(Args...)>::type`，与 `functional_contract::result_of` 同一实体；函数/函数指针/成员函数指针由类型推导，PMD 给 `_Res&`，`reference_wrapper<T>` 委托底层 T，无 `result_type` 对象无 `::type`（SFINAE 干净失败） | **B 类边界**：C++98 无 `decltype`（实参类型不参与推导）；**无 `result_of_t` 别名**（C 类：C++98 无 alias template，负向用例固化）；内部契约 `functional_contract::result_of` 保留以兼容既有内部消费方；**1.1.9 P0-4**：`<cxx14/functional/result_of.hpp>` 单独包含即导出 `cxx14::result_of`（独立头末尾 `using detail::functional::result_of;`；此前仅聚合头 `functional.hpp` 提升、独立头不可见），与聚合头同一实体 | — | 编译期 | `unit/functional/result_of_test.cpp:TEST(FunctionalResultOf, WeakResultTypeOfCallables)`；`unit/functional/result_of_test.cpp:TEST(FunctionalResultOf, FunctionAndMemberPointerTypes)`；`unit/functional/result_of_test.cpp:TEST(FunctionalResultOf, ReferenceWrapperDelegatesToUnderlying)`；`unit/functional/result_of_test.cpp:TEST(FunctionalResultOf, NoResultTypeMeansNoType)`；`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:TEST(FunctionalCxx14DeclLink, ResultOfVisibleFromAggregateHeaderAcrossTu)`；`integration/xintegration_functional_tuple_test.cpp:TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)` | `[x]` |
| 54 | `cxx14::not_fn` / `cxx14::default_searcher` 等 C++17 设施 | D | [func.not_fn]/[func.search]（C++17） | C++17 才有的接口，C++14 标准不含 | D 类：不提供（C++14 口径正确）；负向用例证明不存在 | — | — | neg `neg_functional_not_fn_absent.cpp`、`neg_functional_searcher_absent.cpp` | `[x]` |
| 55 | `function` 的空 function 指针/空成员指针判空门禁 `_M_not_empty_function` | A | [func.wrap.func.con] p2 + GCC 6.4 | 空指针构造得到空 function，调用抛 `bad_function_call` 而非 SEGV（BUG-FUNCTIONAL-003） | 0~8 元 9 个 `_M_init_functor` 均门禁；覆盖矩阵含空指针 9 档 | — | O(1) | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, NullFunctionPointerGivesEmpty)`；`unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, AllAritiesLifecycleMatrix)` | `[x]` |
| 56 | `function` 构造的 Lvalue-Callable SFINAE 约束 | **B（已修复）** | [func.wrap.func.con] p1-2 | 标准要求不可调用体/不兼容函数指针在重载决议阶段被拒绝（`is_constructible` 为 false） | **TB-FUNCTIONAL-01 已修**（`__is_lvalue_callable` 探针，`a0b226c`）：不可调用体/`void(*)(int)`/`int` 已与 std 一致拒绝，`ConstructorSfinaeConstraint` 绿；**成员指针无对象形态**残缺陷 A-004 由 `r3/fix-functional` `4f1eb2c` 修复（is_constructible 矩阵 0/0/1/1 与 std 一致）；残缺陷（cv/实参类型，A-FUNCTIONAL-W2-002/task-200）由 `r3/fix-functional` `05f428a` 修复，独立复核 PASS（`r3-verify-a004-residual.md`（git 历史归档）） | — | 编译期 | `unit/functional/function_lifecycle_test.cpp:TEST(FunctionalFunction, ConstructorSfinaeConstraint)` | `[x]` |
| 57 | `cxx14::mem_fn(pmf/pmd)` 的 `operator()` SFINAE 友好性 | A | [func.memfn] + [func.require]（`std::mem_fn` 的 `operator()` 返回类型由 INVOKE 推导） | 实参不匹配（元数/实参类型/对象类型/cv）时 `operator()` 在重载决议阶段被剔除：detection idiom（`decltype(declval<Fn&>()(declval<Args>()...))`）与 `std::mem_fn` 一致判不可调用，非法调用是替换失败而不是硬错误或误判可用 | 探针档边界见 §8-13：`CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE=0`（MSVC / g++ 4.4~4.8）改用纯类型级额外判据（对象 cv 必须包含成员函数指针 cv + 实参可隐式转换），检测面在「元数 / 对象类别 / cv / 实参可转换性」矩阵内与 `std::mem_fn` 一致；更细的隐式转换/重载集与 C++98 值类别（右值对象上的非 const 成员函数、右值智能指针对象）仍是既有边界（§7-8） | 不抛 | 编译期判定 + O(1) 调用 | `unit/functional/mem_fn_test.cpp:TEST(FunctionalMemFn, SfinaeFriendlyCallOperator)`；回归 `regression/functional/hunt_ex_a5_mem_fn_sfinae_test.cpp`（`// REGRESSION: HUNT-EX-A5`） | `[x]` |
| 58 | `cxx14::bit_not<T>` 非透明形态（`class_template` + `operator()`） | A | [bitwise.operations] p4（C++14 20.9.7） | `~x` 值语义；C++14 公开别名 `argument_type`/`result_type`（GCC 6.4 经 `unary_function<_Tp, _Tp>` 基类提供；C++17 移除该基类，本库按 C++14 面直接给别名，不引入 `unary_function`）；`const` 成员调用 | 透明特化 `bit_not<void>` 原按 C 类不提供处理；**1.1.11 复核改判**：属 C++14 标准要求（[bitwise.operations]）且 GCC 6.4 提供，本库缺席为释放条目 R-1（#66 / §15.2；P0 候选待 1.1.12），负向 `neg_functional_bit_not_transparent_absent.cpp` 已删除。**1.0.4 A-impl**（分类 CSV row 4/92 的 A 动作；实现位于容器支撑派生头 `include/cxx14/detail/container/functional.hpp`，经聚合头 `cxx14::bit_not` 可用） | 不抛（用户 `operator~` 决定） | O(1) | `unit/functional/function_objects_test.cpp:TEST(FunctionalFunctionObjects, NonTransparentBitNot)` | `[x]` |
| 59 | `cxx14::hash<T>` 启用面（整型/枚举/指针/浮点显式特化） | A | [unord.hash] | `result_type=std::size_t`、`argument_type=T`；`operator()(T) const noexcept`；值：整型/枚举直接转 `size_t`、指针取地址值、浮点按 GCC `_Hash_impl` 字节哈希（0→0）；相等→同值 | **1.1.9 P0-1/P0-2**：typedef 仅由启用分支 `__hash_primary<T,true>`（`__hash_base` 继承）提供，禁用分支不泄漏；`hash<const int>`/cv 限定整型不启用（GCC 6.4 仅非 cv 显式特化启用；负向 `neg_functional_hash_const_int_not_constructible.cpp`）；`hash<const E>` 经主模板 `is_enum` 路径启用（同 GCC 6.4）；`hash<long long>` 由主模板整型路径承接（C++14 档，同 GCC 6.4）；浮点具体值不跨实现/平台承诺（实现定义；仅锁 0→0、相等→同值、`operator()` `noexcept`） | 不抛（`operator()` 均 `noexcept`） | O(1) | `tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:TEST(FunctionalCxx14DeclLink, HashEnabledMembersAndValues)`；`unit/functional/function_hash_test.cpp:TEST(FunctionalHash, PrimaryTemplateUsabilityDomainMatchesStd)`；`unit/functional/function_hash_test.cpp:TEST(FunctionalHash, IntegralFloatPointerSpecializations)` | `[x]` |
| 60 | `cxx14::hash<T>` 禁用主模板（非枚举/整型、cv 限定整型、不可哈希类型；含 `hash<S>`） | A（GCC 6.4 实现定义项：禁用声明面仅作基准记录；1.1.11 取消负向锁定（N3，见 §15.3）；C++98 见 §8 #16） | [unord.hash]（标准只要求该特化不启用；声明面按 GCC 6.4 `bits/functional_hash.h:51-64` `__hash_enum<T,false>` 登记；1.1.11 复核：声明面为实现定义、非标准要求，取消负向锁定） | 无 `operator()`、无 `result_type`/`argument_type`；私有移动构造 + 私有析构（GCC 6.4 同形）→ 不可默认构造/不可拷贝/不可移动/不可析构、非 trivially copyable；`hash<ConvertibleToSize>` 不启用；禁用特化不污染启用特化 typedef | **1.1.9 P0-1/P0-2/P0-3**：主模板 `hash<T>` 不再继承 `__hash_base`（1.1.8 注释误判）；`hash<const int>`/`hash<volatile int>`/`hash<const long long>` 走禁用分支；GCC 6.4 的声明面是 libstdc++ 实现选择（C++14 标准未规定禁用特化成员），按「实现定义项锁 GCC 6.4」登记为基准；C++98 档私有形参退化为 `__hash_primary&`（无右值引用），实际构造/拷贝/析构仍编译失败，但 `cxx14::is_*` trait 在 C++98 档仅有近似（§8 #16）；负向 `neg_functional_hash_const_int_not_constructible.cpp`（1.1.11 保留）；`hash_disabled_{copy_constructible,default_constructible,destructible}.cpp` 已于 1.1.11 删除（N3，§15.3）；声明面当前行为仍由正测 `DisabledHashDeclarationSurfaceLockedToGcc64` 记录 | — | 编译期 | `tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:TEST(FunctionalCxx14DeclLink, DisabledHashDeclarationSurfaceLockedToGcc64)` | `[x]` |
| 61 | `function<R(Args...)>` 成员 typedef（1 元 `argument_type`；2 元 `first_argument_type`/`second_argument_type`；`result_type`） | A | [func.wrap.func]（C++14 20.9.11：`argument_type` 仅 1 元、`first/second_argument_type` 仅 2 元；GCC 6.4 `functional:1835` `_Maybe_unary_or_binary_function` 基类分派） | 9 档偏特化均保留 `result_type`；1 元偏特化加 `argument_type=Args...` 首参；2 元偏特化加 `first_argument_type=A1`/`second_argument_type=A2`；0 元与 ≥3 元不得泄漏 argument 族（C++14 标准强制可观察声明面） | **1.1.10 P0-1**：修复前 9 档只有 `result_type`，1 元缺 `argument_type`、2 元缺 `first/second_argument_type`（std/GCC 6.4 有）；修复 `function.hpp` 在 1 元/2 元偏特化补 3 个别名（+9 行，0 元/≥3 元不加）；负向 `neg_functional_function_typedef_absent.cpp` 锁定 2 元不得多暴露 `argument_type`（std/GCC 6.4 同） | — | 编译期 | `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp:TEST(FunctionalCxx14TypeMemberAttrs, FunctionMemberTypedefsMatchStd)`；`unit/functional/member_typedefs_test.cpp:TEST(FunctionalMemberTypedefs, FunctionTypedefsInCxx98Mode)`；负向 `neg_functional_function_typedef_absent.cpp` | `[x]` |
| 62 | `reference_wrapper<T>` 成员 typedef（`type`/`result_type`/`argument_type`/`first_argument_type`/`second_argument_type`）与类嵌套 typedef 探测 | A | [refwrap] p2–p4（20.9.4；弱结果类型 + 1/2 元函数/函数指针/成员函数指针显式特化 + 类类型按嵌套 `argument_type`/`first/second_argument_type` 探测） | 函数类型与 cv、函数指针、PMF × cv：1 元给 `argument_type`、2 元给 `first_argument_type`/`second_argument_type`、`result_type` 取弱结果类型；类类型：仅有嵌套 `result_type` 时给 `result_type`，嵌套 `argument_type` 给 `argument_type`，嵌套 `first&&second` 成对给 first/second（GCC 6.4 `functional:425-515` `_Reference_wrapper_base_impl` 同型）；无嵌套 typedef（含普通类）不暴露；探测用 C++98 可用的 sizeof 语法而非表达式 SFINAE | **1.1.10 P0-2**：修复前基类只有 `_Weak_result_type<_Tp>`——1/2 元函数/函数指针/PMF 形态缺 argument/first/second，类嵌套 typedef 不探测（与 std/GCC 6.4 不符）；修复 `reference_wrapper.hpp` 增 `_Refwrap_has_{argument,first_argument,second_argument}_type` 探测 + `_Reference_wrapper_base_impl<_Unary,_Binary,_Tp>`（4 形态）+ `_Reference_wrapper_base<T>` 条件继承 `_Weak_result_type` + 函数/指针/PMF×cv 显式特化（+244/-4）；不再继承空 `unary_function`/`binary_function`（成员 typedef 与 GCC 6.4 一致面以本行为准）；PMD 的 `result_type=R&` 暴露属 B（#65） | — | 编译期 | `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp:TEST(FunctionalCxx14TypeMemberAttrs, ReferenceWrapperMemberTypedefsMatchStd)`；`unit/functional/member_typedefs_test.cpp:TEST(FunctionalMemberTypedefs, ReferenceWrapperTypedefsInCxx98Mode)`；负向 `neg_functional_refwrap_typedef_absent.cpp` | `[x]` |
| 63 | `mem_fn(pmf)` 结果对象的成员 typedef（`argument_type`/`first_argument_type`/`second_argument_type`/`result_type`） | A（PMD 形态见 #65） | [func.memfn] p2–p3（20.9.10：0 元 PMF → `argument_type=cv T*`；1 元 → `first_argument_type=cv T*`、`second_argument_type=T1`；≥2 元仅 `result_type`） | 成员函数指针 cv 并入 `cv T*`；0 元给 `argument_type`、1 元给 `first/second`、≥2 元不给 argument 族；PMD 不给 argument 族；`result_type=R`（成员函数族）保留（GCC 6.4 `_Mem_fn_traits` + `_Maybe_unary_or_binary_function` 仅 0/1 元基类） | **1.1.10 P0-3**：修复前 PMF 结果对象仅 `result_type`，缺 0 元 `argument_type` 与 1 元 `first/second_argument_type`（与 std/GCC 6.4 不符）；修复 `mem_fn.hpp` 增 `_Memfn_class_pointer<_Class,cv>`、`_Memfn_public_typedefs<_Class,arity,cv,_Args...>`（元数 0/1/其余空）、`_Memfn_typedefs_holder<_MemFunPtr>`，PMF 分支 `_Mem_fn_base<_MemFunPtr,true>` 改继承持有者（+74/-1）；负向 `neg_functional_mem_fn_typedef_absent.cpp` 锁定 1 元不得泄漏 `argument_type` | — | 编译期 | `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp:TEST(FunctionalCxx14TypeMemberAttrs, MemFnMemberTypedefsMatchStd)`；负向 `neg_functional_mem_fn_typedef_absent.cpp` | `[x]` |
| 64 | 透明比较/逻辑透明特化的成员属性（主模板 `= void` 默认实参、`<void>` 特化只暴露 `is_transparent`） | A | [comparisons]/[logical.operations]（C++14 20.9.6–20.9.7 要求 `template<class T = void>` 主模板与透明 `<void>` 特化）；GCC 6.4 `bits/stl_function.h:144/409-511` | 透明比较/逻辑特化只暴露 `is_transparent`（无 `result_type`/`first/second`；`less<int>` 不暴露 `is_transparent`）；主模板带 `= void` 默认实参，`cxx14::less<>`/`logical_and<>` 等空实参在 C++98/11/14 合法（1.1.6/1.0.7 修复）；**1.1.11 拆分**：本行只覆盖已提供的透明比较/逻辑属性；透明算术/位运算（`plus<void>` 等 9 族）缺席移入 #66（R 释放条目，§15.2） | **1.1.10 新登记 B-64 → 1.1.11 拆分改判**（比较/逻辑为 A，见 #2–#4；算术/位运算释放见 #66）；cxx14 对拍断言 std 与 cxx14 比较/逻辑透明特化一致（`PlaceholderAndTransparentAttributes` 覆盖本行） | — | 编译期 | `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp:TEST(FunctionalCxx14TypeMemberAttrs, PlaceholderAndTransparentAttributes)`；`unit/functional/member_typedefs_test.cpp:TEST(FunctionalMemberTypedefs, FunctorTypedefsAndTransparentInCxx98Mode)` | `[x]` |
| 65 | 成员 typedef / 类属性的已知 B 边界（PMD `result_type=R&`；`function` 移动非 `noexcept`；未指定类型 traits） | B | [func.memfn]/[refwrap]/[func.wrap.func] + GCC 6.4 | ① 本库 `reference_wrapper<PMD>` 与 `mem_fn(PMD)` 结果对象暴露 `result_type=R&`（弱结果类型扩展，BUG-FUNCTIONAL-009；GCC 6.4/宿主 std 不暴露）；② `function` 移动构造/赋值经 `tag<function>` 载体实现、未标 `noexcept`：`is_nothrow_move_constructible/assignable<function>` 本库 0 vs std 1（1.1.5 B-1 子面）；③ `result_of<PMD(Obj*)>::type == R&` 与 std 一致（#51，非 B；旧 §8 #6 文字已按实际更正）；④ `_Bind`/`_Mem_fn`/`_Bind_result` 为实现未指定类型，其整体 traits 不承诺与 GCC 6.4 逐项相同 | **1.1.10 新登记 B-65**：成员 typedef 近似/载体边界的汇总行；①由 cxx14 对拍与 B 断言锁定（std 无 `result_type`），②由既有 1.1.5 登记 + 本次对拍锁定；不改实现（PMD 引用语义、`function` 源空契约见 #21/#23/#36/#41 保持）；C++98 档 `member_typedefs_test` 同样锁定 PMD `result_type=int&`（不依赖 std oracle） | — | 编译期 | `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp:TEST(FunctionalCxx14TypeMemberAttrs, KnownBoundariesLocked)`；`unit/functional/member_typedefs_test.cpp:TEST(FunctionalMemberTypedefs, ReferenceWrapperTypedefsInCxx98Mode)` | `[x]` |
| 66 | 透明算术/位运算（`plus/minus/multiplies/divides/modulus/negate<void>`、`bit_and/bit_or/bit_xor/bit_not<void>`）与算术/位运算主模板 `= void` 默认实参 | **R（1.1.11 释放；P0 待 1.1.12 实现）** | [arithmetic.operations]/[bitwise.operations]（C++14 20.9.8 要求 `template<class T = void>` 主模板与透明 `<void>` 特化）；GCC 6.4 `bits/stl_function.h:147-245/595-720` | 1.1.11 复核（task-265）：透明算术/位运算为 C++14 标准强制接口；本库 C++98 载体未实现（`detail/container/functional.hpp` 主模板无 `= void`、无 `<void>` 特化）→ `cxx14::plus<>`/`bit_and<>`/`bit_not<void>` 不可用。1.1.11 释放旧负向 3 条（旧 #16 `bit_not<void>`、旧 #33 透明算术、旧 #34 透明位运算，见 §15.2 R-1）；不补正测/不改库。1.1.12 需补 `= void` 默认实参与透明算术/位运算特化并恢复/新增正向锁定、改判 A | —（1.1.11 删负向 3 条） | `[ ]`（未实现） | 替代写法（1.1.11 期间）：C++14 档用宿主 `std::plus<>`/`std::bit_and<>` 等；当前 `PlaceholderAndTransparentAttributes` 仍记录 std 有/本库无 | `[ ]` |

> **F5-1 证据修正注记（1.0.4 A-impl）**：`classification/meta-extensions.csv` row 4/92 的 evidence 原文
> `basis=probe: g++ -std=c++98 -I include -fsyntax-only probe_func3.cpp PASS` 属**陈旧探针**——该探针只测了
> `bit_and`（`grep bit_not include/` 在 1.0.3 为 0 命中），不能作为 `bit_not<T>` 已提供的证据；1.0.3 复审已将其
> 改判为 A-impl（见 `classification-summary.md` §4.2 A-6 与复审 §14.3 独立探针）。本行 58 与
> `tests/unit/functional/function_objects_test.cpp` 的 `NonTransparentBitNot` + 负向用例
> `neg_functional_bit_not_transparent_absent.cpp` 是 1.0.4 的真实实现证据；**分类 CSV 的 evidence 文本修正由
> lead 在该 CSV 的后续维护中同步（本任务不改 classification CSV）**。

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

> **历史记录**：旧 `tests/unit/functional/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module functional`）。

## 3. 负向测试清单（28 个 TU；1.1.10 基线 34 条，1.1.11 删除 6 条 N3 后重编号为 1–28；每项恰好 1 条 NEG-EXPECT + NEG-LINE，措辞无关）

> 1.1.11（task-265）重分类后重编号；旧编号对照：`1–15→同号`、`17→16`、`18→17`、`19→18`、`20→19`、`21→20`、`22→21`、`23→22`、`24→23`、`28→24`、`29→25`、`30→26`、`31→27`、`32→28`；旧 `16`（`bit_not<void>`）、旧 `25–27`（`hash_disabled_*`）、旧 `33–34`（透明算术/位运算）已删除（§15.2/§15.3）。分类口径见 §15.1。

| # | 分类 | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|---|
| 1 | N1 | C++17 `not_fn` 不提供（#54） | `neg_functional_not_fn_absent.cpp` | `not_fn.*(not a member\|no member\|not declared)` | 编译失败 |
| 2 | N1 | C++17 `default_searcher` 不提供（#54） | `neg_functional_searcher_absent.cpp` | `default_searcher.*(not a member\|no member\|not declared)` | 编译失败 |
| 3 | N1 | `ref(42)` 右值拒绝（#16） | `neg_functional_ref_rvalue.cpp` | `(no matching function\|no match for\|invalid initialization\|cannot bind)` | 编译失败 |
| 4 | N1 | `invoke` 成员函数分派实参不足（#7） | `neg_functional_invoke_arity.cpp` | `(too few arguments\|no matching function\|no match)` | 编译失败 |
| 5 | N1 | `bind()` 零实参拒绝（#28） | `neg_functional_bind_zero_args.cpp` | `(no matching function\|no match for\|candidate)` | 编译失败 |
| 6 | N2 | `bind` 9 个绑定实参超上限（#24/#28；0~8 元定长） | `neg_functional_bind_nine_args.cpp` | `(no matching function\|no match for\|candidate)` | 编译失败 |
| 7 | N1 | `function<int(int)>` 拒绝 0 元可调用体（#37） | `neg_functional_function_noncallable.cpp` | `(no match\|no matching function\|invalid\|no viable\|too many arguments)` | 编译失败 |
| 8 | N1 | `mem_fn` 成员函数实参数不匹配（#20） | `neg_functional_mem_fn_arity.cpp` | `(no match\|no matching function\|too few arguments)` | 编译失败 |
| 9 | N2 | `result_of` 无 `result_type` 时无 `::type`（#51/#53；弱结果类型口径） | `neg_functional_result_of_no_type.cpp` | `(no type named\|'type' in\|is not a member\|no member)` | 编译失败 |
| 10 | N1 | `cxx14::__invoke` 公开别名不存在（#14，C 类公开面边界） | `neg_functional_invoke_public_alias_absent.cpp` | `__invoke.*(not a member\|no member\|not declared)` | 编译失败 |
| 11 | N2 | C++14 `result_of_t` 别名不存在（#53，C 类；C++98 无 alias template；`cxx14::result_of` 本身已公开） | `neg_functional_result_of_t_absent.cpp` | `result_of_t.*(not a member\|no member\|not declared)\|no template named` | 编译失败 |
| 12 | N2 | `function` allocator 构造不存在（#50，D 类；C++11+ `allocator_arg_t` 设施 + C++14 废弃） | `neg_functional_function_allocator_absent.cpp` | `(allocator_arg\|allocator_type\|no match\|no matching function\|not a member\|no member)` | 编译失败 |
| 13 | N1 | move-only binder 不可拷贝（#28；A-R4-COMPOSITE-001 语义面） | `neg_functional_bind_moveonly_copy.cpp` | `(is private\|private within this context\|no matching function\|no match for\|deleted\|implicitly deleted)` | 编译失败 |
| 14 | N2 | C++98 无 `nullptr_t`（#49，C 类） | `neg_functional_nullptr_t_absent.cpp` | `nullptr_t.*(not a member\|has not been declared)\|not declared\|no type named .nullptr_t.` | 编译失败 |
| 15 | N1 | `reference_wrapper<int>` 不能绑定 const 左值（A 类约束违反） | `neg_functional_ref_const_lvalue.cpp` | `(no matching function\|no match for\|invalid initialization\|cannot bind\|is private\|private)` | 编译失败 |
| 16 | N2 | `function` 9 元签名无 9 元偏特化（0~8 元定长上限，不完整类型） | `neg_functional_function_nine_arguments.cpp` | `(incomplete type\|incomplete\|no type named\|implicit instantiation of undefined template)` | 编译失败 |
| 17 | N2 | `reference_wrapper::operator()` 9 元调用无候选（0~8 元定长重载） | `neg_functional_refwrap_nine_args.cpp` | `(no match for call\|no matching function\|candidate)` | 编译失败 |
| 18 | N1 | 1.1.5 `operator=(reference_wrapper<F>)`：底层 F 对签名不可调用时拒绝（#37/#40 可调用性约束） | `neg_functional_function_refwrap_assign_noncallable.cpp` | `(no match\|no matching function\|invalid\|no viable\|too many arguments)` | 编译失败 |
| 19 | N1 | 1.1.5 `operator=(reference_wrapper<F>)`：F 可调用但实参个数与 function 签名不匹配时拒绝 | `neg_functional_function_refwrap_assign_wrong_arity.cpp` | `(no match\|no matching function\|invalid\|no viable\|too many arguments)` | 编译失败 |
| 20 | N1 | 1.1.7 `bad_function_call::what()` 虚覆盖异常规范：`what()` 为 `noexcept` 虚函数，派生类不得声明更松的异常规范（`NEG-STD: c++14`；锁定 `CXX14_DETAIL_OVERRIDE` 补标不回退） | `neg_functional_bad_function_call_looser_noexcept.cpp` | `(looser exception specification\|exception specification of overriding function is more lax)` | 编译失败 |
| 21 | N1 | 1.1.8 `function` 模板构造：over-aligned 可调用体仍须 CopyConstructible（`NEG-STD: c++14`；P0-2 按对齐分配不放松可调用体约束） | `neg_functional_overaligned_private_copy.cpp` | `(is private\|private within this context\|private constructor\|calling a private constructor\|no matching function\|no match for\|deleted\|implicitly deleted\|use of deleted function)` | 编译失败 |
| 22 | N1 | 1.1.8 `function` 模板构造：over-aligned 但不可调用的类型仍须被 Lvalue-Callable 约束拒绝（`NEG-STD: c++14`；P0-2 不绕开可调用性 SFINAE） | `neg_functional_overaligned_callable_required.cpp` | `(no match\|no matching function\|no matching constructor\|invalid\|no viable\|too many arguments\|no type named\|candidate template ignored\|enable_if)` | 编译失败 |
| 23 | N1 | 1.1.9 P0-2：`hash<const int>` 等 cv 限定整型不启用（#59/#60；`NEG-STD: c++14`；GCC 6.4 仅非 cv 显式特化启用） | `neg_functional_hash_const_int_not_constructible.cpp` | `(deleted\|no matching function\|no match for\|no matching constructor\|implicitly-deleted)` | 编译失败 |
| 24 | N1 | 1.1.9 P0-5：`cref(42)` 右值拒绝（#16；`NEG-STD: c++14`；GCC 6.4 `functional:486` deleted 重载） | `neg_functional_cref_rvalue_deleted.cpp` | `(deleted\|use of deleted function\|call to deleted function)` | 编译失败 |
| 25 | N1 | 1.1.9 P0-5：`ref(42)` 右值拒绝（#16；`NEG-STD: c++14`；GCC 6.4 `functional:483` deleted 重载） | `neg_functional_ref_rvalue_deleted.cpp` | `(deleted\|use of deleted function\|call to deleted function)` | 编译失败 |
| 26 | N1 | 1.1.10 P0-1：2 元 `function<int(int,long)>` 只有 `first/second_argument_type`，不得多暴露 `argument_type`（#61；`NEG-STD: c++14`） | `neg_functional_function_typedef_absent.cpp` | `(no type named\|has no member\|not a member\|does not name a type)` | 编译失败 |
| 27 | N1 | 1.1.10 P0-2：2 元函数类型的 `reference_wrapper<int(int,long)>` 不得暴露 `argument_type`（#62；`NEG-STD: c++14`） | `neg_functional_refwrap_typedef_absent.cpp` | `(no type named\|has no member\|not a member\|does not name a type)` | 编译失败 |
| 28 | N1 | 1.1.10 P0-3：1 元成员函数指针的 `mem_fn(&S::f)` 结果只有 `first/second_argument_type`，不得泄漏 `argument_type`（#63；`NEG-STD: c++14`） | `neg_functional_mem_fn_typedef_absent.cpp` | `(no type named\|has no member\|not a member\|does not name a type)` | 编译失败 |

运行器证据：历史 2026-12-11 于 main `519a21bf` 对当时 16 项执行 `python3 tools/run_negative_tests.py --repo . --module functional --cxx g++ --cxxflags="-Wall -Wextra"` → `负向用例: 16 项 … 总计 16 项：PASS 16`（全部编译失败且失败原因命中措辞无关正则）；1.1.6 复核未改负向资产、未重跑（见 `docs/验证/1.1.6/functional.md` 未执行项）；1.1.7（task-169）新增 #21 后重跑 `--cxx g++`/`--cxx clang++` 均 `负向用例: 21 项 … FAIL 0 项`（见 `docs/验证/1.1.7/functional.md`）。1.1.8（task-195）新增 #22/#23 后重跑两编译器均 `23 项 … FAIL 0 项`（日志 `/tmp/cxx14-118b-w5/functional/logs/neg_g++.log`、`neg_clang++.log`，见 `docs/验证/1.1.8/functional.md`）。1.1.9（task-223）新增 #24–#29 后重跑两编译器均 `29 项 … FAIL 0 项`（日志 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-7/tmp/negative_functional.log`，见 `docs/验证/1.1.9/functional.md`）。1.1.10（task-243）新增 #30–#34 后重跑两编译器均 `34 项 … FAIL 0 项`（日志 `/tmp/w118b7-10/logs/neg_g++.log`、`neg_clang++.log`，见 `docs/验证/1.1.10/functional.md`）。**1.1.11（task-265）**：删除 6 条 N3（旧 #16/#25/#26/#27/#33/#34）并按上表重编号后，重跑 `python3 tools/run_negative_tests.py --repo . --module functional --cxx g++` 与 `--cxx clang++` 均 `负向用例: 28 项 … FAIL 0 项`（见 `docs/验证/1.1.11/functional.md` §7/§8）；当前目录共 28 个 TU（上表 1–28），其中 N1 21 条、N2 7 条、N3 0 条。

## 4. 覆盖率记录（公开接口口径：`include/cxx14/functional/**`，排除 `detail/` 与伞头）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module functional --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据（8 条，全部 KILLED；命令模板见 `_TEMPLATE.md` §5）

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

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
# 按 CXX14_HAS_RTTI 正确剔除。覆盖 9 档 function 的 clone/destroy/invoke。
```

## 7. 完成核对清单

- [x] 公开头文件逐个列尽：7 个实现头 + 1 个聚合头，§1 共 66 行覆盖（A 44 / B 17 / C 2 / D 2 / R 1；C/D 共 4 行，R 1 行），无遗漏公开接口
- [x] A 类等价验证；B 类边界与已知差异已登记（§2 差异清单 12 条 + §8 边界 19 条）；C/D 类有负向用例
- [x] 每契约簇有 gtest 断言（1.1.10 复核基线：`tests/unit/functional/` **16 个 TU / 118 个 TEST**〔含 T0 placeholders 2-TU ODR、1.1.10 `member_typedefs_test`〕，`tests/cxx14/functional/` **10 个 TU / 50 个 TEST**〔含 5-TU `decl_link` 族、1.1.10 `type_member_attrs` 对拍〕，另 `tests/regression/functional/` 4 TU / 13 TEST，`tests/integration/` 2 TU / 4 TEST；1.1.9 基线为 unit 15/113、cxx14 9/45、负向 29；1.1.8 基线为 unit 14/111、cxx14 8/40、负向 23；1.1.6 基线为 cxx14 6 TU / 29 TEST；历史演进：v8 第四轮 A 类修复后曾为 20 TU / 129 TEST，随后测试体系重写、旧 oracle/探针资产移除并整编为现有单元集；无恒真、无运行时跳过、无 detail include —— purity 门禁 PASS）
- [x] oracle 双标准差分 3 组（19+13+10 = 42 条用例），已知差异双向核对且不进对拍表
- [x] `tests/negative/functional/` 覆盖 C/D 类与禁止用法（**28** 个 TU × 恰好 1 NEG-EXPECT + NEG-LINE，措辞无关；1.1.11 删除 6 条 N3 后重跑 `--module functional` g++/clang++ 均 28/28 PASS；历史：runner 16/16 PASS；1.1.6 未重跑；1.1.7 重跑两编译器均 21/21 PASS；1.1.8 重跑两编译器均 23/23 PASS；1.1.9 重跑两编译器均 29/29 PASS；1.1.10 重跑两编译器均 34/34 PASS，见 §3/§11/§12/§13/§14/§15）
- [x] `coverage_report.py --module functional --gate` PASS（1.1.8 基线：例外 39 条逐条登记；1.1.9/1.1.10 未改覆盖率口径、未重跑；以命令输出为准）
- [x] 8 条 mutation KILLED 证据（§5；含 1 条 KILLED-BY-BUILD，7 条断言级）
- [x] `ctest -R functional` 历史结果：**12 个 TU / 83 个 TEST 全绿**（历史 2026-12-11 于 main `519a21bf` 实测：单元 8 TU / 69 TEST + 回归 4 TU / 14 TEST，含此前红测 `ConstructorSfinaeConstraint`；1.0.4 A-impl 后于 `feat/104-impl-bitnot` 复测；2026-12-21 复核当前回归 4 TU / 13 TEST）；1.1.6 复核：全套 functional 回归 24 个二进制 / 153 TEST（g++ 全 PASS；cxx14 6 个二进制 clang++ 亦 PASS；详见 §10 与报告）；1.1.9 复核：functional 相关 **30 个目标 / 175 TEST 全 PASS**（unit 113 + cxx14 45 + regression 13 + integration 4，见 §13）；1.1.10 复核：本机两编译器严格档逐 TU 编译运行 **32 个测试 TU / 185 TEST 全 PASS**（unit 16/118 + cxx14 10/50 + regression 4/13 + integration 2/4），未跑全量 cmake/ctest（并发构建约束，见 §14 报告）
- [x] `test_purity.py --module functional --gate` PASS
- [x] 报告/PR 说明已覆盖、未覆盖（含理由）、边界、验证证据：`test-rewrite-functional.md`（git 历史归档）；1.1.9 见 `docs/验证/1.1.9/functional.md`；1.1.10 见 `docs/验证/1.1.10/functional.md`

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
5. **弱结果类型（TR1 口径，1.0.8 B 收口修订）**：无 `result_type` 的可调用体在
   `result_of` 中无 `::type`（SFINAE 干净失败）；`cxx14::invoke` /
   `reference_wrapper::operator()` 对**非 void 返回**的此类可调用体按契约**返回 void**
   （调用执行、结果丢弃；1.0.8 修复了此前模板体 `return 非 void 值` 的硬错误）；
   `bind` 的结果类型在 C++98 下无法表达（无 decltype），无 `result_type` 的非 void
   类可调用体**不能直接 bind**（编译错误），用 `bind<R>` 显式结果类型或为可调用体补
   `result_type`；`function` 直接存储无 `result_type` 的函数对象仍支持（`function`
   的 handler 不走弱结果类型）。
6. **成员数据指针（PMD）弱结果类型（1.1.10 更正）**：`result_of<PMD(Obj*)>::type` 本库与
   `std::result_of` 同为 `_Res&`（A-009/A-010 修复；旧“无 `::type`”文字已过时）；
   但 `mem_fn(PMD)` 结果对象与 `reference_wrapper<PMD>` 本库额外暴露 `result_type=_Res&`，
   GCC 6.4/host std 不暴露（BUG-FUNCTIONAL-009 弱结果类型扩展，见 #65）。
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
12. **`is_reference_wrapper` 是无 std 对应的实现辅助名（#27，R2 由 A 改 B）**：C++14
    [func.bind] 的公开 trait 只有 `is_bind_expression` 与 `is_placeholder`，不存在
    `[func.bind.isrefwrap]`；本名移植自 GCC 6.4 libstdc++ functional 内部（`_Mu` 分派），
    libstdc++ 15 与 libc++（macOS）的 C++14/17 模式均**不公开** `std::is_reference_wrapper`
    （libc++ 仅有内部 `std::__is_reference_wrapper`）。本库在 `cxx14` 命名空间公开它供
    内部/既有消费方使用，**不承诺与 std 等价、不承诺跨版本稳定**；需要可移植代码时请
    直接写 `is_same<T, reference_wrapper<U>>` 等自有判断（判定语义见 #27）。

13. **`mem_fn` 的 SFINAE 精确度按探针档分档（A5 修复，#57）**：`operator()` 的
    返回类型门禁 = 对象形态 + 元数 + 额外判据 + 调用表达式探针。表达式探针只在
    `CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE` 档（GCC≥5 / Clang）可用，此时检测面与
    `std::mem_fn` 逐形态一致。MSVC / g++ 4.4~4.8 该档关闭，额外判据改用纯类型级
    必要条件：对象（INVOKE 归一后）cv 必须包含成员函数指针 cv、每个实参从调用形参
    类型到成员函数形参必须可隐式转换（变参成员函数的变参位不校验）；否则旧 g++
    会把 cv 不匹配的调用判为可用，并在检测式上下文里实例化非法成员函数体
    （centos6 实测 `invalid conversion from 'const Widget*' to 'Widget*'`）。残余近似：
    更细的隐式转换/重载集与 C++98 值类别边界（§7-8）不因此改变。
14. **`mem_fn(&C::member_data)` 对临时对象返回 `const R&`（B-3；std 为 `R&&`）**：C++14
    [func.memfn]/[func.require] INVOKE 对右值对象返回 `R&&`；C++98 无右值引用，本库按
    `const _Obj&` 形态返回 cv 合并后的 `const R&`。`std::mem_fn(&C::m)(C())` 的
    `decltype` 为 `int&&`，本库为 `const int&`；值读取语义一致，绑定引用时同 std 一样
    受临时对象生命周期限制（完整表达式末销毁）。已由 `tests/cxx14/functional/functional_cxx14_return_type_test.cpp`
    的 `WeakResultAndExtensionBoundaries` / `MemFnReturnTypesMatchStd` 双向锁定；契约 #21
    已按实际口径修正，进一步右值语义对齐排入 1.2.0 评估。
15. **C++98 档 `cref(42)` 仍接受右值（1.1.9 P0-5 的语言载体边界）**：C++14 的 deleted 右值重载
    `void ref(const _Tp&&) = delete;` / `void cref(const _Tp&&) = delete;`（GCC 6.4 `functional:483/486`）
    依赖右值引用语法；C++98 无右值引用、无 `= delete` 常规载体，关闭该重载后 `cref(42)` 经
    `cref(const _Tp&)` 绑定临时量（`ref(42)` 因 `_Tp&` 不绑定右值仍被拒绝）。C++14 档已由负向
    `neg_functional_cref_rvalue_deleted.cpp`/`neg_functional_ref_rvalue_deleted.cpp` 锁定；C++98 档
    使用方须自行保证 `cref` 实参生命周期（同 1.1.8 前口径）。
16. **C++98 档禁用 `hash<T>` 的 trait 近似（1.1.9 P0-3 边界）**：禁用 `hash<T>` 的声明面（私有移动
    构造/析构、无 `operator()`、无 typedef）在 C++98/C++11/C++14 三档一致地使实际默认构造/拷贝/
    析构编译失败（C++98 私有形参退化为 `__hash_primary&`）；但 C++98 档 `cxx14::is_default_constructible`
    /`is_destructible` 等输入 trait 本身只有近似（type_traits §7 #10 既有边界；g++/clang++ 对私有
    析构/构造的 C++98 探测结果不一致），故 trait 断言只在 C++14 档（`decl_link` 测试）与正测
    中锁定；原负向用例 #25–#27 已于 1.1.11 删除（N3，GCC 6.4 实现定义，§15.3），C++98 档以编译失败探针为准（报告 §7）。
17. **独立头公开名验证落在 out-of-tree 探针（1.1.9 P0-4）**：`tests/` 禁止直接包含细粒度头
    （`check_test_includes.py`），故 `<cxx14/functional/result_of.hpp>` 单独包含导出 `cxx14::result_of`
    及 8 个公开头独立编译由 out-of-tree 严格编译探针验证（8 头 × 2 编译器 × 3 标准 = 48/48；公开名
    正例 12/12），测试侧以聚合头 + 跨 TU 锁（`decl_link` 5-TU）保证不回退；报告 §7 记录命令与输出。

18. **透明算术/位运算 `<void>` 特化与 `= void` 默认实参缺席（1.1.11 释放条目 R-1；1.1.10 B-64 → 改判）**：
    C++14 [arithmetic.operations]/[bitwise.operations]（GCC 6.4 `bits/stl_function.h:147-245/595-720`）
    要求 `template<class T = void>` 主模板与透明 `plus<void>`/`minus<void>`/`multiplies<void>`/
    `divides<void>`/`modulus<void>`/`negate<void>`/`bit_and<void>`/`bit_or<void>`/`bit_xor<void>`/
    `bit_not<void>` 特化。**1.1.11 复核（task-265）**：这是 C++14 标准强制接口，本库 C++98 载体
    未实现（`detail/container/functional.hpp` 主模板无 `= void`、无 `<void>` 特化）→ 不再登记为
    「B 边界」，改为释放条目 R-1（#66 R；P0 候选移交 1.1.12）；旧负向 `neg_functional_transparent_arithmetic_absent.cpp`、
    `neg_functional_transparent_bitwise_absent.cpp`、`neg_functional_bit_not_transparent_absent.cpp`
    已删除（不再把标准接口缺失固化为负向）；`cxx14::bit_not<void>` 归本行 R（#58 仅非透明 `bit_not<T>`）。
    替代写法（1.1.11 期间）：C++14 档用宿主 `std` 函数对象（`std::plus<>`/`std::bit_and<>` 等）；
    1.1.12 实现后恢复正测锁定并改判 A。详见 §15.2 与 `docs/验证/1.1.11/functional.md`。
19. **成员 typedef 已知 B 边界与 out-of-tree 单头验证（1.1.10 B-65 + 迁移）**：
    ① `reference_wrapper<PMD>`/`mem_fn(PMD)` 本库暴露 `result_type=_Res&`（#23/#51 弱结果类型扩展），
    GCC 6.4/host std 无；② `function` 移动构造/赋值经 `tag<function>` 载体实现且未标 `noexcept`，
    `is_nothrow_move_constructible/assignable<function>` 本库 0 vs std 1（1.1.5 B-1 子面）；
    ③ `_Bind`/`_Mem_fn`/`_Bind_result` 是标准未指定实现类型，其整体 traits 不承诺逐项同 GCC 6.4；
    ④ `<cxx14/container/map.hpp>` 单头可达性（1.1.10 跨模块 P0 迁移）与 `<functional>`/`<cxx14>`/
    `function_objects.hpp` 兼容入口由 out-of-tree 探针验证（4 路径 × 2 编译器 × C++98/11/14 = 24/24
    及 2-TU 无重复定义链接 2/2），`tests/` 因禁止细粒度头不含 `map.hpp`；报告 §7 记录命令与输出。


## 9. 1.0.7 A 复审（meta/extensions 组 · functional 200 A 行）

> 任务：task-34「1.0.7 A 复审：meta 组（342 行）」；A 行逐行记录见
> `docs/API分析/api-surface/a-review/meta-extensions.csv` 与 `meta-extensions.md`。
> 口径不变：A = 语义等价；不得把近似继续标 A。

### 9.1 方法与证据

- **C++14 标准模式 std 对拍**（同一实参/表达式下 cxx14 与 std 可观察结果一致）：
  `tests/cxx14/functional/functional_cxx14_a_review_test.cpp` 覆盖非透明算术/位/
  比较/逻辑函数对象（值 + `first/second_argument_type`/`result_type`）、透明比较/
  逻辑特化（`<>` 拼写、混合类型、短路）、`reference_wrapper`/`ref`/`cref`
  （`get`/转换/解包/函数引用）、`mem_fn`（成员函数/成员数据/指针/ref_wrapper/
  `shared_ptr`/`unique_ptr`）、`function`（空态/`bad_function_call`/调用/
  `target`/`target_type`/深拷贝/赋值/成员与非成员 swap/0 与 8 元面）、`hash`
  （主模板可用域、整型/浮点/指针特化的相等→同值、0/-0 同值）。
- **纯 C++98 档回归**：`unit/functional/function_objects_test.cpp` 增补
  `logical_*<>` 空实参拼写/类型同一/`is_transparent` 断言；
  `unit/functional/function_hash_test.cpp`（新增 TU）锁定 hash 主模板可用域与
  整型/浮点/指针/字符串特化的可移植语义（相等→同值、`size_t` 返回、别名、
  可拷贝）。
- **边界/负向**：既有 18 个负向 TU 继续覆盖 `ref` 右值/const 左值拒绝、
  transparent `bit_not<void>` 缺失、9 元 bind/function 拒绝、`not_fn`/searcher/
  `result_of_t` 不提供等 C/D 面。

### 9.2 复审发现与修复（2 个 A 面缺陷，均已修复）

1. **`logical_and<>`/`logical_or<>`/`logical_not<>` 空实参拼写缺默认实参**
   （分类行 17/18/19 等）。C++14 std 主模板是 `template<class T = void>`，
   `std::logical_and<>` 合法；本库主模板缺 `= void`，只能写 `<void>`，
   与 C++14 公开面不一致（比较族已带默认实参，属族内不一致）。
   修复：`include/cxx14/detail/container/functional.hpp` 三个主模板补 `= void`；
   空实参选择 `function_objects.hpp` 的 `<void>` 透明特化。证据：
   `unit/functional/function_objects_test.cpp`（C++98 档）+ std14 对拍 TU。
2. **`hash` 主模板可调用面过宽**（分类行 15）。GCC 6.4 `std::hash<_Tp>` 主模板
   经 `__hash_enum` 对**非枚举类型 SFINAE-毒化**（无 `operator()`）；本库主模板
   对任意可 `static_cast<size_t>` 的类型（如带 `operator size_t()` 的类）可调用，
   std 会拒绝——超范围的可调用面（原头注释“类类型在实例化 operator() 时编译失败”
   对可转换类不成立）。修复：`include/cxx14/detail/container/functional_hash.hpp`
   的主模板按 `is_enum || is_integral` 门控 `operator()`（复用 type_traits；
   `long long`/`unsigned long long` 等 C++98 无显式特化的整型仍由主模板承接，
   与 std 显式特化同值），非枚举/非整型类类型不再提供 `operator()`。
   证据：`unit/functional/function_hash_test.cpp`（C++98 档可调用面探测）+
   `tests/cxx14/functional/functional_cxx14_a_review_test.cpp`
   （`is_callable` 与 `std::hash` 逐类型一致）。

### 9.3 未判缺陷的已登记边界（不改变 A 判定）

- `bit_not<bool>` 在 GCC 下触发的 `-Wbool-operation` 来自用户 TU 的模板实例化
  点（std 因 system-header 不告警）；值语义与 std 相同（`std::bit_not<bool>`），
  属工具链告警面差异，不构成 A 面语义差异。
- `bind`/`function` 的 0~8 元定长上限、`function` 无 SBO、`ref` 以 C++98 非
  const 左值引用拒绝右值等，均为既有 B 行边界（§1/§7 已登记），1.0.7 未升级。
- `is_reference_wrapper` 为无 std 对应的实现辅助名（§7-12），仍按 B 登记。

## 10. 1.1.6 属性族复核（task-110）

> 输入：1.1.6 属性族（constexpr / auto 返回 / 返回类型）审计；公开头 8 个（`functional.hpp` 49、`function_objects.hpp` 221、`reference_wrapper.hpp` 436、`invoke.hpp` 1425、`mem_fn.hpp` 1825、`bind.hpp` 8783、`function.hpp` 5674、`result_of.hpp` 865 行）+ 内部 2 个（`detail/container/functional.hpp` 375、`detail/container/functional_hash.hpp` 258 行）。完整报告见 `docs/验证/1.1.6/functional.md`。

### 10.1 审计结论与改动

- **P0（1 类）**：C++98 词汇移植剥除了 GCC 6.4 中 28 个标准函数对象 `operator()` 的 constexpr（9 个透明特化 + 19 个非透明）。修复落在两处：
  - 本写域 `include/cxx14/functional/function_objects.hpp` +11/−0 行：补 `constexpr_spec.hpp` 并恢复 10 处 `operator()` 的 `CXX14_DETAIL_CONSTEXPR`（9 个透明 `<void>` 特化 + `less<T>`）；
  - 跨写域 `include/cxx14/detail/container/functional.hpp` +22/−20 行（由 worker-7/task-104 落地）：18 个公开非透明函数对象 + 非标准 `identity` + detail 内部 `less<T>`，另补 `constexpr_spec.hpp`。
- **P1-B 新增 3 条**（均登记、不阻塞）：透明比较/逻辑族 `operator()` 返回类型代理（`bool`）与 std 不同；透明算术/位运算 `<void>` 特化缺失（C++98 语言限制，1.1.5 既有登记复核）；`mem_fn` 对 PMD 临时对象返回 `const&`（std 返回 `T&&` 的 C++98 载体边界）。
- **既有 B 复核 7 条**：均维持 B 登记（0~8 元定长、`function` 无 SBO、`ref` 左值引用形参、`tag` 移动载体、`__invoke`/`is_reference_wrapper` 非标准名、透明族 C++98 近似、tag/返回形态）。
- **P2 6 条**：契约告警边界、`-fno-rtti`、文档/注释、GCC 6.4 实机未跑、负向重跑、API 快照等，详见报告。
- **auto / 返回类型**：公开头 0 处 `auto`/尾置返回；逐接口 `decltype`/`is_same` 对照无 P0。

### 10.2 测试与验证（摘要）

- 新增 `tests/cxx14/functional/functional_cxx14_constexpr_test.cpp`（421 行；3 TEST / 65 `static_assert` / 6 个契约标记）与 `tests/cxx14/functional/functional_cxx14_return_type_test.cpp`（744 行；6 TEST / 68 `static_assert` / 19 个契约标记），合计 2 TU / 9 TEST / 133 `static_assert` / 25 个契约标记。
- `tests/cxx14/functional/` 合计 6 TU / 29 TEST；全套 functional 回归 24 个二进制 / 153 TEST（14 unit + 4 regression + 6 cxx14）g++ 全 PASS，cxx14 6 个二进制 clang++ 亦 PASS；修复前探针 60 行 error / 30 个 `static_assert` 失败 → 修复后 0 错误。
- 两编译器严格档告警 0；C++98/11/14 语法探针、constexpr 对象探针与 7 门禁（purity/contract/includes/license/layout/platform/api_guard）PASS。
- 未跑全量 `build-1.1.6`/ctest（遵守不与其他 worker 并发全量构建约束）；负向用例未改未跑；GCC 6.4 实机未跑。

> 注：§1 契约行、CONTRACT 标记与 1.0.x 历史段落保持原样；本模块未见 `functional` 写域内 `auto`/尾置返回/返回类型问题。

## 11. 1.1.7 属性族复核（task-169）

> 输入：1.1.7 属性族（virtual / override / final 及其适用项，见 `docs/接口属性审查范围.md` §4）；公开头 8 个（`functional.hpp` 49、`bind.hpp` 8783、`function.hpp` 5675、`function_objects.hpp` 221、`invoke.hpp` 1425、`mem_fn.hpp` 1825、`reference_wrapper.hpp` 436、`result_of.hpp` 865 行）+ 内部 2 个（`detail/container/functional.hpp` 375、`detail/container/functional_hash.hpp` 258 行）。完整报告见 `docs/验证/1.1.7/functional.md`。

### 11.1 审计结论与改动

- **公开多态类仅 1 个**：`cxx14::bad_function_call`（`include/cxx14/functional/function.hpp`，派生 `std::exception`）——GCC 6.4 `functional:1427-1435` 同形：`class bad_function_call : public std::exception`、`virtual ~bad_function_call() noexcept`、`virtual const char* what() const noexcept`。`function`、`reference_wrapper`、`bind` 返回类型、`mem_fn` 结果类型、`invoke`、`result_of` 及函数对象族均非多态、无虚表/虚析构/override/final（新测试以 `!is_polymorphic`/`!has_virtual_destructor` 断言）；公开头 `grep virtual|override|final` 仅命中 `bad_function_call` 的 2 处虚成员（旧行号 102/104）与注释。
- **P0：0 处**；**A 级属性对齐必做项（override 缺口 1 处，已补齐，非 P0）**：`bad_function_call::what()` 未标 `override`，`-Wsuggest-override` 严格档报 1 处缺口（签名已正确覆盖、无未覆盖/签名不匹配语义问题，故按计划书 functional 定级与 lead 裁决不计 P0；GCC 6.4 本身也未写 `override` 关键字，1.1.7 A 级属性对齐要求覆盖成员显式标 `override`）。修复：`function.hpp` +2/−1 行——补 `#include <cxx14/detail/platform/compiler/override_spec.hpp>`，`what() const CXX14_DETAIL_NOEXCEPT` → `what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE`；`virtual ~bad_function_call()` 保留 `virtual`（与 GCC 6.4 一致）。C++14+ 展开 `override`，C++98/C++11 宏空（无回归）。
- **P1-B**：无新增 B 登记；既有 B 边界（0~8 元定长、C++98 无 `decltype`/透明特化近似、`function` 无 SBO、`tag` 移动载体等）不变。`CXX14_DETAIL_OVERRIDE` 在 C++98/C++11 为空，该两档不校验 `override`（C++98 语言无此关键字），为 B 类语言载体口径。
- **P2**：`what()` 文案未断言（标准不规定具体文案，仅断言非空/稳定/虚派发一致）；GCC 6.4 实机未跑；全量 cmake/ctest 未跑（由 lead 统一构建）；`-fno-rtti` 非本任务范围（1.1.6 P2 保留）。
- **1.1.6 口径保持**：未改 `function_objects.hpp`/`invoke.hpp`/`mem_fn.hpp` 的 constexpr、`has_is_transparent`、透明比较族等 1.1.6 成果；`bad_function_call` 的 `noexcept` 构造/析构/`what()` 与异常传播语义不变；`-Wsuggest-override` 全伞头探针由 1（`function.hpp:105`）→ 0。

### 11.2 测试与验证（摘要）

- 新增 `tests/cxx14/functional/functional_cxx14_override_test.cpp`（391 行；4 TEST / 27 `static_assert` / 4 条 CONTRACT 行覆盖 8 个契约行引用）：`bad_function_call` 类型属性与 std 对拍（基类/多态/虚析构/非 final/`what()` 返回类型与 `noexcept`）、`what()` 虚派发与经 `std::exception*`/`bad_function_call*` 多态删除、空 `function` 抛 `bad_function_call` 及 `std::exception_ptr` 往返、final 目标/可调用体经 `function`/`reference_wrapper`/`bind`/`mem_fn`/`invoke`/`result_of` 与非多态断言；不写宿主 std 实现定义差异断言（不锁文案、不锁尺寸/typeid 名称）。
- 新增 `tests/negative/functional/neg_functional_bad_function_call_looser_noexcept.cpp`（`NEG-STD: c++14`；锁定 `what()` 为 `noexcept` 虚覆盖，派生类声明更松异常规范必须编译失败，措辞无关正则同时覆盖 GCC/Clang）。
- 验证（g++ 15.2.0 / clang++ 22.1.2，严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`，cxx14 加 `-Wsuggest-override`）：新测试两编译器 4/4 PASS；functional 全套 25 个二进制 / 157 TEST（14 unit + 4 regression + 7 cxx14）PASS（unit 111 + regression 13 + cxx14 33）；集成 `xintegration_functional_tuple_test`/`tuple_invoke_test` 4 TEST PASS；负向 `--module functional` 两编译器均 21/21 PASS（含新增 #21）；`test_purity.py --module functional` 16 项 FAIL 0；`check_contract_refs.py --module functional` 5 项 FAIL 0；`platform_guard.py` 10 项 FAIL 0；修复前探针 1 告警 → 修复后 0 告警；多标准合成头 c++98/11/14/17 探针 PASS。
- 未跑：全量 `build-1.1.6`/`build-1.1.7` 或 ctest 全集（由 lead 统一构建）；GCC 6.4 实机；非 GCC/Clang 编译器。

> 注：§10 的 1.1.6 行数/计数为历史快照；1.1.7 改动后 `function.hpp` 为 5675 行、公开头合计 19279 行、`tests/cxx14/functional/` 7 TU / 33 TEST、负向 21 条（§0/§3/§7 已同步）。

## 12. 1.1.8 属性族复核（task-195）

> 输入：1.1.8 属性族 = 标准属性（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`）+ 对齐（`aligned_storage` / `max_align_t` / over-aligned / `operator new` / 算法临时缓冲；i386 ABI 探针）+ TLS（`thread_local` 公开 API 缺口登记、内部 TLS 载体；不新增公开 TLS API），见 `docs/接口属性审查范围.md` §5 与 `docs/1.1.8计划书.md`。公开头 8 个（`functional.hpp` 49、`bind.hpp` 8783、`function.hpp` 5767、`function_objects.hpp` 221、`invoke.hpp` 1425、`mem_fn.hpp` 1825、`reference_wrapper.hpp` 436、`result_of.hpp` 865 行，合计 19371 行）+ 内部 2 个（`detail/container/functional.hpp` 375、`detail/container/functional_hash.hpp` 258 行）；行数为 1.1.8 复核后实测。完整报告见 `docs/验证/1.1.8/functional.md`。

### 12.1 审计结论与改动

- **P0：2 处（均已修复）**。
  - **P0-1 空调用异常路径在 `-fno-exceptions` 下编译硬错**：`function::operator()` 9 档原直接 `throw bad_function_call();`；`bad_function_call` 派生 `std::exception`，GCC 6.4 以内部 `std::__throw_bad_function_call()`（`__attribute__((__noreturn__))`，`bits/functexcept.h:105`）抛出，`-fno-exceptions` 下经 `_GLIBCXX_THROW_OR_ABORT`（`bits/c++config.h:133-138`）转 `abort`。1.1.8 修复：`function.hpp` 在 `bad_function_call` 后新增内部 `cxx14::__throw_bad_function_call()`（`CXX14_NORETURN inline`；`CXX14_COMPILER_HAS_EXCEPTIONS` 为真 `throw bad_function_call();`，为假 `CXX14_BUILTIN_ABORT();`），9 档 `operator()` 改调该助手；修复前 `-fno-exceptions` 探针 g++ 报 `error: exception handling disabled, use '-fexceptions' to enable`、clang++ 报 `error: cannot use 'throw' with exceptions disabled`，修复后两编译器 `-fno-exceptions` 编译/运行 rc=0，空调用运行期 abort（`SIGABRT`，rc=134）；`std::function` 对照同行为。C++14 档 `CXX14_NORETURN` 为 `[[noreturn]]`，异常档仍抛 `bad_function_call` 语义不变（1.1.7 `what()` `noexcept` 虚覆盖保持）。
  - **P0-2 over-aligned 目标经 `function` 堆存储未对齐**：`_Base_manager` 的 `_M_init_functor`/`_M_clone` 走 `new _Functor(...)`、`_M_destroy` 走 `delete`；C++14 的 `::operator new` 只保证基础对齐（`alignof(long double)`=16），`alignof(_Functor)` 为 64/128 的可调用体（或含 over-aligned 绑定实参的 `bind` 结果，`_Bind` `alignof`=64）被静默放到未对齐地址（`-fno-exceptions` 档同样）。GCC 6.4 同形（`functional:1571/1586/1647` 直接 `new`/`delete`；`_M_max_align` 仅用于 SBO 判据，1.1.8 不新增 SBO）。1.1.8 修复：`function.hpp` 引入 `detail::container::allocator.hpp`（`__aligned_alloc`/`__aligned_free`），在 `detail::functional` 新增 `__functor_is_over_aligned<_Functor>`（`CXX14_ALIGNOF(_Functor) > CXX14_ALIGNOF(long double)`）、`__allocate_functor` 与 `__deallocate_functor` 的 `true_type`/`false_type` 重载；`_M_init_functor(false_type)`、`_M_clone(false_type)`、`_M_destroy(false_type)` 改调助手；`false_type` 仍原生 `new`/`delete`（基础对齐行为不变）；`true_type`（`_Local_storage=true_type` 死路径）保留原位构造/析构。异常安全：`__allocate_functor` 在 `CXX14_COMPILER_HAS_EXCEPTIONS` 档以 try/catch 在 placement new 抛异常时先 `__aligned_free(__raw)` 再重抛；`_M_clone` 拷贝目标抛异常时 `__aligned_free` 原始块后重抛，源 function 不变；`_M_destroy` 先显式析构再 `__aligned_free` 配对。修复前证据：g++ 严格档 `-Werror=aligned-new=` 直接失败（`new` of type with extended alignment，12 条 error）；放宽该告警后运行 4 FAILED（`OverAlignedFunctorStoredAndCopiedAligned` 48/48/64、`OverAlignedBindResultStoredAligned`、`OverAlignedLifecyclePairsAllocationAndRelease`、`ThreadLocalFunctionAndOverAlignedTlsIsolated` 48）；clang++ 严格档编译通过但运行 2 FAILED（functor 48、TLS 48；bind 因运行期堆块偶然 64 对齐而通过，非判别项）。修复后两编译器 7/7 PASS；`-fno-exceptions` 探针两编译器 over-aligned `function`/`bind` 仍可构造调用；ASan/LSan 两编译器 7/7 PASS（含拷贝抛异常路径无泄漏/无重复释放）。
- **P1-B：无新增 B 登记；A/B/C/D 计数不变（A 38 / B 16 / C 2 / D 2，共 58 行）**。1.1.8 复核的 B 类边界仍落在既有行与 §8，不新增 A/B 行（新增 A/B 行须有 CONTRACT 标记覆盖；本次新测试标记覆盖既有行）。内部助手 `cxx14::__throw_bad_function_call` 为 `__` 前缀内部名（对齐 GCC 6.4 `std::__throw_bad_function_call`），不进入公开契约表、不冒充公开 API。
- **标准属性**：公开 API 无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点（对 10 个头 grep：属性语法/属性宏仅命中 `function.hpp` 注释与内部助手 `CXX14_NORETURN`；无 `[[deprecated]]`/`[[carries_dependency]]`；`bad_function_call::what()` 沿用 1.1.7 `noexcept` 虚覆盖）；B：C++98/C++11 无标准属性语法，`CXX14_NORETURN` 在 C++14+ 为 `[[noreturn]]`、旧档为编译器属性（平台头 `attributes.hpp` 既有宏，本模块未新增宏）；`__throw_bad_function_call` 为内部名，不属公开消费点。
- **对齐**：除 P0-2 外，`function` 仍恒堆存储、无 SBO（`_Local_storage` 为 `false_type`；`sizeof(function<int()>)`=32、`alignof`=8 与 1.1.7 基准一致；宿主 `std::function` 尺寸不锁）；`_M_max_align = CXX14_ALIGNOF(_Nocopy_types)` 仅为既有 SBO 判据保留（死路径）；`bind` 直达对象 `alignof(_Bind)`=64 由编译器栈对齐保证（测试断言 `&bound % 64 == 0`）；C++14 用户直接 `new over_aligned_type` 仍不保证 over-aligned（环境/语言边界，B；本库不接管用户 `operator new`）；over-aligned 不予 64/256 桶上限，`alignas(128)` 亦走 `__aligned_alloc`；i386 ABI：`long double` 对齐 4，`alignof(Over64/Over128)`=64/128，function/bind 对齐在两平台（`-m32`/`-m64`）× 两编译器 × c++98/c++14 均成立（8/8 探针）。
- **TLS**：functional 公开头无 `thread_local` 公开 API（grep 0）、无内部 TLS 载体（无 `__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc`）；不新增公开 TLS API；C++14 档用户 `thread_local cxx14::function<...>`/`thread_local` over-aligned 对象按标准工作（测试验证每线程独立、目标地址 64 对齐、线程内空调用抛 `bad_function_call`）；C++98 无 `thread_local` 为语言/标准边界（B）；P0-1 的 noreturn/abort 行为在线程内空调用同样成立。
- **P2（均如实登记，非阻塞）**：① GCC 6.4 实机未跑（仅源码比对：`functional:1571/1586/1647/2126`、`bits/functexcept.h:105`、`bits/c++config.h:133-138`；1.1.7 沿用）；② 全量 ctest 未跑（仅按模块/相关目标构建并跑 `ctest -R functional`，27/27；见 §12.2 与报告未执行声明）；③ `what()` 具体文案/`target_type` 名称等实现定义项不锁；④ over-aligned `bind` 判别项在修复前 clang++ 运行期可能因堆块偶然对齐而通过（非确定性；判别力由 functor 目标与 TLS 项保证），报告如实记录。

### 12.2 测试与验证（摘要）

- 新增 `tests/cxx14/functional/functional_cxx14_align_tls_test.cpp`（578 行；7 TEST / 15 `static_assert` / 94 条 EXPECT·ASSERT / 7 条 CONTRACT 标记覆盖 20 个契约行引用：`functional:6,15,20,28,32,33,34,35,37,40,42,44,53`）：空调用 `bad_function_call` 与 `operator()` 非 noexcept（`functional:32,34,44`）；over-aligned 目标构造/拷贝/模板赋值/`alignas(128)`/基础对齐（`:33,35,37`）；over-aligned `bind` 结果及拷贝（`:28,37`）；生命周期/交换/赋值配对与 `TrackedFunctor` 无未对齐 `this`（`:35,40,42`）；拷贝构造抛异常（`_M_init_functor` 与 `_M_clone` 两路径）无泄漏/源不变（`:37`）；`thread_local function`/over-aligned TLS 隔离与线程内空调用（`:33,44`）；公开面与属性哨兵（`type_traits` 对齐/`is_nothrow`/`!is_polymorphic` 等，`:6,15,20,28,32,53`）。
- 新增负向 2 条（§3 #22/#23；均 `NEG-STD: c++14`）：over-aligned 私有拷贝构造仍须被拒绝（锁定 CopyConstructible 约束不因 P0-2 放松）；over-aligned 不可调用类型仍须被 Lvalue-Callable 约束拒绝（锁定 P0-2 不绕开可调用性 SFINAE）。
- 验证（g++ 15.2.0 / clang++ 22.1.2；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：新测试两编译器 7/7 PASS；修复前同源测试 g++ 严格档编译失败/运行 4 FAILED、clang++ 运行 2 FAILED；functional 全套 `tests/cxx14/functional/` 8 TU / 40 TEST 两编译器 PASS；`tests/unit/functional/` 14 TU / 111 TEST（C++98）两编译器 PASS；负向 `--module functional` 两编译器均 23/23 PASS；`test_purity.py --module functional --gate` 16 项 FAIL 0；`check_contract_refs.py --module functional` 5 项 FAIL 0；`check_test_includes.py --repo .` PASS（1382 条 cxx14 include，0 条 detail include）；`check_license_headers.py --repo .` bad=0；`git diff --check` rc=0；独立 CMake/Ninja 构建目录 `/tmp/cxx14-118b-w5/cmake_build`，functional 相关 27 目标构建 rc=0，`ctest -R functional -LE cxx14_timing` 27/27 PASS；`-fno-exceptions` 探针两编译器 PASS；i386/x86-64 8/8 探针 PASS；ASan/LSan 两编译器 7/7 PASS。
- 未跑：全量 `ctest`（仅本模块相关目标）、三机验证、GCC 6.4 实机、coverage_report（未改覆盖率口径/未新增登记例外）、`-fno-rtti` 重测（1.1.6 P2 保留）。

> 注：§10（1.1.6）、§11（1.1.7）行数/计数为历史快照；1.1.8 改动后 `function.hpp` 为 5767 行、公开头合计 19371 行、`tests/cxx14/functional/` 8 TU / 40 TEST、负向 23 条（§0/§3/§7/§12 已同步）；`docs/验证/1.1.8/functional.md` 为本轮完整报告。

## 13. 1.1.9 声明与链接审查（task-223）

> 输入：1.1.9 声明与链接族（类外定义、static、friend、using、默认实参、defaulted/deleted、模板参数默认、显式实例化/`extern template`、匿名命名空间、ODR、`extern "C"`、内联/静态数据成员、命名空间/可见性、声明修饰与结构化绑定等），见 `docs/接口属性审查范围.md` §6 与 `docs/1.1.9计划书.md`；唯一基准 `third_party/gcc-6.4/`。公开头 8 个（`functional.hpp` 49、`bind.hpp` 8786、`function.hpp` 5767、`function_objects.hpp` 206、`invoke.hpp` 1425、`mem_fn.hpp` 1825、`reference_wrapper.hpp` 450、`result_of.hpp` 872 行，合计 19380 行）+ 内部 2 个（`detail/container/functional.hpp` 386、`detail/container/functional_hash.hpp` 291 行，含 1.1.9 三机验证追加的 `__hash_enabled`）；行数为 1.1.9 实测（`functional_hash.hpp` 为追加修复后）。完整报告见 `docs/验证/1.1.9/functional.md`。

### 13.1 审计结论与改动

- **P0：5 处（均已修复，模块内 3 个文件；无公开签名破坏）**。
  - **P0-1 `hash` 主模板泄漏 `result_type`/`argument_type`**：1.1.8 将 `__hash_base` 留在主模板 `hash<T>` 上并注释为"GCC `__hash_enum` 非枚举基类形态"，与 GCC 6.4 不符——`bits/functional_hash.h:51-64` 的 `__hash_enum<T,false>` 无基类、无 typedef，只有 `__hash_enum<T,true>` 继承 `__hash_base`。修复：`detail/container/functional_hash.hpp` 主模板改继承 `__hash_primary<T>`，`__hash_base<size_t,_Tp>` 移入启用分支 `__hash_primary<_Tp,true>`；禁用特化不再暴露 typedef（负向编译 + `decl_link` 断言）。
  - **P0-2 `hash<const int>` 等 cv 限定整型误入启用面**：旧主模板以 `is_integral` 判定启用，`const int`/`volatile int`/`const long long` 均得到 `operator()`（`hash<const int>()(42)` 可调用），而 GCC 6.4 仅非 cv 显式特化（`_Cxx_hashtable_define_trivial_hash` 族）与整型主模板路径对非 cv 生效，cv 形态落入禁用 `__hash_enum<T,false>`。修复：启用条件收紧为 `is_enum || (is_integral && !is_const && !is_volatile)`（`hash<const E>` 仍经 `is_enum` 启用，同 GCC 6.4）；负向 `neg_functional_hash_const_int_not_constructible.cpp`。
  - **P0-3 禁用 `hash<T>` 声明面偏离 GCC 6.4**：旧禁用分支为空基类（可默认构造/可拷贝/可析构/trivially copyable，`is_empty` 为 1）；GCC 6.4 `__hash_enum<T,false>` 为私有移动构造 + 私有析构（`bits/functional_hash.h:57-63`）→ 不可默认构造/不可拷贝/不可析构、非 trivially copyable。修复：`__hash_primary<T,false>` 复刻该私有声明面（C++11+：`__hash_primary(__hash_primary&&);`；C++98：`__hash_primary(__hash_primary&);`；析构私有）；`decl_link` 断言 `!is_default_constructible`/`!is_copy_constructible`/`!is_move_constructible`/`!is_destructible`/`!is_trivially_copyable`/`is_empty`、无 typedef、无 `hash<ConvertibleToSize>`；负向 #25–#27。C++14 标准未规定禁用特化成员，该声明面按「实现定义项锁 GCC 6.4」登记（#60）。
  - **P0-4 `<cxx14/functional/result_of.hpp>` 单独包含不暴露 `cxx14::result_of`**：`result_of` 的 `cxx14` 级 `using` 此前只在聚合头 `functional.hpp` 中；独立头仅定义 `detail::functional::result_of` / `functional_contract::result_of`，单独包含时 `cxx14::result_of` 不可见（与 `invoke.hpp` 的公开名提升不一致）。修复：`result_of.hpp` 末尾（`} // namespace detail` 之后、`} // namespace cxx14` 之前）补 `using detail::functional::result_of;`；独立头探针与 `decl_link` 跨 TU 测试锁定。
  - **P0-5 `ref`/`cref` 缺 GCC 6.4 的 deleted 右值重载 → C++11+ 档 `cref(42)` 绑定临时量**：GCC 6.4 `functional:483/486` 有 `void ref(const _Tp&&) = delete;` / `void cref(const _Tp&&) = delete;`；本库 `reference_wrapper.hpp` 只有 `ref(_Tp&)`/`cref(const _Tp&)`/wrapper 重载，`cref(42)` 经 `const _Tp&` 被接受（`reference_wrapper<const int>` 指向临时量，悬垂风险），`ref(42)` 因 `_Tp&` 仍拒绝。修复：`reference_wrapper.hpp` 在 `#if CXX14_TT_CXX11` 下补两条 deleted 右值重载（C++98 无右值引用，保持原载体，§8 #15）；负向 `neg_functional_cref_rvalue_deleted.cpp`/`neg_functional_ref_rvalue_deleted.cpp` 与 `decl_link` 锁定。
- **T0（task-215）落盘复核（不计入本任务 P0）**：`bind.hpp:113-142` `extern const _Placeholder<1..29>` 声明（`detail::functional` 内 `_Placeholder`、`cxx14::placeholders` 命名空间）；`src/libs.cpp:35-63` 29 个 `const _Placeholder<N> _N;` 定义；`class _Placeholder` 声明位置使 `is_placeholder`/`is_bind_expression` 语义不变；`src/CMakeLists.txt` 把 `libs.cpp` 编入库目标；`README.md` 与 `tests/unit/functional/placeholders_odr_test.cpp`(+`_tu2.cpp`) 2-TU ODR 测试到位；`nm` 显示 `cxx14::placeholders::_N` 29 个强符号，不链 `libs.cpp` 的探针链接失败、链接后地址一致；`decl_link` 5-TU 地址/值稳定断言 PASS。无遗漏、无回退。
- **less 统一（T1/lead 落盘）复核**：`detail/container/functional.hpp:61` 定义 `template <typename _Tp = void> struct less`（`cxx14::less`），`:164 using ::cxx14::less;` 供容器；`function_objects.hpp` 只提供 `less<void>` 与透明栈；`function_objects_test.cpp` 的 `OrderedLess`/`TransparentLess` 与 cxx14 A 复审 PASS；契约 #1/#2 已更新。未改共享头。
- **P1-B：无新增 B 登记；A/B/C/D 计数 = A 40 / B 16 / C 2 / D 2（共 60 行）**。新增 2 行为 A 类（#59/#60）；§8 新增边界 15–17（C++98 `cref(42)`、C++98 禁用 hash trait 近似、独立头验证方式），无新增 B 行。
- **声明/链接其余审计（逐项无缺陷）**：功能头无 `friend`/`extern "C"`/`extern template`/显式实例化/匿名命名空间/`using namespace`；`static` 仅用于成员函数/局部；唯一强符号来自 `src/libs.cpp` placeholders（T0）与 `main`；无静态数据成员类外定义缺口（`function.hpp:2746-2747` `_M_max_size/_M_max_align` 为未使用内部 `static const`，GCC 6.4 `functional:1532-1533` 同形；`function_objects.hpp` traits `static const bool value` 均为整型常量表达式）；`functional.hpp` 的 `using` 经 `detail::functional`/`function_hash` 引入，与公开名一致；`bind.hpp`/`mem_fn.hpp`/`function.hpp` 无默认实参问题（`_Mem_fn_arg_list` 默认模板实参为内部实现细节，GCC 6.4 同类）；`functional_hash.hpp` `_Hash_impl::hash(ptr,len,seed=0xc70f6907UL)` 默认实参与 GCC 6.4 相同；`hash` 值不跨编译器承诺（实现定义）；`result_of.hpp`/`invoke.hpp`/`reference_wrapper.hpp` 独立头均可编译并暴露各自公开名。C++98/11/14 三档公开头独立严格编译 48/48 PASS。

### 13.2 测试与验证（摘要）

- 新增 `tests/cxx14/functional/functional_cxx14_decl_link_test.cpp`（5-TU 族：主 TU + `_tu2/_tu3/_tu4/_tu5` 自动链接；5 TEST：`HashEnabledMembersAndValues`、`DisabledHashDeclarationSurfaceLockedToGcc64`、`ResultOfVisibleFromAggregateHeaderAcrossTu`、`RefCrefLvalueAndWrapperOverloadsUsable`、`PlaceholdersAndInlineValuesStableAcrossTus`；11 条 CONTRACT 标记覆盖 #16/#24/#53/#59/#60 等 10 个契约行引用）。
- 新增负向 6 条（§3 #24–#29，均 `NEG-STD: c++14`）：`hash<const int>` 拒绝、禁用 hash 拷贝/默认构造/析构拒绝、`cref(42)`/`ref(42)` deleted 拒绝。
- 验证（g++ 15.2.0 / clang++ 22.1.2；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：`decl_link` 5-TU 两编译器均 5/5 PASS（`$B/tmp/decl_link_strict.log`）；负向 `--module functional` 两编译器均 **29/29 PASS**；底层 `tests/unit/functional/` 15 TU / 113 TEST（C++98 两编译器）与 `tests/cxx14/functional/` 9 TU / 45 TEST（C++14 两编译器）PASS；`test_purity.py --module functional --gate` 16 项 FAIL 0；`check_test_includes.py --repo .` PASS；`check_contract_refs.py --module functional` 5 项 FAIL 0（60 行 A/B 覆盖）；`platform_guard.py` 结果见报告；独立 CMake/Ninja 构建目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-7/cmake`，functional 相关 30 个目标构建 rc=0，`ctest -R 'functional|tuple_invoke'` 30/30 PASS（175 TEST）；独立头严格编译 48/48、公开名正例 12/12、T0 链接探针 PASS；C++98/11/14 边界探针 PASS。命令与输出摘要见 [1.1.9 functional 验证报告](../../验证/1.1.9/functional.md)（本文件同目录 `docs/验证/1.1.9/functional.md`）。
- 未跑：全量 `ctest`（仅构建并运行本模块相关 30 目标，由 lead 统一全量）、GCC 6.4 实机、三机/Windows、`-m32` 运行（1.1.9 声明/链接审查不改 ABI；`-m64` 两编译器覆盖）、coverage_report（未改覆盖率口径/未新增例外）、`-fno-exceptions`/`-fno-rtti` 重测（1.1.8/1.1.6 边界保留）。

> **三机验证追加修复（1.1.9，centos6 GCC 4.4.7）**：`detail/container/functional_hash.hpp` 中 `__hash_primary` 的默认模板实参 `bool = is_enum || (is_integral && !is_const && !is_volatile)` 在 GCC 4.4.7 `-std=c++98 -Werror -pedantic-errors` 下触发 `-Wparentheses`（“建议在‘||’的操作数中出现的‘&&’前后加上括号”；`hash<PlainClass>` 被完整实例化时致命，`function_hash_test.cpp` 失败）。修复：把判定移入 `detail::container::__hash_enabled<_Tp>` 的 `static const bool value`，默认实参改为 `bool = __hash_enabled<_Tp>::value`；`__hash_primary<T,bool>` 接口、启用域与 `hash` 语义均不变。验证：g++ 15.2.0 / clang++ 22.1.2 严格档 C++98 `function_hash_test` 3/3、C++14 `decl_link` 5/5、负向 29/29 × 2；centos6 GCC 4.4.7 与全量两配置见 `docs/验证/1.1.9/three-machine.md`（lead 汇总）。

> 注：§10/§11/§12 行数/计数为历史快照；1.1.9 改动后 `bind.hpp` 8786、`function_objects.hpp` 206、`reference_wrapper.hpp` 450、`result_of.hpp` 872、`functional.hpp` 49、`function.hpp` 5767、`invoke.hpp` 1425、`mem_fn.hpp` 1825 行（公开头合计 19380；内部 `detail/container/functional.hpp` 386、`functional_hash.hpp` 291），`tests/unit/functional/` 15 TU / 113 TEST、`tests/cxx14/functional/` 9 TU / 45 TEST、负向 29 条（§0/§3/§7/§13 已同步）；`docs/验证/1.1.9/functional.md` 为本轮完整报告。

## 14. 1.1.10 类型/成员/模板属性复核（task-243）

> 输入：1.1.10 属性族 = 类型/成员/模板属性（[basic.types]/[class]/[class.prop]/[class.mem]/[temp.param]/[temp.arg]/[temp.deduct]/[temp.spec]；`docs/接口属性审查范围.md` §7、`docs/1.1.10计划书.md`）；唯一基准 `third_party/gcc-6.4/`（`include/c++/6/bits/stl_function.h`、`bits/functional_hash.h`、`functional`）；宿主 `std` 仅作标准强制可观察语义补充。公开头 8 个（`functional.hpp` 49、`bind.hpp` 8786、`function.hpp` 5776、`function_objects.hpp` 68、`invoke.hpp` 1425、`mem_fn.hpp` 1898、`reference_wrapper.hpp` 690、`result_of.hpp` 872 行，合计 **19564** 行）+ 内部 2 个（`detail/container/functional.hpp` 530 行归 container、`detail/container/functional_hash.hpp` 299 行，functional 写域）；行数为 1.1.10 复核后实测。完整报告见 `docs/验证/1.1.10/functional.md`。

### 14.1 审计结论与改动

- **P0：3 处（均模块内修复；无公开签名破坏；C++98/C++11/C++14 同源）**。
  - **P0-1 `function<R(Args...)>` 成员 typedef 缺失**：GCC 6.4 `functional:1835` 单一变参模板经 `_Maybe_unary_or_binary_function<_Res,_ArgTypes...>` 基类使 1 元 `argument_type`、2 元 `first_argument_type`/`second_argument_type`；C++14 [func.wrap.func] 同（1 元仅 `argument_type`、2 元仅 first/second）。修复前 9 档偏特化只有 `result_type`。修复：`include/cxx14/functional/function.hpp`（+9 行）在 1 元偏特化补 `typedef _A1 argument_type;`、2 元偏特化补 `typedef _A1 first_argument_type; typedef _A2 second_argument_type;`；0 元/≥3 元不加。负向 `neg_functional_function_typedef_absent.cpp` 锁定 2 元不多暴露 `argument_type`。
  - **P0-2 `reference_wrapper<T>` 成员 typedef 与类嵌套 typedef 探测缺失**：GCC 6.4 `functional:425-515` `_Reference_wrapper_base_impl<__has_argument_type<T>, __has_first&&__has_second, T>` 条件继承 `_Weak_result_type<T>` 并探测类嵌套 typedef，另对 1/2 元函数类型、函数指针、成员函数指针 × cv 显式特化（`argument_type`/`first_argument_type`/`second_argument_type`）；[refwrap] p2–p4。修复前 `_Reference_wrapper_base<Tp> : _Weak_result_type<Tp>` 仅弱结果类型，PMF/函数类型齐全但 1/2 元缺 argument/first/second、类嵌套 typedef 不探测。修复：`reference_wrapper.hpp`（+244/-4）增 `_Refwrap_has_{argument,first_argument,second_argument}_type`（`_Wrap_type`/sizeof 语法，C++98 可用）、`_Reference_wrapper_base_impl<_Unary,_Binary,_Tp>`（4 形态）、`_Reference_wrapper_base<T>` 条件继承 `_Weak_result_type`、函数/指针/PMF×cv 显式特化；不再继承空 `unary_function`/`binary_function`（GCC 6.4 同形基类仅作别名载体；本库按 C++14 直接给别名）。负向 `neg_functional_refwrap_typedef_absent.cpp`。
  - **P0-3 `mem_fn(pmf)` 结果对象成员 typedef 缺失**：GCC 6.4 `_Mem_fn_traits` 的 `__maybe_type` 仅 0 元（`argument_type=cv T*`）与 1 元（`first_argument_type=cv T*`/`second_argument_type=T1`）为 unary/binary 基类；[func.memfn] p2–p3 同。修复前 PMF 结果只有 `result_type`。修复：`mem_fn.hpp`（+74/-1）增 `typedef _Class __class;`、`_Memfn_class_pointer<_Class,cv>`、`_Memfn_public_typedefs<_Class,arity,cv,_Args...>`（arity 0/1/其余空）、`_Memfn_typedefs_holder<_MemFunPtr>`，`_Mem_fn_base<_MemFunPtr,true>` 改继承持有者；PMD 分支不变（仍无 argument 族、`result_type=R&` 见 #65）；`mem_fn` 对 PMF 的 `result_type=R` 保留（GCC 6.4 同）。负向 `neg_functional_mem_fn_typedef_absent.cpp` 锁定 1 元不多暴露 `argument_type`。
- **跨模块 P0（lead 协调 container w118b-1；非本模块写域实现）**：仅含 `<cxx14/container/map.hpp>` 时 `cxx14::map<int,int,cxx14::less<>>` 因 9 个透明 `<void>` 特化只在 `function_objects.hpp` 而失败（GCC 6.4 `<map>` 单头可用 `std::less<>`）。裁决：w118b-1 将 `less<void>` + 8 个透明比较/逻辑特化迁入 `include/cxx14/detail/container/functional.hpp`（行 381-507）；本任务删除 `include/cxx14/functional/function_objects.hpp` 中对应定义（206→68 行，保留 `#include` 与空 `namespace cxx14` 兼容入口；文件行 30-60 注释已同步 1.1.10 迁移）。契约 #1/#2/#3 已同步迁移注。验证：out-of-tree 探针 `<map.hpp>`/`<functional.hpp>`/`<cxx14/cxx14.hpp>`/`<function_objects.hpp>` 4 路径 × g++/clang++ × C++98/11/14 = 24/24 PASS；`two_tu` 双 TU 同含 `map.hpp` 链接无重复定义 2/2 PASS；功能树 9 个 `<void>` 特化定义唯一位于 `detail/container/functional.hpp`（grep 9 命中）且 `function_objects.hpp` 0 命中。
- **既有 1.1.6/1.1.7/1.1.8/1.1.9 结论不回退**：functor `= void` 默认实参与 constexpr/透明比较逻辑、`bit_not`、`hash` 启用/禁用声明面、`ref`/`cref` deleted、`result_of` 独立头、`bad_function_call` override/noreturn/over-aligned 均未改；C++98 档 unit 118 TEST 全 PASS。
- **模板层/类型属性审计（无新增 P0）**：`is_empty`/`is_trivial`/`is_trivially_copyable`/`is_standard_layout`/`is_polymorphic`/`is_final`/`is_literal_type`/`is_nothrow_*`/`is_move_*` 对拍（`probe_1110.cpp`）：`less<T>`/`less<void>`/`plus<int>`/`equal_to<int>`/`logical_and<void>`/`bad_function_call`/`function`/`reference_wrapper`（含函数/PMF/PMD 形态）/`_Placeholder`/`hash<int>` 与 std 逐值一致；唯一差异 `function` 的 `is_nothrow_move_*`（既有 1.1.5 B-1）；`is_transparent` 仅 8 个透明特化有（`less<int>` 无）；`_Mem_fn`/`_Bind` 未指定类型不逐项对拍；C++14 标准函数对象族（比较/逻辑）`is_literal_type=1`（1.1.6 constexpr 保持）。模板参数/默认实参/SFINAE/偏特化/显式实例化：1.1.7–1.1.9 审计面保持，本次未改；`function` 构造 SFINAE、`mem_fn` SFINAE、`hash` 禁用面、`bind` 0~8 元等负向与回归全 PASS。
- **B 新增 2 行**：`#64` 透明算术/位运算 `<void>` 特化缺席（1.1.6 P1-B-2 契约化，负向 2 条）；`#65` 成员 typedef 已知边界（PMD `result_type=R&` 暴露、`function` 移动非 `noexcept`、未指定类型 traits）。C/D 不变（C 2：`__invoke` 公开别名、`not_fn`/`searcher` 等 C++17 设施；D 2：`function` allocator 扩展、`not_fn`/`searcher`）。A 40→43、B 16→18，共 **65** 行。
- **§8 更正**：旧 §8 #6“成员数据指针无弱结果类型 / `result_of` 直接无 `::type`”与 1.1.5 A-009/A-010 后实际不符（`result_of<PMD(Obj*)>::type == R&`，同 std），已按实际改写并交叉引用 #65；新增 §8 #18（B-64）/#19（B-65 + out-of-tree 迁移验证）。

### 14.2 测试与验证（摘要）

- 新增 `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp`（883 行；5 TEST：`FunctionMemberTypedefsMatchStd`、`ReferenceWrapperMemberTypedefsMatchStd`、`MemFnMemberTypedefsMatchStd`、`PlaceholderAndTransparentAttributes`、`KnownBoundariesLocked`；std 对拍 + B-64/B-65 锁定；5 个 `CONTRACT:` 标记指向 #61–#65）与 `tests/unit/functional/member_typedefs_test.cpp`（327 行；5 TEST：`FunctionTypedefsInCxx98Mode`、`ReferenceWrapperTypedefsInCxx98Mode`、`FunctorTypedefsAndTransparentInCxx98Mode`、`PlaceholderAndBindExpressionTraits`、`TypedefAliasesUsableInCxx98Mode`；C++98 严格档，不依赖 std oracle）。
- 新增负向 5 条（§3 #30–#34，均 `NEG-STD: c++14`）：`neg_functional_function_typedef_absent.cpp`、`neg_functional_refwrap_typedef_absent.cpp`、`neg_functional_mem_fn_typedef_absent.cpp`、`neg_functional_transparent_arithmetic_absent.cpp`、`neg_functional_transparent_bitwise_absent.cpp`。
- 验证（g++ 15.2.0 / clang++ 22.1.2；严格档 `-std=<98|14> -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`；gtest 头 `-isystem`，`gtest-all.o/gtest_main.o` 来自 1.8.1 源码，`libs98.o`/`libs14.o` 来自 `src/libs.cpp` 29 个占位符定义）：
  - `tests/cxx14/functional/` 10 个测试 TU / 50 TEST 两编译器 **10/10 PASS**（`/tmp/w118b7-10/logs/cxx14_{g++,clang++}.log`）；`tests/unit/functional/` 16 个测试 TU / 118 TEST 两编译器 **16/16 PASS**（`unit_*.log`）；`tests/regression/functional/` 4 TU / 13 TEST 两编译器 **4/4 PASS**（`reg_*.log`）；`tests/integration/` `tuple_invoke_test.cpp` 2 TEST + `xintegration_functional_tuple_test.cpp` 2 TEST 两编译器 **2/2 PASS**（`integ_*.log`、`integ2_*.log`）。
  - 负向 `python3 tools/run_negative_tests.py --repo . --module functional --cxx g++` 与 `--cxx clang++` 均 **34/34 PASS，FAIL 0**（`logs/neg_{g++,clang++}.log`）。
  - 迁移/单头探针（`/tmp/w118b7-10/mig/`）：4 路径 × 2 编译器 × C++98/11/14 **24/24 PASS**；2-TU 无重复定义链接 **2/2 PASS**。
  - 类型属性对拍探针 `/tmp/w118b7-10/probe_1110.cpp`（g++ C++14 严格档，34 行输出）：仅 `is_nothrow_move_constructible/assignable<function>` 为既有 B，其余 0 DIFF；PMD `result_type` 探针 `/tmp/w118b7-10/pmd2.cpp` 确认 cxx mem_fn(PMD)/refwrap(PMD) 有 `result_type=int&`、std 无（B-65），`result_of<PMD(S*)>::type` 双端均 `int&`。
  - 门禁：`check_contract_refs.py --repo . --module functional` PASS（65 行 A/B 覆盖、无幽灵标记）；`test_purity.py --module functional --gate` PASS；`check_test_includes.py --repo .` PASS；`git diff --check` rc=0。
- 未跑：全量 cmake/ctest（并发构建约束，仅逐 TU 严格档编译运行；由 lead 统一全量构建/三机）、GCC 6.4 实机、三机/Windows、`-m32` 运行（本轮不改布局/ABI）、coverage_report（未改覆盖率口径/未新增例外）、ASan/LSan（本轮无堆/生命周期改动）。GCC 6.4 源码比对范围：`bits/stl_function.h:144/409-511`、`bits/functional_hash.h`、`functional:425-515/734/1323-1335/1835`、`bits/functexcept.h:105`。
- **测试集成说明（C++98 Debug/-O0）**：`tests/unit/functional/member_typedefs_test.cpp` 的 5 个匿名命名空间 trait（`has_result_type`/`has_argument_type`/`has_first_argument_type`/`has_second_argument_type`/`has_is_transparent`）的 `static const bool value` 在 `-O0`/Debug（C++98）下被 gtest 断言 odr-use，缺类外定义会链接失败（`-O2` 严格档未暴露）；1.1.10 集成已由 lead 补 5 条类外定义（`const bool <trait>::value;`），本说明不改 A/B 行与计数。

> 注：§10/§11/§12 行数/计数为历史快照；1.1.10 改动后 `function.hpp` 5776、`mem_fn.hpp` 1898、`reference_wrapper.hpp` 690、`function_objects.hpp` 68、`bind.hpp` 8786、`invoke.hpp` 1425、`result_of.hpp` 872、`functional.hpp` 49（公开头合计 19564；内部 `detail/container/functional.hpp` 530、`functional_hash.hpp` 299），`tests/unit/functional/` 16 TU / 118 TEST、`tests/cxx14/functional/` 10 TU / 50 TEST、负向 34 条（§0/§3/§7/§8/§14 已同步；1.1.10 快照）；`docs/验证/1.1.10/functional.md` 为 1.1.10 完整报告。1.1.11 负向修订后负向 28 条（§15）。

## 15. 1.1.11 负向测试修订（task-265）

> 输入：`docs/1.1.11计划书.md` §3（N1/N2/N3 判定规则）、§2（functional 基线 34 条）；写域 `tests/negative/functional/**`、`docs/test-contract/functional.md`、`docs/验证/1.1.11/functional.md`；**不改库源码/正测**。完整报告 `docs/验证/1.1.11/functional.md`。

### 15.1 判定口径与计数

- 34 条逐条判定：**N1 21 条**、**N2 7 条**、**N3 6 条**；N3 6 条全部删除 → 保留 **28 条（N1 21 + N2 7，N3 清零）**。
- N1 = C++14 明确禁止/无匹配/明确不提供（标准条款 + GCC 6.4 锚点 + 真实诊断/对拍）；N2 = C++14 合法但 C++98 不可表达或仅 C++11+ 设施且库明确不提供（B/C/D 行 + 替代写法，见报告 §5）；N3 = 旧契约/旧分类/实现细节推导（报告 §3 删除清单）。
- 行分类变化：#64 由 B 拆为 **A**（已提供的透明比较/逻辑属性，标记仍指 #64）+ 新增 **#66 R**（透明算术/位运算/`bit_not<void>` 释放条目，不计 A/B/C/D）；#58 删去 `bit_not<void>` C 类注（移入 #66 R）；#60 保持 A 但注明 GCC 6.4 实现定义、取消负向锁定。
- 契约计数：**66 行** = A 44 / B 17 / C 2 / D 2 / **R 1**（R 行 #66）。

### 15.2 释放条目 R-1（N3 删除，P0 移交 1.1.12）

| 释放条目 | 删除负向 | 依据 | 现状与处置 |
|---|---|---|---|
| **R-1a 透明算术** | 旧 #33 `neg_functional_transparent_arithmetic_absent.cpp` | C++14 [arithmetic.operations] `template<class T = void>` 主模板 + 透明 `plus/minus/multiplies/divides/modulus/negate<void>`；GCC 6.4 `bits/stl_function.h:147-245` | 本库 `detail/container/functional.hpp` 主模板无 `= void`、无 `<void>` 特化 → `cxx14::plus<>` 不可用；1.1.11 不改库，P0 候选待 1.1.12；负向删除（不再把标准接口缺失固化为“边界”）；临时替代：C++14 档用宿主 `std::plus<>` 等 |
| **R-1b 透明位运算** | 旧 #34 `neg_functional_transparent_bitwise_absent.cpp` | C++14 [bitwise.operations]；GCC 6.4 `bits/stl_function.h:595-720` | 同上（`bit_and<>`/`bit_or<>`/`bit_xor<>`） |
| **R-1c 透明 `bit_not<void>`** | 旧 #16 `neg_functional_bit_not_transparent_absent.cpp` | C++14 [bitwise.operations] p4；GCC 6.4 `bit_not<void>` | 同上；原 #58 C 类注已移除，非透明 `bit_not<T>` 仍 A（#58） |

- `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp` 的 `PlaceholderAndTransparentAttributes` 当前仍以“std 有/本库无”记录该缺口（正测未改）；1.1.12 实现后应改判为 A 并恢复/新增正向锁定。
- 契约同步：#64 由 B 拆为 A（透明比较/逻辑属性，本库已提供）+ 新增 #66 R（透明算术/位运算/`bit_not<void>`，1.1.11 释放、P0 待 1.1.12）；#58 保留非透明 `bit_not<T>` A 并移除 `bit_not<void>` C 类注；原 3 条负向（旧 #16/#33/#34）删除。
- 原 `docs/验证/1.1.10/functional.md` 的 B-64 登记与 `1.1.6 P1-B-2` 历史结论保留不改；本行为 1.1.11 重分类。

### 15.3 N3 实现假设删除（`hash_disabled_*`，不释放接口）

| 删除负向 | 原契约点 | 理由 |
|---|---|---|
| 旧 #25 `neg_functional_hash_disabled_copy_constructible.cpp`、旧 #26 `neg_functional_hash_disabled_default_constructible.cpp`、旧 #27 `neg_functional_hash_disabled_destructible.cpp` | #60 | GCC 6.4 `bits/functional_hash.h:58-100` `__hash_enum<T,false>` 的私有移动构造 + 私有析构是 libstdc++ 实现选择；C++14 [unord.hash] 只要求禁用特化不启用（无 `operator()`/typedef），未规定声明面。旧负向把 GCC 6.4 实现定义固化为标准错误 → 删。 |

- 保留：`neg_functional_hash_const_int_not_constructible.cpp`（N1，cv 整型不启用）；
- 声明面当前行为仍由正测 `tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:TEST(FunctionalCxx14DeclLink, DisabledHashDeclarationSurfaceLockedToGcc64)` 记录并与 GCC 6.4 对拍；若未来实现调整声明面，只需复核该正测，不再有负向阻塞。
- #60 已同步为“GCC 6.4 实现定义；1.1.11 取消负向锁定（N3）”。

### 15.4 N1 依据 / N2 替代写法

- 逐条依据与实测诊断见 `docs/验证/1.1.11/functional.md` §2/§4/§5；N1 21 条、N2 7 条（`bind_nine_args`、`result_of_no_type`、`result_of_t_absent`、`function_allocator_absent`、`nullptr_t_absent`、`function_nine_arguments`、`refwrap_nine_args`）。
- 重点：`result_of_no_type` 为 B 类弱结果类型口径（C++98 无 `decltype`；替代：为可调用体补 `result_type` 或在 C++14 档用 `decltype`/宿主 `std::result_of`）；`invoke_public_alias_absent` 为 C 类公开面边界（GCC 6.4 `std::__invoke` 为内部名；替代 `cxx14::invoke`）；`bind_moveonly_copy` 语义为 [func.bind] move-only binder 不可拷贝（内部类型名 `_Bind`/`_Placeholder` 为实现未指定名，C++98 无 `decltype` 直接表达；语义不依赖具体名字）。

### 15.5 验证

- 删除 6 条后 `tests/negative/functional/` 28 条；`run_negative_tests.py --module functional` g++/clang++ 均 28/28 PASS（日志、命令与输出见 `docs/验证/1.1.11/functional.md` §7/§8）；`check_contract_refs.py --module functional`、`test_purity.py --module functional --gate`、`check_test_includes.py` 结果见同报告。
- 未执行：全量 cmake/ctest、三机 8 配置、GCC 6.4 实机；由 lead 统一执行。
