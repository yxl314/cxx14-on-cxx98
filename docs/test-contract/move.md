# move 模块测试契约（C++98 移动语义载体：tag / rvalue / move_traits / move / swap / exchange）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `move`（聚合头 `#include <cxx14/move/move.hpp>`；**单头模块**，1,457 行） |
| 公开头文件 | `include/cxx14/move/move.hpp`（1457 行）；共 **1** 个公开头（排除 `detail/`；合计 1457 行） |
| 标准依据 | 本模块是**本库扩展**（C++98 无右值引用）：以 `[utility.arg.requirements]`（MoveConstructible/MoveAssignable/Swappable）、`[utility.swap]`、`[utility.exchange]`、`[forward]` 的**可观察语义**为基准，用 `tag<T>`/`rvalue<T>` 载体复刻 C++14 的移动调用点形状；另见本库 `docs/cxx14兼容说明.md §3`（移动语义）、`docs/API分析/14-move.md`。无直接对应的 std 名字（`std::move`/`std::move_if_noexcept`/`std::forward`/`std::swap`/`std::exchange`）按“可观察等价/边界”分类。 |
| 测试目录 | `tests/unit/move/`（13 个测试 TU + 2 个辅助 TU `rvalue_test_allocation.cpp`、`move_linkage_odr_test_tu2.cpp` + 1 个共享头 `move_linkage_shared.hpp` / 117 个 TEST）；`tests/cxx14/move/`（8 个测试 TU + 1 个辅助 TU `move_cxx14_link_odr_test_tu2.cpp` / 33 个 TEST）；`tests/negative/move/`（23 条负向用例：既有 17 + 1.1.9 默认实参约束 4 + 1.1.10 exchange 泛型入口 3，1.1.11 删 N3 #15 后 23 = N1 13 + N2 10 + N3 0）；跨模块断言见 `tests/integration/`（1 个 TU / 2 个 TEST） |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（task-108）+ 1.1.7 virtual/override/final 属性审查（task-178，同步 cxx14 5 TU / 18 TEST、负向 15 条、§11）+ 1.1.8 标准属性/对齐/TLS 审查（task-198，同步 cxx14 6 TU / 23 TEST、负向 17 条、§12）+ 1.1.9 声明与链接审查（task-232，同步 unit 13 测试 TU + 2 辅助 TU + 1 共享头 / 117 TEST、cxx14 7 TU + 1 辅助 TU / 28 TEST、负向 21 条、§1.4 边界 B1–B3、§13）+ 1.1.10 类型/成员/模板属性审查（task-252，同步 cxx14 8 TU + 1 辅助 TU / 33 TEST、负向 24 条、§1 行 36、§1.4 边界 B4、§14）+ 1.1.11 负向分类与 N3 删除修订（task-274，删 #15、负向 23 条 = N1 13 + N2 10，§15）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6/1.1.7/1.1.8/1.1.9/1.1.10 复核报告见 `docs/验证/1.1.6/move.md`、`docs/验证/1.1.7/move.md`、`docs/验证/1.1.8/move.md`、`docs/验证/1.1.9/move.md`、`docs/验证/1.1.10/move.md` |
| 完成状态 | **本轮测试重写交付 + 1.0.5 B 复核 + 1.1.6 属性族复核（task-108）+ 1.1.7 属性审查（task-178，P0=0、库文件 0 改动）+ 1.1.8 标准属性/对齐/TLS 审查（task-198，P0=0、库文件 0 改动）+ 1.1.9 声明与链接审查（task-232，P0=1 已修：`move.hpp` 净 +21/−1 行、1343→1363 行；cxx14 7 TU + 1 辅助 TU / 28 TEST；unit 13 测试 TU + 2 辅助 TU + 1 共享头 / 117 TEST；负向 21 条；契约 35 行 + §1.4 边界 3 行；见 §13）+ 1.1.10 类型/成员/模板属性审查（task-252，P0=1 已修：C++11+ 泛型 `exchange(T&, U&&)` 统一入口；P2=1：`tag<void>` 私有拷贝构造/拷贝赋值补齐；`move.hpp` 1363→1457 行；cxx14 8 测试 TU + 1 辅助 TU / 33 TEST；负向 24 条；契约 36 行 + §1.4 边界 4 行；见 §14）+ 1.1.11 负向分类与 N3 删除修订（task-274，P0=0、库文件 0 改动；负向 23 条 = N1 13 + N2 10 + N3 0；见 §15）**：契约 36 行（A 20 / B 11 / C 5 / D 0；1.0.5 复核 #11/#22/#23 由「A（B）」明确为 B——语义等价、载体/交付形态边界）；`tests/unit/move/` 13 个测试 TU + 2 个辅助 TU + 1 共享头 / 117 TEST；`tests/cxx14/move/` 8 个测试 TU + 1 个辅助 TU / 33 TEST；负向 23 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module move`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module move --gate` 输出为准 |

**A/B/C/D 计数**：A 类 20 行、B 类 11 行、C 类 5 行、D 类 0 行（共 36 行）。

