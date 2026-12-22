# move 模块测试契约（C++98 移动语义载体：tag / rvalue / move_traits / move / swap / exchange）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `move`（聚合头 `#include <cxx14/move/move.hpp>`；**单头模块**，1,342 行） |
| 公开头文件 | `include/cxx14/move/move.hpp`（1342 行）；共 **1** 个公开头（排除 `detail/`；合计 1342 行） |
| 标准依据 | 本模块是**本库扩展**（C++98 无右值引用）：以 `[utility.arg.requirements]`（MoveConstructible/MoveAssignable/Swappable）、`[utility.swap]`、`[utility.exchange]`、`[forward]` 的**可观察语义**为基准，用 `tag<T>`/`rvalue<T>` 载体复刻 C++14 的移动调用点形状；另见本库 `docs/cxx14兼容说明.md §3`（移动语义）、`docs/API分析/14-move.md`。无直接对应的 std 名字（`std::move`/`std::move_if_noexcept`/`std::forward`/`std::swap`/`std::exchange`）按“可观察等价/边界”分类。 |
| 测试目录 | `tests/unit/move/`（12 个测试 TU + 1 个辅助 TU `rvalue_test_allocation.cpp` / 113 个 TEST）；`tests/cxx14/move/`（5 个 TU / 18 个 TEST）；`tests/negative/move/`（15 条负向用例）；跨模块断言见 `tests/integration/`（1 个 TU / 2 个 TEST） |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（task-108）+ 1.1.7 virtual/override/final 属性审查（task-178，同步 cxx14 5 TU / 18 TEST、负向 15 条、§11）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6/1.1.7 复核报告见 `docs/验证/1.1.6/move.md`、`docs/验证/1.1.7/move.md` |
| 完成状态 | **本轮测试重写交付 + 1.0.5 B 复核 + 1.1.6 属性族复核（task-108）+ 1.1.7 属性审查（task-178，P0=0、库文件 0 改动）**：契约 35 行（A 20 / B 10 / C 5 / D 0；1.0.5 复核 #11/#22/#23 由「A（B）」明确为 B——语义等价、载体/交付形态边界）；`tests/unit/move/` 12 个测试 TU + 1 个辅助 TU / 113 TEST；`tests/cxx14/move/` 5 个 TU / 18 TEST；负向 15 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module move`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module move --gate` 输出为准 |

**A/B/C/D 计数**：A 类 20 行、B 类 10 行、C 类 5 行、D 类 0 行（共 35 行）。

**1.0.5 B 复核（meta-extensions B 组，12 行 diff）**：逐边界组复现结论见
`docs/API分析/api-surface/b-actions/meta-extensions.md` §4。12 行 B 全部为 C++98
无右值引用/无 noexcept 的语言边界，**不可升级 A**：`move(T&)` 返回 `tag<T>`（#11）、
数组/const/volatile/函数左值返回左值引用而非 `T&&`（#14–#17）、`move_if_noexcept`
以公开 `move_traits<T>::nothrow_move` 申报制代替 `noexcept` 探测（#18）、`forward`
单跳受限（#19）、`exchange` 两入口（#22/#23）旧值交付/回退形态。边界由
`unit/move/*` 与负向 `tests/negative/move/` 锁定；1.0.5 独立探针复现见
`docs/API分析/api-surface/b-actions/meta-extensions.md` §6。

**1.0.8 B 收口（meta-extensions B 组，move 12 行）**：逐行处置见
`docs/API分析/api-surface/b-review/meta-extensions.md` §2/§3。12 行
**保留 B 12 + fix 0 + upgrade 0**。复核证据：
（a）C++98 档 `b-actions/probes/p_move_boundaries.cpp` 与 1.0.5 记录逐行一致
（`move(非平凡左值)` 源未被搬、数组/cv/函数左值引用形态、`exchange` copy/tag
两入口、`move_if_noexcept` 申报分支）；
（b）与 `std::exchange`/`std::swap` 的可观察语义对拍（同实参：旧值返回、
新值落位、自交换 no-op、数组逐元素、copy-only 类型回退）：结果/对象状态 0 差异
（副本计数差异属交付形态边界，非语义差异）；
（c）12 行边界仍全部存在：无 `T&&`/无 `noexcept` 运算符/无引用折叠，
**无可升级 A 项**。

**4 条历史缺陷（修复 commit `8977cff`）的回归覆盖**：

