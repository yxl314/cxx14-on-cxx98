# tuple 模块 1.1.10 审查报告（模板 / 成员属性与默认构造参与约束）

- task：**task-246**（`1.1.10/tuple`，owner `w118b-2`）
- 写域：`include/cxx14/tuple/**`、`tests/cxx14/tuple/**`、`tests/negative/tuple/**`、`docs/test-contract/tuple.md`、`docs/验证/1.1.10/tuple.md`
- 基准：GCC 6.4 源码 `third_party/gcc-6.4/include/c++/6/{tuple,bits/stl_pair.h}`（C++14 分支）；宿主 std（g++ 15.2.0 / clang++ 22.1.2）仅作标准强制可观察语义补充；实现定义项（默认构造 noexcept/平凡性、布局）锁 GCC 6.4。
- 工作树：`/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver1110/integration`，基线 HEAD `c64f4bf7`（含暂停快照 `02d60606`）。

## 0. 结论摘要

| 项 | 结论 |
|---|---|
| P0 | **2**：P0-1 `detail::__tuple_ctor_pass` 空类默认构造公开 → C++14 `{}` 被尾部默认实参吸收（`tuple<int>(1, {})`、`tuple<int,int>(1,2,{})`、`tuple_cat(t1,t2,{})` 静默编译）；P0-2 `tuple` 主模板默认构造缺 `_TC2` 式参与约束（`tuple<NoDef>`/`tuple<int&>` 假阳可默认构造；`tuple<ExplDef> t = {}` 非显式）。均已模块内修复并双编译器严格档验证。 |
| P1 | **0** |
| B（新增） | **2**：T4 默认构造 noexcept/平凡性锁 GCC 6.4（`is_trivially_default_constructible<tuple<int>>`=1、`is_nothrow_default_constructible<tuple<int>>`=0；host std C++17 起变动，不写等值）；K16 定长空源 `tuple_cat(t, {})` 载体近似（本库 `const tuple<>&` 可绑 `{}`；std 变参包不能推导而拒）。C++98 档保留 K7-B 无约束默认构造（B 分档）。 |
| P2 | 新 C++14 2-TU 正测 1 目标（5 TEST，`tuple_cxx14_attr_ctor_test.cpp` + `_tu2.cpp`）；4 条 `NEG-STD: c++14` 负向（§3 #27–#30）；契约 48→53 行、§15、报告（本文件）。 |
| 改动 | `include/cxx14/tuple/tuple.hpp` +123/-9（4450→4572 行）；新增 2 正测文件 + 4 负向；契约 466 行；本报告。 |
| 门禁 | 正测严格档 g++/clang++ 全 PASS（cxx14 10/10、C++98 unit+regression 18/18 TU）；负向 30/30 双编译器；独立 ctest 28/28 PASS；contract 5/5、purity 16/16、includes PASS。 |

## 1. 范围、口径与基线

### 1.1 审计范围（§2 审计维度 → 本模块）

- **模板属性**：8 元主模板 `tuple<T0..T7>`、0 元特化、`_Tuple_impl` 递归、`pair` 交互构造/赋值/比较约束；
- **成员属性**：默认构造参与约束（`_TC2`）、`explicit`/平凡性/noexcept、静态成员与内部探针；
- **默认实参与 SFINAE 可观察语义**：尾部 `__tuple_ctor_pass` 默认实参、转换构造/赋值与 1~8 元转发构造约束（1.1.4–1.1.9 既有结论）；
- **B 类既有边界**：K7-B（C++98 默认构造无约束）、K10（cv 空元素）、K7-C 同型短路。
- 不重开：1.1.6 constexpr B-1（K8）、1.1.7 final/EBO B-2（K9）、1.1.8 K10–K13、1.1.9 K14–K15；只做声明/链接/新增行为的差分核对。

### 1.2 基线（进入 task-246 时）

- `include/cxx14/tuple/tuple.hpp` 4450 行（1.1.9 末态）；契约 `docs/test-contract/tuple.md` 410 行 / 48 行（A28/B17/C1/D2）；unit 14 TU/92 TEST、cxx14 9 TU/37 TEST、regression 4 TU/15 TEST、负向 26 条。
- 1.1.9 报告 `docs/验证/1.1.9/tuple.md`（9 节）；1.1.10 计划与 `接口属性审查范围.md` §7。
- 既有正测 27 个 tuple 目标（ctest `cxx14_module_tuple`）全绿。