**§1.4 B 类边界（1.1.9/1.1.10）**：另登记边界 4 条（B1–B4；表头含「契约点」，由 `check_contract_refs.py` 计为 B 边界行、不计入 §1 的 36 行 A/B/C/D；逻辑合计 40 行）。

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
| 9 | `is_tag<T>` / `is_rvalue<T>` | A | 本库 traits（判定载体形态） | `is_tag` 对 tag<U>/rvalue<U>（含顶层 cv）为真，引用不计；`is_rvalue` 只对 rvalue<U>（含 cv）为真 | 顶层 cv 忽略、T& 不判入 | 不抛 | O(1) | `unit/move/tag_test.cpp:TEST(MoveTag, IsTagAndIsRvalueTraits)`；`tests/cxx14/move/move_cxx14_type_member_attrs_test.cpp:TEST(MoveTypeMemberAttrs, CarrierAndTraitRuntimeSurface)` + `:TEST(MoveTypeMemberAttrs, TagVoidPlaceholderTraitFacts)` | `[x]` |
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
| 33 | `rvalue<T>` 对齐存储（1..256 对齐桶/over-aligned） | A | 本库契约（`aligned_storage`） | T 就地存储且地址满足 `alignof(T)`；超出桶范围/非法对齐在**实例化期**编译失败（不静默错位） | 实现实体在 `detail/aligned_buffer.hpp`（不计本模块覆盖率）；本模块契约只承诺“载体 get() 返回对象地址满足对齐、不额外堆分配”（`g_heap_news` 记账验证）；桶 1..256 与 over-256 实例化拒绝由 1.1.8 测试锁定（负向 #16）；over-aligned 堆路径属既有 B 环境边界（§6.5） | — | O(1) | `unit/move/rvalue_test.cpp:TEST(MoveRvalue, InPlaceStorageIsAlignedAndAllocatesNothing)` | `[x]` |
| 34 | `rvalue<T>` 未被消费时析构回收（不泄漏） | A | 本库契约（RAII） | 载体析构必须 destroy 存储中对象（未消费/未 release 时），不泄漏、不双删 | 与 #6 配套：destroy 违约时吞下且不二次 destroy | 吞下（违约场景） | O(1) | `unit/move/rvalue_test.cpp:TEST(MoveRvalue, HeapPointerConstructorStealsAndRecyclesShell)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, ReleaseMovesBackToHeap)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, CopyOnlyTypeUsesCopyFallbackProtocol)`；`unit/move/rvalue_test.cpp:TEST(MoveRvalue, UnconsumedCarrierRecyclesStoredObject)` | `[x]` |
| 35 | `move_traits_base<T>` 默认协议异常路径 | A | 本库契约 | 默认 `steal_from`/`move_to_heap` 的构造/分配抛异常原样传播；`destroy` 调 T 析构 | 分配失败经类级 operator new 注入；放置构造抛经抛异常拷贝/tag 构造注入；`release` 在分配失败时不动载体、可重试 | 异常透传（回收见 #5） | O(1) | `unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, StealConstructionThrowPropagates)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, HeapDispatchAllocationThrowPropagates)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, ReleaseAllocationThrowKeepsCarrierIntact)`；`unit/move/exception_safety_test.cpp:TEST(MoveExceptionSafety, MakeRvalueCopyAllocationOrCopyThrow)` | `[x]` |
| 36 | `template<class T, class U = T> T exchange(T&, U&&)` | **B**（语义等价；C++14 标准形态补全） | `[utility.exchange]`（C++14 `std::exchange`；GCC 6.4 `utility:252-256` / `bits/move.h:139-148`） | 1.1.10 P0 修复：新值按 `U&&` 转发赋值 `obj = static_cast<U&&>(new_value)`，旧值 `T(move_if_noexcept(obj))` 取出返回；U 默认 T（`exchange(x, {})` 与显式 `<T,U>` 可达）；异型可赋值实参、同型右值与 `nullptr` 可用；tag/rvalue 新值排除出泛型入口、仍走 #23；同型新值地址自交换保护 | **边界**：C++11+ 档泛型入口与载体入口并存（tag 实参由 #23 承担）；`0` 不特判为空指针（负向 #22）；不可赋值异型实参与错配 tag 无匹配（负向 #23/#24）；不标 `constexpr`/`noexcept`（与 GCC 6.4 同形，见 B3）；C++98 档保留 #22/#23 旧形态（B4） | 旧值构造/赋值异常透传 | O(1) | `tests/cxx14/move/move_cxx14_type_member_attrs_test.cpp:294`（`GenericExchangeForwardsHeterogeneousValue`）+ `:353`（`GenericExchangeSameTypeCopyAndSelfGuard`）+ `:400`（`TagEntryStillOwnsTagArguments`） | `[x]` |

### 1.4 声明与链接 B 类边界（1.1.9 task-232 / 1.1.10 task-252）

> 逐条登记、不判缺陷；不计入 §1 的 36 行 A/B/C/D。表头含「契约点」，由 `check_contract_refs.py` 计为 B 边界行；测试证据列由 `// CONTRACT: move:B1` 等标记回填。

| # | 契约点 | 类 | 标准条款 | 语义/边界 | 测试证据 |
|---|---|---|---|---|---|
| B1 | `tag` 转换构造的默认实参约束载体（P0 已修） | B | `[dcl.init.ref]` 8.5.3 / `[over.match]`（C++14 `Base&& r(std::move(d))` 可绑定；`Base&& r(std::move(d), 0)` 无匹配） | GCC 6.4 无本库 `tag` 对应物；C++14 参照式按引用绑定/重载决议。约束写在默认实参上：C++98 无模板默认实参，改用 `move_detail::__tag_ctor_pass` 类类型默认实参（`move.hpp:121-127`，空类、默认构造私有、拷贝构造公开（AppleClang 兼容）、`friend tag<...>`；转换构造 `:483-490`）。合法：派生→基类单参直接/复制初始化、`const`/左值/右值标签、`rvalue<T>` 载体切片；拒绝：`(tag<Derived>, 0)`、`(..., nullptr)`、`(..., {})`、非派生 `tag<Other>`、`tag<void>` 构造；`is_constructible`/`is_convertible` 与 C++14 参照式同值。诊断措辞/内部类型名不同（`{}` 命中私有构造/无匹配）；约束不满足阶段 SFINAE 淘汰，不产生硬错误。 | `tests/cxx14/move/move_cxx14_link_odr_test.cpp:75` 起静态矩阵 + `:190`（`TagConversionRuntimeAndStdParity`）+ `:210`（`ValidConversionPathsAndCarrierSlicing`）；`tests/unit/move/move_linkage_odr_test.cpp:141`（`TagConversionBindsSameBaseSubobjectAcrossTUs`）；负向 #18–#21 |
| B2 | 声明/链接/ODR 的 C++98 兼容载体（2-TU） | B | 本库契约（C++98 无 `noexcept`/`constexpr`/inline 变量）；`[basic.def.odr]` 3.2 | GCC 6.4 函数模板全部头内定义；本库 `move.hpp` 的自由函数全部 `inline`、模板头内定义、无类外定义/类外静态数据成员定义；`using` 13 处：minimal 7 别名（`:97-103`）、`aligned_buffer`（`:259`）、adl 探针 `using a::swap; using b::swap;`（`:1103-1104`，仅声明不定义）；函数局部静态（含用户类型内联函数 `movable::count()`）跨 TU 同一实体；`friend` 仅 `tag` 访问 `__tag_ctor_pass`（`:127`）；0 `extern`/`extern "C"`/`extern template`/显式实例化/匿名命名空间/`using namespace`/命名空间 `static`/`thread_local`/`__thread`/`pthread_key`/`FlsAlloc`；内部默认模板实参 2 处（`:183` `tag_address_of`、`:1128` `has_adl_swap_impl`，非公开 API）；`tag<void>` 惰性特化私有默认/拷贝/赋值只声明未定义（`:513-520`，FIND-MOVE-003，不泄漏为可构造/可拷贝）。 | `tests/unit/move/move_linkage_odr_test.cpp:70`（`InlineFunctionsAndTemplateInstantiationsShareAddresses`）+ `:116`（`FunctionLocalSingletonStateIsSharedAcrossTUs`）+ `:174`；`tests/cxx14/move/move_cxx14_link_odr_test.cpp:156`（`InlineFunctionsAndTemplateAddressesMatchAcrossTUs`）+ `:254`（`CarrierSwapExchangeAndSingletonAcrossTUs`） |
| B3 | `noexcept` 面与 `swap`/`exchange` 既有边界 | B | `[utility.swap]` 20.2.2（C++14 `swap` 条件 `noexcept`）、`[utility.exchange]` 20.2.6（GCC 6.4 `exchange` 无 `noexcept`）；X-1 同源（1.1.5 登记） | `move`/`move_if_noexcept`/`forward`/`fwd`/转换构造/`tag` 值构造均 `CXX14_DETAIL_NOEXCEPT`，与 GCC 6.4 `bits/move.h:78-123` 的 `noexcept` 面一致；`cxx14::swap` 无 `noexcept` 规范（`!noexcept(cxx14::swap(movable&, movable&))` 锁定，属既有 X-1 边界不升级）；`cxx14::exchange` 两个入口均无 `noexcept`（与 GCC 6.4 `utility:252-256` 同形；1.1.10 泛型入口 `:1438-1450` 同样不标）；`move_if_noexcept` 仍为公开申报位制（#32 边界不升级）；`move_traits<T>::nothrow_move` 值语义不变（有 tag 构造=1、纯拷贝=0、特化可覆盖）。 | `tests/cxx14/move/move_cxx14_link_odr_test.cpp:132` 起 noexcept 静态矩阵 + `:239`（`NothrowTraitAndNoexceptStateAcrossTUs`） |

