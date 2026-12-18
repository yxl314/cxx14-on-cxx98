# move —— 1.1.4 第一轮属性验证（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（属性族：**explicit / safe-bool / 隐式转换 / move-only**） |
| 模块 | `move`（公开头 1 个：`include/cxx14/move/move.hpp` 1322 行；私有 detail 适配头 3 个） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/move` / `ver114/move` |
| 基线 | `4a0f6002`（1.1.3 集成合并，tag `1.1.3`） |
| C++14 参考 | vendored GCC 6.4：`bits/move.h`（`std::move`/`forward`/`move_if_noexcept`/`swap`）、`utility`（`std::exchange`）；本机 g++ 15.2 `-std=c++14` 标准库作为转换接受度 oracle；`tag`/`rvalue`/`move_traits` 为本库扩展载体（按契约 #1–#35 与 C++14 `T&&` 的标准转换规则对照） |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径）；严格编译 g++/clang++ `-Wall -Wextra -pedantic -Werror` |
| 审计维度 | ① explicit 构造/转换（`tag(T&)`、`rvalue(T*)`/`rvalue(T&)`、`rvalue(tag)`）；② **隐式转换**（C++14 `T&&` 的派生→基类 / cv 限定转换；move 结果消费；`move_if_noexcept`/`fwd`/`forward`/`exchange` 实参转换）；③ safe-bool / traits 隐式布尔/整型转换；④ move-only（tag/rvalue 搬运不复制、载体复制即转移、copy-init 边界） |
| 结论 | **P0 = 1 类（派生→基类 / cv 限定 tag 隐式转换，9 个探针形态，已修复）**：C++14 的 `T&&` 在调用点执行标准转换——`Base b(std::move(derived))`、`Base&& r = std::move(derived)`、`const Base&& r = std::move(x)`；cxx14 的 `tag<T>` 作为 `T&&` 载体**没有** tag 间转换，`tag<Derived>` 不能转 `tag<Base>` ⇒ `Base b(cxx14::move(derived))`、`tag<Base> t = cxx14::move(derived)`、`take_tag_base(cxx14::move(derived))`、`fwd`/`move_if_noexcept`(derived) 经基类 tag 构造、载体切片转基类标签等全部硬错误。修复：`tag<T>` 增**转换构造**（`tag<Derived>`→`tag<Base>`/`tag<const Base>`/`tag<Base&>`…，仅当指针可隐式转换；反向/不相关/私有或二义基类保持拒绝）+ `tag_value<void>` 惰性特化 + 显式引入 type_traits（`is_convertible`）。其余属性面与 C++14 一致：explicit 构造 0 处放宽；traits 隐式 bool/int 与 `std::integral_constant` 同形（无额外泄漏）；move-only 搬运不复制；9 项 B 边界登记。**源码 +29 行**；新增 **10 TEST** |
| 测试 | 新增 `tests/unit/move/explicit_conversion_test.cpp`（10 TEST）；既有 move 11 TU 全绿 |
| 结果 | move 模块 ctest **12/12 PASS**（含新增 TU）；全量 ctest **308/308 PASS**；负向 move **12/12 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；严格编译 g++/clang++ PASS；探针：显式/隐式矩阵 **59/59 PASS**（SAME 42 + BOUNDARY 9 + CXX_ONLY 8）；派生矩阵修复前 SAME 3/DIFF 12 → 修复后 **SAME 17/DIFF 3**（剩余 3 项为 B 边界） |
| 探针 | `/home/wpx/桌面/tmp/cxx14-114-probes-move/`：`run_move_explicit_probes.py` + `move_explicit_final.log`（59 项）；`run_derived_probes.py` + `move_derived_matrix.log`（修复前 15 项）/`move_derived_after.log`（修复后 20 项）；`move_explicit_matrix_v1.log`（首版原始记录） |

## 1. 审计口径

- **P 级定义（1.1.4 计划书 §2/§4）**
  - **P0**：必须修复——explicit 构造可隐式；safe-bool 允许不应有的 bool/int 转换；move-only 可拷贝；转换运算符/隐式转换失效（C++14 合法形态在 cxx14 不可用且可在 C++98 近似实现）。
  - **P1/B**：C++98 不可精确表达（无右值引用/引用折叠/`noexcept`/`explicit operator bool`、tag 载体与 `T&&` 的表示差异），登记 B 类边界并写清限制。
  - **P2**：测试/契约/文档缺口、诊断差异。
  - **A / B / C / N/A**：A = 与 C++14 同类规则/契约一致；B = 已登记近似边界；C = 显式不提供。
- **对照方式（三轨）**
  1. **声明级**：逐项核对 C++14 `T&&` 可参与的隐式转换（[conv] 派生→基类、cv 限定、按值/copy-init、const& 绑定、函数实参传递）在 `tag`/`rvalue`/`move`/`move_if_noexcept`/`fwd`/`forward`/`exchange` 的落点；对照 GCC 6.4 `bits/move.h`、`utility` 与契约 #1–#35；
  2. **编译级**：`run_move_explicit_probes.py` 59 项（SAME / BOUNDARY / CXX_ONLY 分类，修复后 59/59 PASS）+ `run_derived_probes.py` 20 项（修复前/后对拍）；
  3. **测试级**：新增 10 TEST 固化 P0 修复与 A 面正向语义、B 边界可观察语义；既有 move 11 TU（含 `special_members_test`/`ref_boundary_test`/`rvalue_test`/`swap_test`/`exchange_forward_test` 等）全量回归；负向 12 条保留。
- **B 不写成 A**：move-only copy-init、`const T&`/`const Base&` 绑定 move 结果、跨类型 exchange、`forward<T&>`、tag 显式构造等均按 B/C 登记，不宣称与 C++14 等价。

## 2. 审计矩阵

### 2.1 explicit 构造/转换矩阵（0 处放宽）

| # | 形态 | C++14 规则 | cxx14 现状 | 判定 | 证据（探针/单测） |
|---|---|---|---|---|---|
| 1 | `tag<T>(T&)` 普通左值→tag | `std::move(x)` 需显式调用；左值本身不隐式变右值 | **explicit**；`tag<int> t = x` 编译拒绝（契约 #28） | **A** | A1；契约负向 #4；单测 `TagExplicitValueConstructionAndCopy` |
| 2 | `rvalue<T>(T&)` / `rvalue<T>(T*)` | 移动/接管需显式 | **explicit**；`rvalue<S> r = s` 拒绝（A11） | **A** | A11（CXX_REJECT）；探针 |
| 3 | `rvalue<T>(const tag<T>&)` | 交付载体 copy-init（契约 #4） | **非 explicit**：`rvalue<S> r = cxx14::move(s)` 可用 | **A（契约 #4）** | A12；单测 `RvalueCarrierExplicitAndImplicitConstruction` |
| 4 | `tag<T>` 值构造到转换构造（1.1.4 新增） | 派生→基类 / cv 转换隐式 | **非 explicit**（仅 source 已为 tag 时）；不新增「普通左值→tag」隐式路径（#28 保持） | **A（P0 修复）** | G1–G6/G8/G13/G14；单测 `TagDerivedToBaseAndCvConversions` |
| 5 | `tag<int>` 从 `tag<int&>` / `tag<Derived>` 等 | C++14 右值引用转换 | 转换构造按归一化指针可转换判定 | **A（契约 #3 等价）** | 单测 `TagDerivedToBaseAndCvConversions` |
| 6 | 裸临时量/字面量 `move(42)`、`move(T())` | 合法 | 无匹配（契约 #25 C；负向 `neg_move_literal_rejected`/`neg_move_temp_object_rejected`） | **C** | 既有负向 |
| 7 | `tag<void>` | 无对应 | 占位不可构造；转换构造 SFINAE 经 `tag_value<void>` 不形成硬错误 | **A（占位）** | B0/单测 `TraitsIntegralConstant…` |

### 2.2 P0：派生→基类 / cv 限定 tag 转换矩阵（修复前/后）

| # | 形态 | std C++14 | 修复前 cxx14 | 修复后 | 判定 |
|---|---|---|---|---|---|
| G1 | `Base b(cxx14::move(derived))`（基类有 tag 构造） | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G2 | `tag<Base> t = cxx14::move(derived)`（copy-init） | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G3 | `tag<Base> t(cxx14::move(derived))`（direct-init） | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G4 | `tag<const Base> t = cxx14::move(derived)`（cv 限定） | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G5 | `tag<Base&> t = cxx14::move(derived)` | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G6 | `tag<const Base&> t = cxx14::move(derived)` | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G7 | `const Base& r = cxx14::move(derived)` | ACCEPT | REJECT | REJECT | **B-1**（需第二重 UDC） |
| G8 | `take_tag_base(cxx14::move(derived))`（`const tag<Base>&` 形参） | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G9 | `take_base_ref(cxx14::move(derived))`（`const Base&` 形参） | ACCEPT | REJECT | REJECT | **B-1** |
| G10 | `Base b(cxx14::move_if_noexcept(derived))` | ACCEPT | ACCEPT | ACCEPT | A（拷贝回退/转换） |
| G11 | `Base b(cxx14::move(const_derived))`（const 派生→基类拷贝） | ACCEPT | ACCEPT | ACCEPT | A（拷贝） |
| G12 | `tag<Base> t = cxx14::move(const_derived)` | ACCEPT | REJECT | REJECT | **B-5**（`move(const)` 返回 const&，非 tag） |
| G13 | `Base b(cxx14::rvalue<Derived>(d))`（载体切片→基类 tag） | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G14 | `Base b(cxx14::fwd(cxx14::move(derived)))` | ACCEPT | **REJECT** | **ACCEPT** | **P0 修复** |
| G15 | `tag<Base> t(derived)`（直接基类 tag；既有替代写法） | ACCEPT | ACCEPT | ACCEPT | A |
| G16 | 派生类自带 tag 构造：`Base b(move(derived_tagged))` | ACCEPT | —（修复后测） | ACCEPT | A |
| G17 | 私有基类转换 | REJECT | — | REJECT | A（访问约束保持） |
| G18 | 二义基类转换（多继承） | REJECT | — | REJECT | A（歧义保持） |
| G19 | 不相关类型 `tag<U> = move(derived)` | REJECT | — | REJECT | A |
| G20 | 去 cv（`tag<Base> ← tag<const Base>`） | REJECT | — | REJECT | A |

> 探针汇总：修复前 15 项 **SAME 3 / DIFF 12**（`move_derived_matrix.log`）；修复后 20 项 **SAME 17 / DIFF 3**（G7/G9/G12 为 B 边界，`move_derived_after.log`）。

### 2.3 隐式转换 / 消费边界矩阵（59 项探针分类）

| 组 | 内容 | 结果 |
|---|---|---|
| A（move/tag/rvalue，20 项） | `S y = move(s)`（可拷贝 copy-init）A4 SAME；`MO y = move(mo)` A5 BOUNDARY；`const S& r = move(s)` A6 SAME 编译（语义 B-1）；`S y(move(s))`/`MO y(move(mo))` A7/A8 SAME；`take_s(move(s))` A9 SAME；`take_mo(move(mo))` A10 BOUNDARY；`rvalue<S> r = s` A11 REJECT；`rvalue<S> r = move(s)` A12 ACCEPT；工厂载体 A13/A14/A15/A16/A20；`make_rvalue`/`make_rvalue_copy` A13/A14；切片 A17；平凡/const 平凡 A18/A19 SAME | SAME 12（ACCEPT 11 + REJECT 1）+ BOUNDARY 3 + CXX_ONLY 5 |
| B（traits safe-bool，6 项） | `bool b = is_tag<...>::value`、`bool b = is_tag<...>()`、`if (is_rvalue<...>())`、`is_tag<...> t; bool b = t;`、`int i = is_tag<...>()`、`bool b = move_traits<int>::nothrow_move` | **6/6 SAME**（与 `std::integral_constant` 同形；无额外 int/bool 泄漏） |
| C（move_if_noexcept，8 项） | `const S& r = move_if_noexcept(s)` C1 SAME 编译（语义 B-1）；`S y = …` C2 SAME；`MO y = …` C3 BOUNDARY；直接初始化 C4/C5 SAME；拷贝回退 C6/C7 SAME；平凡 C8 SAME | SAME 7 + BOUNDARY 1 |
| D（fwd/forward，10 项） | `const S& r = fwd(s)` D1 SAME；`S y(fwd(move(s)))` D2 SAME；`S y = fwd(move(s))` D3 SAME；`MO y = fwd(move(mo))` D4 BOUNDARY；`MO y(fwd(make_rvalue(...)))` D5 SAME；`forward` 同形 D6/D7 SAME；`forward<S>(move(s))` D8 SAME；`forward<S&>(s)` D9 BOUNDARY（C #26）；`forward<S>(s)` D10 SAME（std 亦接受） | SAME 8 + BOUNDARY 2 |
| E（exchange/swap，11 项） | 拷贝入口 E1/E4/E5 SAME；tag 入口 move-only→载体 E2 SAME；`MO o = exchange(mo, move(mo2))` E3 BOUNDARY；异型新值 E6/E7 BOUNDARY（B-6 1.1.2）；`exchange(mo, mo2)` E8 SAME REJECT；const obj E9 SAME REJECT；`swap(mo1,mo2)` E10 SAME；异型 swap E11 SAME REJECT | SAME 8（ACCEPT 5 + REJECT 3）+ BOUNDARY 3 |
| F（move-only 载体，4 项） | `MO y(move(mo))` + 载体 F1 SAME；载体复制即转移 F2；`make_rvalue(new MO)` F3；`make_rvalue_copy(mo)` F4 拒绝 | SAME 1 + CXX_ONLY 3 |
| **合计** | 59 项：**SAME_ACCEPT 38 + SAME_REJECT 4（SAME 42）、BOUNDARY 9、CXX_ACCEPT 6 + CXX_REJECT 2（CXX_ONLY 8）** | **59/59 PASS** |

> BOUNDARY 9 = A5/A10/C3/D4/E3/E6/E7/G7/G9 类（已登记 B：move-only copy-init/按值、`const&` 绑定；G7/G9 见派生矩阵）；CXX_ONLY = 扩展载体行为（显式/工厂/载体复制/切片等，按契约 #4/#13/#28 预期）。

### 2.4 safe-bool / traits 与 move-only 矩阵

| 项 | 结论 | 证据 |
|---|---|---|
| safe-bool | `tag`/`rvalue` **无** `operator bool`/任何隐式 bool 转换；`if (tag)`/`bool b = rvalue` 均拒绝（std 无对应类型，N/A）；`empty()` 为显式方法 | 声明级 + 探针/单测 |
| traits 隐式转换 | `is_tag`/`is_rvalue` 继承 `integral_constant`：`value`、对象→bool、对象→int（bool 提升）与 `std::integral_constant` 完全同形（6/6 SAME）；无多余 int/算术/比较泄漏 | B1–B6 |
| `move_traits` | `nothrow_move` 为整型申报位；`bool`/`if` 隐式布尔正常；`move_traits<T>` 派生 `move_traits_base<T>`；用户特化可用 | 单测 `TraitsIntegralConstantAndMoveTraitsConversions`；1.1.3 既有 |
| move-only 搬运 | `move_only`（拷贝私有）经 `tag`/`rvalue` 搬运零拷贝：`MO y(move(mo))`、`rvalue<MO> r = move(mo)`、`MO y(move(r))`、`MO y(make_rvalue(new MO))`；live/构造计数闭合；`make_rvalue_copy(mo)` 编译拒绝 | 单测 `MoveOnlyResourceThroughTagAndCarrier`；F1–F4 |
| 载体可拷贝 | `rvalue<MO>` 复制即转移（源载体空、无双所有权；1.1.3 B-1） | F2；既有 `special_members_test` |

## 3. P0 修复详情

| 项 | 内容 |
|---|---|
| 缺陷 | C++14 中 `T&&` 在调用点执行标准转换（派生→基类、cv 限定、`const&` 绑定）：`Base b(std::move(d))` 经 `Base` 的移动构造（派生→基类转换）；`Base&& r = std::move(d)`；`const Base&& r = std::move(x)`。cxx14 的 `move(d)` 返回 `tag<Derived>`，`tag` 无任何转换路径 ⇒ 上述 9 个形态（G1–G6/G8/G13/G14）全部硬错误。其中 `Base b(cxx14::move(derived))` 是最典型的「基类有 tag 移动构造、派生对象被移动」场景。 |
| 基线证据 | `move_derived_matrix.log`：G1–G6/G8/G13/G14 = REJECT vs std ACCEPT（15 项中 DIFF 12）。 |
| 修复（`include/cxx14/move/move.hpp`，+29 行） | ① `tag<T>` 增转换构造（`:439-452`）：`template<typename _Up> tag(const tag<_Up>&, enable_if<is_convertible<tag_value<_Up>::type*, _M_value_type*>>::type* = 0)`，以 `tag_address_of<_M_value_type>::get(__o.get())` 取目标基类/限定指针；仅当**归一指针可隐式转换**（Derived*→Base*、T*→cv T*；含 `tag<T&>`↔`tag<T>` 归一等价）时参与，反向/向下/不相关/私有或二义基类由 `is_convertible` 判假；② `tag_value<void>` 惰性特化（`:216-221`）：实参为 `tag<void>` 时只取 `type`，不形成 `void&` 硬错误；③ 显式 `#include <cxx14/type_traits/type_traits.hpp>`（`:47-49`，底层模块无环，`aligned_buffer` 已传递引入，此处声明依赖）。 |
| 语义对拍 | 与 GCC 6.4 一致：基类 tag 构造经转换后窃取基类子对象（G1/G16：`derived.value=0`、`extra` 保持——仅基类部分被搬走）；`tag<Base>` 指向派生对象的基类子地址（单继承同址）；cv/引用标签返回对应 cv 引用；私有/二义基类与不相关类型保持编译期拒绝（G17–G20）；不改变普通左值→tag 的显式性（契约 #28，A1 仍拒绝）。 |
| 回归 | 既有 move 11 TU、负向 12 条、全量 308 全绿；严格编译 g++/clang++ `-Wall -Wextra -pedantic -Werror` 零告警；`tag<T&>`/数组/函数标签与 utility/smart_ptr 既有 tag 入口无歧义回归（`tag<unique_ptr<...>>` 等非指针派生关系不触发转换）。 |
| 修复后证据 | `move_derived_after.log`：G1–G6/G8/G13/G14 全部 ACCEPT/SAME；20 项 SAME 17 / DIFF 3（剩余 G7/G9/G12 = B-1/B-5）。 |

