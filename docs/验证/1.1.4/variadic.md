# variadic —— 1.1.4 explicit / safe-bool / 隐式转换 / move-only 审查与修复

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.4 / 第一轮（属性族：**explicit / safe-bool / 隐式转换 / move-only**） |
| 模块 | `variadic`（`include/cxx14/variadic/**`、`tests/unit/variadic/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-114-worktrees/variadic`，分支 `ver114/variadic`，基线 `4a0f6002`（1.1.3 集成，tag `1.1.3`） |
| 审查清单 | `接口属性审查范围.md` §2.4（转换与 explicit：explicit 构造、`explicit operator bool`、隐式转换、safe-bool 实测口径）/§2.3/§5；`docs/1.1.4计划书.md` |
| C++14 参照 | C++14 `[temp.variadic]` + `new T(args...)` 语义（转发引用折叠：左值实参 → `_P&`，由目标构造函数完成派生到基类 / cv / 用户定义转换）；`typelist`/`construct` 为本库扩展名，C++14 无同名对象类型（无 explicit/safe-bool 公开接口） |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；C++14 模式探针与 `std` 同源双编译对拍（std 侧 `fwd<T>(args...)` 转发参照 vs cxx14 `construct<T, typelist<...>>::apply(args...)`） |
| 结论 | **P0 = 1（已修复）**：1.1.3 及以前左值族 SFINAE 门禁仅接受「与 `lparam` 精确同型」的实参，导致 C++14 合法构造被拒——派生类左值 → 基类非 const 引用（单/多/虚继承）、cv 只增绑定（`volatile Derived` → `volatile Base&`、`int` 左值 → `volatile int&`）、用户定义转换到左值引用（`operator int&()` 对象 → `T(int&)`）、`typelist<const int>` + int 左值 → `T(int&)` 等。1.1.4 将门禁放宽为「`_P&` 可隐式绑定 `lparam&`」（`apply` 与 `in_place` 同步），39 case 转换矩阵差异 **13 → 2**（剩余 2 项均为已登记 B）。P1/B 6 项、P2 2 项登记。 |

---

## 0. C++14 参照语义

- C++14 `new T(args...)`：实参按转发引用折叠——左值实参 `_P` 折叠为 `_P&`，目标构造函数在重载决议时自行完成：同型绑定、派生到基类（公开/无歧义，含多继承与虚继承）、cv 只增（`T&`→`const T&`/`volatile T&`）、用户定义转换到左值引用（`operator int&()`）等。
- 右值实参折叠为 `_P&&`，可绑定 `T&&` / 触发移动构造；C++98 无右值引用，本库以 `typelist<tag<X>>`/`typelist<rvalue<X>>` + `cxx14::move(x)` 载体近似（1.1.2 既定 B）。
- `construct<T, TL>` 是静态分派器（扩展设施），`typelist`/`null_type` 为无状态空载体；C++14 无同名对象类型，故 **explicit/safe-bool 无 C++14 对应面**（N/A）；目标构造函数的 explicit 性由直接初始化 `new T(args...)` 天然支持。
- `typelist<A>` 元素表示**声明实参类型**：左值族把非 const 左值按 `A&` 传入（1.1.2），右值/const 左值按 `const A&`（C++98 近似）；元素类型与实际左值类型不同时（如 `typelist<int>` + short 左值）按 const& 族做隐式转换到 `A`（B 模型边界，§5）。

## 1. P0 修复：左值族绑定门禁过严（派生 / cv / 用户定义转换被拒）

### 1.1 缺陷与位置