| B4 | `exchange` 泛型入口的默认模板实参 `U = T` 与 `U&&` 转发（1.1.10 P0 已修） | B | `[utility.exchange]`（C++14 `std::exchange`；GCC 6.4 `utility:252-256` / `bits/move.h:139-148`）；C++98 无模板默认实参/右值引用 | GCC 6.4：`template<typename _Tp, typename _Up = _Tp> _Tp exchange(_Tp&, _Up&&)`。本库 C++11+ 档同形泛型入口（`move.hpp:1438-1450`：`U = T` 默认实参、`exchange_forward_enable` 排除 tag/rvalue、同型自交换保护、`static_cast<U&&>` 转发）；C++98 档保留 `exchange(T&, const T&)`（#22）与载体入口（#23）。行为：异型赋值（`AssignFromInt& = int`）、显式 `<T, U>`/`<T, U&>`、同型右值自交换只取旧值、`{}` 默认新值、`nullptr` 空指针合法；`0` 不冒充空指针、不可赋值异型/错配 tag 无匹配；tag 新值仍由 #23 承担（返回 `rvalue<T>`）。 | `tests/cxx14/move/move_cxx14_type_member_attrs_test.cpp:294`/`:353`/`:400` + 顶部静态断言矩阵（返回类型/转发）；负向 #22–#24（`tests/negative/move/neg_exchange_*.cpp`） |
## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/move/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module move`）。

## 3. 负向测试清单（23 条，全部 PASS）

