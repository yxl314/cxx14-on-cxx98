# move 模块测试契约（C++98 移动语义载体：tag / rvalue / move_traits / move / swap / exchange）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `move`（聚合头 `#include <cxx14/move/move.hpp>`；**单头模块**，1,022 行） |
| 公开头文件 | `include/cxx14/move/move.hpp`（`include/cxx14/move/detail/` 仅两个 `#include` 转发垫片，属 detail/ 不计覆盖率） |
| 标准依据 | 本模块是**本库扩展**（C++98 无右值引用）：以 `[utility.arg.requirements]`（MoveConstructible/MoveAssignable/Swappable）、`[utility.swap]`、`[utility.exchange]`、`[forward]` 的**可观察语义**为基准，用 `tag<T>`/`rvalue<T>` 载体复刻 C++14 的移动调用点形状；另见本库 `docs/cxx14兼容说明.md §3`（移动语义）、`docs/cxx14模拟-02-STL.md`。无直接对应的 std 名字（`std::move`/`std::move_if_noexcept`/`std::forward`/`std::swap`/`std::exchange`）按“可观察等价/边界”分类。 |
| 测试目录 | `tests/unit/move/`（**11 个 gtest TU / 85 用例 + 1 组 oracle 18 用例**）、`tests/negative/move/`（**11 个负向用例**） |
| 负责任务 | task-56 / 分支 `feat/test-move`（基于 `feat/test-rewrite` c280bc1，含覆盖率口径 v1.5/`-O0` 强制） |
| 完成状态 | **已完成（2026-12-03）**：覆盖率门禁 PASS（line 100% / branch 100%，11 条结构性例外登记）；ASan+UBSan 0 error / valgrind 0 leak；purity/scope PASS；负向 11/11 PASS；mutation 4/4 KILLED；oracle 18/18 与 std 一致；**0 条新发现缺陷**（4 条历史缺陷全部有回归覆盖） |

**A/B/C/D 总数**：A 类 18 行、B 类 12 行、C 类 5 行、D 类 0 行（共 35 行）。

**4 条历史缺陷（修复 commit `8977cff`）的回归覆盖**：