## 4. B / C 边界登记（C++98 限制，不写成 A）

| # | 边界 | C++14 合法形态 | cxx14 现状与限制 | 替代写法 |
|---|---|---|---|---|
| B-1 | move 结果绑定 `const T&` / 派生→基类 `const Base&` | `const T& r = std::move(x)`（绑定原对象，源不变）；`const Base& r = std::move(derived)`（派生→基类直接绑定） | 同型：可编译但经 `T(const tag&)` 构造临时量并搬空源（A6/C1/D7，语义与 std 不同，登记 B）；派生→基类（G7/G9）：需 tag→tag 再 tag→Base 两重用户定义转换 ⇒ 编译拒绝 | 派生：`Base b(cxx14::move(d));`（基类 tag 构造）或 `const Base& r = d;`；同型：直接 `const T& r = x;`（不动源）或直接消费 `T y(cxx14::move(x));` |
| B-2 | move-only 的 copy-init / 按值形参 | `MO y = std::move(m);`、`take_mo(std::move(m));`、`MO y = std::move_if_noexcept(m);`、`MO y = std::forward<MO>(std::move(m));`、`MO o = std::exchange(m, std::move(m2));`、`MO y = std::move(factory());` | C++98 copy-init 在用户定义转换后仍要求目标拷贝构造可访问（move-only 拷贝私有）⇒ 拒绝（A5/A10/C3/D4/E3/A15）；C++14 经移动构造/省略 | 直接初始化 `MO y(cxx14::move(m));`、`MO y(cxx14::make_rvalue(new MO));`；exchange 旧值用 `rvalue<MO>` 载体（契约 #23）；工厂用 `rvalue` 载体（同 1.1.2 B-5/B-6） |
| B-3 | `exchange` 新值类型/旧值交付 | `exchange(T&, U&&)` 任意 U（含异型 `Base←Derived`）；返回 `T` | 只提供 `const T&` 拷贝入口与 `const tag<T>&` tag 入口（同型）；异型新值 E6/E7 拒绝、move-only 旧值交付载体 E3（1.1.2 B-6 已登记，本轮探针 G/E 复证） | 拷贝入口 / tag 入口 + 载体消费；异型先构造同型临时量 |
| B-4 | `forward<T>` 任意显式模板实参 | `std::forward<T&>(x)` 等任意 cv/引用组合（引用折叠） | 无引用折叠；只提供 tag/rvalue/const P& 受限入口：`forward<S>(tag)` 可用（D8）；`forward<S&>(s)` 拒绝（D9，契约 #26 C）；`forward<S>(s)`（非引用实参+左值）与 std 一样接受（D10，返回 const&/S&& 均绑定原对象） | 单跳转发（契约 #19）；`fwd`/`forward` 仅用于工厂参数→单次构造 |
| B-5 | `move(const T&)` 返回形态与 `tag<Base>` copy-init | `std::move(const D&)` 返回 `const D&&`，可绑定 `const Base&&`/`tag` 类比 | 入口 ⑥（契约 #15）返回 `const T&`（非 tag）⇒ `tag<Base> t = cxx14::move(const_d)` 拒绝（G12）；直接 `tag<const Base> t(cxx14::move(const_d))` 可用；同型 `const T& r = cxx14::move(const_x)` 绑定原对象 | 需要只读借用时直接 `const Base& r = d;` / `tag<const Base> t(d);`；显式 `tag<const Base>(cxx14::move(const_d))` |
| B-6 | `tag` 显式构造与「移动必须显式」 | 右值引用由 `std::move` 显式产生；普通左值不隐式变右值 | `tag(T&)`/`rvalue(T&)`/`rvalue(T*)` explicit（A1/A11 拒绝）；仅 tag→tag 的派生/cv 转换非显式（P0 修复不新增左值→tag 路径，契约 #28 保持） | 需要移动/借用时显式 `cxx14::move(x)` / `rvalue<T>` |
| B-7 | 私有/二义基类与旧编译器探针 | 标准 access/歧义规则拒绝 | 转换谓词用 `type_traits::is_convertible`：有内建（GCC4.4+/Clang/MSVC 经典集）时与 std 一致（G17/G18 拒绝）；无内建回退表达式探针在私有基类上的访问错误可能硬报（type_traits 已登记的探针限制，不引入假接受） | 派生→基类 tag 转换仅用于公有基类 |
| B-8 | 载体可拷贝性 / 切片 / 空载体 | 无对应载体类型（move-only 不可拷贝） | `rvalue<T>` 复制即转移（1.1.3 B-1）；`tag<T> = rvalue<T>` 切片仅载体存活期有效（1.1.3 B-3）；空载体 `get()` 契约外（B-9） | 单次消费契约；slice 后勿超载体生命周期 |
| B-9 | `exchange` 自交换 / 拷贝入口语义 | `std::exchange` 语义 | 拷贝入口旧值经 `move_if_noexcept` 搬出、新值拷贝赋值（源不变）；tag 入口自交换只搬旧值（契约 #23）；move-only 左值新值两侧同样拒绝（E8，std 拒绝） | 契约 #22/#23 |