- **位置**：`include/cxx14/variadic/variadic.hpp` 的 8 个 `construct` 元数特化（1~8 元）内 `_M_lvalue_ok` 判定（36 个条件项，1+2+…+8）。
- **缺陷**：1.1.2 起左值族门禁为 `detail::same<_P, remove_ref<lparam>>::value`（实参类型须与 `lparam` 去引用后**完全同型**）。C++14 转发引用对任意左值实参折叠为 `_P&` 后由目标构造函数转换；以下 C++14 合法构造在 1.1.3 及以前被拒（std 转发参照 ACCEPT / cxx14 REJECT）：
  1. `construct<T(Base&), typelist<Base>>::apply(derived_lvalue)`（单继承）；
  2. 多继承 `Multi : A1, B1` → `T(A1&)`；虚继承 `VDerived : virtual VBase` → `T(VBase&)`；
  3. `volatile VolDerived` 左值 → `T(volatile VolBase&)`；非 volatile `VolDerived` 左值 → `T(volatile VolBase&)`（cv 只增）；
  4. `typelist<int>` + `operator int&()` 对象 → `T(int&)`（用户定义转换到左值引用）；
  5. `typelist<const int>` + int 左值 → `T(int&)`；`typelist<volatile int>` + int 左值 → `T(volatile int&)`（cv 只增绑定）；
  6. 2 元 `typelist<Base, typelist<int>>` + `(derived_lvalue, int_lvalue)` → `T(Base&, int&)`。
- **根因**：左值族模板 `apply(_P1& ...)` 若只按「精确同型」参与重载，则派生/cv/用户转换场景下模板被 SFINAE 淘汰，回落到 `const A&` 族；`const A&` 实参再交给要求 `A&`/`volatile A&` 的目标构造函数时失败（`binding reference of type 'Base&' to 'const Base' discards qualifiers`）。

### 1.2 修复

`variadic::detail` 新增最小绑定判定（模块保持不依赖 type_traits）：

```cpp
template <typename _From, typename _To>
struct is_convertible_lvalue_ref
{
  static char _S_test(_To&);
  static char (&_S_test(...))[2];
  static const bool value = sizeof(_S_test(*static_cast<_From*>(0))) == 1;
};
```

- 8 个元数特化的 36 个 `_M_lvalue_ok` 条件项由 `same<_Pk, remove_ref<lparamk>>` 改为 `is_convertible_lvalue_ref<_Pk, remove_ref<lparamk>>`；`_M_lvalue_ok` 仍为 private 实现细节（1.1.3）。
- 语义：左值族对「`_P&` 可隐式绑定 `lparam&`」的实参启用（同型 / 派生到基类（含多/虚继承）/ cv 只增 / 用户定义转换到左值引用 / 数组与函数引用），随后调用 `new T(_P&)`，由目标构造函数按 C++14 语义完成转换；`apply` 与 `in_place` 同步生效。`const` 左值仍优先由非模板 `const&` 族接收（同序时非模板优先）；右值仍走 `const&` 族。
- 头文件 B 类边界说明同步 1.1.4 口径。

### 1.3 证据（转换矩阵：std C++14 转发参照 vs cxx14，39 case）

探针 `/home/wpx/桌面/tmp/variadic-114-probes/conv_matrix.py`（`std` 侧 `fwd<T>(args...)` 转发参照；cxx14 侧 `construct<T, typelist<...>>::apply(args...)`）。**修复前差异 13 项 → 修复后 2 项**：

| # | case（目标 / typelist / 实参） | 修复前 | 修复后 | std |
|---|---|---|---|---|
| 1 | `T(Base&)` / `typelist<Base>` / Derived 左值 | ✗ | **✓** | ✓ |
| 2 | `T(A1&)` / `typelist<A1>` / Multi 左值 | ✗ | **✓** | ✓ |
| 3 | `T(VBase&)` / `typelist<VBase>` / VDerived 左值 | ✗ | **✓** | ✓ |
| 4 | `T(volatile VolBase&)` / `typelist<volatile VolBase>` / volatile VolDerived 左值 | ✗ | **✓** | ✓ |
| 5 | `T(volatile VolBase&)` / `typelist<volatile VolBase>` / 非 volatile VolDerived 左值 | ✗ | **✓** | ✓ |
| 6 | `T(int&)` / `typelist<int>` / ConvObj（`operator int&()`）左值 | ✗ | **✓** | ✓ |
| 7 | `T(int&)` / `typelist<const int>` / int 左值 | ✗ | **✓** | ✓ |
| 8 | `T(volatile int&)` / `typelist<volatile int>` / int 左值 | ✗ | **✓** | ✓ |
| 9 | `T(Derived&)` / `typelist<Base>` / Derived 左值 | ✗ | **✓** | ✓ |
| 10 | `T(volatile Base&)` / `typelist<Base>` / Derived 左值（cv 加 + 派生） | ✗ | **✓** | ✓ |
| 11 | `T(volatile int&)` / `typelist<const volatile int>` / volatile int 左值 | ✗ | **✓** | ✓ |
| 12 | `T(Base&, int&)` / `typelist<Base, typelist<int>>` / (Derived 左值, int 左值) | ✗ | **✓** | ✓ |
| 13 | `T(int&)` / `typelist<volatile int>` / int 左值 | ✗ | **✓** | ✓ |
| R1 | `T(short&)` / `typelist<int>` / short 左值 | ✗ | ✗ | ✓（**B**：元素类型 int ≠ 实际 short；写 `typelist<short>` 则 ✓，§5-1） |
| R2 | `T(Base&, int)` / `typelist<Base, typelist<int>>` / (Derived 左值, 5 右值) | ✗ | ✗ | ✓（**B**：混合左值/右值，1.1.2 既定 B，§5-2） |