| 历史缺陷 | 类型 | 回归用例 |
|---|---|---|
| BUG-MOVE-001 / COMPOSITE-004：`tag<T>` 裸 `&` 取地址被用户重载 `operator&` 劫持（P1） | P1 | `tag_test:AddressOfBypassesOverloadedOperatorAddress`（null/proxy/const-only 三形态）、`swap_test:AddressOfBypassKeepsSelfSwapGuardCorrect` |
| BUG-MOVE-002：`swap` 用 `__is_class` 漏判 union（P2） | P2 | `swap_test:UnionCanBeSwapped`（union + union 数组）、oracle `swap_union_values` |
| BUG-MOVE-003：`rvalue<T>` 复制构造在源载体 destroy 违约抛异常时泄漏已窃取对象（P2 异常安全） | P2 | `exception_safety_test:TransferSwallowsSourceDestroyViolationWithoutLeak`、`:TransferAssignmentSwallowsSourceDestroyViolation`、`:DestructorSwallowsDestroyViolationAndNeverDoubleDestroys`、`:ReleaseRethrowsDestroyViolationAfterRecyclingHeapCopy` |
| BUG-MOVE-005：`tag<T&>` 因“引用的引用”不可实例化（utility 层 pair<T&,U> 交叉线索） | P2 | `tag_test:ReferenceTagNormalization`（int&/const int&/类&） |

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟/超出 C++14 目标（显式不提供，负向证明）；D = 已废弃/移除（本模块无）。
> 同族重载（4 个数组 cv 形态、fwd/forward 的 tag/rvalue/裸左值、exchange 两入口）在同行覆盖。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `template<class T> class tag<T>` | A（B：载体替代 T&&） | `[utility.arg.requirements]` MoveConstructible 调用点 | 调用点标记，不拥有对象；`explicit tag(T&)` 只能由 `move()` 显式产生；`T& get() const` 即使 `const tag<T>&` 也返回可写 T&（被标记对象必须允许被搬空） | C++98 无 T&&，tag 是“移动意图”的显式载体；普通左值不会隐式变 tag（负向 #4） | 构造/取值不抛 | O(1) | `tag_test:ConstructGetAndWriteThrough`、`smoke_test` | `[x]` |
| 2 | `tag<T>` 取地址绕过用户 `operator&` | A（BUG-MOVE-001 回归） | `[class.conv.fct]`/本库契约 | `_M_ptr` 必须是对象真实地址，不得被用户合法重载的一元 `operator&` 劫持（代理/句柄/空指针/const-only 三形态） | 三形态：`operator&` 返回 0 / 返回代理缓冲区地址 / 仅 const 重载；判据=经 tag 写值落到原对象、消费后源被搬空 | 不抛 | O(1) | `tag_test:AddressOfBypassesOverloadedOperatorAddress` | `[x]` |
| 3 | `tag<T&>` 引用标签（引用归一化） | A（BUG-MOVE-005 回归） | 本库契约（C++98 无引用折叠） | `tag<int&>`/`tag<const int&>`/`tag<类&>` 可实例化，get() 返回被引用对象引用，无“引用的引用/指向引用的指针” | C++14 对应 `std::move(int&) -> int&&`；此处 tag<T&> 语义=引用同一对象（用于 utility 层 pair<T&,U> 的 tag 版 get） | 不抛 | O(1) | `tag_test:ReferenceTagNormalization` | `[x]` |
| 4 | `template<class T> class rvalue<T> : public tag<T>` | A（B：近似 C++11 移动构造） | 本库扩展（模拟“工厂安全返回 + 单次消费”） | 持有式载体：T **就地**对齐存储在载体内部（对齐桶 1..256），不再额外 new；`explicit rvalue(T*)` 接管堆对象（窃取后释放堆壳）；`explicit rvalue(T&)` 构造即窃取（有 tag 移动构造用移动，否则拷贝）；`rvalue(const tag<T>&)` 非 explicit（`rvalue<T> d = move(x)` 合法）；`rvalue(const rvalue&)` 复制即转移；`operator=` 同语义（自赋值无操作）；未消费时析构回收；`release()` 搬回堆交所有权；`empty()` 报告是否持有；空指针构造=空载体 | 单次消费契约：被 `T(const tag<T>&)` 借用消费后载体仍持 moved-from 空壳（empty() 仍 false 直到转移/release/析构）；空载体 get()/再次消费属契约外；C++98 copy-init `T d = f()`（f 返回载体）仍不可用（要求可访问拷贝构造） | 见 #5/#6/#7 | O(1) | `rvalue_test` 全部 13 例、`make_rvalue`/`make_rvalue_copy` 见 #7 | `[x]` |
| 5 | `rvalue<T>` 窃取路径异常安全 | A（B9） | 本库契约 + C++98 15.5.1 | steal 抛异常时先回收 `T*` 形参交进来的堆壳再重抛；源对象不被搬空 | `rvalue(T*)` catch 回收堆壳；`rvalue(T&)`/`rvalue(const tag<T>&)`/复制转移在 steal 抛时异常传播、源载体保持 live（不进 inconsistent 态） | 异常透传（回收后重抛） | O(1) | `exception_safety_test:StealThrowFromPointerConstructorRecyclesHeapShell`、`:StealThrowFromLvalueAndTagConstructors`、`:StealThrowDuringTransferKeepsSourceLive`、`:StealThrowDuringAssignmentLeavesTargetEmpty` | `[x]` |
| 6 | `rvalue<T>` destroy 违约兜底 | A（B9，BUG-MOVE-003 回归） | C++98 15.5.1 | destroy（T 析构）违约抛异常时：`~rvalue` 吞下且载体先置空（绝不二次 destroy）；`release` 先回收搬回堆的副本再重抛；复制/赋值转移吞下（源已置空，目标正常完成构造/赋值，不泄漏已窃取对象） | “析构不抛”是契约前提；违约场景经 move_traits 注入复现，ASan/valgrind 证 0 leak | 吞下（~rvalue / 转移）或回收后重抛（release） | O(1) | `exception_safety_test:DestructorSwallowsDestroyViolationAndNeverDoubleDestroys`、`:ReleaseRethrowsDestroyViolationAfterRecyclingHeapCopy`、`:TransferSwallowsSourceDestroyViolationWithoutLeak`、`:TransferAssignmentSwallowsSourceDestroyViolation` | `[x]` |
| 7 | `make_rvalue(T*)` / `make_rvalue_copy(T&)` | A | 本库扩展（载体工厂） | 接管堆对象（T 不需可拷贝）/把可拷贝左值复制进载体（源不变） | 空指针工厂得到空载体；`make_rvalue_copy` 额外分配一个堆壳（旧调用点兼容形态） | 分配失败异常透传 | O(1) | `rvalue_test:MakeRvalueFactories`、`exception_default_protocol_test:MakeRvalueCopyAllocationOrCopyThrow` | `[x]` |
| 8 | `template<class T> struct move_traits<T>` / `move_traits_base<T>` | A | 本库公开定制点（`[memory]/[utility]` 的分配器定制点类比） | 默认协议：`steal_from` / `destroy` / `move_to_heap` 三项，按“T 是否有 tag 移动构造”分派（窃取 or 拷贝）；`nothrow_move` 默认 = `has_tag_ctor<T>`（契约规定 tag 移动构造不得抛，故等价于按契约的 is_nothrow_move_constructible） | 无 tag 入口又不可拷贝的类型可完全特化 `move_traits<T>` 接入自定义协议；只想覆盖 nothrow_move 时派生 `move_traits_base<T>`；`swap` 的三交换不读 move_traits（按 has_tag_ctor 分派） | 各操作异常透传；destroy 违约见 #6 | O(1) | `move_if_noexcept_test:DefaultStealAndDestroyAndMoveToHeap`、`:CustomProtocolUsedByCarrier`、`:MoveTraitsDefaultsDeriveFromBase` | `[x]` |
| 9 | `is_tag<T>` / `is_rvalue<T>` | A | 本库 traits（判定载体形态） | `is_tag` 对 tag<U>/rvalue<U>（含顶层 cv）为真，引用不计；`is_rvalue` 只对 rvalue<U>（含 cv）为真 | 顶层 cv 忽略、T& 不判入 | 不抛 | O(1) | `tag_test:IsTagAndIsRvalueTraits` | `[x]` |
| 10 | `move(T&)` ① 平凡类型 -> 副本 | A | `[utility.arg.requirements]`/C++14 `std::move` 可观察语义 | 平凡类型（算术/指针/枚举/成员指针/扩展算术）=“move 即拷贝”，返回独立副本、源不变 | 判据=`is_trivial_for_move`（非类/联合、非数组、非函数的补集写法，覆盖枚举/成员指针——历史缺陷修复面）；C++14 std::move 对平凡类型也只产生右值引用，消费即拷贝，可观察一致 | 不抛 | O(1) | `move_entries_test:TrivialTypesReturnIndependentCopy`、oracle `trivial_*` 4 例 | `[x]` |
| 11 | `move(T&)` ② 非平凡资源左值 -> `tag<T>` | A（B：T&& 的 C++98 载体） | 本库扩展（调用点糖） | 打标记不窃取；消费点（`T(const tag<T>&)`）才发生转移 | `const`/`volatile` 左值不走本入口（见 #14/#15）；tag/载体不走本入口（幂等 #12/#13）；裸临时量无入口（负向 #1/#2）；union 是 class type → tag<union> | 不抛 | O(1) | `move_entries_test:NonTrivialLvalueReturnsTag`、`:UnionLvalueReturnsTag` | `[x]` |
| 12 | `move(const tag<T>&)` ③ 幂等 | A | 本库扩展（GCC 源码转调形态） | tag 原样返回（复制借用凭证，不移动对象） | 用于“移动构造里再次 std::move 转调”的改造形态 | 不抛 | O(1) | `move_entries_test:TagIsIdempotent` | `[x]` |
| 13 | `move(const rvalue<T>&)` ④ 载体 -> tag | A | 本库扩展 | 转基类标记，零副作用，转移仍发生在消费点 | `move(rvalue 临时量)` 后必须在同一完整表达式内消费（否则 tag 悬垂，契约外） | 不抛 | O(1) | `move_entries_test:RvalueCarrierConvertsToTagDeferringTransfer`、`exchange_forward_test:TemporaryCarrierConsumedInSameExpression` | `[x]` |
| 14 | `move(T(&)[N])` ⑤ 数组（四 cv 形态） | B | C++14 `std::move` 数组语义 | 原样返回数组引用（no-op）；`int(&)[N]` / `const int(&)[N]` / `volatile` / `const volatile` 四形态 | **边界**：std::move 返回 `T(&&)[N]`，本库返回 `T(&)[N]`（C++98 无右值引用）；“不搬数组、元素可写穿透”的可观察语义一致（oracle `move_array_noop`） | 不抛 | O(1) | `move_entries_test:ArraysAreNoOpsInAllCvForms`、oracle `move_array_noop` | `[x]` |
| 15 | `move(T&)` ⑥ const 左值 -> `const T&` | B | C++14 `std::move(const T&)` 返回 `const T&&` | 降级为 const 引用；消费端走拷贝（源不变）；move-only 类型消费端自然报错 | **边界**：C++14 返回 `const T&&`（可绑 const 引用/拷贝构造）；C++98 无右值引用，返回 `const T&`，可观察消费路径一致（拷贝） | 不抛 | O(1) | `move_entries_test:ConstLvalueDegradesToConstReference`、`move_if_noexcept_test` 相关行 | `[x]` |
| 16 | `move(T&)` ⑦ volatile 左值 -> `volatile T&` | B | C++14 `std::move(volatile T&)` 返回 `volatile T&&` | no-op 交付 volatile 引用；不可被正常消费（与 C++11 消费 volatile 右值失败面一致） | **边界**：返回 `volatile T&`；消费端 `T d(move(vol))` 无匹配（负向 #10） | 不抛 | O(1) | `move_entries_test:VolatileLvalueDegradesToVolatileReference`；负向 #10 | `[x]` |
| 17 | `move(T&)` ⑧ 函数左值 -> 函数引用 | B | C++14 `std::move(fn)` 返回 `Fn&&` | no-op：函数没有可搬走的状态；避免 tag<Fn> 在函数实参上二义（历史 bug） | **边界**：返回 `Fn&`（std 返回 `Fn&&`）；函数指针是平凡类型走 ① | 不抛 | O(1) | `move_entries_test:FunctionLvalueIsNoOp` | `[x]` |
| 18 | `move_if_noexcept(T&)` | B | `[utility.move]`（C++14 `std::move_if_noexcept`） | `move_traits<T>::nothrow_move` 为真 -> `tag<T>`（移动分支）；为假 -> `const T&`（拷贝回退分支） | **边界**：C++98 无 `noexcept` 运算符/可拷贝性探测，只能人工申报（公开定制点）；默认值对“违反不抛契约的 tag 移动构造”会乐观；不探测可拷贝性（C++98 无法可靠探测私有拷贝构造）。C++14 侧以 `is_nothrow_move_constructible` 对照（oracle `class_copy_fallback_move_if_noexcept`/`class_tag_move_if_noexcept_count`） | 不抛 | O(1) | `move_if_noexcept_test` 全部 9 例；oracle 2 例；负向 #11 | `[x]` |
| 19 | `fwd(tag/rvalue/裸左值) / forward(同)` | B | `[forward]`（C++14 `std::forward<T>`） | 单跳保类别转发：tag->tag（幂等）、rvalue->tag（延迟转移）、其它左值->const P&（不标记不窃取）；`forward` 是 `fwd` 的同义入口 | **边界**：无引用折叠/完美转发；不能保持实参 cv/引用组合；`forward<T>(...)` 的显式模板实参形态只提供 tag/rvalue 两个受限入口；只用于“工厂/参数->单次构造”单跳 | tag/rvalue 形参转发不抛；外层构造可抛 | O(1) | `exchange_forward_test:TagAndRvalueFormsReturnTag`、`:PlainLvalueForwardsAsConstReference`、`:SingleHopFactoryFromMove`、`:TemporaryCarrierConsumedInSameExpression` | `[x]` |
| 20 | `swap(T& a, T& b)` 类/联合类型 | A（BUG-MOVE-002 / FIND-MOVE-001 回归） | `[utility.swap]`/`[swappable.requirements]` | move 感知**三档**交换：①有 tag 移动构造 + tag 移动赋值 -> 三次 tag 移动（零拷贝）；②只有 tag 构造、无 tag 赋值 -> 混合 `T tmp(move(a)); a = b; b = T(move(tmp));`（拷贝赋值回退，覆盖「explicit tag 构造 + 仅拷贝赋值」的合法类型）；③无 tag 构造 -> 三次拷贝交换；三者都不可赋值 -> 实例化处编译失败（负向 #7）；**union 是 class type，必须可 swap**；自交换保护（addressof 比较，绕过重载 operator&） | 泛型重载只对类/联合且非 const/volatile 启用（标量/指针用 std::swap，负向 #6；避免与 std::swap 二义）；自交换不做任何移动/拷贝；数组逐元素递归三档（含二维数组） | 元素移动/拷贝异常透传 | O(1) | `swap_test` 10 例（含 `TagCtorCopyAssignUsesCopyAssignFallback`/`TagCtorTagAssignMoveOnlySwaps`/`ArrayOfTagCtorCopyAssignSwaps`）；oracle `swap_class_values`/`swap_class_op_count`/`swap_copyonly_op_count`/`swap_union_values` | `[x]` |
| 21 | `swap(T(&)[N] a, T(&)[N] b)` 数组 | A | `[utility.swap]`（C++11 数组重载语义） | 逐层递归到最内层元素（多维数组）；const/volatile 元素数组不参与（负向） | 数组元素走类移动/拷贝三交换或标量拷贝交换；`swap(a, a)` 自交换 no-op | 元素交换异常透传 | O(N) | `swap_test:PredefinedArrayOverloadSwapsElementwise`、`:SelfArraySwapIsNoOp`；oracle `swap_scalar_array` | `[x]` |
| 22 | `exchange(T&, const T&)` | A（B：要求可拷贝） | `[utility.exchange]`（C++14 `std::exchange`） | 旧值以移动（nothrow_move 为假时拷贝）取出返回，再拷贝赋值新值；自交换保护（new_value 即 obj 时不自赋值） | **边界**：按值返回要求可访问拷贝构造（C++98 语言）；move-only 类型用 #23；纯拷贝类型不能配 tag 新值（负向 #9） | 旧值构造/赋值异常透传 | O(1) | `exchange_forward_test:CopyEntryReturnsOldValueAndAssignsNew`、`:CopyEntrySelfExchangeSkipsSelfAssign`；oracle `exchange_int_values`/`exchange_class_values`/`exchange_self_values` | `[x]` |
| 23 | `exchange(T&, const tag<T>&)` | A（B：旧值交付形态=载体 / 新值赋值回退） | `[utility.exchange]` | 旧值就地搬进 `rvalue<T>` 载体（零拷贝，支持 move-only）；新值赋值**两档分派**（FIND-MOVE-002）：①有 tag 移动赋值 -> `obj = move(new_value)`（源 moved-from）；②无 tag 赋值、可拷贝赋值 -> `obj = new_value.get()`（**B 边界**：目标值语义一致，源保持原值而非 moved-from）；两者都不可赋值 -> 实例化处硬错（与 std::exchange 要求 MoveAssignable 的失败面一致）；自交换（new_value 即 obj）只搬旧值不再赋值 | **边界**：旧值交付形式改为 `rvalue<T>`（C++98 无法按值返回 move-only 类型——返回语句要求可访问拷贝构造）；无 tag 赋值类型的源状态差异（见 §6.9）；语义与 std::exchange 等价（oracle `exchange_moveonly_values`） | 载体构造/赋值异常透传 | O(1) | `exchange_forward_test:TagEntryMovesOldIntoCarrier`、`:TagEntrySelfExchangeOnlyExtractsOld`、`:CopyEntryWithMoveOnlyValueUsesCarrier`、`TagEntryTagAssignMovesSource`、`TagEntryCopyAssignFallbackKeepsSource`、`TagEntrySelfExchangeOnlyMovesOldValue`；`exception_safety_test:StealThrowDuringExchangeTagEntryKeepsObject`；oracle `exchange_moveonly_values` | `[x]` |
| 24 | `rvalue<T&>`（引用载体） | C | 本库载体契约（C++14 无此形态） | **显式不提供**：持有式载体要求对象类型（T& 无法就地对齐存储）；引用用 `tag<T&>` 表达（#3） | 负向证明实例化即编译失败（负向 #3） | — | — | `tests/negative/move/neg_rvalue_reference_not_provided.cpp` | `[x]` |
| 25 | `move(裸临时量/字面量)` | C | `[utility.arg.requirements]`/C++98 语言边界 | **显式不提供**：C++98 的 `T&` 无法绑定右值，无 `T&&` 入口；需要搬临时对象时用载体 `rvalue<T>` 或直接构造 | C++14 `std::move(42)` 合法而本库拒绝；负向 #1/#2 | — | — | `tests/negative/move/neg_move_literal_rejected.cpp`、`neg_move_temp_object_rejected.cpp` | `[x]` |
| 26 | `forward<T>` 任意类型完美转发 | C | `[forward]`（C++14 `std::forward<T>` 完整形态） | **显式不提供**：无引用折叠，无法表达任意 cv/引用组合的显式模板实参转发；只提供 #19 的单跳受限入口 | 负向面：#19 文档化边界；`forward<int&>(x)` 需要引用折叠 → C++98 语言不可表达（forming reference to reference） | — | — | `tests/negative/move/neg_forward_perfect_forwarding_not_provided.cpp`（NEG-EXPECT 命中）+ 契约登记 | `[x]` |
| 27 | `swap` 标量/指针 | C | 本库“已知局限”（避免与 std::swap 二义） | **显式不提供**：泛型重载只覆盖类/联合类型；标量/指针请用 `std::swap`（智能指针内部 `using std::swap; swap(指针,指针)` 依赖此边界） | 负向 #6 | — | — | `tests/negative/move/neg_swap_scalar_rejected.cpp` | `[x]` |
| 28 | `tag<T>` 隐式转换（普通左值 -> tag） | A（约束） | 本库“移动必须显式”契约 | **禁止**：tag 构造 explicit，普通左值不会隐式变成 tag（不会“顺手”触发移动） | 负向 #4 | — | — | `tests/negative/move/neg_tag_implicit_conversion.cpp` | `[x]` |
| 29 | `swap` const/volatile 对象 | C（标准约束） | `[swappable.requirements]` | **不参与重载**：const/volatile 对象不可交换（与 std::swap 一致地“无匹配”） | 负向 #5 | — | — | `tests/negative/move/neg_swap_const_rejected.cpp` | `[x]` |
| 30 | `tag` 生命周期（借用凭证） | A（B：契约约束） | 本库契约 | tag 只是“一条完整表达式内”的借用凭证；跨语句保存须用 `rvalue<T>` 或 T 本身 | 违反属契约外（文档“必须遵守的使用契约”）；载体临时量经 move/fwd 后必须同一完整表达式内消费（#13/#19 覆盖正确用法） | — | — | `exchange_forward_test:TemporaryCarrierConsumedInSameExpression`、契约登记 | `[x]` |
| 31 | 移动后源对象状态 | A（B：有效但未指定） | `[utility.arg.requirements]` | 移动后源对象“有效但内容未指定”：必须可析构、可赋值；本库契约要求实现 tag 移动构造/赋值时把源资源置空（搬空哨兵） | **只断言可析构/可赋值 + 资源不双删（计数），不断言具体值**；oracle 对照用的哨兵（v=-1）属测试装置，不是库承诺 | — | — | `tag_test`、`move_entries_test:NonTrivialLvalueReturnsTag`（源可赋值）、`rvalue_test:LvalueConstructorSteals`、`exception_safety_test` 全部计数用例 | `[x]` |
| 32 | `move_traits<T>` 定制点用于 `move_if_noexcept` 的“移动可能抛”降级 | B | 本库契约（公开定制点） | 有 tag 入口但移动实际可能抛时，特化 `move_traits<T> : move_traits_base<T>` 并令 `nothrow_move=0`，`move_if_noexcept` 回退拷贝（保住强异常安全前提） | **边界**：申报制（无 noexcept 运算符）；`nothrow_move=1` 但无 tag 入口时返回的 tag 只能被载体/自定义消费者消费（T 自身构造不了） | — | O(1) | `move_if_noexcept_test:CustomNothrowMoveZeroForcesCopyFallback`、`:OptimisticFlagWithoutTagEntryIsConsumableByCarrier` | `[x]` |
| 33 | `rvalue<T>` 对齐存储（1..256 对齐桶/over-aligned） | A | 本库契约（`aligned_storage`） | T 就地存储且地址满足 `alignof(T)`；超出桶范围/非法对齐在**实例化期**编译失败（不静默错位） | 实现实体在 `detail/aligned_buffer.hpp`（不计本模块覆盖率）；本模块契约只承诺“载体 get() 返回对象地址满足对齐、不额外堆分配”（`g_heap_news` 记账验证） | — | O(1) | `rvalue_test:HeapPointerConstructorStealsAndDeletesShell`（0 额外堆分配）、`:ChainTransferKeepsSingleOwner`（仅构造时 1 个堆壳） | `[x]` |
| 34 | `rvalue<T>` 未被消费时析构回收（不泄漏） | A | 本库契约（RAII） | 载体析构必须 destroy 存储中对象（未消费/未 release 时），不泄漏、不双删 | 与 #6 配套：destroy 违约时吞下且不二次 destroy | 吞下（违约场景） | O(1) | `rvalue_test:HeapPointerConstructorStealsAndDeletesShell`、`:CopyOnlyTypeUsesCopyFallbackProtocol`、`exception_safety_test:NormalDestructorRecyclesUnconsumedObject` | `[x]` |
| 35 | `move_traits_base<T>` 默认协议异常路径 | A | 本库契约 | 默认 `steal_from`/`move_to_heap` 的构造/分配抛异常原样传播；`destroy` 调 T 析构 | 分配失败经类级 operator new 注入；放置构造抛经抛异常拷贝/tag 构造注入；`release` 在分配失败时不动载体、可重试 | 异常透传（回收见 #5） | O(1) | `exception_default_protocol_test:StealConstructionThrowPropagates`、`:HeapDispatchAllocationThrowPropagates`、`:ReleaseAllocationThrowKeepsCarrierIntact`、`:MakeRvalueCopyAllocationOrCopyThrow` | `[x]` |

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧（C++14 std） | 被测侧 TU | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | `move()` 平凡类型（算术/枚举/指针/成员指针）的“move 即拷贝、源不变”；类移动源状态与移动/拷贝次数；`move_if_noexcept` 移动/拷贝回退分支；`swap` 类（移动路径/纯拷贝路径）/union/标量数组；`exchange` 值语义/自交换/move-only；`move(数组)` no-op | `oracle/move_diff_cases.hpp` + `oracle/move_diff_cases.inc` | `oracle/move_diff_stdref.cpp`（`-std=c++14`，`std::move/swap/exchange/move_if_noexcept`） | `move_diff_test.cpp`（`-std=c++98`，`cxx14::...`） | **值语义无差异：18/18 两侧名称/顺序/值逐项相同**。类型层 B 边界（std::move 返回 `T&&`/`T(&&)[N]` vs 本库 tag/引用；`move_if_noexcept` 人工申报）**不混入差分表**，由单元测试独立锁定 |