运行：`python3 tools/run_negative_tests.py --repo . --module move --cxx g++` / `--cxx clang++` → 23/23 PASS（两编译器；1.1.11 删 N3 #15 后 23 条 = N1 13 + N2 10 + N3 0；1.1.9 新增 #18–#21 与 1.1.10 新增 #22–#24 均 `NEG-STD: c++14`，既有 17 条口径不变）。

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
| 16 | 1.1.8 对齐属性证据（C++14）：`rvalue<T>` 对齐桶上限 256，`alignas(512)` 类型进入载体须实例化期拒绝（不静默截断对齐） | `neg_move_rvalue_align_over_256_bucket.cpp` | `incomplete type\|implicit instantiation of undefined template\|undefined template` | 编译失败 |
| 17 | 1.1.8 TLS 证据（C++14）：`thread_local const T` 仍为 const 对象，`rvalue<T>` 窃取入口拒绝 const 源（载体不做 `const_cast` 窃取） | `neg_move_tls_const_not_movable.cpp` | `discards qualifiers\|no matching constructor\|no matching function\|cannot bind\|would lose const qualifier` | 编译失败 |
| 18 | 1.1.9 A 约束（C++14）：`tag<Base>(tag<Derived>(d), 0)` 越权第二实参不得被默认实参吸收（P0） | `neg_move_tag_convert_extra_arg.cpp` | `no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败 |
| 19 | 1.1.9 A 约束（C++14）：`tag<Base>(tag<Derived>(d), {})` 花括号第二实参不得借私有默认构造通过（P0） | `neg_move_tag_convert_brace_arg.cpp` | `private\|no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败 |
| 20 | 1.1.9 A 约束（C++14）：`tag<Base>(tag<Derived>(d), nullptr)` 指针第二实参不得被默认实参吸收（P0） | `neg_move_tag_convert_nullptr_arg.cpp` | `no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败 |
| 21 | 1.1.9 B 边界（C++14）：无继承关系的 `tag<Other>` 不得转换为 `tag<Base>`（SFINAE 删除） | `neg_move_tag_convert_not_convertible.cpp` | `no matching function\|no matching constructor\|no known conversion\|cannot convert` | 编译失败 |
| 22 | 1.1.10 B 边界（C++14）：泛型 `exchange` 以 `U&&` 转发新值，不把整数 `0` 吸成空指针常量（与 `std::exchange(p, 0)` 失败面一致；空指针写 `nullptr`） | `neg_exchange_null_pointer_literal.cpp` | `invalid conversion\|incompatible integer\|no matching function\|no viable conversion` | 编译失败 |
| 23 | 1.1.10 B 边界（C++14）：泛型转发 `U&&` 不解救不可由新值赋值的目标（纯拷贝类型 `exchange(target, 5)`） | `neg_exchange_heterogeneous_not_assignable.cpp` | `no match for\|no viable overloaded\|no matching function` | 编译失败 |
| 24 | 1.1.10 B 边界（C++14）：tag/rvalue 新值被泛型入口排除；新值标签类型与目标不匹配时无匹配（载体入口仍只在同 T 时可用） | `neg_exchange_mismatched_tag_rejected.cpp` | `no matching function\|no match for\|no type named` | 编译失败 |

> 1.1.8 复核时 `tests/negative/move/` 共 **17 条**负向用例（既有 15 条 + 新增 2 条：`#16` 以 `aligned_storage` 主模板未定义（incomplete type）锁定 `rvalue<T>` 对齐桶上限 256、超桶对齐不静默截断；`#17` 以 const 限定/无匹配构造锁定 `thread_local const T` 不可被 `rvalue<T>` 窃取、载体不绕过 const），全部 `run_negative_tests.py --module move` PASS（g++/clang++ 两编译器，见 §12）；新增用例声明 `NEG-STD: c++14`，既有 12 条 C++98 口径不变、#13–#17 为 C++14 口径。
>
> 1.1.9 复核时 `tests/negative/move/` 共 **21 条**负向用例（既有 17 条 + 新增 #18–#21：`#18` 额外 `0`、`#19` 花括号 `{}`、`#20` `nullptr` 第二实参借默认实参吸收 P0 的三条锁定；`#21` 非派生 `tag<Other>` 转换的 B 边界锁定），均声明 `NEG-STD: c++14`，`run_negative_tests.py --module move --cxx g++`/`clang++` 各 **21/21 PASS**（见 §13）。
>
> 1.1.10 复核时 `tests/negative/move/` 共 **24 条**负向用例（既有 21 条 + 新增 #22–#24：`#22` `0` 不冒充空指针、`#23` 异型不可赋值无匹配、`#24` 错配 tag 被泛型入口排除的三条 B4 锁定），新增 3 条均声明 `NEG-STD: c++14`，`run_negative_tests.py --module move --cxx g++`/`clang++` 各 **24/24 PASS**（见 §14）。
>
> 1.1.11 复核时 `tests/negative/move/` 共 **23 条**负向用例（既有 24 条中删 N3 `#15` `neg_move_tag_void_ctor_private.cpp` 后 23 条；编号沿用不重排）：N1 = 13 条（#4/#5/#7/#10/#13/#14/#18–#21/#22–#24，标准禁止或 std 对拍拒绝）、N2 = 10 条（#1/#2/#3/#6/#8/#9/#11/#12/#16/#17，C++14 对拍合法但本库为 C++98 载体边界）、N3 = 0 条。23 条均带 `1.1.11 N1/N2 依据` 注释；`run_negative_tests.py --module move --cxx g++`/`clang++` 各 **23/23 PASS**（见 §15）。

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
4. **已知逃逸边界（历史报告“存疑”项的负向/正向锁定）**：`rvalue(T*)` 构造中 `delete __p` 在 try/catch 之外（`move.hpp:544/:550` 登记的 EH 臂；1.1.9 插入 P0 载体后行号重定位，原引 470 一带）；若 T 析构违反契约抛异常，异常逸出构造函数且已窃取对象泄漏（触发条件是析构违约，属契约外，仍由 `move.coverage-exceptions` 登记该 EH 臂，未伪装成测试覆盖）。空载体的 `move()/fwd()` 后消费是契约外用法（#30 登记）。
5. **对齐/over-aligned**：载体就地存储复用 `detail/aligned_storage`（`aligned_buffer<T>` 经 `platform/support/aligned_buffer.hpp` 转发；对齐桶 1/2/4/8/16/32/64/128/256）；`rvalue<T>` 的 `alignof` 等于 `alignof(T)`、`get()` 返回对象地址按 `alignof(T)` 对齐，桶外（如 `alignas(512)`）/非法对齐在实例化期由 `aligned_storage` 主模板声明未定义拒绝（负向 #16，`1.1.8` 锁定）。**B 环境边界**：C++14 全局 `new` 只保证 `max_align_t`，over-aligned T 的堆路径（`release()` 的 `new T`、`make_rvalue_copy` 的 `new T`，以及用户 `new T` 后交 `make_rvalue` 接管）的对齐是 C++17 前的环境级限制（非本模块缺陷）：实测 g++ 15.2.0 `new T` 返回地址不满足对齐（`%align != 0`），clang++ 22.1.2 恰好对齐但非标准保证；且 GCC `-Wall` 隐含 `-Waligned-new=`，在 `new T` 实例化点（`move.hpp:384/:391` 经 `steal_dispatch`、`:728` 经 `make_rvalue_copy`；1.1.9 行号重定位）告警、`-Werror` 严格档下用户编译失败，GCC 不接受 `#pragma GCC diagnostic ignored "-Waligned-new"`（`attributes.hpp` 1c 已登记）；Clang 由 `CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW()` 压住。载体就地使用不受影响（始终对齐，本模块测试在 `max_align_t` 级堆路径与 1..256 载体对齐上断言）。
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
11. **1.1.8 标准属性/对齐/TLS 边界（`task-198`）**：①标准属性——`[[noreturn]]` 在 move 公开面无适用消费点（`swap`/`exchange` 可抛、无“永不返回/终止”函数；`tag<void>` 私有构造非 `noreturn`），`[[deprecated]]`/`[[carries_dependency]]` 无任何消费点（无废弃 API、无依赖链/原子转发）；C++98 档 `[[...]]` 拼写不可用（T0 `CXX14_NORETURN` 回退 `__attribute__((noreturn))/__declspec(noreturn)`，move 0 引用），不新增无消费点宏。②对齐——`tag<T>` 只存 `T*`（对齐为指针）；`rvalue<T>` 就地存储对齐见 §6.5；over-256 对齐由负向 #16 锁定拒绝。③TLS——move 公开面 0 个 `thread_local` API，库头/目录内 0 个 `thread_local`/`__thread`/`pthread_key_*`/`FlsAlloc` 载体（内部 TLS 载体位于 `concurrency`/`platform` 层：`os/posix/gthread.hpp` 的 `pthread_key_t`、`os/win32/gthread.hpp` 的 `FlsAlloc`），C++98 无 `thread_local` 关键字；不新增公开 TLS API、不伪造。④`tag<T>` 与 `fwd`/`forward` 的裸左值入口不存储对象，无对齐要求；`rvalue<T>` 是唯一持有式载体，承担全部 `alignas`/对齐义务。详见 `docs/验证/1.1.8/move.md`。
12. **1.1.9 声明与链接边界（`task-232`）**：①P0（默认实参吸参）——`tag` 转换构造旧写法 `enable_if<...>::type* = 0` 允许 C++14 显式第二实参 `(tag<Derived>, 0)`/`(..., nullptr)` 借默认实参完成调用，`(td, {})` 经空指针初始化通过，与 C++14 参照式 `Base&& r(std::move(d), ...)`（二参皆不可构造）不一致；已改 `move_detail::__tag_ctor_pass` 类类型默认实参（`move.hpp:119-125`：空类、默认/拷贝构造私有、`friend tag<...>`；转换构造 `move.hpp:480-487`），合法单参/派生→基类/标签/载体切片保持，越权二参/花括号/非派生被拒；见 §1.4 B1、§13、`docs/验证/1.1.9/move.md`。②声明/链接——自由函数全 `inline`/模板头内定义；无 `extern "C"`/`extern template`/显式实例化/匿名命名空间/`using namespace`/命名空间 `static`/类外静态数据成员定义/隐藏友元泄漏；`using` 13 处（minimal 7 别名 + `aligned_buffer` + adl 探针 2 声明）；`friend` 仅 `template<typename> friend class ::cxx14::tag;`；内部默认模板实参 2 处（`tag_address_of`、`has_adl_swap_impl`，非公开 API）；函数局部静态/模板实例化/inline 函数跨 TU 同一实体（2-TU 锁定）；`tag<void>` 惰性特化私有构造不泄漏。③noexcept 面见 B3（`swap`/`exchange` 既有 X-1 边界不升级，`exchange` 与 GCC 6.4 `utility:252-256` 同形；`move`/`forward`/`move_if_noexcept` 与 GCC 6.4 `bits/move.h:78-123` 一致）。④TLS 0/属性 0（1.1.8 结论沿用）；C 类 5 项沿用（§1 #24–#27、#29）。⑤`move_traits`/`swap`/`exchange` 行为回归两编译器全绿。