| 历史缺陷 | 类型 | 回归用例 |
|---|---|---|
| BUG-MOVE-001 / COMPOSITE-004：`tag<T>` 裸 `&` 取地址被用户重载 `operator&` 劫持（P1） | P1 | `tag_test:AddressOfBypassesOverloadedOperatorAddress`（null/proxy/const-only 三形态）、`swap_test:AddressOfBypassKeepsSelfSwapGuardCorrect` |
| BUG-MOVE-002：`swap` 用 `__is_class` 漏判 union（P2） | P2 | `swap_test:UnionCanBeSwapped`（union + union 数组） |
| BUG-MOVE-003：`rvalue<T>` 复制构造在源载体 destroy 违约抛异常时泄漏已窃取对象（P2 异常安全） | P2 | `exception_safety_test:TransferSwallowsSourceDestroyViolationWithoutLeak`、`:TransferAssignmentSwallowsSourceDestroyViolation`、`:DestructorSwallowsDestroyViolationAndNeverDoubleDestroys`、`:ReleaseRethrowsDestroyViolationAfterRecyclingHeapCopy` |
| BUG-MOVE-005：`tag<T&>` 因“引用的引用”不可实例化（utility 层 pair<T&,U> 交叉线索） | P2 | `tag_test:ReferenceTagNormalization`（int&/const int&/类&） |

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟/超出 C++14 目标（显式不提供，负向证明）；D = 已废弃/移除（本模块无）。
> 同族重载（4 个数组 cv 形态、fwd/forward 的 tag/rvalue/裸左值、exchange 两入口）在同行覆盖。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `template<class T> class tag<T>` | A（B：载体替代 T&&） | `[utility.arg.requirements]` MoveConstructible 调用点 | 调用点标记，不拥有对象；`explicit tag(T&)` 只能由 `move()` 显式产生；`T& get() const` 即使 `const tag<T>&` 也返回可写 T&（被标记对象必须允许被搬空） | C++98 无 T&&，tag 是“移动意图”的显式载体；普通左值不会隐式变 tag（负向 #4） | 构造/取值不抛 | O(1) | `unit/move/tag_test.cpp:TEST(MoveTag, ConstructGetAndWriteThrough)`；`unit/move/tag_test.cpp:TEST(MoveTag, MarkingDoesNotOwnOrTransfer)` | `[x]` |
| 2 | `tag<T>` 取地址绕过用户 `operator&` | A（BUG-MOVE-001 回归） | `[class.conv.fct]`/本库契约 | `_M_ptr` 必须是对象真实地址，不得被用户合法重载的一元 `operator&` 劫持（代理/句柄/空指针/const-only 三形态） | 三形态：`operator&` 返回 0 / 返回代理缓冲区地址 / 仅 const 重载；判据=经 tag 写值落到原对象、消费后源被搬空 | 不抛 | O(1) | `unit/move/swap_test.cpp:TEST(MoveSwap, AddressOfBypassKeepsSelfSwapGuardCorrect)`；`unit/move/tag_test.cpp:TEST(MoveTag, AddressOfBypassesNullReturningOperatorAddress)`；`unit/move/tag_test.cpp:TEST(MoveTag, AddressOfBypassesProxyReturningOperatorAddress)`；`unit/move/tag_test.cpp:TEST(MoveTag, AddressOfBypassesConstOnlyOperatorAddress)`；`unit/move/tag_test.cpp:TEST(MoveTag, AddressOfBypassIsObservableThroughWritingTarget)` | `[x]` |
| 3 | `tag<T&>` 引用标签（引用归一化） | A（BUG-MOVE-005 回归） | 本库契约（C++98 无引用折叠） | `tag<int&>`/`tag<const int&>`/`tag<类&>` 可实例化，get() 返回被引用对象引用，无“引用的引用/指向引用的指针” | C++14 对应 `std::move(int&) -> int&&`；此处 tag<T&> 语义=引用同一对象（用于 utility 层 pair<T&,U> 的 tag 版 get） | 不抛 | O(1) | `unit/move/tag_test.cpp:TEST(MoveTag, ReferenceTagNormalization)` | `[x]` |
| 4 | `template<class T> class rvalue<T> : public tag<T>` | A（B：近似 C++11 移动构造） | 本库扩展（模拟“工厂安全返回 + 单次消费”） | 持有式载体：T **就地**对齐存储在载体内部（对齐桶 1..256），不再额外 new；`explicit rvalue(T*)` 接管堆对象（窃取后释放堆壳）；`explicit rvalue(T&)` 构造即窃取（有 tag 移动构造用移动，否则拷贝）；`rvalue(const tag<T>&)` 非 explicit（`rvalue<T> d = move(x)` 合法）；`rvalue(const rvalue&)` 复制即转移；`operator=` 同语义（自赋值无操作）；未消费时析构回收；`release()` 搬回堆交所有权；`empty()` 报告是否持有；空指针构造=空载体 | 单次消费契约：被 `T(const tag<T>&)` 借用消费后载体仍持 moved-from 空壳（empty() 仍 false 直到转移/release/析构）；空载体 get()/再次消费属契约外；C++98 copy-init `T d = f()`（f 返回载体）仍不可用（要求可访问拷贝构造） | 见 #5/#6/#7 | O(1) | `unit/move/rvalue_test.cpp:TEST(MoveRvalue, LvalueConstructorSteals)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, TagConstructorTransfers)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, CopyConstructorTransfersOwnership)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, CopyAssignmentTransfersAndSelfAssignmentIsNoop)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, HeapPointerConstructorStealsAndRecyclesShell)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, ReleaseMovesBackToHeap)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, CopyOnlyTypeUsesCopyFallbackProtocol)` | `[x]` |
| 5 | `rvalue<T>` 窃取路径异常安全 | A（B9） | 本库契约 + C++98 15.5.1 | steal 抛异常时先回收 `T*` 形参交进来的堆壳再重抛；源对象不被搬空 | `rvalue(T*)` catch 回收堆壳；`rvalue(T&)`/`rvalue(const tag<T>&)`/复制转移在 steal 抛时异常传播、源载体保持 live（不进 inconsistent 态） | 异常透传（回收后重抛） | O(1) | `unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, StealThrowFromPointerConstructorRecyclesHeapShell)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, StealThrowFromLvalueAndTagConstructors)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, StealThrowDuringTransferKeepsSourceLive)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, StealThrowDuringAssignmentLeavesTargetEmpty)` | `[x]` |
| 6 | `rvalue<T>` destroy 违约兜底 | A（B9，BUG-MOVE-003 回归） | C++98 15.5.1 | destroy（T 析构）违约抛异常时：`~rvalue` 吞下且载体先置空（绝不二次 destroy）；`release` 先回收搬回堆的副本再重抛；复制/赋值转移吞下（源已置空，目标正常完成构造/赋值，不泄漏已窃取对象） | “析构不抛”是契约前提；违约场景经 move_traits 注入复现，ASan/valgrind 证 0 leak | 吞下（~rvalue / 转移）或回收后重抛（release） | O(1) | `unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, DestructorSwallowsDestroyViolationAndNeverDoubleDestroys)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, TransferSwallowsSourceDestroyViolationWithoutLeak)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, TransferAssignmentSwallowsSourceDestroyViolation)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, ReleaseRethrowsDestroyViolationAfterRecyclingHeapCopy)` | `[x]` |
| 7 | `make_rvalue(T*)` / `make_rvalue_copy(T&)` | A | 本库扩展（载体工厂） | 接管堆对象（T 不需可拷贝）/把可拷贝左值复制进载体（源不变） | 空指针工厂得到空载体；`make_rvalue_copy` 额外分配一个堆壳（旧调用点兼容形态） | 分配失败异常透传 | O(1) | `unit/move/rvalue_test.cpp:TEST(MoveRvalue, HeapPointerConstructorStealsAndRecyclesShell)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, MakeRvalueFactories)` | `[x]` |
| 8 | `template<class T> struct move_traits<T>` / `move_traits_base<T>` | A | 本库公开定制点（`[memory]/[utility]` 的分配器定制点类比） | 默认协议：`steal_from` / `destroy` / `move_to_heap` 三项，按“T 是否有 tag 移动构造”分派（窃取 or 拷贝）；`nothrow_move` 默认 = `has_tag_ctor<T>`（契约规定 tag 移动构造不得抛，故等价于按契约的 is_nothrow_move_constructible） | 无 tag 入口又不可拷贝的类型可完全特化 `move_traits<T>` 接入自定义协议；只想覆盖 nothrow_move 时派生 `move_traits_base<T>`；`swap` 的三交换不读 move_traits（按 has_tag_ctor 分派） | 各操作异常透传；destroy 违约见 #6 | O(1) | `unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, DefaultStealAndDestroyAndMoveToHeap)`；`unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, MoveTraitsDefaultsDeriveFromBase)`；`unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, CustomProtocolUsedByCarrier)` | `[x]` |
| 9 | `is_tag<T>` / `is_rvalue<T>` | A | 本库 traits（判定载体形态） | `is_tag` 对 tag<U>/rvalue<U>（含顶层 cv）为真，引用不计；`is_rvalue` 只对 rvalue<U>（含 cv）为真 | 顶层 cv 忽略、T& 不判入 | 不抛 | O(1) | `unit/move/tag_test.cpp:TEST(MoveTag, IsTagAndIsRvalueTraits)` | `[x]` |
| 10 | `move(T&)` ① 平凡类型 -> 副本 | A | `[utility.arg.requirements]`/C++14 `std::move` 可观察语义 | 平凡类型（算术/指针/枚举/成员指针/扩展算术）=“move 即拷贝”，返回独立副本、源不变 | 判据=`is_trivial_for_move`（非类/联合、非数组、非函数的补集写法，覆盖枚举/成员指针——历史缺陷修复面）；C++14 std::move 对平凡类型也只产生右值引用，消费即拷贝，可观察一致 | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, TrivialTypesReturnIndependentCopy)` | `[x]` |
| 11 | `move(T&)` ② 非平凡资源左值 -> `tag<T>` | **B**（语义等价；T&& 的 C++98 载体，返回类型形态边界） | 本库扩展（调用点糖） | 打标记不窃取；消费点（`T(const tag<T>&)`）才发生转移 | `const`/`volatile` 左值不走本入口（见 #14/#15）；tag/载体不走本入口（幂等 #12/#13）；裸临时量无入口（负向 #1/#2）；union 是 class type → tag<union> | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, NonTrivialLvalueReturnsTag)`；`unit/move/move_entries_test.cpp:TEST(MoveEntries, UnionLvalueReturnsTag)`；`unit/cxx14/umbrella_order_test.cpp:TEST(UmbrellaOrder, PairTagPathAvailableUnderUmbrellaFirstOrder)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, MoveOnlyOwnersTransferredThroughContainerAndSort)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)` | `[x]` |
| 12 | `move(const tag<T>&)` ③ 幂等 | A | 本库扩展（GCC 源码转调形态） | tag 原样返回（复制借用凭证，不移动对象） | 用于“移动构造里再次 std::move 转调”的改造形态 | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, TagIsIdempotent)` | `[x]` |
| 13 | `move(const rvalue<T>&)` ④ 载体 -> tag | A | 本库扩展 | 转基类标记，零副作用，转移仍发生在消费点 | `move(rvalue 临时量)` 后必须在同一完整表达式内消费（否则 tag 悬垂，契约外） | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, RvalueCarrierConvertsToTagDeferringTransfer)` | `[x]` |
| 14 | `move(T(&)[N])` ⑤ 数组（四 cv 形态） | B | C++14 `std::move` 数组语义 | 原样返回数组引用（no-op）；`int(&)[N]` / `const int(&)[N]` / `volatile` / `const volatile` 四形态 | **边界**：std::move 返回 `T(&&)[N]`，本库返回 `T(&)[N]`（C++98 无右值引用）；“不搬数组、元素可写穿透”的可观察语义一致 | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, ArraysAreNoOpsInAllCvForms)` | `[x]` |
| 15 | `move(T&)` ⑥ const 左值 -> `const T&` | B | C++14 `std::move(const T&)` 返回 `const T&&` | 降级为 const 引用；消费端走拷贝（源不变）；move-only 类型消费端自然报错 | **边界**：C++14 返回 `const T&&`（可绑 const 引用/拷贝构造）；C++98 无右值引用，返回 `const T&`，可观察消费路径一致（拷贝） | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, ConstLvalueDegradesToConstReference)` | `[x]` |
| 16 | `move(T&)` ⑦ volatile 左值 -> `volatile T&` | B | C++14 `std::move(volatile T&)` 返回 `volatile T&&` | no-op 交付 volatile 引用；不可被正常消费（与 C++11 消费 volatile 右值失败面一致） | **边界**：返回 `volatile T&`；消费端 `T d(move(vol))` 无匹配（负向 #10） | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, VolatileLvalueDegradesToVolatileReference)` | `[x]` |
| 17 | `move(T&)` ⑧ 函数左值 -> 函数引用 | B | C++14 `std::move(fn)` 返回 `Fn&&` | no-op：函数没有可搬走的状态；避免 tag<Fn> 在函数实参上二义（历史 bug） | **边界**：返回 `Fn&`（std 返回 `Fn&&`）；函数指针是平凡类型走 ① | 不抛 | O(1) | `unit/move/move_entries_test.cpp:TEST(MoveEntries, FunctionLvalueIsNoOp)` | `[x]` |
| 18 | `move_if_noexcept(T&)` | B | `[utility.move]`（C++14 `std::move_if_noexcept`） | `move_traits<T>::nothrow_move` 为真 -> `tag<T>`（移动分支）；为假 -> `const T&`（拷贝回退分支） | **边界**：C++98 无 `noexcept` 运算符/可拷贝性探测，只能人工申报（公开定制点）；默认值对“违反不抛契约的 tag 移动构造”会乐观；不探测可拷贝性（C++98 无法可靠探测私有拷贝构造）。C++14 侧以 `is_nothrow_move_constructible` 对照（见 `unit/move/move_if_noexcept_test.cpp`） | 不抛 | O(1) | `unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, NothrowMoveReturnsTagBranch)`；`unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, CopyFallbackReturnsConstReference)` | `[x]` |
| 19 | `fwd(tag/rvalue/裸左值) / forward(同)` | B | `[forward]`（C++14 `std::forward<T>`） | 单跳保类别转发：tag->tag（幂等）、rvalue->tag（延迟转移）、其它左值->const P&（不标记不窃取）；`forward` 是 `fwd` 的同义入口 | **边界**：无引用折叠/完美转发；不能保持实参 cv/引用组合；`forward<T>(...)` 的显式模板实参形态只提供 tag/rvalue 两个受限入口；只用于“工厂/参数->单次构造”单跳 | tag/rvalue 形参转发不抛；外层构造可抛 | O(1) | `unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagAndRvalueFormsReturnTag)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, PlainLvalueForwardsAsConstReference)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, SingleHopFactoryFromMove)` | `[x]` |
| 20 | `swap(T& a, T& b)` 类/联合类型 | A（BUG-MOVE-002 / FIND-MOVE-001 回归） | `[utility.swap]`/`[swappable.requirements]` | move 感知**三档**交换：①有 tag 移动构造 + tag 移动赋值 -> 三次 tag 移动（零拷贝）；②只有 tag 构造、无 tag 赋值 -> 混合 `T tmp(move(a)); a = b; b = T(move(tmp));`（拷贝赋值回退，覆盖「explicit tag 构造 + 仅拷贝赋值」的合法类型）；③无 tag 构造 -> 三次拷贝交换；三者都不可赋值 -> 实例化处编译失败（负向 #7）；**union 是 class type，必须可 swap**；自交换保护（addressof 比较，绕过重载 operator&） | 泛型重载只对类/联合且非 const/volatile 启用（标量/指针用 std::swap，负向 #6；避免与 std::swap 二义）；自交换不做任何移动/拷贝；数组逐元素递归三档（含二维数组） | 元素移动/拷贝异常透传 | O(1) | `unit/move/swap_test.cpp:TEST(MoveSwap, TagCtorTagAssignUsesMovePath)`；`unit/move/swap_test.cpp:TEST(MoveSwap, TagCtorCopyAssignUsesCopyAssignFallback)`；`unit/move/swap_test.cpp:TEST(MoveSwap, CopyOnlyUsesCopyTripleSwap)`；`unit/move/swap_test.cpp:TEST(MoveSwap, UnionCanBeSwapped)`；`unit/move/swap_test.cpp:TEST(MoveSwap, SelfSwapIsNoOp)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, MoveOnlySortUniqueAndEraseOwnershipBalanced)` | `[x]` |
| 21 | `swap(T(&)[N] a, T(&)[N] b)` 数组 | A | `[utility.swap]`（C++11 数组重载语义） | 逐层递归到最内层元素（多维数组）；const/volatile 元素数组不参与（负向） | 数组元素走类移动/拷贝三交换或标量拷贝交换；`swap(a, a)` 自交换 no-op | 元素交换异常透传 | O(N) | `unit/move/swap_test.cpp:TEST(MoveSwap, PredefinedArrayOverloadSwapsElementwise)`；`unit/move/swap_test.cpp:TEST(MoveSwap, SelfArraySwapIsNoOp)` | `[x]` |
| 22 | `exchange(T&, const T&)` | **B**（语义等价；按值返回要求可访问拷贝构造） | `[utility.exchange]`（C++14 `std::exchange`） | 旧值以移动（nothrow_move 为假时拷贝）取出返回，再拷贝赋值新值；自交换保护（new_value 即 obj 时不自赋值） | **边界**：按值返回要求可访问拷贝构造（C++98 语言）；move-only 类型用 #23；纯拷贝类型不能配 tag 新值（负向 #9） | 旧值构造/赋值异常透传 | O(1) | `unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, CopyEntryReturnsOldValueAndAssignsNew)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, CopyEntryUsesCopyForCopyOnlyType)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, CopyEntrySelfExchangeSkipsSelfAssign)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, CopyEntryAssignmentThrowPropagates)` | `[x]` |
| 23 | `exchange(T&, const tag<T>&)` | **B**（语义等价；旧值交付形态=载体 / 新值赋值回退） | `[utility.exchange]` | 旧值就地搬进 `rvalue<T>` 载体（零拷贝，支持 move-only）；新值赋值**两档分派**（FIND-MOVE-002）：①有 tag 移动赋值 -> `obj = move(new_value)`（源 moved-from）；②无 tag 赋值、可拷贝赋值 -> `obj = new_value.get()`（**B 边界**：目标值语义一致，源保持原值而非 moved-from）；两者都不可赋值 -> 实例化处硬错（与 std::exchange 要求 MoveAssignable 的失败面一致）；自交换（new_value 即 obj）只搬旧值不再赋值 | **边界**：旧值交付形式改为 `rvalue<T>`（C++98 无法按值返回 move-only 类型——返回语句要求可访问拷贝构造）；无 tag 赋值类型的源状态差异（见 §6.9）；语义与 std::exchange 等价 | 载体构造/赋值异常透传 | O(1) | `unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntryMovesOldIntoCarrier)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntryTagAssignMovesSource)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntryCopyAssignFallbackKeepsSource)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntryAssignmentThrowPropagates)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntrySelfExchangeOnlyExtractsOld)`；`unit/move/exchange_forward_test.cpp:TEST(MoveExchangeForward, TagEntryWithMoveOnlyValueUsesCarrier)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 24 | `rvalue<T&>`（引用载体） | C | 本库载体契约（C++14 无此形态） | **显式不提供**：持有式载体要求对象类型（T& 无法就地对齐存储）；引用用 `tag<T&>` 表达（#3） | 负向证明实例化即编译失败（负向 #3） | — | — | `tests/negative/move/neg_rvalue_reference_not_provided.cpp` | `[x]` |
| 25 | `move(裸临时量/字面量)` | C | `[utility.arg.requirements]`/C++98 语言边界 | **显式不提供**：C++98 的 `T&` 无法绑定右值，无 `T&&` 入口；需要搬临时对象时用载体 `rvalue<T>` 或直接构造 | C++14 `std::move(42)` 合法而本库拒绝；负向 #1/#2 | — | — | `tests/negative/move/neg_move_literal_rejected.cpp`、`neg_move_temp_object_rejected.cpp` | `[x]` |
| 26 | `forward<T>` 任意类型完美转发 | C | `[forward]`（C++14 `std::forward<T>` 完整形态） | **显式不提供**：无引用折叠，无法表达任意 cv/引用组合的显式模板实参转发；只提供 #19 的单跳受限入口 | 负向面：#19 文档化边界；`forward<int&>(x)` 需要引用折叠 → C++98 语言不可表达（forming reference to reference） | — | — | `tests/negative/move/neg_forward_perfect_forwarding_not_provided.cpp`（NEG-EXPECT 命中）+ 契约登记 | `[x]` |
| 27 | `swap` 标量/指针 | C | 本库“已知局限”（避免与 std::swap 二义） | **显式不提供**：泛型重载只覆盖类/联合类型；标量/指针请用 `std::swap`（智能指针内部 `using std::swap; swap(指针,指针)` 依赖此边界） | 负向 #6 | — | — | `tests/negative/move/neg_swap_scalar_rejected.cpp` | `[x]` |
| 28 | `tag<T>` 隐式转换（普通左值 -> tag） | A（约束） | 本库“移动必须显式”契约 | **禁止**：tag 构造 explicit，普通左值不会隐式变成 tag（不会“顺手”触发移动） | 负向 #4 | — | — | `unit/move/tag_test.cpp:TEST(MoveTag, ExplicitTagConstructionIsPureBorrow)` | `[x]` |
| 29 | `swap` const/volatile 对象 | C（标准约束） | `[swappable.requirements]` | **不参与重载**：const/volatile 对象不可交换（与 std::swap 一致地“无匹配”） | 负向 #5 | — | — | `tests/negative/move/neg_swap_const_rejected.cpp` | `[x]` |
| 30 | `tag` 生命周期（借用凭证） | A（B：契约约束） | 本库契约 | tag 只是“一条完整表达式内”的借用凭证；跨语句保存须用 `rvalue<T>` 或 T 本身 | 违反属契约外（文档“必须遵守的使用契约”）；载体临时量经 move/fwd 后必须同一完整表达式内消费（#13/#19 覆盖正确用法） | — | — | `unit/move/tag_test.cpp:TEST(MoveTag, BorrowLifetimeConfinedToFullExpression)` | `[x]` |
| 31 | 移动后源对象状态 | A（B：有效但未指定） | `[utility.arg.requirements]` | 移动后源对象“有效但内容未指定”：必须可析构、可赋值；本库契约要求实现 tag 移动构造/赋值时把源资源置空（搬空哨兵） | **只断言可析构/可赋值 + 资源不双删（计数），不断言具体值**；用例中的哨兵值属测试装置，不是库承诺 | — | — | `unit/move/tag_test.cpp:TEST(MoveTag, MovedFromSourceStaysDestructibleAndAssignable)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, MoveOnlySortUniqueAndEraseOwnershipBalanced)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)`；`integration/xintegration_utility_traits_variadic_test.cpp:TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)` | `[x]` |
| 32 | `move_traits<T>` 定制点用于 `move_if_noexcept` 的“移动可能抛”降级 | B | 本库契约（公开定制点） | 有 tag 入口但移动实际可能抛时，特化 `move_traits<T> : move_traits_base<T>` 并令 `nothrow_move=0`，`move_if_noexcept` 回退拷贝（保住强异常安全前提） | **边界**：申报制（无 noexcept 运算符）；`nothrow_move=1` 但无 tag 入口时返回的 tag 只能被载体/自定义消费者消费（T 自身构造不了） | — | O(1) | `unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, CustomNothrowMoveZeroForcesCopyFallback)`；`unit/move/move_if_noexcept_test.cpp:TEST(MoveIfNoexcept, OptimisticFlagWithoutTagEntryIsConsumableByCarrier)` | `[x]` |
| 33 | `rvalue<T>` 对齐存储（1..256 对齐桶/over-aligned） | A | 本库契约（`aligned_storage`） | T 就地存储且地址满足 `alignof(T)`；超出桶范围/非法对齐在**实例化期**编译失败（不静默错位） | 实现实体在 `detail/aligned_buffer.hpp`（不计本模块覆盖率）；本模块契约只承诺“载体 get() 返回对象地址满足对齐、不额外堆分配”（`g_heap_news` 记账验证） | — | O(1) | `unit/move/rvalue_test.cpp:TEST(MoveRvalue, InPlaceStorageIsAlignedAndAllocatesNothing)` | `[x]` |
| 34 | `rvalue<T>` 未被消费时析构回收（不泄漏） | A | 本库契约（RAII） | 载体析构必须 destroy 存储中对象（未消费/未 release 时），不泄漏、不双删 | 与 #6 配套：destroy 违约时吞下且不二次 destroy | 吞下（违约场景） | O(1) | `unit/move/rvalue_test.cpp:TEST(MoveRvalue, HeapPointerConstructorStealsAndRecyclesShell)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, ReleaseMovesBackToHeap)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, CopyOnlyTypeUsesCopyFallbackProtocol)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, UnconsumedCarrierRecyclesStoredObject)` | `[x]` |
| 35 | `move_traits_base<T>` 默认协议异常路径 | A | 本库契约 | 默认 `steal_from`/`move_to_heap` 的构造/分配抛异常原样传播；`destroy` 调 T 析构 | 分配失败经类级 operator new 注入；放置构造抛经抛异常拷贝/tag 构造注入；`release` 在分配失败时不动载体、可重试 | 异常透传（回收见 #5） | O(1) | `unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, StealConstructionThrowPropagates)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, HeapDispatchAllocationThrowPropagates)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, ReleaseAllocationThrowKeepsCarrierIntact)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, MakeRvalueCopyAllocationOrCopyThrow)` | `[x]` |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/move/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module move`）。