- **保持拒绝（std/cxx14 两端一致）**：`const Derived` 左值 → `T(Base&)`；`Derived` 右值 → `T(Base&)`；`Base` 左值 → `T(Derived&)`；`typelist<int>` + short 左值 → `T(int&)`；`Base*`/`Base*&` 指针转换；`const int` 左值 → `T(int&)`；`volatile int` 左值 → `T(int&)`；`typelist<int>` + const int 左值 → `T(int&)`。
- **in_place 路径**：`inplace.derived_base_ref`、`inplace.convobj_int_ref`（C++98 编译探针）修复后均 PASS。
- **1.1.2 左右值对拍回归**（`variadic-112-probes/ref_matrix.py`）：差异仍为 2 项（`lv_int_ref2`/`mix_int_ref`，混合左右值 B），其余 13 项一致。
- **既有测试**：variadic 12 TU / 65 TEST 全 PASS；1.1.3 `special_members_test`、1.1.2 `lvalue_forward_test` 11 TEST 等无回归。

## 2. explicit / safe-bool 面（N/A + 目标显式构造）

| 项 | 判定 | 证据 |
|---|---|---|
| `typelist`/`null_type`/`construct` 转换运算符 / `operator bool` | **无**（无 safe-bool 面） | 声明级检查：模块无 `operator bool`、`operator T()`、转换构造；载体为无状态空类型（1.1.3） |
| 载体构造 explicit | **无用户构造**（聚合空类型） | `typelist<int> t = {}; construct<...> c = {};`；1.1.3 平凡/聚合矩阵 |
| 目标构造函数的 explicit | 由直接初始化 `new T(args...)` 支持（C++14 同） | 新增 `ExplicitTargetConstructorAndNoCopyTarget`：`explicit ExplicitBaseRefTarget(Base&)` + Derived 左值 ✓；不可拷贝目标 `NoCopyTarget(int)` apply/in_place ✓ |
| 隐式转换面 | `construct` 的实参转换（§1、§3）；载体自身无隐式转换 | 39 case 转换矩阵 |
| `construct::paramN`/`lparamN` | `paramN` = `const A&`（引用元素 `A&`）；`lparamN` = 左值族形参类型（1.1.2 公开扩展） | `PairDerivedAndLvalueConversion`：`param1=const Base&`、`lparam1=Base&` 等；`paramN`/`lparamN` 无 explicit 面 |

## 3. 其余隐式转换场景（矩阵覆盖）

- `typelist<Base>` + Derived 左值 → `T(Base)` 按值 / `T(const Base&)` ✓（原有 const& 族，回归）；const Derived → `T(const Base&)` ✓；Derived 右值 → `T(Base)`/`T(const Base&)` ✓。
- `typelist<const int>` + int 左值 → `T(const int&)` ✓；`typelist<int>` + const int 左值 → `T(const int&)` ✓；`typelist<volatile int>` + volatile int 左值 → `T(const volatile int&)` ✓；`typelist<const volatile int>` + volatile int 左值 → `T(volatile int&)` ✓（修复后）。
- `typelist<int&>`（显式引用元素）+ ConvObj（`operator int&()`）→ `T(int&)` ✓（const& 族原已支持）。
- `typelist<int>` + short 左值 → `T(int)`/`T(const int&)` ✓（const& 族隐式转换）；`typelist<short>` + short 左值 → `T(short&)` ✓（左值族）。
- `typelist<Base*>` + Derived* 左值 → `T(Base*)` ✓（const& 族指针转换）；`T(Base*&)` 两端拒绝 ✓。

