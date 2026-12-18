# 1.1.2 属性修复验证 · type_traits

> 版本轮次：**1.1.2 / ref 限定（ref/cv/ref-qualified trait + 左右值探针）**
> worktree：`/home/wpx/桌面/tmp/cxx14-112-worktrees/meta`（分支 `ver112/meta`，基线 1.1.1 `b232d8dd`）
> 模块：`include/cxx14/type_traits/**`、`tests/unit/type_traits/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§2.2/§2.12、P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`
> 构建目录：`/home/wpx/桌面/tmp/cxx14-112-build/meta-tt`（`-j4` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1（已修复）** | **abominable（cv/ref 限定函数类型）作为转换源/构造实参/赋值操作数时，无内建老编译器（GCC 4.4–12，无 `__is_convertible`/`__is_constructible`/`__is_assignable` 内建）走模板探针会实例化 `declval<abominable>` → 形成“引用限定函数类型的引用”而**硬编译错误**，违反契约 B30「无内建时绝不硬错误」。修复：探针入口按 `is_abominable_function` 分派为 false（std 对这类源恒为 false），新增 `is_convertible_probe_safe` / `constructible_ref_probe_safe` 及 5 处调用点替换。修复后 23 项 cv 形态 + 16 项 ref 限定形态在模拟回退档全部编译通过且与 std 逐值一致 |
| P1 | 2 | ① `declval<T>` 标准模式仍返回 `T&`（契约 A52 / §7 #15 既有登记，本轮不改变——修复会改变全库 SFINAE 面）；② 老编译器回退档剩余 9 项近似（`volatile T` 拷贝判真、`const T&`→`T&` 可转换判真、析构/trivial/nothrow 保守判假），均属已文档化 B 类「假阳性优先/保守」近似，非硬错误，不判缺陷 |
| P2 | 0 | 无；新增 1 个回归测试 TU（6 TEST）锁定 P0 修复 |

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/type_traits/type_traits.hpp` | 修改（+37/−6） | 新增 `constructible_ref_probe_safe`（`:2293-2302`）与 `is_convertible_probe_safe`（`:2322-2332`）；`is_convertible_rvalue_dispatch` 两处、`is_convertible_probe_select`、`is_convertible_class_same_source_impl`、`constructible1_class_approx`、赋值近似探针共 5 处调用点改用安全入口（`:2427/:2433/:2440/:2493/:3136/:3608`） |
| `tests/unit/type_traits/abominable_function_probe_test.cpp` | 新增 | abominable 左右值探针回归测试（6 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.2/type_traits.md` | 新增 | 本报告 |

## 3. P0 详情：abominable 函数类型探针硬错误（已修复）

### 3.1 缺陷

C++98 语法可拼写 cv 限定函数类型（如 `void() const`），C++11 起另有 ref 限定形态（`void() &`/`&&`/`const &` 等）。标准对所有「转换源 / 构造实参 / 赋值操作数」为 abominable 的判定恒为 false。旧实现的无内建档探针：

- `detail::type_traits::constructible_ref_probe<From,To>::value = sizeof(test(declval<From>())) == 1`（`type_traits.hpp:2272-2285`）
- `detail::is_convertible_probe<From,To>::value = sizeof(test(declval<From>())) == 1`（`:2300`）

对 `From = void() const` 实例化 `declval<void() const>()` → `declval_result<T>::type = remove_reference<T>::type &` = **引用到 cv 限定函数类型** → 硬错误（`forming reference to qualified function type`、随后 `no matching function for call to declval`）。

影响面（模拟老编译器档实测）：`is_convertible<abom, …>`、`is_constructible<T, abom>`、`is_assignable<…, abom>` 及其 `is_trivially_*`/`is_nothrow_*` 变体全部硬错误；有内建的现代编译器（GCC 13+/Clang/MSVC）走内建不触发，因此常态测试未暴露。

### 3.2 修复

```cpp
// 探针入口：abominable 源在 std 中不存在任何转换/构造/赋值 → 直接分派假，
// 不实例化 declval<abominable>（引用限定函数类型不能形成引用）。
template <typename From, typename To,
          bool = is_abominable_function<From>::value>
struct is_convertible_probe_safe : is_convertible_probe<From, To> { };

template <typename From, typename To>
struct is_convertible_probe_safe<From, To, true> : false_type { };
```

`constructible_ref_probe_safe` 同构；调用点：`is_convertible` 右值探针分派、`is_convertible_probe_select`、类目标同源探针、`constructible1_class_approx`、赋值近似探针。`is_abominable_function` 已存在（`:578-600`，0~16 元 cv 形态匹配 + 形态无关兜底），无需扩展枚举。

### 3.3 证据（模拟旧能力档 `-D'__has_builtin(x)=0' -DCXX14_TT_CLASSIC=1`）