## 3. 负向测试清单（15 条，全部 PASS）

运行：`python3 tools/run_negative_tests.py --repo . --module move` → 15/15 PASS。

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | C 类：裸字面量作 move 实参不提供 | `neg_move_literal_rejected.cpp` | `no matching function\|no match for\|cannot bind` | 编译失败 |
| 2 | C 类：类临时量作 move 实参不提供 | `neg_move_temp_object_rejected.cpp` | `no matching function\|no match for\|cannot bind` | 编译失败 |
| 3 | C 类：`rvalue<T&>` 引用载体不提供 | `neg_rvalue_reference_not_provided.cpp` | `no matching function\|no match for\|invalid\|cannot bind\|reference` | 编译失败 |
| 4 | A 约束：tag 构造 explicit（普通左值不能隐式移动） | `neg_tag_implicit_conversion.cpp` | `no match for\|cannot convert\|no viable conversion\|invalid initialization\|explicit\|conversion from` | 编译失败 |
| 5 | C 标准约束：const 对象不可 swap | `neg_swap_const_rejected.cpp` | `no matching function\|no match for\|cannot bind\|discards qualifiers` | 编译失败 |
| 6 | C 边界：`cxx14::swap` 不覆盖标量（用 std::swap） | `neg_swap_scalar_rejected.cpp` | `no matching function\|no match for` | 编译失败 |
| 7 | A 约束：既无 tag 入口又不可拷贝的类型不可 swap | `neg_swap_nocopy_nomove.cpp` | `is (private\|protected)\|within this context\|no matching function\|no match for\|deleted` | 编译失败 |
| 8 | B 边界：纯拷贝类型无 tag 消费入口（不静默拷贝） | `neg_move_purecopy_consume.cpp` | `no matching function\|no match for\|no viable conversion\|cannot convert` | 编译失败 |
| 9 | B 边界：纯拷贝类型不能用 exchange tag 入口 | `neg_exchange_purecopy_tag_entry.cpp` | `no matching function\|no match for\|no viable conversion\|cannot convert` | 编译失败 |
| 10 | B 边界：volatile 结果不可被正常消费 | `neg_volatile_class_consume.cpp` | `no matching function\|no match for\|cannot bind\|no viable conversion\|discards qualifiers` | 编译失败 |
| 11 | B 边界：move-only + nothrow_move=0 的拷贝回退不可消费 | `neg_move_if_noexcept_moveonly_copyfallback.cpp` | `is (private\|protected)\|within this context\|no matching function\|no match for\|deleted` | 编译失败 |
| 12 | C 类：#26 `forward<T>` 任意显式模板实参完美转发不提供（引用折叠形态） | `neg_forward_perfect_forwarding_not_provided.cpp` | `forming reference\|form a reference\|reference to reference\|pointer to a reference\|no matching function\|no match\|invalid` | 编译失败 |
| 13 | 1.1.7 无多态证据（C++14）：`tag<int>` 标记载体非多态，`dynamic_cast` 源类型必须多态（`[expr.dynamic.cast]`） | `neg_move_tag_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 14 | 1.1.7 无多态证据（C++14）：`rvalue<int>` 持有式载体非多态 | `neg_move_rvalue_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 15 | 1.1.7 访问控制证据（C++14）：`tag<void>` 占位默认构造私有、不可构造 | `neg_move_tag_void_ctor_private.cpp` | `is private within this context\|calling a private constructor` | 编译失败 |