## 2. 审计

### 2.1 方法与原始证据

1. **GCC 6.4 源码对照**（`third_party/gcc-6.4/include/c++/6/tuple`）：
   - `tuple:555-598`：`_TC2` / `_TC` / `_ImplicitlyConvertiblePair` / `__is_implicitly_default_constructible` 与显式/隐式默认构造分流；
   - `tuple:572-576`：构造尾部 `_TC2<_Dummy>(...)` 默认实参形态（`__tuple_ctor_pass` 对应位）；
   - `tuple:584-598`：`tuple() : _Inherited() {}` 与 `explicit tuple()` 两版；
   - `tuple:339-430`：`_Tuple_impl` 递归 `_TC` 约束（1.1.4+ 已按此修转换/赋值/转发，本机复测保持）；
   - `bits/stl_pair.h:75-79`：`piecewise_construct_t` 默认构造（1.1.9 F1 已对齐）。
2. **宿主 std 探针**（`/tmp/w118b-2-tuple/`，外部、不落仓；g++ 15.2 / clang++ 22.1.2）：
   - `dflt2.cpp`：`is_default_constructible` 矩阵 ours/std：`tuple<NoDef>`、`tuple<NoDef,int>`、`tuple<int&>`、`tuple<const int&>` 修复前 `ours=1 / std=0`（P0-2 证据）；`tuple<ExplDef>` 修复前 `is_convertible<tuple<ExplDef>,tuple<ExplDef>>` 恒真无法判显式，改用 `tuple<ExplDef> t = {}` 直接检测：修复前可编译、修复后两编译器拒（`explicit constructor`/`chosen constructor is explicit`）。
   - `tprobe3.cpp`：`tuple<int> a(1, {});`、`tuple<int,int> b(1,2,{});` 修复前两编译器 rc=0、修复后 rc=1（g++ `converting to '__tuple_ctor_pass' from initializer list would use explicit constructor`；clang++ `no matching constructor`）；std 对照同样拒。
   - `catprobe.cpp`：`tuple_cat(t1, t2, {})` 修复前 rc=0、修复后 rc=1；`tuple_cat(t, {})` 两侧 rc=0（std rc=1，K16 边界）；`tuple_cat(t1, t2, 0)` 旧版已拒（`enable_if::type* = 0` 时代遗留已由 1.1.3+ 类类型默认实参堵住，本机复测 rc=1）。
   - `matrix.cpp`：修复后 `is_default_constructible`/`is_trivially_default_constructible` 与 std 逐项等值；`is_nothrow_default_constructible<tuple<int>>` ours=0 / std=1（host C++17 后 std 变化；锁 GCC 6.4=0，T4 边界）。
   - `B<const Empty>` 继承探针：g++/clang++ `-std=c++14` 合法；host `std::tuple<const Empty>` `is_empty`=1；本库 `tuple<const Empty,int>` `is_empty`=0（K10 既有 B；见 §5.2）。
3. **实现审查**：`tuple.hpp` 默认构造仅 `CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}`（无约束）；`__tuple_ctor_pass` 为空 struct 且无显式构造；`tuple_cat` 空源重载（`:4499-4571` 10 个）第二源为具体 `const tuple<>&`；8 元内构造与 `tuple_cat` 尾部默认实参 `... = detail::__tuple_ctor_pass()`。
4. **既有测试回归**：每次修复后运行 cxx14 tuple（9 既有）与 C++98 unit/regression；首次补 `explicit` 时漏 `CXX14_DETAIL_CONSTEXPR` 致 `tuple_cxx14_constexpr_test` 失败（`non-literal type` in constant expression），补宏后 5/5 PASS。

### 2.2 逐项结论（A–D）