## 5. 测试补充（`tests/unit/move/explicit_conversion_test.cpp`，10 TEST）

| TEST | 覆盖 |
|---|---|
| `TagExplicitValueConstructionAndCopy` | `tag(T&)` 显式直接构造/拷贝/赋值/写穿；explicit move 语义（契约 #1/#2/#28） |
| `TagDerivedToBaseAndCvConversions` | **P0 回归**：`tag<Base>`/`tag<const Base>`/`tag<Base&>`/`tag<const Base&>` ← `move(derived)`（copy-init + direct-init）；`tag<const T>`←`tag<T>`、`tag<T&>`↔`tag<T>`、`tag<volatile T>` |
| `DerivedMoveConsumptionThroughBaseTagConstructor` | **P0 回归**：`Base b(move(derived))`、`move_if_noexcept(derived_tagged)`、`fwd(move(derived))`、`Base b(make_rvalue(new Derived))`、载体切片 `tag<Base> = carrier`、载体移交基类 tag 构造 |
| `RvalueCarrierExplicitAndImplicitConstruction` | `rvalue(T&)` explicit 窃取、`rvalue = move(s)` 非 explicit、`make_rvalue(new T)` / `make_rvalue_copy` 工厂 copy-init、载体复制即转移、`tag<T>` 切片借用 |
| `MoveResultConsumptionAndConstRefBoundary` | move 结果 copy-init/直接初始化搬空源；`const T& = move(x)`/`move_if_noexcept(x)` 的 B 语义（临时量、源搬空）；`T y = move_if_noexcept(x)` |
| `MoveOnlyResourceThroughTagAndCarrier` | move-only 经 tag/载体搬运零拷贝：`MO y(move(mo))`、`rvalue<MO> = move(mo)`、`MO y(move(r))`、`MO y(make_rvalue(new MO))`；live/tag_ctor 计数闭合 |
| `TraitsIntegralConstantAndMoveTraitsConversions` | `is_tag`/`is_rvalue` 的 value/对象→bool/对象→int 转换（与 `std::integral_constant` 同形）；`tag<void>` 形态；`move_traits::nothrow_move` |
| `MoveIfNoexceptBranchesAndCopyFallback` | nothrow 分支经 tag 构造消费（基类/同型示例）；拷贝回退 const& 绑定原对象、源不变；自定义 `nothrow_move=0` 强制回退 |
| `FwdForwardSingleHopConversions` | fwd/forward 裸左值→const P& 绑定原对象；tag/rvalue 单跳消费；`forward<T>(tag)` 受限显式入口；`forward<T>(lvalue)` 与 std 同址；move-only 直接初始化 |
| `ExchangeImplicitConversions` | 拷贝入口（旧值搬出/新值拷贝/源不变）；tag 入口（旧值进载体/新值移动赋值/源搬空）；move-only 经载体；自交换只搬旧值；标量入口；`swap` |