| 探针 | 修复前 | 修复后 |
|---|---|---|
| `abom_fallback.cpp`（12 项 cv 形态：`is_convertible/is_constructible/is_assignable/is_trivially_*/is_nothrow_*`） | **编译失败**（`forming reference to qualified function type` + `no matching function for call to declval<void() const>()` …） | 编译通过，12/12 值 = 0，与 std C++14 一致 |
| `abom_cases/*.cpp`（23 个单 trait/单形态 TU） | 7 个 TU 编译失败（convertible 4、constructible 3、trivially_constructible 1、assignable 1，共 10+ error） | 23/23 编译通过；除 2 个「`::value` 用在变换 trait」的探针笔误外全部与 std 逐值一致 |
| `abom_refq.cpp`（16 项 ref 限定形态，`-std=c++11` 模拟档） | 同族硬错误 | 16/16 编译通过、值与 std 逐项一致（全 0） |
| 新回归测试 TU（1.1.1 基线头 vs 修复后头，同为模拟回退档） | 基线头 **64 条 error**（硬错误） | 0 error，可编译并通过全部断言 |

## 4. 左右值 / ref-qualified trait 对拍矩阵（标准模式，vs std）

| 探针 | 覆盖 | 编译/运行 | 结果 |
|---|---|---|---|
| `tt_ref14.cpp` | 43 类型 × 16 unary trait + 6 变换（含 `void() &`/`&&`/`const &`/`const &&` 等 ref 限定函数类型、rvalue 引用、成员函数指针 cv/ref 组合、数组/函数/void） + 44 组 `is_convertible`/`is_constructible`/`is_assignable`/`is_trivially_*`/`is_nothrow_*` 左右值组合 | g++15 `-std=c++11/14`、clang22 `-std=c++14` | **1054 项，0 差异** |
| `tt_cv_matrix.cpp` | 32 trait × 61 cv/ref/数组/函数/成员指针类型 + 构造/赋值/转换/变换组合 | g++15/clang22 `-std=c++14` | 2230 项，2 项差异（均为 `decltype(declval<const/volatile int>)` = `const int&` vs std `const int&&`，契约 A52 既有登记） |
| `tt_ref98_cxx.cpp` vs `tt_ref98_std.cpp` | C++98 语法可拼写的 ref/cv/左右值矩阵（578 项：引用目标转换、cv 引用绑定、函数/成员指针、trivial/nothrow 变体） | 正常 GCC15 C++98 档（有内建）vs std C++14 | **578 项，2 项差异**（均为非平凡/多态类 `is_destructible` 保守假阴性，契约 B22/§7 #5 既有登记） |
| 同上，模拟旧能力档（无内建） | 同 578 项 | 修复后 vs std C++14 | 578 项，**9 项差异**（见 §5 的 B 类列表；修复前该矩阵因硬错误无法运行） |

## 5. P1 登记（本轮不修复）

| # | 项 | 说明 | 级别 |
|---|---|---|---|
| P1-1 | `declval<T>` 标准模式返回左值（`T&`） | 契约 A52/§7 #15 既有登记；精确 `T&&` 会改变全库 SFINAE 面，不在本轮范围。本轮探针已确认 `is_*` 公共 trait 的左右值判定在标准模式与 std 逐值一致（1054 项 0 差异） | P1（文档化） |
| P1-2 | 老编译器回退档 9 项近似 | ① `is_trivially_copyable<const int/const Cls/const int[3]>` 保守判假（无内建档，B25）；② `is_copy_constructible<volatile Cls>`/`is_move_constructible<volatile Cls>` 判真（volatile 源绑定 `const T&` 实为非法，B 类假阳性）；③ 多态类 `is_destructible` 保守假阴性（A3/§7 #5）；④ `is_convertible<const Cls&, Cls&>` 判真（const 左值绑定非 const 左值引用实为非法，B30 假阳性优先族）；⑤ `is_nothrow_assignable<Cls&, const Cls&>` 判假（§7 #14 nothrow 近似）。均只出现在无内建老编译器档，且为「假阳性优先/保守」策略的已文档化 B 类近似，不硬错误 | B（文档化） |

## 6. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/meta \
      -B /home/wpx/桌面/tmp/cxx14-112-build/meta-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-112-build/meta-tt -j4 \
      --target <type_traits 全部 unit/cxx14/regression 目标>
ctest -R "type_traits" --output-on-failure
```

结果：**ctest -R type_traits 24 项全通过**（既有 23 项 + 新增 `abominable_function_probe_test` 1 TU / 6 TEST）；`cxx14_std14` 10 项、`cxx14_regression` 2 项 0 失败。新测试跨档自检（`-fsyntax-only`）：g++ `-std=c++98/14`、clang++ `-std=c++98/14` 0 告警。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module type_traits` / `fake_green_guard`（268/268 源对账）全部 PASS。

## 7. 未纳入本轮

- `declval` 标准模式精确 `T&&`（P1-1；见上）。
- 老编译器回退档的 9 项 B 类近似（P1-2）：修复会改变「假阳性优先」既定策略、需契约同步，留待后续轮次评估。
- ref-qualified 形态（`void() &` 等）为 C++11 语法，纯 C++98 单元测试不拼写；其行为由本节 §4 的 C++11/14 探针覆盖。