| 项 | 结论 | 依据 |
|---|---|---|
| `tuple` 默认构造参与约束（_TC2） | **P0-2 违规**（修后 A） | `dflt2.cpp`/`matrix.cpp`；GCC 6.4 `tuple:555-598` |
| 全元素显式可默认构造 → 整体 `explicit` | **P0-2 违规**（修后 A） | `explicit_neg.cpp`、`tuple<ExplDef> t = {}` 修前可编译/修后拒；`tprobe3` 矩阵 |
| 尾部 `__tuple_ctor_pass` 默认实参 `{}` 可观察 | **P0-1 违规**（修后 A） | `tprobe3.cpp`、`catprobe.cpp`；GCC 6.4 `tuple:572-576` |
| 转换构造/赋值/转发构造 SFINAE（1.1.4 `c05a58a`） | 通过（A；K7-A/K7-C 保留） | 既有 regression `hunt_r2_e_02` 等全 PASS |
| `is_default_constructible` 与 std | 修后 A（C++14 档） | `matrix.cpp` 全等 |
| 平凡性 `is_trivially_default_constructible<tuple<int>>` | 与 GCC 6.4 一致（B/T4） | GCC 6.4 零参 ctor 用户提供 → 非平凡；ours=1 |
| `is_nothrow_default_constructible<tuple<int>>` | 锁 GCC 6.4=0（B/T4） | GCC 6.4 ctor 未标 `noexcept`；host std C++17 起=1 |
| C++98 档 `tuple<NoDef>` | K7-B 保留（B） | `CXX14_TT_CXX11` 档外不约束；C++98 probe |
| `tuple_cat(t, {})` 空源 `{}` | K16 近似（B） | 修前修后均可；std 拒 |
| 1.1.6/1.1.7/1.1.8/1.1.9 既有 B（K8–K15） | 未变 | 对应既有 TU 全 PASS |
| 标准属性/对齐/TLS/链接 ODR | 无新增消费点/无新增 ODR 面 | 静态成员 grep 同 1.1.9；无新增 static data/friend/inline 面 |

## 3. P0 判定与修复

### 3.1 P0-1：尾部 `__tuple_ctor_pass` 零参构造显式（`tuple.hpp:167-170`）

- **修复前**：`struct __tuple_ctor_pass { };`（空类 → 隐式公开默认构造）。`enable_if<..., __tuple_ctor_pass>::type` 默认实参在函数调用处直接初始化 `__tuple_ctor_pass()`，而实参列表末尾 `{}` 可绑定该形参 → `tuple<int>(1, {})`、`tuple<int,int>(1,2,{})`、`tuple_cat(t1, t2, {})` 越权形态被静默接受（std/GCC 6.4 无此形态，硬错）。
- **修复**：`struct __tuple_ctor_pass { explicit CXX14_DETAIL_CONSTEXPR __tuple_ctor_pass() {} };`。默认实参位置 `detail::__tuple_ctor_pass()` 直接初始化仍合法；实参拷贝初始化 `{}` 被拒；`noexcept`/constexpr 参与保持（`__tuple_ctor_pass` 为字面类型，常量表达式 `constexpr tuple<int> k(1)` 仍可）。
- **验证**：`tprobe3.cpp`、`catprobe.cpp`、负向 #27/#29；`tuple_cxx14_constexpr_test` 5/5 PASS。

### 3.2 P0-2：`tuple` 主模板默认构造 `_TC2` 式参与约束（`tuple.hpp:175-262`、`:2125-2150`）

- **修复前**：单版本 `constexpr tuple() : _Inherited() {}`。`tuple<NoDef>`/`tuple<int&>` 不报错但默认构造不可用（`is_default_constructible` 假阳 1），`tuple<ExplDef>` 隐式 → `tuple<ExplDef> t = {}` 不被拒。
- **修复**（仅 `#if CXX14_TT_CXX11` 档，C++98 保持无约束，K7-B 分档）：
  - `detail::__tuple_implicit_default_probe`：`__helper(const _Up&)`；`__test(const _Up&, decltype(__helper<const _Up&>({})) *= 0)`；fallback `__test(...)`；
  - `__tuple_implicitly_default_constructible<_Tp, bool = is_default_constructible<_Tp>::value>`；
  - `__tuple_all_default_constructible<T0..T7>`（全元素 `is_default_constructible`）；
  - `__tuple_all_implicitly_default_constructible<T0..T7>`；
  - `__tuple_default_ctor_implicit_ok<_Dummy,T0..T7>` / `__tuple_default_ctor_explicit_ok<_Dummy,T0..T7>`：以公共依赖形参 `_Dummy` 包装，使 `enable_if` 仅在重载替换时求值（若直接依赖 `T0..T7`，类模板实例化即求值 → `no type named 'type' in 'enable_if<false,bool>'` 硬错；GCC 6.4 `_TC2<_Dummy>` 即为此）；
  - 两版零参 ctor：隐式版 `template<typename _Dummy=void, typename enable_if<implicit_ok<_Dummy,...>::value,bool>::type=true> constexpr tuple()`；显式版 `...explicit_ok...=false> explicit constexpr tuple()`。