## 4. move-only 矩阵

探针 `/home/wpx/桌面/tmp/variadic-114-probes/move_matrix.py`（C++14 模式 std 转发参照 vs cxx14，8 case）+ `tagmove` 运行探针（C++98）：

| 场景 | std | cxx14 | 判级 |
|---|---|---|---|
| `T(MoveOnly&)` / `T(const MoveOnly&)` + `typelist<MoveOnly>` + MoveOnly 左值 | T | T | —（左值族绑定，写穿/只读） |
| `T(MoveOnly)` 按值 + MoveOnly 左值 | F | F | —（拷贝删除） |
| `T(MoveOnly)` 按值 + MoveOnly 右值 | **T** | **F** | B：C++98 无移动构造；经 `typelist<tag<MoveOnly>>` 载体（运行：搬入目标、源 v=-1） |
| `T(MoveOnly&&)` + MoveOnly 右值 | **T** | **F** | B：C++98 无右值引用；tag/rvalue 载体 |
| `T(MoveOnly&)` + MoveOnly 右值 | F | F | — |
| 不可拷贝目标 `NoCopyTarget(int)`（左值/右值实参，apply/in_place） | T | T | —（`construct` 就地构造，不复制目标） |
| `typelist<tag<MoveOnly>>` + `cxx14::move(m)` → `T(const tag<MoveOnly>&)` | —（扩展） | **T**（运行：目标 v=10、源 v=-1） | B 载体路径（1.1.2 既定） |
| `typelist<rvalue<MoveOnly>>` + `cxx14::move(m)` → `T(const rvalue<MoveOnly>&)` | —（扩展） | **T**（运行：目标 v=11、源 v=-1） | B 载体路径 |
| `typelist` 查询（`tuple_size`/`contains`/`index_of`）含 move-only 元素 | — | T | —（纯类型运算，不要求可拷贝） |
| `typelist`/`construct` 载体自身拷贝/平凡性 | — | T（1.1.3） | — |

## 5. P1 登记（B 类边界，本版不修）

1. **`typelist<A>` 元素表示声明实参类型**：`typelist<int>` + short 左值 + `T(short&)` 拒绝（C++14 原始转发会演绎 `short&`；需写 `typelist<short>`）；对应 `typelist<int>` + short 左值 + `T(int)`/`T(const int&)` 可用（隐式转换到 int）。探针 `short_ref.int_typelist`（B 模型边界）。
2. **混合左值/右值实参**（1.1.2 既定 B）：`typelist<Base, typelist<int>>` + `(Derived 左值, 5 右值)` → `T(Base&, int)` 拒绝（左值族要求逐位左值；2^N 族不可行）；探针 `two.base_ref_int_val`。
3. **move-only 右值 / `T&&` 移动构造**：C++98 无右值引用/移动语义；经 `typelist<tag<X>>`/`typelist<rvalue<X>>` + `cxx14::move(x)` 载体（源搬空、目标接管）；`typelist<MoveOnly>` + 右值不直接可用（B，契约 #27 同族）。
4. **cv 限定类型表**作 `construct`/变换输入不支持（1.1.1 B；查询 cv 转发可用）；元数上限 8（#16 B）；`tuple_size<null_type>::value` 不可 ODR-use（1.1.1 B）。
5. **`tag`/`rvalue` 载体自身特殊成员/转换**属 move 模块（1.1.3/1.1.4 各自审计）；本模块只前向声明 `tag` 并按 `const tag<X>&` 透传（1.1.3 已核对声明一致）。
6. **`construct` 的 `paramN`/`lparamN` 元数据**：`lparamN` 为 1.1.2 新增公开扩展（契约 #20 未列，P2 文档更新）。

## 6. P2