13. **1.1.10 类型 / 成员 / 模板属性审查（`task-252`）**：①P0——`exchange` 缺 C++14 标准形态 `template<class T, class U = T> T exchange(T&, U&&)`；旧版仅载体/`const T&` 入口，异型赋值、显式 `<T,U>`、同型右值、`int*`+`nullptr` 等标准合法调用不可编译，`exchange(p, 0)` 语义与 std 不同。已补 C++11+ 泛型入口（`move.hpp:1438-1450`：`U = T` 默认实参、`exchange_forward_enable` 排除 tag/rvalue、同型自交换保护、`U&&` 转发；旧 `exchange(T&, const T&)` 仅 C++98 档保留）；见 §1.4 B4、§14、`docs/验证/1.1.10/move.md`。②P2——`tag<void>` 占位原仅私有默认构造，隐式拷贝构造/拷贝赋值公开，使 `is_copy_constructible`/`is_copy_assignable`/`is_move_constructible` 为真；已补私有只声明拷贝构造/拷贝赋值（`move.hpp:513-520`），`is_tag` 识别不变、仍不可构造（负向 #15 继续 PASS）。③类型属性面——`tag<T>` 仅存指针/非多态/非 final/平凡可拷贝、`tag<void>` 空类大小 1 且不可构造/拷贝/赋值、`rvalue<T>` 公开派生 `tag<T>`/非空/非多态/非 final/不可默认构造/可拷贝（复制即转移）、`move_traits<T>` 空类/可默认构造/派生自 `move_traits_base<T>`；`exchange` 返回类型与 `U` 转发矩阵 static_assert 锁定。④B 边界——B4 泛型入口默认实参/转发约束、`0` 不冒充空指针、tag 新值仍由载体入口承担；既有 B1–B3 行号按 1.1.10 版更新（B1 `:121-127`/`:483-490`；B2 `:259`/`:1103-1104`/`:127`/`:183`/`:1128`/`:513-520`；B3 泛型入口无 `noexcept`）。⑤负向 #22–#24 锁定（`0` 空指针、不可赋值异型、错配 tag）；既有 21 条不回退。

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
- [x] 1.1.8 标准属性/对齐/TLS 审查：**P0 = 0**（`include/cxx14/move/move.hpp` 0 改动）；新增 `tests/cxx14/move/move_cxx14_align_tls_test.cpp`（562 行 / 5 TEST / 48 条 `static_assert` / 73 `EXPECT_EQ` + 34 `EXPECT_TRUE` + 4 `EXPECT_NE` + 1 `ASSERT_TRUE`）与负向 `#16/#17`；cxx14 **6 TU / 23 TEST**、unit 12 TU+1 辅助 / 113 TEST、负向 **17/17 PASS**（g++/clang++ 严格档）、对齐桶 1..256 两编译器实测 + over-256 实例化拒绝锁定；`check_contract_refs --module move`（133 标记/17 文件，新 TU 无契约标记）PASS、`test_purity --module move --gate` FAIL 0；详见 §12 与 `docs/验证/1.1.8/move.md`
- [x] 1.1.9 声明与链接审查（`task-232`）：**P0 = 1 已修**（`move.hpp` 净 +21/−1 行，1343→1363 行；`__tag_ctor_pass` 默认实参载体）；新增 `tests/cxx14/move/move_cxx14_link_odr_test.cpp`（301 行 / 5 TEST / 25 `static_assert` / 52 gtest 断言 / 3 标记）+ `_tu2.cpp`（131 行）、`tests/unit/move/move_linkage_odr_test.cpp`（217 行 / 4 TEST / 58 断言 / 2 标记）+ `_tu2.cpp`（131 行）+ 共享头 `move_linkage_shared.hpp`（107 行）、负向 #18–#21；cxx14 **7 测试 TU + 1 辅助 / 28 TEST**、unit **13 测试 TU + 2 辅助 + 1 共享头 / 117 TEST**、负向 **21/21 PASS**（两编译器严格档）；独立 Ninja `ctest -R move -E algorithm` **27/27 PASS**；`check_contract_refs --module move` 5/5（A/B 30、B 边界 3、标记 138/19 文件）；`test_purity --module move --gate` 16/16；详见 §13 与 `docs/验证/1.1.9/move.md`
- [x] 1.1.10 类型/成员/模板属性审查（`task-252`）：**P0 = 1 已修**（`move.hpp` 1363→1457 行：C++11+ 泛型 `exchange(T&, U&&)` 统一入口；`tag<void>` 拷贝/赋值私有补齐；`__tag_ctor_pass` 无改动）+ **P2 = 1**；新增 `tests/cxx14/move/move_cxx14_type_member_attrs_test.cpp`（456 行 / 5 TEST / 58 `static_assert` / 61 断言 / 10 标记）与负向 #22–#24；cxx14 **8 测试 TU + 1 辅助 / 33 TEST**、unit 13 TU + 2 辅助 + 1 共享头 / 117 TEST 不变、负向 **24/24 PASS**（两编译器严格档）；独立 ctest move **21/21 PASS**；`check_contract_refs --module move` 5/5（A/B 31、B 边界 4、标记 148/20 文件）；`test_purity --module move --gate` 16/16；详见 §14 与 `docs/验证/1.1.10/move.md`
- [x] 1.1.11 负向测试分类修订（`task-274`）：**P0 = 0**（`include/cxx14/move/move.hpp` 0 改动）；24 条负向分类为 N1 13 + N2 10 + N3 1，删 N3 #15（`neg_move_tag_void_ctor_private.cpp`，标签访问控制路径由正测 `move_cxx14_virtual_final_test.cpp:214`、`move_cxx14_link_odr_test.cpp:126-130` 锁定）后 **23 条（N1 13 + N2 10 + N3 0）**；23 条补 `1.1.11 N1/N2 依据` 注释；std 对拍探针 `/home/wpx/桌面/tmp/cxx14-110b-8/probe/move_1111/`（N1 全 rc=1、N2 全 rc=0；`p_tls_const` clang rc=0、g++ 仅 `-Werror=redundant-move`）；负向 **23/23 PASS**（g++/clang++ 严格档）；cxx14/move **8 TU + 1 辅助 / 33 TEST**、unit/move **13 TU + 2 辅助 + 1 共享头 / 117 TEST** 不变；`check_contract_refs --module move` 5/5；`test_purity --module move --gate` 16/16；详见 §15 与 `docs/验证/1.1.11/move.md`


## 14. 1.1.10 类型 / 成员 / 模板属性审查（worker w118b-8，task-252）

> 范围：`include/cxx14/move/move.hpp`、`tests/{unit,cxx14,negative}/move/`；口径 `docs/1.1.10计划书.md`、`接口属性审查范围.md`（1.1.10 类型/成员/模板属性维度）、`docs/铁面测试规范.md`；逐项证据与实测命令输出见 `docs/验证/1.1.10/move.md`。