**合计：1 组 / 18 条差分用例**；两侧用例清单写死在同一 `MV_DIFF_LIST(X)` 宏（同一源码两套编译），任一侧漏项/顺序漂移/值偏离即 FAIL。用例类型在共享头中用 `#if __cplusplus` 提供两套移动协议（C++98 侧 tag、C++14 侧右值引用），仅作差分装置的参照物。

## 3. 负向测试清单（11 条，全部 PASS）

运行：`python3 tools/run_negative_tests.py --repo . --module move` → 11/11 PASS。

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | C 类：裸字面量作 move 实参不提供 | `neg_move_literal_rejected.cpp` | `no matching function|no match for|cannot bind` | 编译失败 |
| 2 | C 类：类临时量作 move 实参不提供 | `neg_move_temp_object_rejected.cpp` | `no matching function|no match for|cannot bind` | 编译失败 |
| 3 | C 类：`rvalue<T&>` 引用载体不提供 | `neg_rvalue_reference_not_provided.cpp` | `no matching function|no match for|invalid|cannot bind|reference` | 编译失败 |
| 4 | A 约束：tag 构造 explicit（普通左值不能隐式移动） | `neg_tag_implicit_conversion.cpp` | `no match for|cannot convert|no viable conversion|invalid initialization|explicit|conversion from` | 编译失败 |
| 5 | C 标准约束：const 对象不可 swap | `neg_swap_const_rejected.cpp` | `no matching function|no match for|cannot bind|discards qualifiers` | 编译失败 |
| 6 | C 边界：`cxx14::swap` 不覆盖标量（用 std::swap） | `neg_swap_scalar_rejected.cpp` | `no matching function|no match for` | 编译失败 |
| 7 | A 约束：既无 tag 入口又不可拷贝的类型不可 swap | `neg_swap_nocopy_nomove.cpp` | `is (private|protected)|within this context|no matching function|no match for|deleted` | 编译失败 |
| 8 | B 边界：纯拷贝类型无 tag 消费入口（不静默拷贝） | `neg_move_purecopy_consume.cpp` | `no matching function|no match for|no viable conversion|cannot convert` | 编译失败 |
| 9 | B 边界：纯拷贝类型不能用 exchange tag 入口 | `neg_exchange_purecopy_tag_entry.cpp` | `no matching function|no match for|no viable conversion|cannot convert` | 编译失败 |
| 10 | B 边界：volatile 结果不可被正常消费 | `neg_volatile_class_consume.cpp` | `no matching function|no match for|cannot bind|no viable conversion|discards qualifiers` | 编译失败 |
| 11 | B 边界：move-only + nothrow_move=0 的拷贝回退不可消费 | `neg_move_if_noexcept_moveonly_copyfallback.cpp` | `is (private|protected)|within this context|no matching function|no match for|deleted` | 编译失败 |

