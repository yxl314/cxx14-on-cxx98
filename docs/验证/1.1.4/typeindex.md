# 1.1.4 typeindex：explicit / safe-bool / 隐式转换 / move-only 审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（explicit、safe-bool、隐式转换、move-only） |
| 模块 | typeindex（公开头 `include/cxx14/typeindex/typeindex.hpp`：`type_index`、`hash<type_index>`；依赖宿主 `<typeinfo>`/`<cstddef>` 与 `cxx14/container`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/typeindex` / `ver114/typeindex`（基于 1.1.3 集成 `4a0f6002` 新建 worktree） |
| 对照参考 | vendored GCC 6.4 `<typeindex>`（`-nostdinc++` 双编译，列 `std64`）；C++14 [type.index]；宿主 `<typeinfo>`（GCC 15，x86_64 LP64） |
| 审计维度 | `explicit`（`type_index(const type_info&)` 非 explicit；`hash<type_index>` 无构造约束）；safe-bool / 布尔转换（`type_index`、`hash`）；隐式转换（`type_info → type_index` 的全部表达式上下文、比较运算符右操作数、`type_index → 其他` 反向、hash/容器键隐式入口、观察者结果标量转换）；move-only（`type_index` 非 move-only；C++98 移动载体边界） |
| 结论 | **P0 = 0**；**P1 = 1（继承 1.1.3 登记的 noexcept 族，本轮不改）**。58 项表达式级探针（C++14 模式 + C++98 目标档）中：C++14 模式 **53 对齐 / 5 差异**；5 项差异全部属 **B（`cxx14::move` 对无 tag 构造的平凡可拷贝类的载体边界）**——`type_index` 与 `hash<type_index>` 自身的隐式移动/拷贝语义在 C++14 模式与 std 一致（`static_cast<TI&&>` 构造/赋值两侧均可用），仅 `cxx14::move(x)` 形态因返回 `tag<T>` 而不可用（改用拷贝即可）。`type_info → type_index` 的 copy-init/传参/返回/条件运算符/赋值/六个比较运算符/容器键/hash 调用等全部隐式上下文与 std 逐项一致；`int`/`const char*`/`type_info*` 来源与 `type_index → type_info&/int/bool` 反向、`if (ti)`/`bool b = ti`/`!ti`/`ti ? :` 均为拒绝（无 safe-bool）；`hash<type_index>` 与 `type_index` 均无 bool 转换，`name()`/`hash_code()`/`hash::operator()` 结果按标量标准转换 |
| 源码改动 | **无**（P0=0；`type_index` 与 `hash<type_index>` 的 explicit/隐式转换/布尔/移动形态与 GCC 6.4 及 C++14 标准一致；`cxx14::move` 载体为 C++98 通用边界，给 `type_index` 加 tag 构造会破坏其平凡可拷贝/无用户特殊成员形态，不做伪修复） |
| 测试 | 新增 `tests/unit/typeindex/explicit_implicit_test.cpp`（6 TEST，纯 C++98，GLOB 自动注册） |
| 结果 | typeindex 测试 **5/5 PASS**（新增 TU 6/6）；全量 ctest **308/308 PASS**；typeindex 负向 **4/4 PASS**（既有，源码未动）；purity 8/8、契约 5/5、include 粒度(988)/license(827, bad=0)/layer/layout 全绿；新 TU 在 g++-4.8/15、clang++ `-std=c++98 -Wall -Wextra -Werror` 下 0 告警 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：`explicit` 属性与 C++14 参考矛盾（C++14 拒绝而 cxx14 接受 / 反之）；safe-bool 或隐式转换方向错误（如 `type_info → type_index` 非法显式化、`type_index` 错误获得 bool/int 转换、比较运算符丢失隐式转换）；move-only 类型被错误拷贝或合法移动入口缺失。
  - **P1**：跨轮继承的 noexcept 族（1.1.3 登记，需契约同步，非本轮写作用域）。
  - **P2**：测试/契约/文档缺口。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = C++98 载体边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨）**
  1. **表达式级探针矩阵（58 case，C++14 语言模式）**：`std64` vs cxx14 逐项 `ACCEPT/REJECT`，覆盖 explicit/隐式构造上下文、safe-bool、六个比较运算符的 `type_info` 右操作数、反向比较、hash 调用与容器键隐式入口、观察者结果转换、move 载体；
  2. **C++98 目标档**：同矩阵在 `g++-4.8`、`g++-15`、`clang++` `-std=c++98` 三档验证；
  3. **trait 对拍**：`is_constructible`/`is_convertible`/`is_assignable`/拷贝移动平凡性 20 项在 g++4.8/15、clang++ C++98 三编译器输出完全一致。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-typeindex/`
    - `run_typeindex_matrix.py` + `cases/`（58 case 源）+ `results.json`
    - `titr.cpp`（trait 20 项三编译器对拍）
    - `build114ti.log` / `ctest114ti.log`

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | `type_index(const type_info&)` 非 explicit（C++14 [type.index] / GCC 6.4 同形）→ `type_info → type_index` 在 copy-init/传参/返回/条件运算符/赋值/六个比较运算符/容器键/hash 调用全部隐式上下文与 std 一致；`int`/`const char*`/`type_info*` 不可构造/不可转换，`type_index` 不可反向转为 `type_info&`/`int`/`bool`；无 bool 转换（无 safe-bool 载体）；`type_index` 非 move-only（平凡可拷贝，C++14 隐式移动可用） |
| P1 | 1（继承，不改） | noexcept 族（`type_index` 构造/六比较/`hash_code`/`name` + `hash::operator()` 共 10 处缺 `noexcept`，派生 3 项 nothrow trait 差异）——1.1.3 已登记，修复需补 `throw()` 并同步契约异常保证列，留待 noexcept/属性专轮 |
| P2 | 1 | explicit/隐式转换/safe-bool/move-only 表达式级测试缺口（1.1.3 已用 trait 矩阵覆盖构造/转换边界，但未成组锁定 copy-init/传参/返回/条件运算符/比较右操作数/容器键/hash 隐式入口与 `cxx14::move` 载体边界）→ **本轮补**（§6） |
| B 边界（保持） | 2 类 | ① `cxx14::move` 对「无 tag 构造的平凡可拷贝类」的载体边界：`type_index b(cxx14::move(a))` / `= cxx14::move(a)` / `a = cxx14::move(b)` / `hash` 拷贝移动均 REJECT（std ACCEPT）；`static_cast<TI&&>` 与拷贝可用；② C++98 无 `T&&` 语法、移动即拷贝（既有 A2/A3 契约 B 边界） |
| N/A | 3 类 | move-only 类型（`type_index` 平凡可拷贝、`hash` 空类）；safe-bool 载体（无 bool 转换）；显式特殊成员/`=delete`/`=default`（1.1.3 已审：均隐式、无删除） |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**B** = C++98 载体边界；**N/A** = 无此属性。`std64` = vendored GCC 6.4 C++14 模式；cxx14 列含 C++14 模式与 C++98 目标档。