- **结论**：**P0 = 1（已修）**、**P1 = 0**、**P2 = 1（已修）**；新增 B 边界 1 条（B4）；既有 B1–B3 行号按 1.1.10 版更新；C 类 5 项沿用（§1 #24–#27、#29）；1.1.5–1.1.9 结论不回退。
- **P0（已修）**：`exchange` 缺 C++14 `[utility.exchange]` 标准形态 `template<class T, class U = T> T exchange(T&, U&&)`（GCC 6.4 `utility:252-256` / `bits/move.h:139-148`）。基线仅 `exchange(T&, const T&)`（C++98 拷贝入口）与 `exchange(T&, const tag<T>&)`（载体入口）：异型可赋值新值（`AssignFromInt& = int`）、显式 `<T,U>`/`<T,U&>`、同型右值新值、`int*` 配 `nullptr` 均无法编译；`exchange(p, 0)` 不可编译（std 同）而旧 generic/默认实参语义不同。修复：C++11+ 档反射一个泛型入口（`move.hpp:1438-1450`，`U = T`、`exchange_forward_enable` 排除 tag/rvalue、同型地址自交换保护、`static_cast<U&&>` 赋值、`move_if_noexcept` 取旧值）；旧 `exchange(T&, const T&)` 包入 `#if !CXX14_TT_CXX11` 仅 C++98 档保留；tag/rvalue 新值仍由载体入口处理（`:1419` 起）。
- **P2（已修）**：`tag<void>` 占位原只私有默认构造、隐式拷贝构造/赋值公开；已补私有只声明 `tag(const tag<void>&)` / `operator=(const tag<void>&)`（`move.hpp:513-520`），`is_copy_constructible`/`is_copy_assignable`/`is_move_constructible` 归 0；`is_tag`/空类/size 1/不可默认构造保持不变，负向 #15 继续 PASS。
- **类型/成员属性实测**（g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 严格档，新 TU 静态断言 + 运行期）：`tag<int>` size 8/align 8（= `int*`）、非空、非多态、非 final、has_virtual_destructor=0、trivially_copyable=1、standard_layout=1、不可默认构造、可拷贝；`tag<void>` 空类 size 1/align 1、不可默认/拷贝/移动构造、不可拷贝赋值、is_tag=1；`rvalue<int>` size 16/align 8、公开派生 `tag<int>`、非空、非多态、非 final、不可默认构造、可拷贝（复制即转移）、非平凡可拷贝；`move_traits<T>` 空类、trivially_copyable=1、standard_layout=1、可默认构造、派生自 `move_traits_base<T>`，`nothrow_move` 有 tag 构造=1/纯拷贝=0。
- **新增测试**：`tests/cxx14/move/move_cxx14_type_member_attrs_test.cpp`（456 行 / 5 TEST `:294/:353/:400/:418/:445` / 58 `static_assert` / 61 gtest 断言（47 `EXPECT_EQ` + 14 `EXPECT_TRUE`）/ 10 个 `// CONTRACT:` 标记）；覆盖 §1 行 4/8/9/23/36、§1.4 B3/B4。**负向新增 3 条**（§3 #22–#24，均 `NEG-STD: c++14`）。
- **验证**（独立构建/临时目录 `/home/wpx/桌面/tmp/cxx14-110b-move`、CMake/Ninja `/home/wpx/桌面/tmp/cxx14-110b-cmake-error`；所有编译/运行经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`）：新 TU 严格档 g++/clang++ 各 **5/5 PASS**；unit/move 13 TU+2 辅助 **117/117 PASS**、cxx14/move 8 TU+1 辅助 **33/33 PASS**（两编译器）；负向 **24/24 PASS**（两编译器，含新增 3 条）；独立 ctest `-L cxx14_module_move` **21/21 PASS（100%）**；`check_contract_refs --module move` **5/5 PASS**（A/B 31、B 边界 4、标记 148/20 文件）；`test_purity --module move --gate` **16/16 PASS**；`check_test_includes`/`check_license_headers`/`layer_guard`/`platform_guard`/`git diff --check` 见 `docs/验证/1.1.10/move.md`。
- **未执行**：三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）、GCC 6.4 实机、全仓全量 ctest、`-fno-exceptions` 重跑、覆盖率门禁、ASan/UBSan/valgrind、`-m32`、链接期 ODR 冲突负向（负向仅 `-c`）；C++98 档行为回归由既有 C++98 unit/负向覆盖。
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

## 12. 1.1.8 标准属性/对齐/TLS 审查（task-198，worker-w118b-6）

- **范围与基线**：`include/cxx14/move/move.hpp`（1343 行；**库文件仅注释更正 +5/−4（净 +1），无功能改动**）及 `tests/{cxx14,unit,negative}/move/**`、本契约、`docs/验证/1.1.8/move.md`。基准 `third_party/gcc-6.4/`（`bits/move.h`/`utility`/`type_traits`）：move 族（`move`/`move_if_noexcept`/`forward`/`swap`/`exchange`）在 GCC 6.4 无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`、无 `alignas`/`alignof` 用法、无 TLS；`std::aligned_storage` 支持任意 2 的幂对齐，本库载体受 `type_traits` 对齐桶 1..256 约束（超桶在实例化期硬错）。
- **标准属性（A/B/C）**：`[[noreturn]]` 适用点 0（`move`/`move_if_noexcept`/`fwd`/`forward` 非永不返回；`swap`/`exchange` 异常透传；载体析构不标 `noreturn`）；`[[deprecated]]` 0 消费点（无废弃 API）；`[[carries_dependency]]` 0 消费点（无依赖链/原子转发）。C++98 档无标准属性拼写（T0 `CXX14_NORETURN` 回退扩展，move 0 引用）；**不新增**无消费点宏，登记 B/C。
- **对齐（A/B）**：`tag<T>` 仅存 `T*`；`rvalue<T>` 就地存储 `aligned_buffer<T>`（对齐桶 1/2/4/8/16/32/64/128/256，`alignof(rvalue<T>) == alignof(T)`、`sizeof(rvalue<T>)` 按桶取整）；`make_rvalue` 接管堆对象、`make_rvalue_copy`/`release` 的堆分配只保证 `max_align_t`（C++14 全局 `new`；over-aligned 堆路径属 B 环境边界，负向 #16 锁定超桶实例化拒绝）。实测 g++ 15.2.0 / clang++ 22.1.2 严格档：桶 1..256 对齐断言全过；i386 `-m32` 探针载体对齐 `%16/%64/%256 == 0` 通过。
- **TLS（B/C）**：move 公开面 0 个 `thread_local` API；目录内 0 个 TLS 载体（`thread_local`/`__thread`/`pthread_key*`/`FlsAlloc` 均为 0 命中）；内部 TLS 载体在 `concurrency`/`platform` 层（`gthread.hpp` POSIX `pthread_key_t` / Win32 `FlsAlloc`），不属 move 写域；不新增公开 TLS API。C++14 `thread_local const T` 仍为 const（负向 #17 锁定 `rvalue<T>` 不窃取 const TLS 对象）；`thread_local T` 的 `swap`/`exchange`/`move` 与普通对象一致（新 TU 第 5 个 TEST）。
- **P0 / P1 / P2**：**P0 = 0**（无库内修复；1.1.6 constexpr 与 1.1.7 多态结论均保持）；**P1 = 0**；**B 类登记 4 项**（B-1 标准属性 C++98 拼写边界/T0 回退扩展、B-2 对齐桶 256 上限（跨模块 `type_traits`，over-256 实例化拒绝）、B-3 over-aligned 堆路径环境限制 + GCC `-Waligned-new`、B-4 TLS 无内部载体/C++98 无 `thread_local`）；**C 类 3 项**（`[[deprecated]]` 不提供、`[[carries_dependency]]` 不提供、公开 TLS API 不提供）；**P2 = 4**（新增 cxx14 对齐/TLS TU、新增负向 #16/#17、本契约同步、新建 `docs/验证/1.1.8/move.md`）。
- **测试与验证**：`tests/cxx14/move/move_cxx14_align_tls_test.cpp`（562 行 / 5 TEST / 48 条 `static_assert` / 73 `EXPECT_EQ` + 34 `EXPECT_TRUE` + 4 `EXPECT_NE` + 1 `ASSERT_TRUE`；g++/clang++ 严格档 5/5 PASS、0 告警）；`tests/cxx14/move/` 合计 **6 TU / 23 TEST**；负向 `#16`（`neg_move_rvalue_align_over_256_bucket.cpp`，30 行）、`#17`（`neg_move_tls_const_not_movable.cpp`，44 行）均 `NEG-STD: c++14`，g++/clang++ `run_negative_tests.py --module move` **17/17 PASS**；独立 CMake `ctest` move 子集 19 目标全 PASS（cxx14 6 + unit_move 12 + integration 1；move 相关 23+113+2 TEST）；`check_contract_refs --module move` PASS（5/5，133 标记/17 文件）；`test_purity --module move --gate` FAIL 0（16 项）；`git diff --check` rc=0。GCC 6.4 仅源码对照未实机运行；三机/六机未重跑（本机验证）。
- **报告**：`docs/验证/1.1.8/move.md`（头部表 + §0–§9：摘要、范围与口径、C++14 规范清单与对照、审计方法与证据、P0 判定、P1/B/C 登记、P2 与测试、验证命令与结果、跨模块登记与风险、未执行声明与结论）。

---

## 13. 1.1.9 声明与链接审查（worker w118b-8，task-232）

> 范围：`include/cxx14/move/move.hpp`、`tests/{unit,cxx14,negative}/move/`；口径 `接口属性审查范围.md` §6、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`；逐项证据与命令输出见 `docs/验证/1.1.9/move.md`。

- **结论**：**P0 1 项（已修：`move.hpp` 净 +21/−1 行，1343→1363 行）**、P1 0 项、P2 4 项；B 边界 3 项（B1 P0 修复约束载体、B2 声明/链接 C++98 载体、B3 noexcept 面与既有 X-1 边界）；C 类 5 项沿用（§1 #24–#27、#29）；TLS 0 新增；1.1.5/1.1.6/1.1.7/1.1.8 结论不回退。
- **声明/链接审计**：`extern`/`extern "C"`/`extern template`/显式实例化/匿名命名空间/`using namespace`/命名空间作用域 `static`/类外静态数据成员定义/`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 均 0 命中；自由函数全部 `inline`（`make_rvalue`/`make_rvalue_copy`/`move` 各重载/`move_if_noexcept`/`fwd`/`forward`/`swap`/`exchange`）或模板头内定义，无类外定义/隐藏友元泄漏；`using` 13 处（minimal 7 别名 `:97-103` + `aligned_buffer` `:256` + adl 探针 `using a::swap; using b::swap;` `:1096-1097` 仅声明不定义）；`friend` 仅 `template<typename> friend class ::cxx14::tag;`（`:124`，`__tag_ctor_pass` 访问）；内部默认模板实参 2 处（`tag_address_of` `:179`、`has_adl_swap_impl` `:1120`，非公开 API）；公开默认实参仅转换构造约束载体 `__tag_ctor_pass()`（`:486`）；`tag<void>` 惰性特化私有未定义构造（`:508-516`，FIND-MOVE-003）；无 `[[...]]`/`__attribute__`/`virtual`/`override`/`final`/`noreturn`/`deprecated`/`carries_dependency`，无 `__cplusplus`/`_MSC_VER`/`__GNUC__`/`__clang__` 极性分支（0 命中）。
- **P0（已修）**：`tag` 转换构造旧写法 `enable_if<is_convertible<...>, ...>::type* = 0`（基线 1343 行版 `move.hpp:462-468`；现 `:480-487`）在 C++14 下可被显式第二实参 `(tag<Derived>(d), 0)`、`(..., nullptr)` 借默认实参完成调用，`(td, {})` 经空指针初始化通过；与 C++14 参照式 `Base&& r(std::move(d), 0)`（二参不可构造）不一致。改 `move_detail::__tag_ctor_pass` 类类型默认实参（`move.hpp:119-125`：空类、默认/拷贝构造私有、`friend tag<...>`；转换构造 `:480-487` 的 `= move_detail::__tag_ctor_pass()`）；合法单参/派生→基类/标签/载体切片保持，越权二参/花括号/非派生被拒。
- **新增测试**：C++98 `tests/unit/move/move_linkage_odr_test.cpp`（217 行 / 4 TEST / 58 gtest 断言 / 2 标记）+ `_tu2.cpp`（131 行）+ 共享头 `move_linkage_shared.hpp`（107 行）；C++14 `tests/cxx14/move/move_cxx14_link_odr_test.cpp`（301 行 / 5 TEST / 25 `static_assert` / 52 gtest 断言 / 3 标记）+ `_tu2.cpp`（131 行）；负向 4 条（§3 #18–#21）；既有测试 0 改动。
- **验证**（本机 g++ 15.2.0 / clang++ 22.1.2；独立目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-8`，所有编译/运行经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 串行）：严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）unit/move 13 测试 TU + 2 辅助 TU **117/117 PASS**、cxx14/move 7 测试 TU + 1 辅助 **28/28 PASS**（两编译器均 0 告警）；负向 **21/21 PASS**（g++/clang++）；独立 Ninja `ctest -R move -E algorithm` **27/27 PASS**；`check_contract_refs --module move` 5/5（A/B 30、B 边界 3、标记 138/19 文件）；`test_purity --module move --gate` 16/16；`check_test_includes` move 0 违规；`check_license_headers` move 0 违规（全局 bad=2 属 `tests/cxx14/atomic/` 并行 worker）；`layer_guard`/`platform_guard`/`git diff --check` PASS。
- **未执行**：全仓全量 ctest、三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）、GCC 6.4 实机、`-fno-exceptions` 重跑、覆盖率门禁、链接期 ODR 冲突负向（负向仅 `-c`；2-TU 链接成功为 ODR 正向证据）、ASan/UBSan/valgrind、`-m32`（沿用 1.1.8 结论/由 lead 收口）。
- **交接口径**：本轮不改 `functional/bind.hpp`、`src/libs.cpp`、`function_objects.hpp`、`detail/container/functional.hpp`；不改 `docs/验证/1.1.9/README.md`（索引由 lead 收口）；`tests/cxx14/atomic/` 两条许可头缺失为并行 worker 文件，未越界修改。

## 15. 1.1.11 负向测试分类修订（worker w118b-8，task-274）

> 范围：`tests/negative/move/`（24 条 → 23 条）、`docs/test-contract/move.md`、`docs/验证/1.1.11/move.md`；库文件 `include/cxx14/move/move.hpp` **0 改动**（1,457 行不变）；口径 `docs/1.1.11计划书.md` §2.1（N1/N2/N3）、`接口属性审查范围.md` §7、`docs/铁面测试规范.md`；逐项证据与实测命令输出见 `docs/验证/1.1.11/move.md`。

- **结论**：**P0 = 0**、**P1 = 0**、**P2 = 1（负向分类/删 N3 已落）**；24 条既有负向按 1.1.11 口径重分类为 **N1 13 + N2 10 + N3 1**，删 N3 #15 后 **23 条 = N1 13 + N2 10 + N3 0**；既有 B1–B4、C 类 5 项、1.1.5–1.1.10 结论不回退。
- **N1（13 条，标准禁止/不提供或 std 对拍拒绝）**：`#4` tag 显式构造不得隐式转换（`[class.conv.ctor]`/`[dcl.init.ref]`；std 对拍 `int&& r = lvalue` 失败）；`#5` const 对象 swap（`[swappable.requirements]`；`std::swap(const&,const&)` 失败）；`#7` 无可访问拷贝且无 tag 入口者不可 swap（`std::swap` 同失败）；`#10` volatile 结果不可消费（`std::move(volatile T&)` 后构造/绑定 `T&&` 在 std 同样失败）；`#13/#14` 非多态 `tag`/`rvalue` 的 `dynamic_cast` 源类型必须多态（`[expr.dynamic.cast]`/6；std 非多态 `dynamic_cast<void*>` 失败）；`#18` extra 0、`#19` brace `{}`、`#20` nullptr、`#21` 非派生 `tag<Other>`（C++14 参照式 `Base&& r(std::move(d), ...)` 与 `Base&& r(std::move(o))` 均无匹配）；`#22` `std::exchange(p, 0)` 失败、`#23` `std::exchange(target, 5)` 失败、`#24` `std::exchange` 新值须可赋值（错配 tag 无匹配）。
- **N2（10 条，C++14 合法但本库为 C++98 载体/交付形态边界）**：`#1` 字面量 move、`#2` 类临时量 move、`#3` `rvalue<T&>` 引用载体不提供、`#6` swap 标量（`std::swap(int&,int&)` 合法，本库用 `std::swap`/手动交换）、`#8` move 纯拷贝消费（C++14 合法拷贝，本库载体无拷贝消费入口）、`#9` exchange 纯拷贝 tag 入口（C++14 合法拷贝赋值，本库 tag 入口要求 tag 赋值，改拷贝入口 `exchange(a,b)`）、`#11` move-only + `nothrow_move=0` 拷贝回退（C++14 声明 `noexcept` 移动即返回 `T&&`，本库公开申报位制）、`#12` `forward<int&>` 完美转发（C++14 合法，C++98 无引用折叠，用 tag/载体/裸左值）、`#16` `alignas(512)` 超 256 对齐桶（C++14 栈对象合法；本库载体桶上限 256，改堆/直接对象/对齐存储，C14 环境边界 §6.5）、`#17` `thread_local const T` 不可被 `rvalue` 窃取（C++14 `T y(std::move(c))` 合法拷贝，本库载体不做 `const_cast`；直接拷贝/传 const 引用）。
- **N3（1 条，删除）**：`#15` `neg_move_tag_void_ctor_private.cpp` 仅锁 `tag<void>` 私有默认构造访问路径；C++14 无 `tag<void>` 对象，“不可构造”已由正测 `tests/cxx14/move/move_cxx14_virtual_final_test.cpp:214`、`tests/cxx14/move/move_cxx14_link_odr_test.cpp:126-130` 锁定，删除后 N3 = 0、编号不重排。原 N3 删除使 `tests/negative/move/` 24 → **23 条**。
- **std 对拍与注释**：探针目录 `/home/wpx/桌面/tmp/cxx14-110b-8/probe/move_1111/`（`p_*.cpp` + `run.sh`，严格档 g++/clang++）：N1 对拍 std 全 rc=1（`p_exchange0`、`p_exchange_hetero`、`p_exchange_mismatch`、`p_swap_const`、`p_swap_nocopy`、`p_volatile`、`p_nonpoly`、`p_implicit_rvref`、`p_tls_const_ref`）；N2 对拍 std 全 rc=0（`p_move_literal`、`p_move_temp`、`p_swap_scalar`、`p_purecopy_consume`、`p_exchange_purecopy_tag`、`p_move_if_noexcept_moveonly`、`p_forward_intref`、`p_align_over256`）；`p_tls_const` clang rc=0、g++ rc=1 仅 `-Werror=redundant-move`（去 `-Werror` rc=0）。23 条负向均加一行 `1.1.11 N1/N2 依据` 注释（N1 引条款+std 对拍 rc=1；N2 引 C++14 合法面+替代写法），既有 `NEG-STD`/`NEG-EXPECT`/`NEG-LINE` 未改。
- **改动文件**：删 `tests/negative/move/neg_move_tag_void_ctor_private.cpp`；改 `tests/negative/move/` 其余 23 条（仅增依据注释、行号顺延）；改 `docs/test-contract/move.md`（§0、§3、§7、§15）；新增 `docs/验证/1.1.11/move.md`。**库文件 0 改动**。
- **验证**（本机 g++ 15.2.0 / clang++ 22.1.2；独立构建/日志目录 `/home/wpx/桌面/tmp/cxx14-110b-8`、CMake `cxx14-110b-cmake-error`；所有编译/运行经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 串行）：负向 `run_negative_tests.py --repo . --module move --cxx g++`/`clang++` 各 **23/23 PASS**（FAIL 0）；`check_contract_refs --module move` **5/5 PASS**（A/B 31、B 边界 4、标记 148/20 文件）；`test_purity --module move --gate` **16/16 PASS**；`check_test_includes`/`check_license_headers`/`layer_guard`/`platform_guard`/`git diff --check` 见 `docs/验证/1.1.11/move.md`。
- **未执行/边界**：全仓全量 ctest、三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）、GCC 6.4 实机、ASan/UBSan/valgrind、链接期 ODR 冲突负向（负向仅 `-c`）；`tests/cxx14/atomic/` 两条许可头缺失为并行 worker 文件，未越界修改。