- **语义**：
  - `tuple<NoDef>`、`tuple<NoDef,int>`、`tuple<ExplDef,NoDef>`、`tuple<int&>`、`tuple<const int&>`：`is_default_constructible`=0；
  - `tuple<int>`、`tuple<ImplDef>`、`tuple<ExplDef>`、`tuple<int,ImplDef>`、`tuple<>`：=1；
  - `tuple<ExplDef>` / `tuple<ExplDef,ImplDef>` / `tuple<ImplDef,ExplDef>`：显式（`tuple<ExplDef> t = {}` 拒，直接初始化可用）；
  - `tuple<ImplDef>`：非显式（`= {}` 可用）；`tuple<int,ImplDef>` 非显式。
- **验证**：`dflt2.cpp`、`dflt_ok.cpp`、`explicit_neg.cpp`、`matrix.cpp`、正测 T1/T2、负向 #28/#30。

### 3.3 P0 修复的边界与保留

- C++98 档不修 K7-B（依赖 C++11 函数模板默认模板实参 + `enable_if` 延迟；`_Dummy` 手法本身依赖模板默认实参）：`is_default_constructible<tuple<NoDef>>` 仍为 1/0；文档 K7-B 已更新为「C++14 档已修 / C++98 档保留 B 分档」，§7.3 项 6 同步。
- 既有 `tuple<E>` 转换/赋值/转发约束（1.1.4 `c05a58a`）与 `tuple_cat` 54 组合矩阵未改动；本机既有回归全 PASS。
- `__tuple_ctor_pass` 仍为 `detail` 内部名；无公开名/布局变化。

## 4. 测试变更

### 4.1 新增 C++14 正测（2-TU，1 个测试目标）

- `tests/cxx14/tuple/tuple_cxx14_attr_ctor_test.cpp`（227 行；5 TEST；9 个契约标记 T1–T4/K16；只 include `<cxx14/tuple/tuple.hpp>`）：
  - `TEST(TupleCxx14AttrCtor, DefaultConstructibilityConstraintsMatchStd)`（T1）：不依赖宿主 std 的硬编码矩阵（`NoDef`/`NoDef,int`/`ExplDef,NoDef`/`int&`/`const int&`/`NoDef&` = 0；`int`/`ImplDef`/`ExplDef`/`int,ImplDef`/`Empt`/`<>` = 1）；`ImplDef` 隐式可 `= {}`；`ExplDef` 直接初始化可用；
  - `TEST(TupleCxx14AttrCtor, ExplicitDefaultCtorIsDirectInitOnly)`（T2）：`tuple<ExplDef> t;`、`tuple<ExplDef>{}`、`tuple<ExplDef,ImplDef>`、`tuple<ImplDef,ExplDef>`、`tuple<int,ExplDef>` 直接初始化；`tuple<ImplDef> = {}`、`tuple<int,ImplDef> = {}` 隐式；
  - `TEST(TupleCxx14AttrCtor, TrailingCtorPassStillAcceptsStandardCalls)`（T3/K16）：1–8 元合法构造、`tuple_cat(t)`/`tuple_cat(t1,t2)`/`tuple_cat(t1, tuple<>())`、`tuple_cat(t1, {})`（K16 正锁）；`tuple<int> t(1)` 等；
  - `TEST(TupleCxx14AttrCtor, DefaultCtorNoexceptAndTrivialityLockGcc64)`（T4）：`is_trivially_default_constructible<tuple<int>>`、`<tuple<int,long>>` =1（本机 g++/clang++ C++14 验证）；`<tuple<ImplDef>>`=0；不写 `is_nothrow_default_constructible<tuple<int>>` 与 std 等值（GCC 6.4 锁 0；host std C++17 起 1）——以注释与探针记录（§2.1）；
  - `TEST(TupleCxx14AttrCtor, DefaultCtorConstraintsAndImplicitConversionAcrossTUs)`（T1/T4 跨 TU）：主 TU + `_tu2.cpp` 各自构造/检查 `tuple<int>`、`tuple<tu2_explicit_default>`（直接）、`tuple<tu2_implicit_default> = {}`、`tuple<tu2_no_default>` 不可默认构造、`tuple_cat` 结果；跨 TU 模板实例一致（链接通过）。