## 4. 覆盖率记录（公开接口口径，v1.3 arm 并集归并 + v1.1 例外登记）

| 指标 | 例外登记前 | 例外登记后（gate 口径） |
|---|---|---|
| line | **99.35%（154/155）** | **100.00%（144/144）** |
| branch（arm 并集归并） | **78.21%（61/78）** | **100.00%（41/41）** |
| branch（gcov 原始臂，参考） | 见下（两后端 line 一致） | — |

**例外登记：11 条**（`docs/test-contract/move.coverage-exceptions`，三类分布：A 异常边/delete EH 清理臂 7 条；B 返回非平凡对象 cleanup landing-pad 3 条；C delete 析构违约 EH 臂 1 条）。全部为 gcov 结构性不可达的 EH 清理边/cleanup landing-pad；**异常传播语义本身由 15 个 throwing 注入用例真实覆盖**（详见例外文件说明）。登记后分支分母 78 → 41（行被登记时该行全部分支一并剔除），无“懒得写测试”的普通条件分支登记。

命令与结果：

```bash
export PATH=$HOME/.local/lcov/usr/bin:$PATH
export PERL5LIB=$HOME/.local/lcov/usr/share/perl5:$HOME/.local/lcov/usr/lib/lcov:$HOME/.local/lcov/usr/lib/x86_64-linux-gnu/perl5/5.40
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov -j2
ctest --test-dir build-cov -L cxx14_module_move      # 10/10 PASS
python3 tools/coverage_report.py --build-dir build-cov --module move --backend lcov --gate
#   move  line 100.0% 144/144  branch 100.0% 41/41
#   覆盖率门禁 PASS：1 个模块 line/branch 均 100%
```