1. **测试入库**：新增 `tests/unit/variadic/conversion_test.cpp`（9 TEST）：
   - `DerivedLvalueBindsBaseReference`：单继承/多继承/虚继承派生左值 → 基类非 const 引用（apply + in_place + 写穿）；
   - `DerivedLvalueValueAndConstRef`：按值 / const& / const 派生 / 右值派生回归；
   - `VolatileAndCvLvalueConversions`：volatile 派生 → volatile Base&、非 volatile 派生 → volatile Base&、int 左值 → volatile int&、volatile int → const volatile int&；
   - `UserDefinedConversionToLvalueReference`：`operator int&()` 对象 → `T(int&)`/`T(const int&)`/`T(int)`、显式引用元素；
   - `CvQualifiedLvalueBoundaries`：`typelist<const int>` + int 左值 → `T(int&)`、const/volatile 边界；
   - `TypelistElementTypeModelBoundary`：元素类型模型（`typelist<int>` + short → const& 族；`typelist<short>` + short → `short&`）；
   - `ExplicitTargetConstructorAndNoCopyTarget`：目标显式构造、不可拷贝目标 apply/in_place；
   - `MoveOnlyElementAndTagCarrier`：move-only 左值绑定、tag/rvalue 载体搬空、类型表查询；
   - `PairDerivedAndLvalueConversion`：2 元派生+左值转换、`paramN`/`lparamN` 与载体平凡/空回归。
   variadic 单元测试由 **12 TU / 65 TEST** 增至 **13 TU / 74 TEST**。
2. **契约/文档建议（契约文件不在本轮写作用域）**：`docs/test-contract/variadic.md` #18/#21/#22 补「左值族绑定门禁：`_P&` 可隐式绑定 `lparam&`（派生到基类含多/虚继承、cv 只增、用户定义转换到左值引用、数组/函数引用）；`typelist<A>` 元素表示声明实参类型」；#20 补 `lparam1..lparamN`（1.1.2 遗留）并注明 `_M_lvalue_ok` 为 private 实现细节（1.1.3）；#27 补 `rvalue<X>` 载体同 tag 透传；§7-4 补左值族转换边界。负向建议：`neg_variadic_construct_typelist_mismatch.cpp`（`typelist<int>` + short 左值 + `T(short&)` 必须失败，锁定声明类型模型）。

## 7. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/variadic/variadic.hpp` | 修改 | 新增 `detail::is_convertible_lvalue_ref`；8 个元数特化 36 个 `_M_lvalue_ok` 条件项放宽；头注释 1.1.4 说明 |
| `tests/unit/variadic/conversion_test.cpp` | 新增 | 隐式转换/显式构造/move-only 回归（9 TEST） |
| `docs/验证/1.1.4/variadic.md` | 新增 | 本报告 |

验证（Ubuntu26 / GCC 15.2，`-j3` 串行）：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j3
ctest --test-dir build -j3
python3 tools/check_contract_refs.py --repo . --module variadic   # 5 项 PASS
python3 tools/test_purity.py --repo . --module variadic --gate    # 8 项 PASS
python3 tools/run_negative_tests.py --repo . --module variadic --jobs 3   # 7/7 PASS
```

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j3
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j3
100% tests passed, 0 tests failed out of 308
（含新增 cxx14_test_unit_variadic_conversion_test #226）

$ ctest --test-dir build -R variadic -j3
100% tests passed, 0 tests failed out of 14

$ python3 tools/check_contract_refs.py --repo . --module variadic
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module variadic --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/run_negative_tests.py --repo . --module variadic --jobs 3
小结：7 项，FAIL 0 项

# std 对拍（C++14 模式，探针 /home/wpx/桌面/tmp/variadic-114-probes/）
conv_matrix.py（39 case）：差异 13 项 → 2 项（short_ref.int_typelist = 声明类型模型 B；
  two.base_ref_int_val = 混合左值/右值 1.1.2 B）
inplace_move_probe.py：in_place 派生→基类引用 / operator int&() 对象→int& 均 PASS
move_matrix.py（8 case）：差异 2 项（move-only 右值按值/T&&，B：tag 载体）
tagmove 运行探针（C++98）：typelist<tag<MO>> / typelist<rvalue<MO>> 搬入目标、
  源 v=-1；move-only 元素类型表查询 PASS
variadic-112-probes/ref_matrix.py 回归：差异仍 2 项（混合左右值 B），其余 13 项一致
```

variadic 单元测试面：**13 TU / 74 TEST 全 PASS**（基线 1.1.3 为 12 TU / 65 TEST + 新增 `conversion_test.cpp` 9 TEST）；全库 ctest 308/308 通过；负向 7/7 PASS。