- `tests/cxx14/tuple/tuple_cxx14_attr_ctor_test_tu2.cpp`（55 行；辅助 TU；定义 `bool tuple_attr_ctor_tu2_probe()`，由 CMake `file(GLOB "${_dir}/${_stem}_*.cpp")` 自动收拢，无需改 CMake）。
- 负向编译/不通过形态由 4 条负向锁定（4.2）。

### 4.2 新增负向（`tests/negative/tuple/`，4 条；§3 #27–#30）

| # | 文件 | 形态 | NEG-STD | NEG-EXPECT（措辞无关） |
|---|---|---|---|---|
| 27 | `neg_cxx14_tuple_empty_brace_ctor_pass.cpp` | `cxx14::tuple<int> t(1, {});` | `c++14` | `explicit constructor\|initializer list\|no matching constructor\|no matching function\|converting to` |
| 28 | `neg_cxx14_tuple_default_ctor_unconstrained.cpp` | `cxx14::tuple<no_default> t;`（`no_default() = delete`） | `c++14` | `no matching constructor\|no matching function\|use of deleted function\|deleted\|no default constructor\|not viable` |
| 29 | `neg_cxx14_tuple_cat_empty_brace_ctor_pass.cpp` | `cxx14::tuple_cat(t1, t2, {})` | `c++14` | `explicit constructor\|initializer list\|no matching function\|no matching constructor\|converting to` |
| 30 | `neg_cxx14_tuple_explicit_default_ctor_copy_init.cpp` | `cxx14::tuple<explicit_default> t = {};` | `c++14` | `explicit constructor\|explicit in copy-initialization\|chosen constructor is explicit\|converting to` |

- 运行器只做 `-c`，每条均 `NEG-STD: c++14`（C++14 标准模式）、恰 1 条 `NEG-EXPECT` + 1 条 `NEG-LINE`；未引用 detail/宏。
- 首轮 `tuple_cat(t, {})` 误判：`{}` 实际绑定既有空源 `const tuple<>&` 重载（K16），已改写 #29 为 `tuple_cat(t1, t2, {})`，并把 `tuple_cat(t1, {})` 纳入正测 T3/K16。

### 4.3 契约与测试映射

- 新契约行：**T1–T4**（§1，`// CONTRACT: tuple:T1/T2/T3/T4`）+ **K16**（`// CONTRACT: tuple:K16`，正测行 186）；§3 #27–#30。
- 契约标记对账：147 个标记 / 17 文件（+6 标记、+1 文件），50 条 A/B 行全覆盖（checker PASS）。
- 测试计数（实测）：`tests/cxx14/tuple/` **10 个测试 TU（ctest 目标）/ 42 个 TEST**，目录内共 12 个 `.cpp`（10 个 `_test.cpp` + 2 个辅助 TU：`tuple_cxx14_odr_link_test_tu2.cpp`、`tuple_cxx14_attr_ctor_test_tu2.cpp`）；`tests/unit/tuple/` 14 个测试 TU / 92 个 TEST（另 1 个辅助 TU `odr_link_test_tu2.cpp`，目录内 15 个 `.cpp`）；`tests/regression/tuple/` 4 个 TU / 15 个 TEST；负向 30 条。

### 4.4 计数（实测）

- `include/cxx14/tuple/tuple.hpp`：4450 → **4572** 行（+123/-9；`git diff --numstat`）。
- 契约：410 → **466** 行；行数 48 → **53**（A31/B19/C1/D2；A/B 契约行 50）。
- 负向：26 → **30**。
- ctest `cxx14_module_tuple`：27 → **28** 个目标（unit 14 + regression 4 + cxx14 10）。

## 5. P1 / B / C 登记

### 5.1 新 B 边界

- **T4（B）**：默认构造 noexcept/平凡性锁 GCC 6.4：GCC 6.4 `tuple:582-598` 零参 ctor 用户提供且未标 `noexcept` → `is_trivially_default_constructible<tuple<int>>`=1（构造体平凡）、`is_nothrow_default_constructible<tuple<int>>`=0；host std C++17 起 `is_nothrow_default_constructible<tuple<int>>`=1、`is_trivially_default_constructible` 可能变化（实现演进）。本库按 GCC 6.4 保持；测试不写 `is_nothrow` 与 host std 等值断言；GCC 6.4 未实机。
- **K16（B）**：定长空源 `tuple_cat(t, {})`：`tuple.hpp:4499-4571` 10 个第二源为空 tuple 重载使用具体 `const tuple<>&`，`{}` 可绑定；std/GCC 6.4 变参 `_Tpls&&...` 无法从 `{}` 推导（硬错）；显式 `tuple_cat(t, tuple<>())` 两侧合法。属 C++98 定长/变参载体近似，不改签名、不修；正测锁定 `tuple_cat(t1, {})` 可用（K16），负向 #29 锁定 `tuple_cat(t1,t2,{})` 被 P0-1 拒绝。

