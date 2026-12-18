# move —— 1.1.1 第一轮属性验证（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（属性族：**const · volatile · mutable**） |
| 模块 | `move`（公开头 1 个：`include/cxx14/move/move.hpp` 1260 行；私有 detail 3 个适配头） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/move` / `ver111/move` |
| 基线 | `11c465f3`（`cxx14_on_cxx98` 1.1.0，tag `1.1.0`） |
| C++14 参考 | vendored GCC 6.4：`third_party/gcc-6.4/include/c++/6/bits/move.h`（`std::move`/`forward`/`move_if_noexcept`/`swap`）、`.../6/utility`（`std::exchange`）；本机 g++ 15.2 `-std=c++14` 标准库 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径） |
| 审计维度 | const/volatile 成员与载体、**const 对象的 move/forward/swap 属性**、const 重载、`mutable`、返回/形参 cv、访问控制、特殊成员、explicit、noexcept/`throw()`、constexpr、ref 限定 |
| 结论 | **P0 = 0**；const 对象的 move/forward/swap/exchange 与 C++14 可观察语义一致（22 项编译矩阵 + 10 项签名级 cv 对拍 + 11 项新单测全绿）；**源码无改动**；P1 = 1 族（noexcept/`throw()` 缺省，登记不改）；P2 = 5 项（含本轮已补的 const 测试缺口） |
| 测试 | 新增 `tests/unit/move/const_volatile_test.cpp`（11 TEST；仅 include 模块聚合头 + 既有测试支持头） |
| 结果 | move 单元 ctest **9/9 PASS**（含新增 TU）；全量 ctest **248/248 PASS**；负向 move **12/12 PASS**；测试纯净度 **8/8 PASS**；契约对账 **5/5 PASS**；探针矩阵 **22/22 PASS**、签名对拍 **10/10** |
| 探针 | `/home/wpx/桌面/tmp/cxx14-111-probes-move/`：`run_move_const_probes.py` + `const_probe_matrix.log`（22 项）、`signature_probe.cpp`（10 项签名级 cv 对拍） |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.1 其他模块一致）**
  - **P0**：C++14 合法用法在 cxx14 不可用（**const 对象或 const API 不可用一律 P0**）；可编译但 const 传播/语义错误；const 成员缺失或非 const 误暴露。
  - **P1**：属性差异影响可观察行为（异常规格、常量求值、重载参与等），但 C++98 不可精确表达或影响面受限，登记不改。
  - **P2**：文档化边界、诊断/SFINAE 差异、测试/契约缺口、仅影响元数据（trivial/literal 等）。
  - **A / B / C / N/A**：A = 与 C++14 一致（或契约等价）；B = 已登记的 C++98 近似边界；C = 显式不提供（负向锁定）；N/A = C++14 公开面本来没有该维度。
- **对照方式（声明级 + 编译级 + 签名级三轨）**
  1. **声明级**：逐条对照 GCC 6.4 原文行号与 cxx14 行号（§2 表），重点是 const/volatile 响应的入口、载体 cv 语义、mutable 成员。
  2. **编译级**：`run_move_const_probes.py` 把 22 个 case 分别以 **std14 oracle**（`g++ -std=c++14`）与 **cxx14 目标档**（`g++ -std=c++98 -I include`）编译/运行（正向），或比较 ACCEPT/REJECT（负向）；**22/22 PASS**（§3）。
  3. **签名级**：用 `static_cast` 到精确函数指针类型，锁定 cxx14 const/volatile 重载的**返回类型与形参 cv**（`signature_probe.cpp`，**10/10 PASS**，§4）。
  4. **单测**：新增 11 个黑盒 TEST 固化 const/volatile/mutable 行为（§8）。

## 2. 审计矩阵

> 等级列：**P0** = 缺陷；**A** = 与 C++14/契约一致；**B** = 已登记近似边界；**C** = 显式不提供；**N/A** = C++14 无此维度。
> cxx14 行号 = `include/cxx14/move/move.hpp`；REF 行号 = vendored GCC 6.4。

### 2.1 const / volatile / mutable 核心面

| # | 维度 | API / 位置（cxx14 ← REF） | C++14 参考行为 | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | const 左值 `move` | 入口 ⑥ `move(T&)`：cxx14 `724-732` ← REF `bits/move.h:100-103` | `std::move(const T&)` → `const T&&`（可绑定/拷贝消费） | `const T&`（降级；消费端拷贝，源不变） | **A（const 可用）** / B（返回形态） | 单测 `ConstClassObjectDegradesToConstReference`；探针 `P move(const T&) 类类型按拷贝构造消费` |
| 2 | const 平凡对象 `move` | 同上（+ `is_trivial_for_move` `144-156`） | `const int&&`，按拷贝消费 | `const int&`，按拷贝消费 | A（可观察等价） | 单测 `TrivialConstObjectMoveCopies`；探针 `P move(const int&) 后按拷贝消费` |
| 3 | volatile 左值 `move` | 入口 ⑦ `move(T&)`：cxx14 `739-748` ← REF `bits/move.h:100-103` | `std::move(volatile T&)` → `volatile T&&`（平凡类型可按值消费；类类型不可消费） | `volatile T&`（no-op；平凡可消费、类不可消费，失败面一致） | **A（const/volatile 可用）** / B（返回形态） | 单测 `VolatileObjectDegradesToVolatileReference`；探针 `P move(volatile int&) 后按拷贝消费`、`N swap(volatile T&, volatile T&)（类）拒绝` |
| 4 | const volatile 左值 `move` | ⑥（`is_const<const volatile T>` 为真） | `const volatile T&&`；平凡类型可按值消费 | `const volatile T&`；平凡类型可按值消费（不丢 cv） | A / B（返回形态） | 单测 `ConstVolatileObjectKeepsCv`；探针 `P move(const volatile int&) 结果按值消费` |
| 5 | 数组 4 cv 形态 `move` | 入口 ⑤ `706-715` ← REF `bits/move.h:100-103` | `T(&&)[N]` 四 cv 形态 | `T(&)[N]` 四 cv 形态（原样返回引用；const 数组绑定 `const T(&)[N]` 可用；volatile 数组按 ⑦ 放宽为可绑定引用） | A（const 数组可用）/ B（返回形态） | 单测 `ConstVolatileArrayBindingForms`；探针 `P move(const 数组) 绑定 const 元素引用`、`E volatile 数组…` |
| 6 | const tag 载体 | ③ `move(const tag<T>&)`：`689-692`；`tag::get() const`：`398` | C++14 无 tag 类型（本库扩展） | `const tag<T>&` 可再次标记/`get()` 返回可写 `T&`（契约 #1：被标记对象必须允许被搬空）；`tag<const T>` 的 `get()` 返回 `const T&` | A（契约 #1） | 单测 `ConstTagSemanticsAndReferenceNormalization`；签名 `move_tag` |
| 7 | tag 引用标签 cv 归一 | `tag_value<T&>`：`169-180`（BUG-MOVE-005 回归面） | C++14 无 tag（引用折叠等价语义） | `tag<const T&>`/`tag<volatile T&>`/`tag<const volatile T&>` 均可实例化，`get()` 保留被引用对象 cv | A（契约 #3） | 单测 `ConstTagSemanticsAndReferenceNormalization`；探针 `E tag<const T&>/<volatile T&>/<const volatile T&> 可实例化` |
| 8 | const rvalue 载体 | ④ `move(const rvalue<T>&)`：`697-700`；`empty() const`：`581`；拷贝即转移 `rvalue(const rvalue&)`：`481` | C++14 无载体（本库扩展） | const 载体 `empty()`/`get()` 可用；从 const 载体复制即转移（源经 mutable 置空）；`move(const rvalue<T>&)` 转 tag 延迟转移 | A（契约 #4） | 单测 `ConstRvalueCarrierSemantics`；签名 `move_carrier`；探针 `E const rvalue<T> 载体可用` |
| 9 | `mutable` 成员 | `tag::_M_ptr`：`406`；`rvalue::_M_live`：`605` | C++14 无对应类型（tag/rvalue 为本库扩展） | 仅 2 处 mutable，均为契约 #1/#4 的「const 视角下搬空」语义服务；无越权可改性 | A（契约）/ N/A（C++14 无对应） | §5 专项；单测 `ConstTagSemantics…`、`ConstRvalueCarrierSemantics` |
| 10 | const 实参 `move_if_noexcept` | `move_if_noexcept(T&)`：`809-813`；`move_if_noexcept_impl<false>`：`798-803` ← REF `bits/move.h:118-124` | `move_if_noexcept(const T&)` 可用（T 推导为 const T；返回 const T&& 或 const T&） | const 实参可用：`move_traits<const T>::nothrow_move == 0` → 返回 `const T&`，消费端拷贝 | A（const 可用）/ B（分支形态） | 单测 `MoveIfNoexceptConstObjectUsesCopyFallback`；探针 `P move_if_noexcept(const T&) 可用`、`P move_if_noexcept(const volatile int&)` |
| 11 | const 实参 `fwd`/`forward` | `fwd(const P&)`：`841-844`；`forward(const P&)`：`859-862` ← REF `bits/move.h:75-92` | `std::forward<T>(const T&)` → `const T&`（显式模板实参） | `fwd(const P&)`/`forward(const P&)` → `const P&`（单跳转发，不标记不窃取） | A（const 可用）/ B（显式模板实参受限，契约 #19） | 单测 `ForwardConstObjectAsConstReference`；签名 `fwd_const_int` / `forward_const_class`；探针 `P forward/fwd 绑定 const 左值` |
| 12 | const 新值 `exchange` | 拷贝入口 `exchange(T&, const T&)`：`1146-1157`；tag 入口 `exchange(T&, const tag<T>&)`：`1245-1254` ← REF `utility:253-255` | `exchange(T&, const T&)` 形参 const&（新值只读） | const 新值可用；tag 入口接受 `const tag<T>` 新值；`obj` 必须非 const（与 C++14 相同） | A（const 可用） | 单测 `ExchangeAcceptsConstNewValue`；签名 `exchange_const_new` / `exchange_const_tag`；探针 `N exchange(const T&, ...) 拒绝` |
| 13 | const/volatile 对象 `swap` | 泛型 `swap(T&,T&)`：`1115-1122`（enable_if 排除 const/volatile）；数组 `swap(T(&)[N],T(&)[N])`：`1126-1136` ← REF `bits/move.h:178-206` | `std::swap(const T&, const T&)`/类 volatile 均无匹配（enable_if `is_move_constructible && is_move_assignable`） | 同样「无匹配」拒绝（负向用例 `neg_swap_const_rejected.cpp` 锁定） | A（const/volatile 拒绝一致） | 探针 `N swap(const T&, const T&) 拒绝`、`N swap(volatile T&, volatile T&)（类）拒绝` |
| 14 | 载体形态判定忽略顶层 cv | `is_tag`：`615`；`is_rvalue`：`618`（`remove_cv`） | C++14 无对应 trait | `is_tag<const/volatile/cv tag<T>>` 为真；引用形态不计入 | A（契约 #9） | 单测 `CvQualifiedCarrierTraits` |
| 15 | const 对象不可调 mutator | `rvalue::release()`：`555`（非 const）、`swap`/`exchange` 的 obj 形参非 const T& | C++14 对 const 对象同样不可用 | 同样拒绝（探针 N-01/N-03/N-05） | A | §3 负向矩阵 |
| 16 | volatile 成员函数 | C++14 `std::move/forward/swap/exchange` 为自由函数，无 volatile 成员面 | 无 | 无（C++98 无 ref/cv 成员面需要） | N/A | REF 声明对照 |
| 17 | ref 限定 `&`/`&&` | C++14 本模块全部为自由函数，无 ref-qualified 成员 | 无 | 无 | N/A | REF 声明对照 |

### 2.2 本族外属性（逐项核查，登记不改）

| # | 维度 | C++14（GCC 6.4）事实 | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 18 | `noexcept` / `throw()` | `move`/`forward`/`move_if_noexcept` 均 `noexcept`；`swap` 为 `noexcept(is_nothrow_move_constructible && is_nothrow_move_assignable)`；`exchange` C++14 无 noexcept 规格 | 仅 `cxx14::addressof` 带 `throw()`；move/forward/swap/exchange 均无异常规格 | **P1** | 声明对照；§7 登记 |
| 19 | `constexpr` | `move`/`forward`/`move_if_noexcept` 为 `constexpr`（C++14）；`exchange` 为 `constexpr` | 无（C++98 不可表达） | P2（B 类） | 声明对照；§7 登记 |
| 20 | `= delete` / 私有未定义 | 本模块无删除成员；`std::swap` 用 SFINAE 约束（不可移动类型「无匹配」） | `swap` 泛型无 SFINAE 约束，对不可移动/不可赋值类型在实例化处硬错（契约 #20 已登记「与 std::swap 要求 MoveAssignable 一致」的失败面） | P2（诊断差异） | `neg_swap_nocopy_nomove.cpp` |
| 21 | `explicit` | `std::move/forward/...` 无 explicit 面；tag/rvalue 为本库扩展 | `tag(T&)` explicit（契约 #28）；`rvalue(T*)`/`rvalue(T&)` explicit；`rvalue(const tag<T>&)` 非 explicit（契约 #4 copy-init 形态） | A（契约） | 源码对照；既有负向 `neg_tag_implicit_conversion.cpp` |
| 22 | 访问控制 | 本模块无类 API；tag 的载体专用构造 protected | `tag` 公共 explicit 构造 + protected 指针构造（`402`，仅供 rvalue）；`rvalue` 存储私有 | A（契约） | 源码对照；单测经公开面使用 |
| 23 | move-only / 可拷贝性 | `std::move` 不改变类型可拷贝性 | tag/rvalue 为移动调用点载体：`tag` 可拷贝（借用凭证）；`rvalue` 复制即转移（契约 #4） | A（契约） | 既有 `rvalue_test`/`move_entries_test` |
| 24 | 标量 / volatile 标量 `swap` | `std::swap(volatile int&, volatile int&)` 在 C++14 可编译（libstdc++ 泛型 swap 经 `is_move_constructible` 接受） | `cxx14::swap` 按政策只覆盖类/联合且排除 volatile ⇒ 标量请用 `std::swap`；volatile 标量 `cxx14::swap` 无匹配 | B（契约 #27 + 本轮登记） | 探针对照：`std::swap(volatile int&,…)` ACCEPT vs `cxx14::swap` REJECT；§7 登记 |
| 25 | 裸临时量/字面量 `move` | `std::move(42)`/`std::move(T())` 合法 | C 类：C++98 `T&` 绑不上右值，显式不提供（负向 `neg_move_literal_rejected.cpp`/`neg_move_temp_object_rejected.cpp` 锁定） | C（契约 #25） | 负向 12/12 PASS |
| 26 | 完美转发 | `std::forward<T>` 任意 cv/引用组合 | 单跳受限（契约 #19/#26）；const 左值 `const P&` 有覆盖、`const volatile`/任意引用组合不可表达 | B/C（契约） | 探针 E/N 面 + 契约登记 |

## 3. 编译级对拍矩阵（cxx14 C++98 vs std C++14）

探针 `/home/wpx/桌面/tmp/cxx14-111-probes-move/run_move_const_probes.py`，日志 `const_probe_matrix.log`；**22 项全部符合预期**（10 正向 ×2 侧、7 扩展面 cxx14、5 负向 ×2 侧）。

| 组 | case | cxx14(C++98) | std(C++14) |
|---|---|---|---|
| P-01 | `move(const int&)` 后按拷贝消费 | PASS | PASS |
| P-02 | `move(const S&)` 类类型按拷贝构造消费 | PASS | PASS |
| P-03 | `move(volatile int&)` 后按拷贝消费 | PASS | PASS |
| P-04 | `move(const volatile int&)` 结果按值消费 | PASS | PASS |
| P-05 | `move_if_noexcept(const S&)` 可用 | PASS | PASS |
| P-06 | `move_if_noexcept(const int&)` 可用 | PASS | PASS |
| P-07 | `move(const 数组)` 绑定 `const T(&)[N]` | PASS | PASS |
| P-08 | `move_if_noexcept(const volatile int&)` 按值消费 | PASS | PASS |
| P-09 | `fwd/forward` 绑定 const 左值（`const T&`） | PASS | PASS |
| P-10 | `exchange(T&, const T&)` 接受 const 新值 | PASS | PASS |
| E-01 | `const tag<T>&` 上 `get()` 返回可写 `T&`（契约 #1） | PASS | n/a（扩展类型） |
| E-02 | `tag<const T>` 的 `get()` 返回 `const T&` | PASS | n/a |
| E-03 | `tag<const T&>/<volatile T&>/<const volatile T&>` 可实例化 | PASS | n/a |
| E-04 | `const rvalue<T>` 载体 `empty/get`/移交消费 | PASS | n/a |
| E-05 | volatile 数组：`move` 返回 `volatile T(&)[N]`（C++14 为 `volatile T(&&)[N]`） | PASS | n/a |
| E-06 | const tag 新值作 exchange tag 入口实参 | PASS | n/a |
| E-07 | `is_tag`/`is_rvalue` 忽略顶层 cv | PASS | n/a |
| N-01 | `swap(const T&, const T&)` 拒绝 | REJECT | REJECT |
| N-02 | `swap(volatile T&, volatile T&)`（类）拒绝 | REJECT | REJECT |
| N-03 | `move` 结果不可绑定非 const `T&`（const 实参） | REJECT | REJECT |
| N-04 | `move(const T&)` 结果不可绑定非 const `T&`（类） | REJECT | REJECT |
| N-05 | `exchange(const T&, ...)` 拒绝（无法修改 const 对象） | REJECT | REJECT |

## 4. 签名级 cv 对拍（cxx14 侧，`signature_probe.cpp`，10/10）

用 `static_cast` 到精确函数指针类型，验证 const/volatile 重载的**返回类型 + 形参 cv**（`-std=c++98 -Wall -Wextra -pedantic` 0 告警）：

| # | 期望签名（cxx14） | 对应入口 |
|---|---|---|
| 1 | `const int& (*)(const int&)` = `&cxx14::move<const int>` | ⑥ const 降级 |
| 2 | `const S& (*)(const S&)` = `&cxx14::move<const S>` | ⑥ 类类型 |
| 3 | `volatile int& (*)(volatile int&)` = `&cxx14::move<volatile int>` | ⑦ volatile 降级 |
| 4 | `volatile S& (*)(volatile S&)` = `&cxx14::move<volatile S>` | ⑦ 类类型 |
| 5 | `const volatile int& (*)(const volatile int&)` = `&cxx14::move<const volatile int>` | ⑥（cv 保留） |
| 6 | `tag<int> (*)(const tag<int>&)` = `&cxx14::move<int>` | ③ const tag 幂等 |
| 7 | `tag<S> (*)(const rvalue<S>&)` = `&cxx14::move<S>` | ④ const 载体转 tag |
| 8 | `const int& (*)(const int&)` = `&cxx14::fwd<int>`；`const S& (*)(const S&)` = `&cxx14::forward<S>` | const 左值转发 |
| 9 | `const S& (*)(const S&)` = `&cxx14::move_if_noexcept<const S>`；`const int& (*)(const int&)` = …`<const int>` | const 实参拷贝回退分支 |
| 10 | `int (*)(int&, const int&)` = `&cxx14::exchange<int>`；`S (*)(S&, const S&)`；`rvalue<S> (*)(S&, const tag<S>&)` | exchange 两个入口的 const 新值 |

> 对照 C++14：`std::move(const T&)` 返回 `const T&&`、`std::move(volatile T&)` 返回 `volatile T&&`（`bits/move.h:100-103`），cxx14 以 `const/volatile T&` 表达（B 类返回形态边界，消费端可观察语义一致，见 §2 #1–#5）。

## 5. mutable 专项

全模块仅 2 处 `mutable`，均服务于契约 #1/#4 的「const 视角下搬空」语义，无其它 mutable：

| 位置 | 声明 | 用途 | 判定 |
|---|---|---|---|
| `move.hpp:406` | `mutable _M_value_type* _M_ptr;`（`tag<T>`） | `rvalue::_M_reset() const` 在 const 载体上把继承的 `tag<T>::_M_ptr` 置空（复制即转移后源载体进入空态） | A（契约 #1/#4） |
| `move.hpp:605` | `mutable bool _M_live;`（`rvalue<T>`） | `_M_reset() const` 在 const 载体上标记已搬空；`empty() const` 读取 | A（契约 #4） |

- 语义边界：`const tag<T>&::get()` 返回可写 `T&` 是契约明确要求（被标记对象必须允许被搬空），**不是** const 传播缺陷；`tag<const T>` 的 `get()` 返回 `const T&`（cv 目标不可写）。
- 单测固化：`ConstTagSemanticsAndReferenceNormalization`（const tag 写穿/const 目标只读）、`ConstRvalueCarrierSemantics`（const 载体 empty/get/复制即转移/延迟转移）。
- 无 UB 风险：mutable 成员属于载体对象自身（非 cast away 真 const 对象），写操作定义良好（与 concurrency 模块的 const_cast UB 类问题不同）。

## 6. volatile 专项

- C++14 `std::move/forward/swap/exchange` 无 volatile 成员函数面（N/A）；本模块以 ⑦ 入口覆盖 `volatile T&` 左值：返回 `volatile T&`（no-op），平凡类型可消费、类类型消费失败面与 C++14 一致（负向 `neg_volatile_class_consume.cpp`）。
- 数组：`move(volatile T(&)[N])` 返回 `volatile T(&)[N]`（C++14 为 `volatile T(&&)[N]`；cxx14 放宽为可绑定引用，元素写穿可用——B 类返回形态）。
- `move(const volatile T&)`：保留 `const volatile` 引用；平凡类型可按值消费，与 std 一致。
- `swap`：类 volatile 对象两侧均拒绝；**volatile 标量**是唯一差异：C++14 `std::swap(volatile int&, volatile int&)` 可编译，而 `cxx14::swap` 按「泛型只覆盖类/联合且排除 volatile」政策无匹配（标量请用 `std::swap`）——已登记 B/P2（§7-4），非 P0（C++14 允许但 cxx14 不覆盖的显式政策边界，且与本模块 `swap` 标量 C 类边界同源）。

## 7. P1 / P2 登记（本轮不修）

| # | 项 | 等级 | 说明 / 依据 |
|---|---|---|---|
| 1 | `noexcept`/`throw()` 缺省 | **P1** | C++14 `std::move`/`std::forward`/`std::move_if_noexcept` 均 `noexcept`；`std::swap` 为条件 `noexcept`。cxx14 对应函数均无异常规格（全库仅 `addressof` 带 `throw()`）。C++98 `throw()` 可表达「不抛」，但 `swap`/`move` 的异常契约与用户类型的移动构造强相关（`std::swap` 为条件 noexcept），统一维持「文档化异常保证」策略（契约 §0），属异常规范族，登记不改 |
| 2 | `constexpr` 缺省 | P2（B） | C++14 `move`/`forward`/`move_if_noexcept`/`exchange` 为 `constexpr`；C++98 不可表达，登记 B |
| 3 | const/volatile 专项测试缺口 | P2（**本轮已修**） | 1.1.0 的 move 单测对 const 对象 move/forward、const tag/rvalue 载体、`move_traits<const T>` 等无系统覆盖；本轮新增 `const_volatile_test.cpp`（11 TEST） |
| 4 | 标量/volatile 标量 `swap` 不覆盖 | P2（B） | `cxx14::swap` 泛型只覆盖类/联合且排除 volatile（契约 #20/#27 的既定政策，避免与 `std::swap` 二义）；C++14 `std::swap` 对标量/volatile 标量可用 ⇒ 消费方应写 `std::swap`。本轮以探针对照登记，不改源码（改则引入与 `std::swap` 的重载二义，破坏契约边界） |
| 5 | `swap` 的 SFINAE 友好性 | P2 | C++14 `std::swap` 用 `enable_if<is_move_constructible && is_move_assignable>` 使不可移动类型「无匹配」；cxx14 在 `swap_dispatch` 实例化处硬错（契约 #20 已登记同失败面，仅诊断差异） |
| 6 | `forward<T>` 显式模板实参受限 | P2（B） | C++98 无引用折叠：`forward<const volatile T&>(x)` 等任意 cv/引用组合不可表达（契约 #19/#26 已登记 B/C） |

**明确不列 P0 的理由**：C++14 要求 const 可用的用法——`move(const T&)`、`move(const T(&)[N])`、`move_if_noexcept(const T&)`、`forward(const P&)`、`exchange(T&, const 新值)`、const `tag`/`rvalue` 载体观察器——在 cxx14 **全部可用**（§3 P 组 + §4 签名级 + §8 单测）；C++14 禁止的用法——`swap(const/volatile 类)`、`move` 结果绑定非 const 引用、`exchange(const obj)`——在 cxx14 **全部同样拒绝**（§3 N 组）。不存在「非 const 可用而 const 不可用」的接口，故 const 族 P0 = 0，无源码可修。

## 8. 测试补充（`tests/unit/move/const_volatile_test.cpp`，11 TEST）

| TEST | 覆盖 |
|---|---|
| `TrivialConstObjectMoveCopies` | const 平凡/指针/成员指针/枚举的 `move`：⑥ 降级、按拷贝消费、源不变 |
| `ConstClassObjectDegradesToConstReference` | const 类对象 `move` 返回 `const T&`、不构造 tag/不拷贝、消费端拷贝、计数闭合 |
| `VolatileObjectDegradesToVolatileReference` | volatile 平凡/类对象 `move` 返回 `volatile T&`（no-op）、不产生 tag/copy |
| `ConstVolatileObjectKeepsCv` | const volatile 结果保留 cv（引用与类成员读取） |
| `ConstVolatileArrayBindingForms` | 数组四 cv 形态：`const T(&)[N]`/`volatile T(&)[N]`/`const volatile T(&)[N]` 绑定与写穿 |
| `MoveIfNoexceptConstObjectUsesCopyFallback` | `move_traits<const T>::nothrow_move == 0`；const 实参走拷贝回退、不构造 tag |
| `ForwardConstObjectAsConstReference` | `fwd`/`forward` 对 const 左值返回 `const P&`（不标记/不窃取/不拷贝） |
| `ConstTagSemanticsAndReferenceNormalization` | const tag 写穿、`tag<const T>` 只读、`tag<cv T&>` 引用归一、`move(const tag&)` 幂等 |
| `ConstRvalueCarrierSemantics` | const 载体 `empty/get`、复制即转移（源置空）、`move(const rvalue&)` 延迟转移 |
| `ExchangeAcceptsConstNewValue` | `exchange` 拷贝入口 const 新值、tag 入口 const tag 新值、旧值/新值/计数 |
| `CvQualifiedCarrierTraits` | `is_tag`/`is_rvalue` 忽略顶层 cv、引用形态不计入 |

## 9. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/move \
      -B /home/wpx/桌面/tmp/cxx14-111-build-move -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-111-build-move -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-move -L cxx14_module_move -j4   # 9/9 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-move -j4                       # 248/248 PASS
python3 tools/run_negative_tests.py --repo . --module move --jobs 4                # 12/12 PASS
python3 tools/test_purity.py --repo . --module move                                # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module move                        # 5/5 PASS
python3 /home/wpx/桌面/tmp/cxx14-111-probes-move/run_move_const_probes.py          # 22/22 PASS
g++ -std=c++98 -I include -Wall -Wextra -pedantic \
    -fsyntax-only /home/wpx/桌面/tmp/cxx14-111-probes-move/signature_probe.cpp     # 0 告警，10/10 签名
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j4`） | PASS |
| `ctest -L cxx14_module_move` | **9/9 PASS**（含新增 `cxx14_test_unit_move_const_volatile_test`） |
| 全量 `ctest -j4` | **248/248 PASS** |
| 负向用例（module move） | **12/12 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵） |
| const/volatile 编译矩阵 | **22/22 PASS**（P 10 双向 / E 7 / N 5 双向） |
| 签名级 cv 对拍 | **10/10**（`signature_probe.cpp` 0 告警） |

## 10. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/move/const_volatile_test.cpp` | **新增**：11 个 TEST（const/volatile/mutable 载体属性、const 对象 move/forward/exchange、const tag/rvalue、cv traits） |
| `docs/验证/1.1.1/move.md` | **新增**：本验证报告 |
| `include/cxx14/move/**` | **无改动**（const/volatile/mutable 族 P0 = 0，无可诚实修复项；P1/P2 已登记） |

基线 `11c465f3`；分支 `ver111/move`；不 push。