### 3.1 explicit / 隐式构造上下文

| # | 表达式 | `std64` | cxx14 C++14 | cxx14 C++98 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `type_index ti(typeid(int));`（直接初始化） | ACCEPT | ACCEPT | ACCEPT | A | `ctor_direct` |
| 2 | `type_index ti = typeid(int);`（copy-init，非 explicit） | ACCEPT | ACCEPT | ACCEPT | A | `ctor_copyinit_typeinfo`；`ImplicitTypeInfoConversionContexts` |
| 3 | `const type_info& t = typeid(int); type_index ti(t);` | ACCEPT | ACCEPT | ACCEPT | A | `ctor_from_const_ref` |
| 4 | `type_info& t = const_cast<type_info&>(typeid(int)); type_index ti(t);` | ACCEPT | ACCEPT | ACCEPT | A | `ctor_from_nonconst_ref` |
| 5 | `type_index ti(*static_cast<const type_info*>(0));` | ACCEPT | ACCEPT | ACCEPT | A | `ctor_from_ref_deref` |
| 6 | `type_index ti = 0;` / `= "int";` / `= 3.14;` / `= type_info*;` | REJECT | REJECT | REJECT | A | `ctor_from_int/cstr/double/ptr` |
| 7 | 按值传参 `f(type_index)`、`f(const type_index&)` 传 `typeid(int)` | ACCEPT | ACCEPT | ACCEPT | A | `arg_implicit`、`arg_constref_implicit` |
| 8 | 按值返回 `type_index f(){ return typeid(int); }` | ACCEPT | ACCEPT | ACCEPT | A | `ret_implicit` |
| 9 | 条件运算符 `true ? ti : typeid(int)` | ACCEPT | ACCEPT | ACCEPT | A | `cond_op`；测试 |
| 10 | 赋值 `ti = typeid(double);`（隐式转换 + 拷贝赋值） | ACCEPT | ACCEPT | ACCEPT | A | `assign_from_typeinfo`；测试 |
| 11 | 显式实体 | 无（构造/转换/成员均无 `explicit`） | 同（`grep explicit` = 0） | 同 | A / N/A | 源码审查；`include/cxx14/typeindex/typeindex.hpp` |

