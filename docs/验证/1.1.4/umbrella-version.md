# umbrella / version —— 1.1.4 第一轮属性验证（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（属性族：**explicit / safe-bool / 隐式转换 / move-only**） |
| 模块 | `umbrella/version`：`include/cxx14/cxx14.hpp`（伞头，52 行，20 个 include）+ `include/cxx14/version.hpp`（版本入口，51 行，8 个 `#define` + 1 个自由函数声明）+ 伞头聚合的 17 个模块聚合头与 2 个公开基础头；实现 TU `src/libs.cpp`（版本函数） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/umbrella-version` / `ver114/umbrella-version` |
| 基线 | `4a0f6002`（1.1.3 集成合并，tag `1.1.3`） |
| C++14 参考 | 本模块是本库**扩展配置面/聚合面**，无单个 std 对应；自有面四维度 **N/A**（无类）；聚合导出类型的 explicit 构造/safe-bool/隐式转换/move-only 按各模块 C++14 参考（GCC 6.4）与本机 g++ 15.2 `-std=c++14` std oracle 核对 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；严格编译 g++/clang++ `-Wall -Wextra -pedantic -Werror` |
| 审计维度 | ① 伞头/版本头**自有面**：类声明、explicit/safe-bool/转换/move-only 维度、关键字宏化、自由函数；② 伞头**聚合导出**的 explicit 构造、safe-bool 上下文与禁转、隐式转换（智能指针/容器/函数/引用包装/移动语义）、move-only 拷贝封印矩阵；③ traits 的 `integral_constant` 布尔/整型转换与 `is_convertible` 语义；④ 跨模块 1.1.4 P0 的基线形态与合并依赖登记 |
| 结论 | **本模块自有面 P0 = 0**：两个头均**无任何 `class`/`struct`/`enum`/`union` 声明**（结构扫描 0）⇒ explicit 构造、safe-bool、隐式转换、move-only 四个维度均 **N/A**；仅 7 个对象式宏 + 1 个公开自由函数 `const char *smart_ptr_module_version();`，且**不宏化 explicit/operator 等关键字**（0 处）。**聚合导出面 45 项与 C++14 完全一致**（23 正向 + 22 负向）、2 项已登记 B 边界、4 项 B3 safe-bool 过接受、2 项扩展载体 CXX_ONLY。**源码无改动**。跨模块 1.1.4 P0 的基线形态（7 项探针 + container/functional 引用）在 §2.5 登记，由各 `ver114/*` 分支修复、合并后伞头消费者自动受益。P1/B = 7；P2 = 3；新增 10 TEST |
| 测试 | 新增 `tests/unit/cxx14/explicit_conversion_test.cpp`（10 TEST；先模块聚合头后伞头、伞头重复包含） |
| 结果 | cxx14 模块 ctest **20/20 PASS**（含新增 TU）；全量 ctest **308/308 PASS**；负向 cxx14 **6/6 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；严格编译 g++/clang++ PASS；探针矩阵 **60/60 PASS** |
| 探针 | `/home/wpx/桌面/tmp/cxx14-114-probes-umbrella/`：`run_umbrella_explicit_probes.py` + `umbrella_explicit_baseline.log`（60 项）；`trait_safebool.log`（safe-bool trait 后果） |

## 1. 审计口径

- **P 级定义（1.1.4 计划书 §2/§4）**
  - **P0**：必须修复——explicit 构造可隐式；safe-bool 允许不应有的 bool/int 转换；move-only 可拷贝；隐式转换/转换运算符失效（C++14 合法形态在 cxx14 不可用且可在 C++98 近似实现）。
  - **P1/B**：C++98 不可精确表达（无 `explicit operator bool`、无 `nullptr_t`、无右值引用/移动构造语义），登记 B 类边界并写清限制。
  - **P2**：测试/契约/文档缺口、跨模块依赖登记。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记近似边界；C = 不提供；N/A = 该维度本来无对象。
- **自有面判定**：`cxx14.hpp` 是纯聚合（20 个 include、无声明）；`version.hpp` 只有 7 个对象式宏 + 1 个自由函数声明。**无类** ⇒ 无 explicit 构造、无 safe-bool/转换运算符、无 move-only 类型；可审计的是「不宏化 `explicit`/`operator` 等关键字」「版本宏常量表达式/只读指针」「不引入隐藏转换」。
- **聚合面判定**：经伞头单独包含即可观察导出类型的 explicit/safe-bool/隐式转换/move-only 语义；以 C++14 std 为 oracle（GCC 6.4 + g++ 15.2）。分类：SAME（同接受度）/ BOUNDARY（已登记 B：std 接受 cxx14 拒绝）/ B_BOOL（B3 safe-bool 过接受：cxx14 接受 std 拒绝）/ CXX_ONLY（扩展载体）/ PENDING（跨模块 1.1.4 P0 基线形态，待分支合并）。
- **三轨**：声明级（结构扫描 + 版本值）→ 编译级（60 项探针 + trait 记录）→ 测试级（新增 10 TEST + 全量回归）。

## 2. 审计矩阵

### 2.1 自有面结构扫描（四维度 = N/A）

| # | 项 | 实测 | 判定 | 证据 |
|---|---|---|---|---|
| 1 | `cxx14.hpp`/`version.hpp` 非注释 `class`/`struct`/`enum`/`union` 声明数 | **0** | **N/A**（无类 ⇒ 无 explicit 构造/safe-bool/转换运算符/move-only 类型） | 结构扫描（探针 ①） |
| 2 | `cxx14.hpp` 行数 / include 数 | 52 行 / **20**（version + cstddef + cstdint + 17 模块聚合头） | 纯聚合，无声明 | 结构扫描 |
| 3 | `version.hpp` 行数 / `#define` 数 | 51 行 / **8**（guard + 7 对象式宏）；版本 = `1.1.3`（`MAJOR=1/MINOR=1/PATCH=3`、`STRING "1.1.3"`） | 仅宏，无类/成员 | 结构扫描 |
| 4 | 自由函数声明数 | **1**：`const char *smart_ptr_module_version();`（`:47`，外部链接、public、返回只读指针） | 无 explicit/safe-bool/转换/move-only 面；`char*` 赋值拒绝（1.1.2/1.1.4 smart_ptr 探针） | 结构扫描；单测 `VersionSurfaceReadOnlyAndMacros` |
| 5 | 宏化关键字/访问/特殊成员/`explicit`/`operator` 名 | **0** | 不破坏显式构造/转换语法 | 结构扫描 |
| 6 | 版本宏常量表达式 / 引用绑定 | 纯右值整型/字符串字面量；`#if` 可用性沿用 1.1.1 探针；版本 bump 归发布流程 | A（1.1.3 基线一致） | 单测；既有 `umbrella_version_test`/`umbrella_macro_test` |

### 2.2 聚合导出 explicit 构造 / 隐式转换矩阵（E 组 30 项）

| # | 形态（经伞头） | std C++14 | cxx14 基线 | 判定 | 证据 |
|---|---|---|---|---|---|
| E1 | `unique_ptr = new int*`（裸指针 copy-init） | REJECT | REJECT | **A** | SAME_REJECT |
| E2 | `unique_ptr(new int*)` 直接构造 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E3 | `unique_ptr<int[]> = new int[2]` | REJECT | REJECT | **A** | SAME_REJECT |
| E4 | `shared_ptr = new int*`（裸指针 copy-init） | REJECT | REJECT | **A** | SAME_REJECT |
| E5 | `shared_ptr(new int*)` 直接构造 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E6 | `shared_ptr<int> = wp`（weak→shared copy-init） | REJECT | REJECT | **A（explicit）** | SAME_REJECT |
| E7 | `shared_ptr<int> s(wp)` 直接构造 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E8 | `tag<int> = x`（左值不隐式变 tag，契约 #28） | REJECT | REJECT | **A** | SAME_REJECT |
| E9 | `tag<int>(x)` 直接构造 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E10 | `rvalue<S> = s`（T& 构造 explicit） | n/a | REJECT | **A（契约 #4）** | CXX_REJECT |
| E11 | `rvalue<S> r = move(s)`（tag 构造非 explicit） | n/a | ACCEPT | **A（契约 #4）** | CXX_ACCEPT |
| E12 | `vector<int> = 3`（单参 size 构造 explicit） | REJECT | REJECT | **A** | SAME_REJECT |
| E13 | `vector<int> v(3)` 直接构造 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E14 | `shared_ptr<Base> = sp<Derived>`（异型隐式） | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E15 | `weak_ptr<Base> = sp<Derived>`（weak 隐式） | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E16 | `shared_ptr<const int>` / `shared_ptr<void>` ← `sp<int>`（cv/void 隐式） | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E17 | `unique_ptr<Base> = move(unique_ptr<Derived>)`（move-only copy-init） | ACCEPT | REJECT | **B-2（B-5 1.1.2）** | BOUNDARY |
| E18 | `unique_ptr<Base>(move(unique_ptr<Derived>))` 直接构造 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E19 | `shared_ptr<Base> = move(unique_ptr<Derived>)`（unique→shared 隐式） | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E20 | `shared_ptr<Base> = make_unique<Derived>()` | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E21 | `shared_ptr/weak_ptr<Base> = make_shared<Derived>()` | ACCEPT | ACCEPT | **A**（weak 临时 owner 语义同 std） | SAME_ACCEPT |
| E22–E25 | 负向：不相关类型（`sp<double>`→`sp<int>`、`sp<double>`→`wp<int>`）、去 const、去 void | REJECT | REJECT | **A** | SAME_REJECT ×4 |
| E26 | move：`S y = cxx14::move(s)`（可拷贝 copy-init） | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E27 | move：`MO y = cxx14::move(mo)`（move-only copy-init） | ACCEPT | REJECT | **B-2** | BOUNDARY |
| E28 | move：`MO y(cxx14::move(mo))` 直接构造 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| E29 | move：`exchange(mo, move(mo2))`→载体、`swap(mo1,mo2)` | ACCEPT | ACCEPT | **A（载体近似）** | SAME_ACCEPT |
| E30 | refwrap：`reference_wrapper<int> r = ref(x)`、`int& ri = r` 隐式回引 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |

> 汇总：E 组 30 项 = SAME 26（ACCEPT 16 + REJECT 10）+ BOUNDARY 2 + CXX_ONLY 2；**无「explicit 构造可隐式」放宽**（E1/E3/E4/E6/E8/E12 全拒绝）。

### 2.3 safe-bool / traits 矩阵（S 组 14 项）

| # | 形态 | std C++14 | cxx14 基线 | 判定 | 证据 |
|---|---|---|---|---|---|
| S1 | `unique_ptr` if/!/&&/?:/直接初始化 `bool b(p)` | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| S2/S3 | `bool b = up`、`take_bool(up)` | REJECT | ACCEPT | **B-1（B3）** | B_BOOL ×2 |
| S4–S6 | `int i = up`、`up + 1`、`up == true` | REJECT | REJECT | **A**（无 int/算术/比较泄漏） | SAME_REJECT ×3 |
| S7/S8 | `bool b = sp`、`take_bool(sp)` | REJECT | ACCEPT | **B-1（B3）** | B_BOOL ×2 |
| S9 | `int i = sp`（禁止转 int） | REJECT | REJECT | **A** | SAME_REJECT |
| S10 | `weak_ptr` 无 bool：`if (w)` / `bool b = w` | REJECT | REJECT | **A** | SAME_REJECT |
| S11 | `if (function)` / `static_cast<bool>` | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| S12 | `integral_constant` 对象→bool / →int（`is_same`/`is_convertible`） | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| S13 | `is_convertible<int*, shared_ptr<int>>` 为假（显式构造不参与；编译期断言） | false | false | **A** | SAME_ACCEPT |
| S14 | `is_convertible<D*, B*>` 真；`is_convertible<int*, unique_ptr<int>>` 假（编译期断言） | true/false | true/false | **A** | SAME_ACCEPT |

> safe-bool trait 后果（`trait_safebool.log`）：cxx14 `is_convertible<unique_ptr<int>, bool>` / `<shared_ptr<int>, bool>` = **true**（safe-bool 成员函数指针可隐式转 bool）；std 因 `explicit operator bool` = **false**；`weak_ptr` 两侧 false。登记 B-1，不写成 A。

### 2.4 move-only 矩阵（M 组 9 项）

| # | 形态 | std | cxx14 基线 | 判定 | 证据 |
|---|---|---|---|---|---|
| M1 | `unique_ptr` 拷贝构造/赋值 | REJECT | REJECT（private 未定义） | **A（映射 B-6 诊断）** | SAME_REJECT |
| M2 | `unique_ptr<T[]>` 拷贝构造 | REJECT | REJECT | **A** | SAME_REJECT |
| M3 | `thread` 拷贝 | REJECT | REJECT | **A** | SAME_REJECT |
| M4 | `mutex`/`lock_guard` 拷贝 | REJECT | REJECT | **A** | SAME_REJECT |
| M5 | `atomic`/`atomic_flag` 拷贝 | REJECT | REJECT | **A** | SAME_REJECT |
| M6 | `promise`/`packaged_task` 拷贝 | REJECT | REJECT | **A** | SAME_REJECT |
| M7 | `future` 拷贝赋值 | REJECT | REJECT（构造见 §2.5 并发分支） | **A** | SAME_REJECT |
| M8 | `shared_ptr`/`weak_ptr`/`shared_future` 拷贝 | ACCEPT | ACCEPT | **A** | SAME_ACCEPT |
| M9 | `unique_ptr` tag 移动/交换/载体（`exchange`→`rvalue<unique_ptr>`、`swap`） | ACCEPT | ACCEPT | **A（载体近似）** | SAME_ACCEPT |

> 单测补充：`unique_ptr<Base>(move(unique_ptr<Derived>))`、`shared_ptr<Base> = move(unique_ptr<Derived>)`、`make_unique` 载体移交、`exchange`/`swap` on `unique_ptr`、`rvalue<unique_ptr>` 载体消费、并发/原子类默认构造与正常使用。

### 2.5 跨模块 1.1.4 P0 经伞头可见的基线形态（登记，不重复修复）

> 本分支基于 `4a0f6002`（1.1.3），**未合并**任何 1.1.4 模块分支修复；以下为伞头消费者在基线看到的形态。对应修复已在各 `ver114/*` 分支完成，合并后伞头消费者自动受益。umbrella/version 写范围仅 `cxx14.hpp`/`version.hpp`/`tests/unit/cxx14`/本报告，不重复修复模块头。

| # | 模块 | 经伞头基线形态（探针） | 归属修复分支 / commit | 合并后预期 |
|---|---|---|---|---|
| P1 | smart_ptr | `weak_ptr<int> w = cxx14::move(sp);` REJECT（std ACCEPT） | `ver114/smart-move` `e963ca7d` | ACCEPT（不消费 sp） |
| P2 | smart_ptr | `shared_ptr<int> s(cxx14::move(wp));` REJECT（std ACCEPT） | `ver114/smart-move` `e963ca7d` | ACCEPT（explicit 保持） |
| P3 | move | `tag<Base> t = cxx14::move(derived);` REJECT（std `Base&& r = std::move(d)` ACCEPT） | `ver114/move` `3c888c33` | ACCEPT |
| P4 | move | `Base b(cxx14::move(derived));` REJECT（std ACCEPT） | `ver114/move` `3c888c33` | ACCEPT |
| P5 | concurrency | `launch::async ^ launch::deferred`（及 `&`/`|` 混合枚举、`~(_enum)`）REJECT（std ACCEPT） | `ver114/concurrency` `49ec5795` | ACCEPT（位运算枚举重载补全） |
| P6 | functional | `int i = function;` **ACCEPT**（std REJECT，普通 `operator bool` 泄漏） | `ver114/func-error-var` `c41e6059` | REJECT（改安全 bool；`if`/`!`/`static_cast<bool>`/`bool b = f` 保持） |
| P7 | algorithm | `generate(a, a+n, cxx14::move(move_only_gen))` REJECT（std ACCEPT） | `ver114/algorithm` `2a76c62d` | ACCEPT（tag 生成器调用点） |
| — | container | `vector/vector<bool>(size, alloc)` 缺 explicit、fill 构造误 explicit、`priority_queue(comp, seq)` 缺 explicit（C++11 花括号形态） | `ver114/container` `da74e046` | 对齐 GCC 6.4 C++14 |
| — | functional | `_Bind`/`_Bind_result`/`_Mem_fn` 构造缺 explicit；refwrap 包装转换 | `ver114/func-error-var` `c41e6059` | 对齐 |
| — | iterator / chrono | 本族 P0=0（各自分支已完成：`c1587819` / `c89f5b16`） | 无需修复 | 无变化 |
| — | meta | 未提交（待） | — | 待合并后复核 |

> 基线证据：`umbrella_explicit_baseline.log`（P1–P5/P7 为 REJECT/ACCEPT 基线、P6 为 ACCEPT/REJECT 基线，均按 PENDING/PENDING_OVER 预期 PASS）。合并各分支后本表应全部转为 SAME；本报告登记为合并依赖，不冒充已修复。

### 2.6 B / C 边界登记

| # | 边界 | 说明 |
|---|---|---|
| B-1（B3） | safe-bool 隐式转 bool 及其 trait 后果 | C++98 无 `explicit operator bool`：`bool b = unique_ptr/shared_ptr`、`take_bool(...)` 可用；`is_convertible<unique_ptr/shared_ptr, bool>` 为 true（std false）；`int`/算术/`==true`/`delete` 正确拒绝；`weak_ptr` 无 bool；`function` 的 `bool b = f` 保持可用（`int i = f` 由 functional 1.1.4 修复收口，见 P6） |
| B-2 | move-only copy-init / 按值 | `unique_ptr<Base> = move(unique_ptr<Derived>)`（E17）、`MO y = move(mo)`（E27）等 C++14 合法 copy-init 在 cxx14 不可用（C++98 copy-init 在用户定义转换后仍要求可访问拷贝构造；1.1.2 B-5/B-6、1.1.4 move B-2）；用直接初始化/`rvalue` 载体/`exchange` 载体 |
| B-3 | tag/rvalue 显式构造 | `tag(T&)`/`rvalue(T&)`/`rvalue(T*)` explicit（普通左值/右值不能隐式变 tag）；`rvalue(const tag&)` 非 explicit（契约 #4）；`tag<Derived>`→`tag<Base>` 转换由 move 1.1.4 分支补齐（P3/P4，基线待合并） |
| B-4 | `const T&` 绑定 move 结果 | `const S& r = cxx14::move(s)` 可编译但经 tag 构造临时量并搬空源（std 绑定原对象）；`const Base& = move(derived)` 需第二重 UDC 拒绝（1.1.4 move B-1） |
| B-5 | `forward<T>` 显式 / `exchange` 异型 / 其他 move 载体边界 | 见 1.1.4 move 报告 B-4/B-3（`forward<T&>`、`exchange(Base, Derived)`、载体可拷贝/切片等） |
| B-6 | 空指针与 `= delete` 映射 | `shared_ptr = 0`（C++98 nullptr 替身）可用；`unique_ptr = 0` copy-init 拒绝、`unique_ptr(0)` 直接可用（C2）；move-only 拷贝封印按「private 未定义」映射，错误形态 `is private` vs `deleted`（1.1.3 B） |
| B-7 | 跨模块 1.1.4 P0 合并依赖 | 见 §2.5（P1–P7 + container/functional）；基线与合并后差异以各分支报告/提交为准 |

## 3. 编译级探针（60/60 PASS）

`/home/wpx/桌面/tmp/cxx14-114-probes-umbrella/run_umbrella_explicit_probes.py`（日志 `umbrella_explicit_baseline.log`）：

| 组 | 项数 | 分类结果 |
|---|---|---|
| ① 自有面结构扫描 | 4 行 | 0 类声明 / 0 关键字宏化 / 20 include / 8 `#define` / 1 自由函数 / 版本 1.1.3 |
| ② E：explicit 构造 / 隐式转换 | 30 | SAME 26（ACCEPT 16 + REJECT 10）+ BOUNDARY 2 + CXX_ONLY 2 |
| ③ S：safe-bool / traits | 14 | SAME 10（ACCEPT 5 + REJECT 5，含编译期断言 2）+ B_BOOL 4 |
| ④ M：move-only / 可拷贝 | 9 | SAME 9 |
| ⑤ P：跨模块 1.1.4 P0 基线登记 | 7 | PENDING 6（P1–P5、P7）+ PENDING_OVER 1（P6） |
| **合计** | **60** | **SAME_ACCEPT 23 + SAME_REJECT 22（SAME 45）、BOUNDARY 2、B_BOOL 4、CXX_ACCEPT 1 + CXX_REJECT 1、PENDING 6、PENDING_OVER 1** = 60/60 PASS |

- 严格编译：g++ / clang++ `-std=c++98 -Wall -Wextra -pedantic -Werror` 对伞头聚合转换 TU：**PASS**（0 告警）。

## 4. 测试补充（`tests/unit/cxx14/explicit_conversion_test.cpp`，10 TEST）

| TEST | 覆盖 |
|---|---|
| `VersionSurfaceReadOnlyAndMacros` | 版本函数只读指针/嵌入版本串；版本宏常量表达式与引用绑定 |
| `ExplicitRawPointerWeakAndContainerConstruction` | 裸指针/数组显式构造（unique/shared）、`= 0` 空指针、weak→shared 显式直构、`vector(size_type)` 显式 |
| `ExplicitTagAndRvalueCarriers` | `tag(T&)` 显式、`rvalue(T&)`/`rvalue(T*)` 显式、`rvalue(const tag&)` 非 explicit、`make_rvalue`/`make_rvalue_copy`、平凡 move 即拷贝 |
| `SafeBoolContextsAndDocumentedImplicitBoolBoundary` | unique/shared/function 上下文、`static_cast<bool>`、直接初始化；B3 `bool b = up`/`take_bool(up)`/`bool b = f` 记录 |
| `IntegralConstantAndConversionTraits` | `is_same`/`is_convertible`（显式构造不参与、隐式方向）/`is_constructible`；`is_tag`/`is_rvalue`；integral_constant 对象→bool/int |
| `SmartPtrImplicitConversions` | 异型/const/void、unique→shared、`make_unique`/`make_shared` 隐式接管、weak 从 shared、weak→shared 显式、拷贝计数 |
| `MoveOnlySealsAndTagMoves` | unique_ptr/数组 tag 移动、`exchange`/`swap` 经载体、`rvalue` 载体移交、shared/weak/shared_future 拷贝、thread/mutex/atomic/future/promise 默认与使用 |
| `MoveModuleConversionConventions` | move copy-init/直接初始化搬空源、move-only 直接初始化、`const T&` 绑定 move 结果（B）、`move_if_noexcept`/`fwd`/`exchange`/`swap`、派生→基类**显式** tag 构造 |
| `ContainerFunctionAndRefwrapConventions` | vector 拷贝/移动、iterator→const_iterator、function 从函数指针 copy-init 与拷贝、ref/cref 隐式回引、launch 位或实参 `async` |
| `ConversionSemanticsAfterModuleFirstAndRepeatedInclude` | 先模块聚合头后伞头 ×2 顺序下的版本/转换/safe-bool/traits/move 语义 |

## 5. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0（本模块自有面）** | **0** | 两文件 0 个类声明 ⇒ explicit/safe-bool/转换/move-only 四维度 N/A；0 处关键字宏化；仅自由函数 + 对象式宏；聚合面 45 项与 C++14 一致，无显式构造放宽、无 move-only 可拷贝、无 move-only 泄漏 |
| 跨模块 P0（非本模块，待合并） | 7 探针 / 6 模块 | 见 §2.5（smart_ptr ×2、move ×2、concurrency ×1、functional ×1 过接受、algorithm ×1；另 container/functional 修复项按分支 commit 引用）；均在各自 `ver114/*` 分支完成 |
| **P1/B** | 7 | B-1 safe-bool 隐式 bool 与 trait 后果；B-2 move-only copy-init；B-3 tag/rvalue 显式与派生 tag（待合并）；B-4 `const&` 绑定 move 结果；B-5 forward/exchange 等 move 边界；B-6 空指针/`=delete` 映射；B-7 跨模块合并依赖 |
| **P2** | 3 | ① explicit/safe-bool/转换/move-only 专项测试缺口 → **本轮补 10 TEST**；② 契约 `cxx14.md` 未单列该维度与跨模块基线（本报告承载；未改契约，写范围限定）；③ 跨模块 1.1.4 P0 合并顺序依赖文档化（§2.5） |

**不把 B 写成 A**：safe-bool 隐式 bool 与 trait 差异按 B-1 登记（含 `is_convertible<unique_ptr, bool>` true vs std false）；move-only copy-init 按 B-2；`const&` 绑定 move 结果按 B-4；跨模块 7 项明确标为「待合并」，不冒充已修复。

## 6. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/umbrella-version \
      -B /home/wpx/桌面/tmp/cxx14-114-build-umbrella -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-114-build-umbrella -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-umbrella -L cxx14_module_cxx14 -j3  # 20/20 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-umbrella -j3                      # 308/308 PASS
python3 tools/run_negative_tests.py --repo . --module cxx14 --jobs 3                  # 6/6 PASS
python3 tools/test_purity.py --repo . --module cxx14                                  # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module cxx14                          # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                         # PASS
python3 /home/wpx/桌面/tmp/cxx14-114-probes-umbrella/run_umbrella_explicit_probes.py  # 60/60 PASS
# 严格编译（g++/clang++ -std=c++98 -Wall -Wextra -pedantic -Werror）：PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j3`） | PASS |
| `ctest -L cxx14_module_cxx14` | **20/20 PASS**（含新增 `cxx14_test_unit_cxx14_explicit_conversion_test`） |
| 全量 `ctest -j3` | **308/308 PASS** |
| 负向用例（module cxx14） | **6/6 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（新增标记指向 `cxx14:1/3/8` A 行） |
| 测试包含粒度守卫 | **PASS**（992 条 include / 0 细粒度） |
| 探针矩阵 | **60/60 PASS**（SAME 45 + BOUNDARY 2 + B_BOOL 4 + CXX_ONLY 2 + PENDING 6 + PENDING_OVER 1） |
| 严格编译 | g++ / clang++ `-std=c++98 -Wall -Wextra -pedantic -Werror`：**PASS** |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/cxx14/explicit_conversion_test.cpp` | **新增**：10 个 TEST（版本面、explicit 裸指针/弱/容器/载体构造、safe-bool 上下文与 B3 边界、转换 trait、智能指针隐式转换、move-only 封印与 tag 移动、move 转换约定、容器/函数/refwrap/launch、顺序与重复包含） |
| `docs/验证/1.1.4/umbrella-version.md` | **新增**：本验证报告 |
| `include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp` | **无改动**（自有面四维度 N/A，P0 = 0；跨模块 P0 归各 `ver114/*` 分支） |

基线 `4a0f6002`（1.1.3）；分支 `ver114/umbrella-version`；不 push。