> 1.1.7 复核时 `tests/negative/move/` 共 **15 条**负向用例（既有 12 条 + 新增 3 条：`#13/#14` 以 C++14 `dynamic_cast` 非多态错误锁定载体无虚函数/无虚析构；`#15` 以私有构造诊断锁定 `tag<void>` 占位不可构造），全部 `run_negative_tests.py --module move` PASS（g++/clang++ 两编译器，见 §11）；新增用例声明 `NEG-STD: c++14`，既有 12 条保持默认 C++98 口径。

## 4. 覆盖率记录（公开接口口径，v1.3 arm 并集归并 + v1.1 例外登记）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module move --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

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
   `（已归档）`）。
10. **FIND-MOVE-003（tag<void>）**：`tag<void>` 惰性全特化（不可构造占位）
    由 functional 修复 commit `0de3ff6` 在 move 侧引入，本分支 cherry-pick
    该特化（保持 move 写范围），使 `bind<void>` 的 `tag<_Func>` 重载族在
    重载决议中因无法转换到 `tag<void>` 被正常淘汰，而非 move_detail
    `tag_value<void>` 的 `void&` 硬错误；move 契约登记该边界。

## 7. 验收核对清单

- [x] 公开头 `move.hpp` 逐个接口列尽（35 行：A 20 / B 10 / C 5 / D 0；含 4 条历史缺陷回归行）
- [x] A 类等价验证；B 类边界与已知差异已登记并测试；C 类有负向用例（§3 共 12 个负向文件，含 #26 完美转发“语法不可表达”登记）
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include：`test_purity.py --module move --gate` PASS）
- [x] oracle 双标准差分 1 组 / 18 用例，两侧 18/18 逐名同值；已知差异未混入差分表
- [x] 负向 12/12 PASS（措辞无关正则）
- [x] 覆盖率 gate PASS：line 100%（144/144）/ branch 100%（41/41），11 条结构性例外登记（剔除前 99.35%/78.21%）
- [x] mutation 4/4 KILLED（4 个契约簇）
- [x] ASan+UBSan（g++/clang++）0 error、valgrind 0 leak（含 15 个 throwing 注入用例）
- [x] 历史 2026-12-11 `ctest -L cxx14_module_move` 11/11 PASS；1.1.6 复核：`tests/unit/move/` 12 个测试 TU（另 1 个辅助 TU）/ 113 TEST 与 `tests/cxx14/move/` 4 TU / 15 TEST 双编译器全 PASS（见 §10）；FIND-MOVE-001/002/003 回归用例全绿
- [x] 历史 1.0.x：未修改库实现，只改 `tests/{unit,negative}/move/**` + 本契约 + 报告 + 例外登记；1.1.6 复核修改 `include/cxx14/move/move.hpp`（constexpr 补齐，见 §10）并新增 `tests/cxx14/move/move_cxx14_constexpr_test.cpp`