### 3.2 safe-bool / 布尔转换

| # | 表达式 | `std64` | cxx14 C++14 | cxx14 C++98 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 12 | `if (ti)` / `bool b = ti;` / `!ti` / `ti ? 1 : 0` / `int i = ti;` | REJECT | REJECT | REJECT | A | `bool_if/init/not/ternary`、`int_init` |
| 13 | `if (h)`（`hash<type_index>` 布尔上下文） | REJECT | REJECT | REJECT | A | `hash_obj_bool` |
| 14 | `bool b = ti.name();`、`if (ti.name())`（`const char*` 标量转换） | ACCEPT | ACCEPT | ACCEPT | A | `name_bool`、`name_if` |
| 15 | `bool b = h(ti);`、`if (h(ti))`（`size_t` 标量转换） | ACCEPT | ACCEPT | ACCEPT | A | `hash_bool`、`hash_if` |
| 16 | `int i = ti.hash_code(); bool b = ti.hash_code();` | ACCEPT | ACCEPT | ACCEPT | A | `hash_code_conv` |
| 17 | trait：`is_convertible<ti,bool>` / `is_constructible<bool,ti>` / `is_convertible<hash,bool>` | 0 | 0 | 0 | A | `titr.cpp`（三编译器一致）；测试 |

> **safe-bool 判定**：`type_index` 与 `hash<type_index>` 均没有 `operator bool` 或转换运算符，布尔上下文
> 两档均拒绝（#12/#13）；`name()`（`const char*`）、`hash_code()`/`operator()`（`size_t`）到 bool/int 的
> 转换是标量标准转换（#14–#16），与 std 一致。故本模块无 safe-bool 实体，无需改动。

### 3.3 比较运算符与隐式转换

| # | 表达式 | `std64` | cxx14 C++14 | cxx14 C++98 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 18 | `ti == / != / < / <= / > / >= typeid(T)`（右操作数 `type_info` 隐式转换） | ACCEPT | ACCEPT | ACCEPT | A | `cmp_*_typeinfo`；`ComparisonsAcceptTypeInfoRightOperand` |
| 19 | `type_id(T) == ti` / `!= ti` / `< ti`（反向：`type_info` 无对应重载，`type_index` 无到 `type_info` 转换） | REJECT | REJECT | REJECT | A | `cmp_rev_*_typeinfo` |
| 20 | `ti == ti2` 等六个 `type_index ↔ type_index` | ACCEPT | ACCEPT | ACCEPT | A | `cmp_ti_ti` |
| 21 | `ti == 0` / `0 == ti` / `ti == "int"` | REJECT | REJECT | REJECT | A | `cmp_eq_int`、`cmp_rev_eq_int`、`cmp_eq_cstr` |
| 22 | trait：`is_convertible<const type_info&, ti>` / `<type_info&, ti>` | 1 | 1 | 1 | A | `titr.cpp`；测试 |
| 23 | trait：`is_convertible<ti, const type_info&>` / `<ti,int>` / `<ti,bool>` | 0 | 0 | 0 | A | `titr.cpp`；测试 |
| 24 | trait：`is_constructible<ti, int/const char*/const type_info*>` | 0 | 0 | 0 | A | `titr.cpp`；测试 |
| 25 | trait：`is_assignable<ti&, const type_info&>` / `<ti&, int>` / `<ti&, const char*>` | 1 / 0 / 0 | 同 | 同 | A | `titr.cpp`；测试 |

### 3.4 hash 函子与容器键的隐式入口