## 6. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0** | **1 类（9 探针形态，已修复）** | `tag<Derived>`→`tag<Base>`/`tag<const Base>`/`tag<Base&>`/`tag<const Base&>` 等派生→基类/cv 隐式转换缺失；`tag<T>` 转换构造（+`tag_value<void>`、显式 type_traits 依赖；+29 行）修复，派生矩阵 SAME 3→17 |
| **P1/B** | 9 | B-1 `const&` 绑定 move 结果（同型临时量语义 + 派生 G7/G9）；B-2 move-only copy-init/按值；B-3 exchange 异型/旧值交付（B-6 1.1.2）；B-4 `forward<T>` 显式（C #26）；B-5 `move(const T&)` 返回 const&（#15）；B-6 tag 显式/#28；B-7 私有/二义基类与旧编译器探针；B-8 载体可拷贝/切片（1.1.3）；B-9 exchange 自交换/空载体（既有） |
| **P2** | 2 | ① explicit/隐式转换/派生 tag 专项测试缺口 → **本轮补 10 TEST**；② 契约 `move.md` 未登记 tag 转换构造（派生→基类/cv）与 B-1/B-2 清单 → 本报告承载（写范围限定；负向/契约未改） |
| 误报排查 | — | explicit 构造 0 处隐式放宽（A1/A11 仍拒绝）；safe-bool/ traits 6/6 SAME 无额外 bool/int 泄漏；move-only 0 处复制；派生转换负向（去 cv/向下/不相关/私有/二义）0 处误接受 |