---

生成时间：2026-12-03；构建：本 worktree `build-cov`（g++ 15.2.0；被测侧 `-std=c++98`、参考侧 `-std=c++14`）。

## 9. 1.0.7 A 复审（meta/extensions 组 · move 3 A 行）

> 任务：task-34「1.0.7 A 复审：meta 组（342 行）」；逐行记录见
> `docs/API分析/api-surface/a-review/meta-extensions.csv`/`meta-extensions.md`。
> 覆盖 classification/meta-extensions.csv 数据行 612（平凡类型 `move`）、
> 636（数组 `swap`）、637（类/联合 `swap`）三个 A 行。

### 9.1 方法：C++14 标准模式行为对拍

`tests/cxx14/move/move_cxx14_a_review_test.cpp`：
- 平凡类型 `cxx14::move（算术/浮点/指针）` 返回独立副本、源不变，与
  `std::move` 消费后的可观察行为一致；
- 数组 `swap`（一维/二维）逐元素结果与 `std::swap(T(&)[N])` 一致；自交换保护；
- 类 `swap`：结果与 `std::swap` 一致，且**移动次数一致**（1 次移动构造 +
  2 次移动赋值），move-only 类（仅 tag 移动）可交换、自交换不依赖自移动赋值。

### 9.2 结论