| # | 表达式 | `std64` | cxx14 C++14 | cxx14 C++98 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 26 | `hash<ti> h; h(ti)`（`operator()` 取 `const type_index&`） | ACCEPT | ACCEPT | ACCEPT | A | `hash_call_ti` |
| 27 | `h(typeid(int))`（实参 `type_info` 隐式转换） | ACCEPT | ACCEPT | ACCEPT | A | `hash_call_typeinfo`；测试（与 `h(ti)` 结果相等） |
| 28 | `hash<ti> h = ti;`（`type_index → hash`） | REJECT | REJECT | REJECT | A | `hash_assign_from_ti` |
| 29 | `map<ti,int> m; m[typeid(int)] = 1;` / `m[ti]`；`find(typeid(int))` | ACCEPT | ACCEPT | ACCEPT | A | `map_key_implicit`、`map_key_direct`；测试 |
| 30 | `set<ti> s; s.insert(typeid(int));` / `find(typeid(int))` | ACCEPT | ACCEPT | ACCEPT | A | `set_insert_implicit`；测试 |
| 31 | `unordered_map<ti,int> um; um[typeid(int)] = 1;`（`cxx14::hash<type_index>` 特化 + 隐式键） | ACCEPT | ACCEPT | ACCEPT | A | `umap_key_implicit`、`umap_key_direct`；测试（`[]`/`count`/`find`） |
| 32 | `hash<ti>::result_type` = `size_t`、`argument_type` = `type_index` | GCC 6.4：有；宿主 15：无（P2 既有） | 有（同 GCC 6.4） | 有 | A（P2 既有） | 1.1.3 报告 §3.3；测试断言 |
| 33 | `hash<ti>` 特殊成员 | 空类、平凡可拷贝、可拷贝/移动 | 同（C++98 移动即拷贝） | 同 | A | `titr.cpp`；测试 |

### 3.5 move-only / 移动载体

| # | 表达式 | `std64`（C++14） | cxx14 C++14 | cxx14 C++98 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 34 | move-only 类型 | 无（`type_index` 平凡可拷贝；`hash` 空类） | 无 | 无 | N/A | `titr.cpp`；1.1.3 §3.1 |
| 35 | 拷贝构造/赋值：`type_index b(a); b = a;` | ACCEPT | ACCEPT | ACCEPT | A | `copy_ctor`、`copy_assign`；测试 |
| 36 | `type_index b(static_cast<type_index&&>(a));` / `b = static_cast<type_index&&>(a);`（C++14 隐式移动） | ACCEPT | ACCEPT | REJECT（C++98 无 `T&&` 语法） | A（C++98 语法 B） | `move_static_cast_ctor/assign` |
| 37 | `type_index b(cxx14::move(a));` / `= cxx14::move(a);` / `b = cxx14::move(a);` | ACCEPT（隐式移动构造/赋值） | **REJECT**（`cxx14::move` 对类返回 `tag<type_index>`；无 tag 构造/赋值） | REJECT | **B-①** | `move_cxx_move_ctor/copyinit/assign` |
| 38 | `hash<ti> h2(cxx14::move(h));` / `= cxx14::move(h);` | ACCEPT（隐式移动） | **REJECT**（同上，空类无 tag 构造） | REJECT | **B-①** | `move_hash_ctor`、`move_hash_ctor_paren` |
| 39 | trait：`is_move_constructible<TI>` / `is_move_assignable<TI>` / `is_copy_*` / `is_trivially_copyable` | 1 / 1 / 1 / 1 / 1 | 1 / 1 / 1 / 1 / 1 | 1 / 1 / 1 / 1 / 1（移动即拷贝） | A（C++98 A2/A3 B 边界） | `titr.cpp`；`CopyAndMoveCarrierSemantics` |

### 3.6 差异汇总（58 case）