**不把 B 写成 A**：`const&` 绑定 move 结果的临时量语义、move-only copy-init、跨类型 exchange、`forward<T&>`、`move(const)` 返回形态均明确登记 B；P0 仅补「已显式产生的 tag 之间的标准派生/cv 转换」，未放宽任何左值→tag 或 move-only 复制/拷贝路径。

## 7. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/move \
      -B /home/wpx/桌面/tmp/cxx14-114-build-move -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-114-build-move -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-move -L cxx14_module_move -j3  # 12/12 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-move -j3                       # 308/308 PASS
python3 tools/run_negative_tests.py --repo . --module move --jobs 3                # 12/12 PASS
python3 tools/test_purity.py --repo . --module move                                # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module move                        # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                      # PASS
python3 /home/wpx/桌面/tmp/cxx14-114-probes-move/run_move_explicit_probes.py       # 59/59 PASS
python3 /home/wpx/桌面/tmp/cxx14-114-probes-move/run_derived_probes.py             # 20 项：SAME 17 / DIFF 3（B-1/B-5）
# 严格编译（g++/clang++ -std=c++98 -Wall -Wextra -pedantic -Werror）：PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j3`） | PASS |
| `ctest -L cxx14_module_move` | **12/12 PASS**（含新增 `cxx14_test_unit_move_explicit_conversion_test`） |
| 全量 `ctest -j3` | **308/308 PASS** |
| 负向用例（module move） | **12/12 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（新增标记指向 `move:1/4/8/10/18/19/22/28` A/B 行） |
| 测试包含粒度守卫 | **PASS**（985 条 include / 0 细粒度） |
| 探针矩阵 | 显式/隐式 **59/59 PASS**；派生 **修复前 SAME 3/DIFF 12 → 修复后 SAME 17/DIFF 3**（剩余 B 边界） |
| 严格编译 | g++ / clang++ `-std=c++98 -Wall -Wextra -pedantic -Werror`：**PASS**（0 告警） |

## 8. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/move/move.hpp` | **P0 修复（+29 行）**：`tag<T>` 派生→基类/cv 转换构造（`is_convertible` 约束、非 explicit）；`tag_value<void>` 惰性特化；显式 `type_traits` 依赖（`is_convertible`）；头注释登记 1.1.4 修复 |
| `tests/unit/move/explicit_conversion_test.cpp` | **新增**：10 个 TEST（explicit/tag 派生与 cv 转换、派生移动消费、载体构造、move 结果消费与 B 边界、move-only 搬运、traits 转换、move_if_noexcept、fwd/forward、exchange/swap） |
| `docs/验证/1.1.4/move.md` | **新增**：本验证报告 |

基线 `4a0f6002`（1.1.3）；分支 `ver114/move`；不 push。