- 3 A 行全部 PASS，未发现语义 bug，无需降级。
- 既有 B 边界（显式 tag 移动、无引用折叠/完美转发、裸临时量不可作 move
  实参、`swap` 泛型重载只覆盖类类型等）按 §B/兼容说明 §4 保持登记，不因
  本轮复审升级。

## 10. 1.1.6 属性族复核（task-108）

> 输入：1.1.6 属性族（constexpr / auto 返回 / 返回类型）审计；本模块写域为 `include/cxx14/move/move.hpp`、`tests/cxx14/move/**`、本契约与 `docs/验证/1.1.6/move.md`。完整报告见 `docs/验证/1.1.6/move.md`。

### 10.1 审计结论与改动

- **P0（1 类、11 处声明）**：C++98 词汇移植剥除了 GCC 6.4 的 constexpr 标注，`cxx14::move`/`move_if_noexcept`/`fwd`/`forward` 均不能用于常量表达式与 `constexpr` 上下文：
  - `move` ① 平凡左值、⑤ 数组四 cv 形态、⑥ const 左值、⑦ volatile 左值、⑧ 函数左值共 8 处；
  - `move_if_noexcept` 拷贝回退 1 处（同时拆为按 `move_traits<T>::nothrow_move` 互斥的 `enable_if` 双载，避免两分支同时可推导）；
  - `fwd`/`forward` 裸左值入口 2 处。
  - `move.hpp` +49/−36 行，现 1342 行；`swap`/`exchange` 保持非 constexpr（与 GCC 6.4 C++14 档一致）。