- **C++14 模式**：53 对齐 / **5 差异**，全部为 B-①（`move_cxx_move_ctor`、`move_cxx_move_copyinit`、`move_cxx_move_assign`、`move_hash_ctor`、`move_hash_ctor_paren`）。
- **C++98 目标档**：51 对齐 / 7 差异 = 上述 5 项 B-① + `move_static_cast_ctor/assign`（C++98 无 `T&&` 语法，语言级 B-②）；其余 51 项（含全部隐式构造/比较/布尔/hash/容器键上下文）在 C++98 档与 std 逐项一致。
- **trait 对拍**：`is_constructible`/`is_convertible`/`is_assignable`/拷贝移动平凡性共 20 项在 g++-4.8 / g++-15 / clang++ C++98 三编译器输出完全一致。
- **C++14 模式 5 项差异的归因**：`type_index` 在 C++98 实现下没有用户声明拷贝/移动/析构 → C++14 模式拥有隐式（平凡）移动构造/赋值（#36 两侧 ACCEPT 证明）；差异仅来自 `cxx14::move` 对非标量类返回 `tag<T>` 的载体形态（GCC 6.4/std 无 tag），而非类型自身移动语义缺失。

## 4. P0 判定依据

- **explicit**：全头 `explicit` = 0（与 GCC 6.4 `<typeindex>` 一致）；`type_index(const type_info&)` 非 explicit，
  copy-init/传参/返回/条件运算符/赋值/六个比较右操作数/hash 实参/容器键等所有隐式上下文与 std 一致（#2、#7–#10、#18、#29–#31）；
  `int`/`const char*`/`type_info*` 来源拒绝（#6、#24）。
- **safe-bool**：`type_index` 与 `hash` 均无 bool 转换（#12/#13）；观察者结果标量转换与 std 一致（#14–#16）。
- **隐式转换**：正向仅 `const type_info&`→`type_index`（非 explicit 构造 + 隐式拷贝赋值）；反向 `type_index`→
  `type_info&`/`int`/`bool` 全拒绝（#23）；比较运算符 `type_info` 右操作数隐式转换对齐（#18），反向对齐拒绝（#19）；
  `type_index` 与 `hash` 间无转换（#28）；容器键/hash 隐式入口全对齐（#26–#31）。
- **move-only**：无 move-only 类型；C++14 模式隐式移动语义存在（`static_cast<TI&&>` #36 对齐）；`cxx14::move`
  形态差异为通用 C++98 载体 B-①，直接拷贝语义等价（平凡可拷贝），非类型缺陷。
- **结论：P0 = 0；`include/cxx14/typeindex/**` 零改动。**

## 5. P1/B/C 登记（本轮不修）

### 5.1 P1-1：noexcept 族（继承 1.1.3）

`type_index(const type_info&)`、六个比较运算符、`hash_code()`、`name()`、`hash<type_index>::operator()`
共 10 处缺 `noexcept`（C++14 std 全部 `noexcept(true)`），并派生 3 项 nothrow trait 差异。1.1.3 已登记；
修复需补 `throw()` 并同步 `docs/test-contract/typeindex.md` 异常保证列（不在本任务写作用域），留待
noexcept/属性专轮统一处理。本轮测试不断言 nothrow 值，避免固化 P1 边界。

### 5.2 B-①：`cxx14::move` 对无 tag 构造的平凡可拷贝类的载体边界

| 项 | 说明 |
|---|---|
| 现象 | `type_index b(cxx14::move(a))`、`type_index b = cxx14::move(a)`、`b = cxx14::move(a)`、`hash<type_index> h2(cxx14::move(h))` 均 REJECT（std64 同形 ACCEPT） |
| 根因 | C++98 无右值引用/move ctor；`cxx14::move` 对类左值返回 `tag<T>`，消费端需 `T(const tag<T>&)` / `operator=(const tag<T>&)`。`type_index` 为保持「无用户特殊成员、平凡可拷贝、无 tag 构造」的 1.1.3 已锁定形态（C++14 隐式移动由编译器生成），不提供 tag 构造/赋值；`hash<type_index>` 为空类同理 |
| 证据 | #37/#38（`move_cxx_move_*`、`move_hash_*`）；对照 #36：`static_cast<type_index&&>` 构造/赋值在 C++14 模式两侧均 ACCEPT，证明类型自身移动语义对齐 |
| 移植写法 | 直接拷贝 `type_index b(a); b = a;`（平凡可拷贝，语义等价）；`hash` 同 |
| 判定 | **B**（C++98 载体边界；与 cstddef `max_align_t`、普通平凡类同族；1.1.2 `move` 轮 B 边界具体表现）。**不修**：加 tag 构造会破坏平凡可拷贝/无用户特殊成员形态，且与 1.1.3 已锁定的特殊成员矩阵冲突 |

### 5.3 B-②：C++98 无 `T&&` 语法 / 移动即拷贝（既有 A2/A3 边界）