### 5.2 既有 B 保持与 K10 记录（不重开）

- **K7-B**：C++14 档已修（T1/T2）；C++98 档仍无约束（`is_default_constructible<tuple<NoDef>>`=1/0），文档更新为分档说明。
- **K7-A/K7-C**：1.1.4 `c05a58a` 已有，未变。
- **K8（1.1.6 B-1）/K9（1.1.7 B-2）/K10–K11（1.1.8）/K12（标准属性 0 消费）/K13（TLS）/K14–K15（1.1.9）**：未变，行为/既有测试保持。
- **K10 措辞记录**：1.1.8 报告 §13.4 写「cv 空类不能作 GCC 6.4 `_Head_base` 基类」；本机探针 `template<class T> struct B : public T {}; B<const Empty>` 在 g++/clang++ C++14 合法，宿主 std `tuple<const Empty>` `is_empty`=1，故该表述不成立（GCC 6.4 实际不 EBO `const Empty` 的具体机制未实机确认，可能因 `__empty_not_final`/`is_empty` 对 cv 类为假或其它）。但 1.1.8 登记的是「本库 `tuple<const Empty,int>` 成员存储、不 EBO」的可观察 B 边界，本轮不改行为、不重开 K10，仅记录并以既有 `tuple_cxx14_attr_align_tls_test` 保持。

### 5.3 C 类

- 无新增 C 类条目；1.1.8/C 与 1.1.9 既有 C 不变。

## 6. P2 与契约/报告同步

- 契约 `docs/test-contract/tuple.md`：§0（公开头 4572、cxx14/负向计数、1.1.10 完成/变更、A31/B19/C1/D2=53、历史摘要）、§1（T1–T4 + K16）、§3（30 条 + #27–#30）、§6（1.1.10 平台行）、§7.2（K7-B 更新、K16）、§7.3（新增项 12）、§8（核对清单更新）、§15（1.1.10 章节）。
- 报告：本文件 `docs/验证/1.1.10/tuple.md`（9 节）。
- 未改动：`tests/CMakeLists.txt`（2-TU 自动 GLOB）、平台头、其它模块、docs 其它文件。

## 7. 验证命令与结果（真实执行）

### 7.1 严格档正向（g++ 15.2.0 / clang++ 22.1.2）

命令模板：
```bash
GT=/home/wpx/桌面/tmp/cxx14-119-build-w118b-2
B=/tmp/w118b-2-tuple/build
STRICT="-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests \
  -isystem third_party/googletest/include -isystem third_party/googletest"
# C++14: tests/cxx14/tuple/*_test.cpp + 同 stem 辅助 _*.cpp -> $GT/libgtest.a $GT/gtest_main.o
# C++98: tests/unit/tuple/*_test.cpp + tests/regression/tuple/*_test.cpp
```
结果：
- g++：`tests/cxx14/tuple/` **10/10 目标 PASS**（含新 `tuple_cxx14_attr_ctor_test` 5/5 TEST）；C++98 unit 14 + regression 4 **18/18 目标 PASS**。
- clang++：cxx14 **10/10 目标 PASS**；C++98 unit+regression **18/18 目标 PASS**（后台 job `bash-bc85a461615c4bb1` exit 0）。
- 新 TU 单测（goto 编译）：`g++ ctor rc=0`、`clang++ ctor rc=0`，各 5 tests PASS。
- 既有 1.1.6/1.1.7/1.1.8/1.1.9 测试全在 10/10 与 18/18 内（`constexpr` 5、`attr_align_tls` 5、`odr_link` 4、`special_members` 3、`traits` 4 等）。

### 7.2 负向（双编译器）

```bash
python3 tools/run_negative_tests.py --repo . --module tuple --cxx g++
python3 tools/run_negative_tests.py --repo . --module tuple --cxx clang++
```
- 各 **30 项，FAIL 0**（A 0、C 0、B 0）；4 条新用例 PASS（COMPILED 形态不再出现）。