- **B 类（4 类边界登记，行为不变）**：`move` ②③④、`move_if_noexcept` 移动分支、`fwd`/`forward` 的 tag/rvalue 入口、tag/rvalue 载体链、`move_traits`/`make_rvalue*` 扩展，均按既有 B 行/扩展口径保留。
- **auto / 返回类型**：公开头 0 处 `auto`/尾置返回；逐接口返回类型与 C++14 标准对照无 P0。

### 10.2 测试与验证（摘要）

- 新增 `tests/cxx14/move/move_cxx14_constexpr_test.cpp`（545 行；5 TEST / 38 `static_assert` / 57 `EXPECT_EQ` + 3 `CHECK_EQ_BOTH` / 10 个契约标记）；`tests/cxx14/move/` 合计 4 TU / 15 TEST / 1246 行。
- 修复前基线探针 26 个错误；修复后 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 新 TU 5/5 PASS，cxx14 全套 15/15 PASS。
- `tests/unit/move/` 12 个测试 TU（另 1 个辅助 TU `rvalue_test_allocation.cpp`）/ 113 TEST，C++98 严格档全 PASS；`tests/negative/move/` 12/12 PASS；头文件冒烟 6/6 PASS；6 项门禁（purity/contract/includes/license/layout/platform）PASS。
- 未跑全量 `build-1.1.6`/ctest（遵守不与其他 worker 并发全量构建约束）；GCC 6.4 仅有源码对照、未实机运行；未改既有负向/契约 §1 行。