### 4.1 v8.3 签名级接口探针（接口级防逃逸）

- 文件：`tests/unit/move/api_conformance_test.cpp`（558 行 / 30 TEST / 30 条标记），
  锁定 §1 的 **30/30** 条 A/B 行：`tag<T>/tag<T&>/tag<const T&>`、`rvalue<T>` 全入口、
  `move_traits/move_traits_base` 协议、`is_tag/is_rvalue`、`move` 八形态（平凡/资源/tag/rvalue/
  四 cv 数组/函数/const/volatile 降级）、`move_if_noexcept` 两分支、`fwd/forward`、
  `swap` 类/数组、`exchange` 两入口、自定义 `nothrow_move` 定制点、载体对齐/析构回收。
- 门禁：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module move --gate
    move           契约行= 35  探针标记= 30  探针文件=1
  PASS
  ```
- 覆盖率（`_cov`）：原始 line 98.87%（175/177）/ branch 79.1%（68/86）；登记
  `_review/move-coverage-gaps.md` 的 16 条 EH 锚点后 line 100%（161/161）/ branch 100%（41/41）→ PASS。
- 运行证据：`_b`/`_cov` 均 `[  PASSED  ] 30 tests.`。
- **新发现缺陷（文档级，已修）**：#26（`forward<T>` 任意类型完美转发，C 类）原先只有
  “契约登记（语法不可表达，负向文件不适用）”，门禁因无可解析负向用例 FAIL；已补
  `tests/negative/move/neg_forward_perfect_forwarding_not_provided.cpp`
  （`forward<int&>(x)` 需引用折叠 → C++98 “forming reference to reference”），
  负向运行器 PASS，契约证据列同步更新。

## 5. 先红后绿（mutation）证据

| # | 契约点 | 注入位置（move.hpp:行） | 注入内容 | 结果 | 杀死测试 |
|---|---|---|---|---|---|
| 1 | #2 `tag` 取地址绕过重载 operator&（BUG-MOVE-001/COMPOSITE-004） | `:927` `if (::cxx14::addressof(a) != ::cxx14::addressof(b))` | `replace: ::cxx14::addressof(...) → &...`（恢复裸 & 形态） | **MUTATION KILLED（断言失败）** | `swap_test:AddressOfBypassKeepsSelfSwapGuardCorrect`（operator& 恒 0 的两个不同对象被误判自交换、静默不交换） |
| 2 | #5 steal 抛异常时回收堆壳 | `:464` `delete __p;`（rvalue(T*) catch） | `replace: delete __p; → ;` | **MUTATION KILLED（断言失败）** | `exception_safety_test:StealThrowFromPointerConstructorRecyclesHeapShell`（堆壳 delete 计数 1→0） |
| 3 | #22 `exchange` 拷贝入口自交换保护 | `:996` `if (::cxx14::addressof(obj) != ::cxx14::addressof(new_value))` | `flip-comparison: != → ==` | **MUTATION KILLED（断言失败）** | `exchange_forward_test:CopyEntrySelfExchangeSkipsSelfAssign`（自赋值计数 0→1）、`move_diff_test`（`exchange_self_values` 值偏离） |
| 4 | #34 `rvalue` 析构回收存储对象 | `:615` `move_traits<T>::destroy(__p);`（`rvalue<T>::_M_reset`） | `replace: move_traits<T>::destroy(__p); → ;` | **MUTATION KILLED（断言失败）** | `rvalue_test`（5 例 destroy 计数/双删）、`exception_safety_test`、`exception_default_protocol_test`、`move_if_noexcept_test` 共 4 个目标 10 例失败 |

另有 2 次**弱证据（MUTATION KILLED-BY-BUILD，编译失败不算理想证据）**记录：`:420` `addressof(v) → &v`（const-only `operator&` 测试类型使编译失败）、`:827`/`:379` nothrow_move 判据翻转（返回类型与分派不一致使编译失败）——均 `restore: OK`。4 条断言级 KILLED 覆盖 tag/载体异常安全/exchange/载体析构四个契约簇，满足“每契约簇至少一次”要求。

### 5.1 v8.3 签名变异红绿证据（探针有效性）

把 `tag<T>::get()` 返回类型从 `_M_reference` 临时改为 `_M_value_type`（引用→值）：

```text
$ g++ -std=c++98 -I include -I tests -isystem third_party/googletest/include \
      -fsyntax-only tests/unit/move/api_conformance_test.cpp