C++14 模式 `static_cast<type_index&&>(a)` 构造/赋值可用（#36）；C++98 目标档无右值引用语法，移动语义
即拷贝（`is_move_*` 与 copy 同值，1.1.2/1.1.3 已登记，A2/A3 契约列）。属语言级 B。

### 5.4 C 类 / 其他

无新增 C 类不提供项。`hash` 的 `result_type`/`argument_type` 与 GCC 6.4 一致、与宿主 GCC 15 差异为 1.1.3
已登记 P2（参考版本差异，非缺陷）。

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | explicit/隐式转换/safe-bool/move-only 表达式级测试缺口：1.1.3 用 trait 矩阵覆盖构造/转换边界，未成组锁定 copy-init/传参/返回/条件运算符/六个比较右操作数/容器键/hash 隐式入口、观察者标量转换、`cxx14::move` 载体边界 | **本轮修复**：新增 `tests/unit/typeindex/explicit_implicit_test.cpp`（6 TEST） |
| P2-2 | C++14 模式 `cxx14::move` 与 `static_cast<TI&&>` 行为无法在 C++98 单元测试中表达 | 以 58 项探针矩阵 + 报告固化（§3/§9） |
| P2-3 | 契约 `docs/test-contract/typeindex.md` 可补充「隐式转换表达式上下文」矩阵与 B-① 边界 | 写范围外，记录于 §3/§5 供后续契约修订 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/typeindex/explicit_implicit_test.cpp` | 新增 | 6 TEST：`type_info → type_index` 隐式上下文（copy-init/直接初始化/传参/返回/条件运算符/赋值）；六个比较运算符 `type_info` 右操作数（运行期与 type_index 操作数结果一致）；不可转换来源/反向转换/赋值 trait；safe-bool（`type_index`/`hash` 无 bool 转换 + `name()`/`hash_code()`/`operator()` 标量转换）；hash 与容器键隐式入口（`operator()`/`map`/`set`/`unordered_map` 的 `[]`/`find`/`count`/`insert`）；拷贝/移动载体（平凡可拷贝、无默认构造、拷贝/赋值运行期、hash 拷贝） |
| `docs/验证/1.1.4/typeindex.md` | 新增 | 本报告 |

> `include/cxx14/typeindex/typeindex.hpp` **零改动**：P0 = 0。

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-114-typeindex-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，`cmake --build . -j3`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| typeindex 测试（5 TU） | `ctest -R typeindex --output-on-failure` | **5/5 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **308/308 PASS** |
| typeindex 负向（既有 4 项） | `python3 tools/run_negative_tests.py --repo . --cxx g++ --module typeindex --jobs 4` | **4/4 PASS** |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module typeindex --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module typeindex` | 5 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（988 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=827 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |
| 布局 | `python3 tools/check_layout.py --repo .` | PASS |
| 严格档（新 TU，g++-4.8/15、clang++ C++98 `-Wall -Wextra -Werror`） | `g++ -std=c++98 -Wall -Wextra -Werror -fsyntax-only …` | 0 告警 |

## 9. 复现（关键探针）

```sh
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-typeindex
REPO=/home/wpx/桌面/tmp/cxx14-114-worktrees/typeindex
G64=$REPO/third_party/gcc-6.4/include/c++/6
G64A=$REPO/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6

# 1) 58 case 表达式级矩阵（C++14 模式 + C++98 目标档；std64 vs cxx14）
python3 $P/run_typeindex_matrix.py
# 预期 C++14 差异仅 5 项 B-①：move_cxx_move_ctor/copyinit/assign、move_hash_ctor、
#   move_hash_ctor_paren；C++98 另加 move_static_cast_ctor/assign（C++98 无 T&& 语法）；
#   其余 51 项（隐式构造/比较/布尔/hash/容器键）全对齐。

# 2) trait 对拍（g++-4.8/15、clang++ C++98 三编译器一致）
for cc in g++-15 g++-4.8 clang++; do
  $cc -std=c++98 -w -I $REPO/include $P/titr.cpp -o /tmp/titr && /tmp/titr
done

# 3) 负向（既有 4 项）与全量测试
python3 $REPO/tools/run_negative_tests.py --repo $REPO --cxx g++ --module typeindex --jobs 4
```