> 注：§1 契约行、CONTRACT 标记与 1.0.x 历史段落保持原样；§8 清单计数按 1.1.6 复核结果更新。

---

## 11. 1.1.7 virtual/override/final 属性审查（task-178，worker-5）

- **范围与基线**：`include/cxx14/move/move.hpp`（1342 行，单头模块；`detail/` 3 个头仅路径转发）；公开类别 `tag<T>`/`tag<void>`/`rvalue<T>`、公开 trait `move_traits`/`is_tag`/`is_rvalue`、自由函数 `move`/`move_if_noexcept`/`fwd`/`forward`/`swap`/`exchange`。`grep -rnE 'virtual|override|final' include/cxx14/move/` 0 处；T0 `override_spec.hpp` 仅经 `platform.hpp` 聚合；无公开多态类、无虚函数/虚析构/override/final 标注位点，`-Wsuggest-override` 严格档 0 告警。
- **结论**：**P0 = 0；P1 = 0**（库头 0 行改动）；**P2 = 2**（本契约计数/负向同步；新增 1 个 C++14 正例 TU + 3 个负向用例）。继承面仅 `rvalue<T> : public tag<T>`（公开、非多态、非 final）；`tag<void>` 占位私有默认构造不可构造；move 载体在 C++98 的 tag/rvalue 形态属既有 B 边界（`#11` 等，非 1.1.7 回归；1.1.6 B-1 载体非字面类型结论继续有效）。
- **新增测试**：`tests/cxx14/move/move_cxx14_virtual_final_test.cpp`（429 行 / 3 TEST `:237/:284/:402` / 源文件 64 处 `static_assert`（可执行 64 条，含 1 条 C++14 模式自检）/ 47 `EXPECT_EQ` + 30 `EXPECT_FALSE` + 13 `EXPECT_TRUE` + 1 `ASSERT_EQ` + 1 `ASSERT_TRUE`）：公开类别非多态/无虚析构/非抽象/非 final/析构不抛；`rvalue` 公开继承 `tag` 且可上行；`tag<void>` 不可默认构造、`tag<int>` 仅接受非 const 左值（`explicit`）；`tag<Derived>→tag<Base>` 与 `tag<int>→tag<const int>` 转换；`move`/`move_if_noexcept`/`swap`/`exchange` 与 std 行为对拍；include 后用户 `override`/`final`/虚析构/虚派发有效，final 用户类型与 tag 移动/swap 正常工作。
- **负向 3 条**（`tests/negative/move/`，`NEG-STD: c++14`）：`neg_move_tag_not_polymorphic.cpp`（22 行）、`neg_move_rvalue_not_polymorphic.cpp`（22 行）以 `dynamic_cast<void*>` 非多态错误锁定“无虚函数/无虚析构”；`neg_move_tag_void_ctor_private.cpp`（20 行）以私有构造诊断锁定 `tag<void>` 占位不可构造；均不引用 `_Sp_*`/内部名。
- **验证**：g++ 15.2.0 / clang++ 22.1.2 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`）新 TU 各 **3/3 PASS**、0 告警；独立 CMake `/tmp/cxx14-117-worker5/cmake` 下 move 相关 **18 目标 / 133 TEST 全 PASS**（12 unit 主 TU + 1 辅助 TU / 113 TEST、5 cxx14 TU / 18 TEST、1 integration TU / 2 TEST）；负向 **15/15 PASS**（g++/clang++，`run_negative_tests.py --module move --gate`）；门禁 `test_purity --module move`（16 FAIL 0）、`check_contract_refs --module move`（5 FAIL 0）、`check_test_includes`（0 违规）、`platform_guard`（10 FAIL 0）、`check_layout` PASS。GCC 6.4 仅源码对照未实机运行；全量 `build-1.1.6`/三机六机未重跑。
- **报告**：`docs/验证/1.1.7/move.md`。