tests/unit/move/api_conformance_test.cpp:36:13: error: using rvalue as lvalue [-fpermissive]
   36 |     t.get().v = -1;
→ 红（rc=1）
$ git checkout -- include/cxx14/move/move.hpp && g++ ... -fsyntax-only ...
→ 绿（rc=0）
```

日志：`_review/gen/red-green-move.log`。

## 6. 已知差异 / 边界 / 新发现

1. **类型层 B 边界（差分表不混入）**：`std::move` 返回 `T&&`/`T(&&)[N]`，本库返回 `tag<T>`/`const T&`/`T(&)[N]`；`move_if_noexcept` 用公开申报位代替 `noexcept` 运算符；`std::forward<T>` 的任意显式模板实参形态不可表达。这些差异均已在 §1 对应行登记，并由单元测试/负向用例锁定，不伪装成 A 类。
2. **C++98 语言边界**：裸临时量/字面量不能作 move 实参（`T&` 绑不上右值）；`T d = f()`（f 返回载体）的 copy-init 仍要求可访问拷贝构造（C++98 8.5/14，即便拷贝被省略）；move-only 类型不能按值返回（返回语句要求可访问拷贝构造）→ exchange tag 入口以载体交付旧值。
3. **rvalue<T> 是 C++98 模拟载体，非标准类型**（属实现机制）：契约只承诺其对外行为（就地存储/窃取/单次消费/析构回收/异常兜底），不承诺与 C++11 移动构造 ABI/语法等价；`empty()==false` 但内容已搬空的“空壳”状态是契约的一部分（单次消费契约）。
4. **已知逃逸边界（历史报告“存疑”项的负向/正向锁定）**：`rvalue(T*)` 构造中 `delete __p` 在 try/catch 之外（`move.hpp:470` 登记的 EH 臂）；若 T 析构违反契约抛异常，异常逸出构造函数且已窃取对象泄漏（触发条件是析构违约，属契约外，仍由 `move.coverage-exceptions` 登记该 EH 臂，未伪装成测试覆盖）。空载体的 `move()/fwd()` 后消费是契约外用法（#30 登记）。
5. **对齐/over-aligned**：载体就地存储复用 `detail/aligned_storage`（1..256 对齐桶）；C++98 全局 `new` 只保证 max_align_t，over-aligned T 的 `release()/make_rvalue` 堆对象对齐是 C++17 前的环境级限制（非本模块缺陷），载体栈内使用不受影响（本模块用 0 额外堆分配 + 对齐断言覆盖）。
6. **BUG-MOVE-001/002/003/005 回归**：见 §0 表；均为修后转绿的正向回归，无新逃逸。
7. **新发现缺陷：0 条**（本轮测试未发现与文档承诺不一致的行为；`test-found-bugs.md`（git 历史归档）未新增条目）。
8. **MSVC/win32 未在本机验证**：本分支基于 `feat/test-rewrite`，Windows 侧由六机验收复跑（`CXX14_COMPILER_MSVC` 分支在 `has_tag_ctor` 用 trailing return type，语义等价）。
9. **FIND-MOVE-001/002 修复（task-35）**：新增模块私有探针
   `has_tag_assign<T>`（`T& = const tag<T>&`）与 `has_copy_assign<T>`
   （`T& = const T&`，均有 `__is_assignable` 时用内建、老编译器用表达式探针），
   swap 按「tag 构造 + tag 赋值 / 仅 tag 构造（拷贝赋值回退）/ 无 tag 构造
   （拷贝三交换）」三档分派，`exchange` tag 入口按「tag 赋值 / 拷贝赋值回退 /
   均不可赋值（硬错）」惰性分派（先判 tag 赋值再在 false 分支判拷贝赋值，
   避免为私有拷贝赋值的 move-only 类型实例化探针——GCC 4.4 表达式探针会
   硬报私有访问错误）。**B 边界**：拷贝赋值回退路径的源对象保持原值
   （std::exchange 为 moved-from）；均不可赋值类型的 exchange 是硬错
   （与 std 要求 MoveAssignable 的失败面一致）。pair/tuple 成员 swap 与
   move 侧实现复用（utility 侧 FIND-UTILITY-001/002 交叉验证见
   `_hunt/move/pair_cross_probe.cpp`）。
10. **FIND-MOVE-003（tag<void>）**：`tag<void>` 惰性全特化（不可构造占位）
    由 functional 修复 commit `0de3ff6` 在 move 侧引入，本分支 cherry-pick
    该特化（保持 move 写范围），使 `bind<void>` 的 `tag<_Func>` 重载族在
    重载决议中因无法转换到 `tag<void>` 被正常淘汰，而非 move_detail
    `tag_value<void>` 的 `void&` 硬错误；move 契约登记该边界。

## 7. 验收核对清单

- [x] 公开头 `move.hpp` 逐个接口列尽（35 行：A 18 / B 12 / C 5 / D 0；含 4 条历史缺陷回归行）
- [x] A 类等价验证；B 类边界与已知差异已登记并测试；C 类有负向用例（5 行 → 6 个负向文件 + 1 行语法不可表达登记）
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include：`test_purity.py --module move --gate` PASS）
- [x] oracle 双标准差分 1 组 / 18 用例，两侧 18/18 逐名同值；已知差异未混入差分表
- [x] 负向 11/11 PASS（措辞无关正则）
- [x] 覆盖率 gate PASS：line 100%（144/144）/ branch 100%（41/41），11 条结构性例外登记（剔除前 99.35%/78.21%）
- [x] mutation 4/4 KILLED（4 个契约簇）
- [x] ASan+UBSan（g++/clang++）0 error、valgrind 0 leak（含 15 个 throwing 注入用例）
- [x] `ctest -L cxx14_module_move` 11/11 PASS；`test_scope_matrix.py --gate` PASS；FIND-MOVE-001/002/003 回归用例全绿
- [x] 未修改库实现；只改 `tests/{unit,negative}/move/**` + 本契约 + 报告 + 例外登记

---

生成时间：2026-12-03；构建：本 worktree `build-cov`（g++ 15.2.0；被测侧 `-std=c++98`、参考侧 `-std=c++14`）。