### 7.3 探针（外部 `/tmp/w118b-2-tuple/`）

- 见 §2.1：默认构造矩阵、`{}` 旁路前后对照、`tuple_cat(t, {})`、`B<const Empty>`、C++98 K7-B 均实跑；修复前 rc=0 → 修复后 rc=1 的对照逐条记录。

### 7.4 契约、纯度、包含、格式

```bash
python3 tools/check_contract_refs.py --repo . --module tuple   # 5/5 PASS；50 A/B 行、147 标记/17 文件
python3 tools/test_purity.py --repo . --module tuple --gate    # 16 项，FAIL 0
python3 tools/check_test_includes.py --repo .                  # PASS（0 细粒度/detail）
git diff --check                                               # 无输出（rc=0）
```
- 收尾复跑（§15/§8/§7.3 全部写入后）：`check_contract_refs.py --repo . --module tuple` 5/5 PASS（50 条 A/B 行、147 标记/17 文件）；`test_purity.py --module tuple --gate` 16/16 PASS；`check_test_includes.py --repo .` PASS（1598 条 include，0 细粒度/detail）；`git diff --check`（本轮文件）rc=0；`wc -l`：`tuple.hpp` 4572、契约 466、本报告 229 行。

### 7.5 独立构建 + ctest

```bash
D=/home/wpx/桌面/tmp/cxx14-1110-tuple-w118b-2
cmake -S . -B "$D" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$D" -j4 --target <30 个 tuple 相关目标>
ctest --test-dir "$D" -L cxx14_module_tuple -j2 --output-on-failure
```
- 结果：构建 rc=0（30 目标）；**28/28 PASS**（unit 14 + regression 4 + cxx14 10；含新 `cxx14_test_cxx14_tuple_tuple_cxx14_attr_ctor_test`；`100% tests passed, 0 tests failed out of 28`）。

### 7.6 未执行声明

- 未执行：GCC 6.4 实机运行（仅源码对照）；MSVC/macOS/ARM；`-m32` 实跑（本轮未做 `-m32 -fsyntax-only`）；coverage 重新采集（历史 1.1.8 641/641、216/216 未在本轮重跑）；全量 ctest/三机验收；ASan/UBSan/TSan；`run_negative_tests.py` 仅 `-c`，链接期形态由正测+探针覆盖。

## 8. 跨模块风险与遗留

- 未改共享头/CMake/平台层；`CXX14_TT_CXX11`、`CXX14_DETAIL_CONSTEXPR`、`enable_if`、`is_default_constructible` 均为既有 T0/type_traits 载体（1.1.6/1.1.9 已验证），无跨模块阻断。
- 风险：`__tuple_default_ctor_implicit_ok` 依赖 `is_default_constructible` 与 `declval`，C++11 档编译器特性差异已按 GCC 6.4 `_TC2` 思路收敛；老编译器（无 `__is_default_constructible`）仍走 `is_default_constructible` 的 type_traits 实现（既有档，未扩大范围）。
- 遗留：GCC 6.4/`-m32`/MSVC/ARM/coverage 未测（如上）；K10 表述记录见 §5.2；K16 为 B 近似（不改签名）；C++98 K7-B 保留。
- 建议集成/lead：如需 `is_nothrow_default_constructible<tuple<int>>` 与 C++14 std 对拍，需先确认 GCC 6.4 行为（本机仅源码推断=0，std host=1）；当前按 GCC 6.4 锁并登记 T4 B。

## 9. 结论

- task-246（1.1.10/tuple）完成：P0-1/P0-2 模块内修复；T4/K16 新 B 边界登记；4 条 C++14 负向 + 2-TU 正测 5 TEST；契约 53 行、报告同步；严格档双编译器、负向 30/30、独立 ctest 28/28、contract/purity/includes 全绿。
- 未执行项已如实声明（§7.6），无伪造结果。
- 收尾后状态：仅写域内文件有改动（`tuple.hpp` 修改；契约修改；新增 2 正测、4 负向、本报告）；未 commit/切分支；工作树中其它模块改动属其它 worker，未触碰。
- 下一步：complete task-246，向 lead 回报（P0×2、B×2、改动清单、真实命令与结果、遗留），并按队列领取下一 ready 1.1.10 模块任务（lead 指示 task 245–256）。
