# smart_ptr —— 1.1.4 第一轮属性验证（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（属性族：**explicit / safe-bool / 隐式转换 / move-only**） |
| 模块 | `smart_ptr`（公开头 5 个：`unique_ptr.hpp`/`shared_ptr.hpp`/`shared_ptr_base.hpp`/`shared_ptr_atomic.hpp`/`smart_ptr.hpp`；`detail/smart_ptr` 私有实现 + `detail/default_delete.hpp` 实体） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/smart-move` / `ver114/smart-move` |
| 基线 | `4a0f6002`（1.1.3 集成合并，tag `1.1.3`） |
| C++14 参考 | vendored GCC 6.4：`bits/{unique_ptr,shared_ptr,shared_ptr_base,shared_ptr_atomic}.h`（`explicit` 标注 / 约束 / 转换构造）；本机 g++ 15.2 `-std=c++14` 标准库作为接受度 oracle |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径） |
| 审计维度 | ① explicit 构造/转换（裸指针、弱→强、转换移动）；② safe-bool（`unique_ptr`/`shared_ptr` `operator bool` 上下文与禁转）；③ 隐式转换（异型/cv/void/unique→shared/weak 右值跨类型构造与赋值、约束负向）；④ move-only（`unique_ptr` 拷贝封印、tag 移动/转换移动、工厂载体）；⑤ 转换函数族（`*_pointer_cast`） |
| 结论 | **P0 = 1 类（8 个 C++14 合法形态，已修复）**：C++14 把右值智能指针传给 `const&` 形参的跨类型构造/赋值——`weak_ptr w = std::move(sp)` / `weak_ptr w(std::move(sp))` / `w = std::move(sp)` / `shared_ptr s(std::move(wp))`（含异型 `Derived→Base`）——cxx14 的 `move` 产生 `tag` 载体、不能绑定 `const shared_ptr/weak_ptr&` ⇒ 全部硬错误。修复：`shared_ptr.hpp` 补 **3 个 tag 形参入口**（`weak_ptr(const tag<shared_ptr<Y>>&)`、`weak_ptr::operator=(const tag<shared_ptr<Y>>&)`、`explicit shared_ptr(const tag<weak_ptr<Y>>&)`），语义与 GCC 6.4 逐项一致（**不消费**源 sp/wp、不增 shared 计数、保持显式性、异型转换/过期 `bad_weak_ptr` 不变）。其余属性面与 C++14 一致：explicit 构造 0 处放宽、safe-bool 20/20 对拍无泄漏（仅已知 B3 隐式 bool）、move-only 拷贝封印完整、约束负向全部编译期拒绝。**B/C 边界登记 6 项**（B3 safe-bool、B-5/B-6 copy-init、C2 `unique_ptr(nullptr_t)`、B-4 tag 不穿透 `const&` 非构造入口、诊断差异、`=delete`→private 错误形态）；**源码 +30 行**；新增 **10 TEST** |
| 测试 | 新增 `tests/unit/smart_ptr/explicit_conversion_test.cpp`（10 TEST）；既有 smart_ptr 17 TEST 全绿 |
| 结果 | smart_ptr 模块 ctest **18/18 PASS**（含新增 TU）；全量 ctest **308/308 PASS**；负向 smart_ptr **24/24 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；探针 **109 项 + 3 项**：修复前 DIFF 19 → 修复后 DIFF 10（全部为 B/C 已登记边界） |
| 探针 | `/home/wpx/桌面/tmp/cxx14-114-probes-smart/`：`run_explicit_probes.py`（51 项）+ `run_extra_probes.py`（38 项）+ `run_safebool_probes.py`（20 项）+ `tag_constref_b4.log`（3 项）；日志 `*_baseline.log`（修复前）/`*_after.log`（修复后） |

## 1. 审计口径

- **P 级定义（1.1.4 计划书 §2/§4）**
  - **P0**：必须修复——explicit 构造可隐式；safe-bool 允许不应有的 bool/int 转换；move-only 可拷贝；转换运算符/转换构造失效（C++14 合法形态在 cxx14 不可用且可在 C++98 近似实现）。
  - **P1/B**：C++98 不可精确表达（无 `explicit operator bool`、无 `nullptr_t`、无右值引用/移动构造语义），登记 B 类边界并写清限制。
  - **P2**：测试/契约/文档缺口、诊断差异。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记近似边界；C = 不提供（负向固化）。
- **对照方式（三轨）**
  1. **声明级**：逐个构造/转换对照 GCC 6.4 `explicit` 标注（`unique_ptr.h:169/185/197/209/223/321/450/467/483/490/498/581`；`shared_ptr.h:116/133/150/169/188/210/221/250/269`；`shared_ptr_base.h:884/894/903/951/1065`；`unique_ptr.h` 拷贝 `= delete` 359-360/637-638）；
  2. **编译级**：109 项 cxx14(C++98) vs std(C++14) 接受度对拍（构造/转换/约束/safe-bool/cast）+ 3 项 tag `const&` 非构造入口；修复前后各跑，记录 DIFF；
  3. **测试级**：新增 10 TEST（正向语义 + P0 回归 + B 边界记录）；既有 smart_ptr 17 TU 全量回归；负向 24 条保留。
- **B 边界不写成 A**：safe-bool 隐式 bool、unique_ptr copy-init、`unique_ptr(nullptr_t)`、tag 不穿透 `const&` 均按 B/C 登记，不宣称与 C++14 等价。

## 2. 审计矩阵

### 2.1 explicit 构造/转换矩阵（0 处放宽）

| # | 构造/转换（GCC 6.4 参考） | C++14 属性 | cxx14 1.1.3 现状 | 判定 | 证据（探针） |
|---|---|---|---|---|---|
| 1 | `unique_ptr(pointer)`（`unique_ptr.h:169`） | explicit | explicit（`unique_ptr.hpp:461`） | **A** | A1 copy-init REJECT / A2 direct ACCEPT |
| 2 | `unique_ptr<T[]> 裸指针/数组指针`（`:450`） | explicit | explicit（`unique_ptr.hpp:777`，含 `_Raw_enable` 约束） | **A** | A5 REJECT / A6 ACCEPT；E10/E11 |
| 3 | `unique_ptr(pointer, deleter)`（`:185/467`） | 非 explicit | 非 explicit（`unique_ptr.hpp:478`；数组 `:790`） | **A** | 声明级对照 |
| 4 | `unique_ptr` move/converting（`:209/223/490/498`） | 非 explicit | 非 explicit tag 构造（`unique_ptr.hpp:505/518/817/829`） | **A(B：tag)** | A8/A10 direct ACCEPT |
| 5 | `unique_ptr` 拷贝（`:359-360/637-638`） | `= delete` | private 未定义（`unique_ptr.hpp:652-653/973-974`） | **A（映射；诊断 B-6）** | D1 REJECT(private)；负向 24/24 |
| 6 | `shared_ptr()` / `shared_ptr(nullptr_t)`（`shared_ptr.h:269`） | 非 explicit | 非 explicit（`shared_ptr.hpp:215/380`；nullptr 走 detail marker） | **A** | B3 `= 0` ACCEPT；B4 direct ACCEPT |
| 7 | `shared_ptr(Y*)`（`:116`） | explicit | explicit（`shared_ptr.hpp:227`） | **A** | B1 REJECT / B2 ACCEPT |
| 8 | `shared_ptr(Y*,D)` / `(Y*,D,A)` / `(nullptr_t,D)` / `(nullptr_t,D,A)`（`:133/150/169/188`） | 非 explicit | 非 explicit（`shared_ptr.hpp:242/256/271/285`） | **A** | 声明级对照 |
| 9 | `shared_ptr` 拷贝/转换/aliasing/移动/tag（`:210/221` 等） | 非 explicit | 非 explicit（`shared_ptr.hpp:319/340/345`；`shared_ptr_base.hpp:1356/1369`） | **A** | B8/B9/B17；E20/E24/E28 |
| 10 | `shared_ptr(weak_ptr)`（`:250`） | **explicit** | explicit（`shared_ptr.hpp:358`） | **A** | B14/B16 copy-init REJECT；E37 direct ACCEPT |
| 11 | `shared_ptr(tag<weak_ptr>)`（**1.1.4 新增**） | 对应 `std::move(wp)` 绑定 explicit `const weak_ptr&` | **新增 explicit**（`shared_ptr.hpp:368`） | **A（P0 修复）** | E18/E38 ACCEPT；B16 `= move(wp)` 仍 REJECT |
| 12 | `shared_ptr(unique_ptr)` 右值/tag（`:133` 对应） | 非 explicit（LWG 2399 约束） | 非 explicit（`shared_ptr.hpp:365`；约束形态同 GCC 无 SFINAE） | **A（诊断 B-5）** | B5/B6/B7 ACCEPT；E1/E2 REJECT |
| 13 | `weak_ptr` 默认/拷贝/从 shared/从 weak/tag 移动 | 非 explicit | 非 explicit（`shared_ptr.hpp:630/633/640/643/648`） | **A** | B10/B13；E20–E22/E29 |
| 14 | `weak_ptr(tag<shared_ptr>)`（**1.1.4 新增**） | 对应 `std::move(sp)` 绑定 `const shared_ptr&` | **新增非 explicit**（`shared_ptr.hpp:652`）；赋值 `:695` | **A（P0 修复）** | B11/B12/E14–E17 ACCEPT |
| 15 | `default_delete` 默认/转换（`unique_ptr.h:57/88` 等） | 非 explicit | 非 explicit | **A** | E12 ACCEPT；E13 REJECT |
| 16 | `*_pointer_cast`（static/dynamic/const） | 显式转换函数 | 显式转换函数 | **A** | S15–S18（不相关类型 REJECT） |
| 17 | `unique_ptr(nullptr_t)`（C2） | 非 explicit | **不提供**（C） | **C（B-3）** | A3 `= 0` REJECT vs std `= nullptr` ACCEPT；A4 direct 两侧 ACCEPT |

### 2.2 safe-bool 矩阵（20/20 SAME；B3 边界 4 项）

| 组 | 用例（cxx14 vs std 接受度） | 结果 |
|---|---|---|
| 上下文可用（safe-bool 正向） | `if (up)` / `!up` / `up && ...` / `up ? 1 : 0`；`shared_ptr` 同；`static_cast<bool>`、`!!`；`bool b(up)` 直接初始化；`unique_ptr<bool>`；`static_cast<bool>`/`!!` 在 S11/S12/S14/S20 与主矩阵 C1/C2 覆盖 | 6 项 SAME ACCEPT（S11/S12/S14/S20、C1/C2）；`static_cast<bool>`/`!!` 另于单测与探针验证 |
| 禁止转换（safe-bool 负向） | `int i = up`、`int i = sp`、`up + 0`、`sp + 0`、`up == true/1/2`、`sp == true/1`、`delete up`；`weak_ptr` 无 bool（`if(w)`、`bool b = w` 均拒绝） | 12 项 SAME REJECT（S1–S10、S13、S19）+ 主矩阵 C5–C10（6 项 REJECT） |
| **B3 已登记边界** | `bool b = up`、`bool b = sp`、`take_bool(up)`、`take_bool(sp)` | cxx14 ACCEPT / std REJECT（4 项，C3/C4/C14/C15）——C++98 无 `explicit operator bool`，safe-bool 成员函数指针可隐式转 `bool`；**unfixable B** |
| 空指针比较 | `up == 0` / `sp == 0` 可用；`weak_ptr == 0` 拒绝 | SAME：C11/C12 ACCEPT、C13 REJECT |
| cast 族（不属 safe-bool，见 §2.1 #16） | `static_pointer_cast`（S15 正向 / S18 不相关拒绝）、`dynamic_pointer_cast`（S16）、`const_pointer_cast`（S17） | 4 项 SAME（3 ACCEPT + 1 REJECT） |

### 2.3 隐式转换矩阵（含 P0 修复面）

| # | 转换形态 | C++14 std | cxx14 1.1.3 | 修复后 | 判定 |
|---|---|---|---|---|---|
| 1 | `shared_ptr<Base> = shared_ptr<Derived>`（copy-init） | ACCEPT | ACCEPT | ACCEPT | A（B8） |
| 2 | `weak_ptr<Base> = shared_ptr<Derived>` | ACCEPT | ACCEPT | ACCEPT | A（B10） |
| 3 | `shared_ptr<const int>` / `shared_ptr<void>` ← `shared_ptr<int>` | ACCEPT | ACCEPT | ACCEPT | A（E30/E33） |
| 4 | `weak_ptr<const int>` ← `shared_ptr<int>`；`unique_ptr<const int>(move(up))` | ACCEPT | ACCEPT | ACCEPT | A（E32/E35） |
| 5 | `shared_ptr<Base> = make_unique<Derived>()`；`= move(up)`；`sp = move(up)`；`sp = make_unique` | ACCEPT | ACCEPT | ACCEPT | A（B5–B7/E24/E25） |
| 6 | `weak_ptr` ← `shared_ptr<Derived>` **右值**（copy-init/direct/异型） | ACCEPT | **REJECT** | **ACCEPT** | **P0-1（B11/B12/E14/E15）** |
| 7 | `weak_ptr` 赋值 ← `shared_ptr` **右值**（同型/异型） | ACCEPT | **REJECT** | **ACCEPT** | **P0-2（E16/E17）** |
| 8 | `shared_ptr<int>` / `shared_ptr<Base>` 直接构造 ← `weak_ptr` **右值** | ACCEPT | **REJECT** | **ACCEPT** | **P0-3（B15/E18/E38）** |
| 9 | `shared_ptr<int> s = wp` / `= move(wp)`（copy-init） | REJECT | REJECT | REJECT | A（B14/B16；explicit 保持） |
| 10 | 不相关类型：`shared_ptr<int> = shared_ptr<double>`、`weak_ptr<int> = shared_ptr<double>`、`shared_ptr<int>(wp<double>)`、`shared_ptr<int> = move(unique_ptr<double>)` | REJECT | REJECT | REJECT | A（E1–E3/E7/E8；诊断 B-5） |
| 11 | 向下转换：`unique_ptr<Derived> = move(unique_ptr<Base>)`、`shared_ptr<Derived>(wp<Base>)`、`shared_ptr<Derived>(move(wp<Base>))` | REJECT | REJECT | REJECT | A（E4/E5/E9/E19） |
| 12 | 不兼容删除器：`unique_ptr<int,Del2> = move(unique_ptr<int,Del>)` | REJECT | REJECT | REJECT | A（E6） |
| 13 | 去 const/去 void：`shared_ptr<int> = shared_ptr<const int>`、`= shared_ptr<void>` | REJECT | REJECT | REJECT | A（E31/E34） |
| 14 | `default_delete<Base> = default_delete<Derived>()`；`default_delete<int> = 0` | ACCEPT / REJECT | ACCEPT / REJECT | 同 | A（E12/E13） |
| 15 | `unique_ptr` copy-init：`= move(up)`、转换、`= make_unique`、`= move(up<const>)` | ACCEPT | REJECT | REJECT | **B-2**（B-5/B-6，1.1.2 已登记；E36 同族） |
| 16 | `unique_ptr<int> p = 0`（`= nullptr` 替身） | ACCEPT | REJECT | REJECT | **B-3**（C2；用 direct `unique_ptr<int>(0)`） |

### 2.4 move-only 矩阵

| # | 形态 | C++14 | cxx14 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `unique_ptr` 拷贝构造/赋值 | `= delete` | private 未定义（编译期拒绝） | A（诊断 B-6） | D1；探针 A1/A3/A5；负向 |
| 2 | `unique_ptr` tag 移动/转换移动（direct-init） | `&&` | `const tag<unique_ptr>&`（非 explicit） | A(B：tag) | A8/A10/E35；单测 `UniquePtrConvertingMoveAndConst` |
| 3 | `unique_ptr` 工厂载体直接初始化/赋值 | 工厂返回 `unique_ptr` | `rvalue<unique_ptr>` 载体 | A(B：载体) | A14d/E23/E27；单测 |
| 4 | `unique_ptr` copy-init / 按值返回 | 可行（move ctor） | 不可（拷贝私有 + C++98 copy-init 规则） | **B-2**（B-5/B-6） | A7/A9/A14/A15/E36 |
| 5 | `shared_ptr`/`weak_ptr` 可拷贝 | 可拷贝 | 可拷贝（含异型/const/void） | A | D2/D3；单测 |
| 6 | 载体 `rvalue<unique_ptr>` 复制即转移 | 无对应（move-only 不可拷贝） | 复制即转移（move 模块契约 #4） | A(B：契约 #4) | 1.1.2/1.1.3 已登记 |

## 3. P0 修复详情

| 项 | 内容 |
|---|---|
| 缺陷 | `cxx14::move(sp)` 对非平凡类型返回 `tag<shared_ptr>`（`move` 模块契约）；C++14 中 `weak_ptr w = std::move(sp)`、`weak_ptr w(std::move(sp))`、`w = std::move(sp)` 由 `weak_ptr(const shared_ptr<Y>&)` / `operator=(const shared_ptr<Y>&)` 绑定右值（**不消费 sp**）；`shared_ptr s(std::move(wp))` 由 `explicit shared_ptr(const weak_ptr<Y>&)` 绑定右值（**wp 不变**）。cxx14 无对应 tag 形参 ⇒ 上述 8 个 C++14 合法形态全部硬错误（不匹配）。 |
| 基线证据 | `explicit_matrix_baseline.log`（B11/B12/B15 = REJECT vs std ACCEPT）+ `explicit_extra_baseline.log`（E14–E18、E38 = REJECT vs std ACCEPT）。 |
| 修复（`include/cxx14/smart_ptr/shared_ptr.hpp`，+30 行，3 个 tag 入口） | ① `weak_ptr(const tag<shared_ptr<_Tp1>>&)`（非 explicit，`:646-652`）→ `__weak_ptr<_Tp>(__r.get())`：不消费 sp、不增 shared 计数、仅 weak 观察；② `weak_ptr& operator=(const tag<shared_ptr<_Tp1>>&)`（`:689-695`）→ 改指 sp 控制块、sp 不变；③ `explicit shared_ptr(const tag<weak_ptr<_Tp1>>&)`（`:361-368`）→ `__shared_ptr<_Tp>(__r.get())`：按 wp 加 shared 计数、过期抛 `bad_weak_ptr`、wp 不变，**保持 explicit**（copy-init `= move(wp)` 仍拒绝）。异型转换（`Derived→Base`、`const` 目标）由模板 `_Tp1` + 既有 `__weak_ptr`/`__shared_ptr` 转换构造直接覆盖。 |
| 语义对拍 | 与 GCC 6.4 逐项一致：不消费源（`sp.use_count()` 保持 1；`wp` lock 不变）；shared 计数变化正确；explicit 保持（B14/B16 仍 REJECT）；向下 weak→shared 仍 REJECT（E19）；不相关类型仍 REJECT；过期抛 `bad_weak_ptr`；空/自指形态与既有一致。 |
| 回归 | 内部无冲突重载（`tag<shared_ptr>` 与 `tag<weak_ptr>` 模板互不匹配）；既有 smart_ptr 17 TU、负向 24 条、全量 308 全绿；对象布局/ABI 不变（仅新增模板构造/赋值声明）。 |
| 修复后证据 | `explicit_matrix_after.log`：B11/B12/B15 → ACCEPT/SAME（51 项：SAME 42 / DIFF 9）；`explicit_extra_after.log`：E14–E18/E38 → ACCEPT/SAME（38 项：SAME 37 / DIFF 1 = E36 B-5）。 |

## 4. B / C 边界登记（C++98 限制，不写成 A）

| # | 边界 | C++14 合法形态 | cxx14 现状与限制 | 替代写法 / 说明 |
|---|---|---|---|---|
| B-1（B3） | safe-bool 隐式转 `bool` | `bool b = up;` / `take_bool(up)` 被 `explicit operator bool` 拒绝 | C++98 无 explicit 转换函数：`operator _UnspecifiedBoolType`（成员函数指针）可隐式转 bool ⇒ 上述 4 形态可用（C3/C4/C14/C15）；`int`/算术/比较/`delete` 均正确拒绝 | 需要严格性时用 `static_cast<bool>(x)` 上下文/显式上下文；契约 U11/S9 已登记 B |
| B-2（B-5/B-6） | `unique_ptr` copy-init / 按值返回 | `unique_ptr<int> q = std::move(p);`、`= make_unique<T>()`、返回 `unique_ptr` | C++98 copy-init 在用户定义转换后仍要求目标拷贝构造可访问（拷贝私有）⇒ 失败；异型/const 转换 copy-init 同族（A9/A15/E36） | 直接初始化 `unique_ptr<T> q(cxx14::move(p));`/`q(cxx14::make_unique<T>(...));` 或赋值 `q = cxx14::move(p);`（A7/A14d/E27 均可用）；工厂按值返回走 `rvalue` 载体（1.1.2 已登记） |
| B-3（C2） | `unique_ptr(nullptr_t)` 构造 | `unique_ptr<int> p = nullptr;` / `unique_ptr<int> p(nullptr);` | C++98 无 `nullptr_t`；marker 类型 `_Sp_nullptr_t*` 与 `pointer` 构造冲突（`unique_ptr<Base>(new Derived)` 二义）⇒ 不提供（C）；`unique_ptr<int> p = 0;` 拒绝，`p(0)` 走 pointer 构造可用；`shared_ptr` 的 `= 0` 可用（B3/B4） | `unique_ptr<T> p(0)` 或 `p.reset()`；契约 §0 C2 已登记 |
| B-4 | `move(x)` tag 不穿透 `const&` 非构造入口 | `std::move(x)` 是 `T&&`，可绑 `const T&`：`sp == std::move(other)`、`sp.owner_before(std::move(other))`、`get_deleter(std::move(sp))`、`std::move(p).release()` 等 | cxx14 `move(x)` 是 `tag<T>` 借用标记，不伪装成 `T`/`T&&` ⇒ 这些 `const&`/成员入口拒绝（1.1.2 B-1/B-7 同族；`tag_constref_b4.log` 3 项 REJECT vs std ACCEPT） | 用命名左值（`sp == other`、`sp.owner_before(other)`、`get_deleter(sp)`、`p.release()`）；需转移的入口用契约 tag 形参（本模块已覆盖 unique_ptr/shared_ptr/weak_ptr 的构造/赋值/转换） |
| B-5（诊断） | 错误转换/约束失败的报错形态 | SFINAE 淘汰（`no matching function`/`no viable conversion`） | `__shared_ptr` 转换构造无模板默认实参（C++98 限制，代码注释已说明），错误类型在成员初始化处硬错；最终均**编译期拒绝**（E1–E9/E19 全 REJECT） | 不影响接受度；仅诊断形态差异，登记 |
| B-6（诊断） | `= delete` → private 未定义 | `deleted function` | `is private within this context`（C++98 既定映射；1.1.3 已登记） | 负向 24 条锁定错误形态；不写成与 `= delete` 完全等价 |
| B-7（诊断） | `unique_ptr` 数组转换移动 | GCC 6.4 std 同样拒绝（A11/A12 SAME REJECT）；`unique_ptr<Base[]> b(new Derived[1])` 两侧同样拒绝（E10） | 与 GCC 6.4 行为一致（数组安全转换边界） | 维持（A/B 记录，不提供额外放宽） |

## 5. 测试补充（`tests/unit/smart_ptr/explicit_conversion_test.cpp`，10 TEST）

| TEST | 覆盖 |
|---|---|
| `ExplicitRawPointerAndNullConstruction` | 裸指针显式构造（unique/数组/shared）、`0` 空指针直构；`shared_ptr = 0` copy-init（C++14 `= nullptr` 同形）；默认空态 |
| `UniquePtrConvertingMoveAndConst` | `unique_ptr<Derived>`→`<Base>` 转换移动、加 const 转换、tag 移动/赋值（源置空） |
| `SharedPtrImplicitConstAndVoidConversions` | shared 异型/加 const/转 void 隐式；weak 加 const；tag 移动 |
| `WeakPtrFromSharedRvalueDoesNotConsumeSource` | **P0 回归**：`weak_ptr = move(sp)`、`weak_ptr(move(sp))`、`w = move(sp)`、异型 `weak_ptr<Base> = move(shared_ptr<Derived>)`、赋值异型；源 sp 保持所有权/计数不变；过期源语义 |
| `SharedPtrFromWeakRvalueKeepsWeakUnchanged` | **P0 回归**：`shared_ptr(move(wp))` 同型/异型/const 目标；wp 不变；计数正确；过期 weak 抛 `bad_weak_ptr` |
| `SafeBoolContextsAndDocumentedCopyInitBoundary` | `if`/`!`/`&&`/`?:`/`static_cast<bool>`/`!!`/直接初始化 `bool b(up)` 可用；B3 边界 `bool b = up`、`take_bool(up)` 记录 |
| `UniquePtrMoveOnlyFormsAndCopyInitBoundary` | tag 移动、工厂载体直接初始化/赋值、转换移动；B-5/B-6 copy-init 边界（探针锁定） |
| `SmartPtrConversionInterop` | `shared_ptr = make_unique<Derived>`、`shared_ptr = move(unique)`、`sp = make_unique`、weak 自工厂（保留 owner）、weak→shared 显式直构 |
| `DefaultDeleteImplicitConversionAndCall` | `default_delete<Base> = default_delete<Derived>()` copy-init、调用、拷贝；`unique_ptr<Base>(new Derived)` |
| `PointerCastFamilyExplicit` | `static_pointer_cast`/`dynamic_pointer_cast`/`const_pointer_cast` 与共享计数；不相关类型拒绝由探针锁定 |

## 6. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0** | **1 类（8 形态，已修复）** | `weak_ptr` ← rvalue `shared_ptr`（copy-init/direct/assign、同型/异型）；`shared_ptr` 直接构造 ← rvalue `weak_ptr`（同型/异型/const 目标）；修复 = `shared_ptr.hpp` +3 个 tag 形参入口（+30 行）；109 项探针 DIFF 19 → 10（剩余 10 全为 B/C 已登记边界） |
| **P1/B** | 6 | B-1（B3 safe-bool 隐式 bool）、B-2（B-5/B-6 copy-init/按值返回）、B-3（C2 `unique_ptr(nullptr_t)`）、B-4（tag 不穿透 `const&` 非构造入口）、B-5/B-6（诊断形态：约束硬错、private vs deleted）、B-7（数组安全转换与 GCC 相同） |
| **P2** | 2 | ① explicit/safe-bool/转换专项测试缺口 → **本轮补 10 TEST**；② 契约 `smart_ptr.md` 未单列本轮 tag 跨类型右值入口与 B 边界 → 本报告承载（写范围限定；负向清单未改） |
| 误报排查 | — | safe-bool 20/20 SAME（无 `int`/算术/`==true`/`delete` 泄漏）；explicit 构造 0 处隐式放宽；move-only 0 处可拷贝；约束负向 0 处误接受 |

**不把 B 写成 A**：safe-bool copy-init/形参实参、`unique_ptr` copy-init、`= 0` 空指针、tag 不穿透 `const&`、诊断形态均明确登记 B/C；P0 修复只覆盖「不消费源的右值跨类型构造/赋值」且保持全部 explicit/约束/负向不变。

## 7. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/smart-move \
      -B /home/wpx/桌面/tmp/cxx14-114-build-smart -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-114-build-smart -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-smart -L cxx14_module_smart_ptr -j3  # 18/18 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-smart -j3                         # 308/308 PASS
python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 3              # 24/24 PASS
python3 tools/test_purity.py --repo . --module smart_ptr                              # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module smart_ptr                      # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                         # PASS
# 探针（修复后，均为 SAME 或已登记 B/C）：
python3 /home/wpx/桌面/tmp/cxx14-114-probes-smart/run_explicit_probes.py   # 51 项：SAME 42 / DIFF 9（全 B/C）
python3 /home/wpx/桌面/tmp/cxx14-114-probes-smart/run_extra_probes.py      # 38 项：SAME 37 / DIFF 1（E36 B-5）
python3 /home/wpx/桌面/tmp/cxx14-114-probes-smart/run_safebool_probes.py   # 20 项：SAME 20
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j3`） | PASS |
| `ctest -L cxx14_module_smart_ptr` | **18/18 PASS**（含新增 `cxx14_test_unit_smart_ptr_explicit_conversion_test`） |
| 全量 `ctest -j3` | **308/308 PASS** |
| 负向用例（module smart_ptr） | **24/24 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵） |
| 测试包含粒度守卫 | **PASS**（985 条 include / 0 细粒度） |
| 探针矩阵（109+3 项） | 修复前 DIFF **19** → 修复后 DIFF **10**（全部 B/C 已登记） |

## 8. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/smart_ptr/shared_ptr.hpp` | **P0 修复（+30 行）**：新增 `weak_ptr(const tag<shared_ptr<_Tp1>>&)`、`weak_ptr::operator=(const tag<shared_ptr<_Tp1>>&)`、`explicit shared_ptr(const tag<weak_ptr<_Tp1>>&)` 三个 tag 形参入口（C++14 `std::move(sp)`→weak / `std::move(wp)`→shared 语义；不消费源、保持 explicit/约束/bad_weak_ptr） |
| `tests/unit/smart_ptr/explicit_conversion_test.cpp` | **新增**：10 个 TEST（explicit 构造、P0 右值跨类型转换回归、safe-bool 上下文与 B3 边界、move-only/copy-init 边界、转换互操作、default_delete、pointer_cast） |
| `docs/验证/1.1.4/smart_ptr.md` | **新增**：本验证报告 |

基线 `4a0f6002`（1.1.3）；分支 `ver114/smart-move`；不 push。
