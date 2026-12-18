# 1.1.1 属性修复验证 · type_traits

> 版本轮次：**1.1.1 / 属性族 const-volatile-mutable（第一轮）**
> worktree：`/home/wpx/桌面/tmp/cxx14-111-worktrees/meta`（分支 `ver111/meta`，基线 1.1.0 `11c465f3`）
> 模块：`include/cxx14/type_traits/**`、`tests/unit/type_traits/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`
> 构建目录：`/home/wpx/桌面/tmp/cxx14-111-build/meta-tt`（`-j4` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 要求 const 可用而 cxx14 不可用」「const 重载缺失」「explicit/delete 失效」「move-only 变为可拷贝」类问题；type_traits 为纯编译期模块，唯一运行期载体 `integral_constant` 的 const 对象/const 引用调用全部可用 |
| P1 | 2 | ① `integral_constant` 转换运算符/`operator()` 在 C++11+ 标准模式缺 `noexcept`（std 为 `noexcept`）——属性轮登记，本轮未改（见 §6）；② `declval<T>` 在标准模式仍返回 `T&`（契约 A52 / §7 #15 既有登记） |
| P2 | 1（已补） | const/volatile/mutable 专项测试覆盖缺口：新增 `tests/unit/type_traits/const_volatile_mutable_test.cpp`（10 个 TEST） |
| B 边界（保持） | 3 类 | C++98 档含 const/引用成员的 `is_copy_assignable` 判真（BUG-TT-003，语言范围差异，实现注释明确「不是实现可修的缺陷」）；C++98 档非平凡/虚析构类的 `is_destructible`/`is_nothrow_destructible` 保守假阴性（A3 分档，契约 §7 #5）；C++98 档 nothrow 族对无 `throw()` 规格的隐式特殊成员判 false（契约 §7 #14 近似） |

**P0 判定依据（逐项）**：const 对象/const 引用可用性见 §3；cv 参数矩阵与 C++14 std 对拍见 §4（2230 项仅 2 项差异，均为已登记 `declval` 左值近似）；题述 `explicit`/`= delete`/move-only 三类在 type_traits 公开面不适用（§5）。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/type_traits/const_volatile_mutable_test.cpp` | 新增 | const/volatile/mutable 属性族专项测试（10 个 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/type_traits.md` | 新增 | 本报告 |

`include/cxx14/type_traits/**` **无源码改动**：本轮未发现需要修复的 P0；P1 中的 `noexcept` 缺口涉及 `tests/cxx14/`（C++14 标准模式测试目录，不在本任务写作用域）的配套断言，按滚动规则登记给后续属性轮。

## 3. const 对象 / const 引用编译矩阵（P0 专项）

| # | 场景 | C++14 要求 | cxx14 现状 | 级别 | 证据 |
|---|---|---|---|---|---|
| 3.1 | `const integral_constant<int,7>` 对象上 `operator value_type()` 隐式转换 | 可用（const 成员） | 可用 | — | 新测试 `ConstObjectAndConstReferenceCarrierUsable`；探针 `tt_attrs2.cpp`（116 项，仅 3 项 noexcept/declval 差异） |
| 3.2 | `const integral_constant<int,7>` 对象上 `operator()()` | C++14 可用（const 成员） | 可用（本库 C++98 档亦提供该重载） | — | 同上；`tt_attrs2.cpp` |
| 3.3 | `const true_type/false_type` 对象转 `bool`、调用 `operator()` | 可用 | 可用 | — | 同上 + `tt_cv_matrix.cpp` |
| 3.4 | `const integral_constant<int,7>&` 绑定并调用两个成员 | 可用 | 可用 | — | 新测试 §3.1 场景的 const 引用分支 |
| 3.5 | 对 const 对象调用 **const 成员函数指针**（`&X::operator()` / `&X::operator bool`，类型 `bool (X::*)() const`） | 可用 | 可用（取址/调用均为 const 成员，编译成功） | — | 新测试 `ConstObjectAndConstReferenceCarrierUsable`；`tt_attrs2.cpp` §5 |
| 3.6 | `const cxx14::is_const<...>` / `const cxx14::is_same<...>` 对象读取 `value` | 可用 | 可用 | — | 新测试同名 TEST（static 成员读取与对象 const 无关） |
| 3.7 | 不可变对象只有 const 重载：`is_assignable<const MutableBox&, MutableBox&>` 必须为假 | 假 | 假（C++98/C++14 两档一致） | — | 新测试 `CvDataMembersAndMutableMember`；`tt_cv_matrix.cpp` |
| 3.8 | const 成员函数缺失检查：type_traits 公开类仅 `integral_constant`，两个成员函数均 `const`，无缺失非 const 对 | 两个成员均 const | 两个成员均 const（`type_traits.hpp:68`、`:75`） | — | 源码 + 3.5 取址编译证据 |

结论：**P0 = 0**。type_traits 不存在「非 const 版本可用、const 对象不可用」的公开接口。

## 4. cv 参数对拍（C++14 标准模式 vs `std`）

探针均在 `/home/wpx/桌面/tmp/cxx14-111-probes/`，逐项输出 `MISMATCH` 行，下表为最终计数：

| 探针 | 覆盖 | 编译/运行 | 结果 |
|---|---|---|---|
| `tt_cv_matrix.cpp` | 32 个 trait × 61 个 cv/ref/数组/函数/成员指针类型 + 构造/赋值/转换 cv 形态 + 变换/对齐/common_type/underlying_type + declval + mutable 类 | g++15 `-std=c++14`、clang22 `-std=c++14` | **2230 项，2 项差异**（均为 `decltype(declval<const int>)`/`<volatile int>`：cxx14=`const int&`，std=`const int&&`，契约 A52 既有登记） |
| `tt_cv11extra.cpp` | C++11+ 专属：右值引用 cv、ref-qualified 函数/成员函数指针、`nullptr_t` cv、>16 元 cv 函数类型、cv 变换 | g++15 `-std=c++14/11`、clang22 `-std=c++14` | **51 项，0 差异** |
| `tt_fn_cv.cpp` | 函数/成员函数指针的 cv 变换、`add_pointer/remove_pointer/decay/common_type` 的 cv 形态 | g++15/clang22 `-std=c++14`，g++15 `-std=c++11` | **31 项，0 差异** |
| `tt_cv_transforms.cpp` | cv 变换期望类型直接断言（含数组/函数/成员指针/引用/void/数组+指针组合） | g++15 `-std=c++98` 与 `-std=c++14` | **47 项，0 失败（两档）** |
| `tt_attrs2.cpp` | const/volatile/ref 限定的 `is_*` 判定、const 对象可用性、`is_convertible/is_constructible` cv 边界、返回值 cv/ref、explicit 边界 | g++15 `-std=c++14/11`、clang22 `-std=c++14/11` | **116 项，3 项差异**：`noexcept(integral_constant 转换)`（P1）、`noexcept(integral_constant::operator())`（P1）、`declval<int&&>` 返回形态（A52 登记） |

### 4.1 C++98 档 vs C++14 `std` 对拍（cv 维度，1859 项）

C++98 语法可拼写的 cv/ref 矩阵（同源双编译：cxx14 C++98 vs std C++14；`tt_cv98_cxx.cpp` / `tt_cv98_std.cpp`）：

| 差异项 | cxx98 | std14 | 归类 |
|---|---|---|---|
| `is_destructible<Poly>` / `<const Poly>` | 0 | 1 | C++98 析构族保守近似（契约 B22/§7 #5，A3 缺陷登记） |
| `is_nothrow_destructible<Poly>` / `<const Poly>` | 0 | 1 | 同上（B24） |
| `is_nothrow_copy_constructible<Poly>` / `<const Poly>` | 0 | 1 | C++98 nothrow 族近似（§7 #14） |

除此之外 1859 项（含 `is_const/is_volatile`、`is_pointer/is_array/is_function/is_member_pointer`、`is_object/is_scalar/is_compound`、`is_signed/is_unsigned`、析构/构造/赋值的 cv 形态）与 std14 一致。

## 5. 其他属性维度（explicit / delete / move-only）

| 维度 | type_traits 公开面情况 | 级别 | 证据 |
|---|---|---|---|
| `explicit` 构造/转换 | 唯一转换是 `integral_constant::operator value_type()`，C++14 std 语义即为**隐式**（非 explicit）；cxx14 同样隐式，`is_convertible<true_type,bool>` 与 std 同值 | 不适用 | `tt_meta2.cpp`（76 项）safe-bool/plain-bool/explicit-bool 转换判定与 std 一致 |
| `= delete` | type_traits 公开类无 `= delete` 成员（`integral_constant` 可拷贝，与 std 一致）；C 类缺失接口由既有负向用例固化（本轮未改） | 不适用 | `tests/negative/type_traits/` 46 条负向用例（1.1.0 基线实测 46/46 PASS） |
| move-only | type_traits 无运行期资源类型；`integral_constant` 在 std 语义下可拷贝，cxx14 与其一致（std 内建 trait 照射：`is_trivial/is_trivially_copyable/is_standard_layout/is_empty/is_nothrow_*` 均同值） | 不适用 | `tt_attrs2.cpp` §7（7 项 std trait 照射全过） |
| const/volatile 数据成员 | 不影响类型自身 cv；含 const 成员的类可拷贝构造（两档一致）；含 const/引用成员的类**赋值判定**在 C++98 档判真（std 判假）属 BUG-TT-003 语言范围边界，实现注释明确不是可修缺陷（`type_traits.hpp:3513-3521`） | B | 新测试 `CvDataMembersAndMutableMember`（关系断言，不硬编码单档）；`tt_cv98` 对拍 |
| `mutable` 成员 | `mutable` 不进入任何 cv trait；含 mutable 成员的类仍可赋值/可转换、const 对象不可赋值 —— 与 std 一致 | 不适用 | `tt_cv_matrix.cpp` MutableBox 组；新测试 `CvDataMembersAndMutableMember` |

## 6. P1 登记（本轮未改）

| # | 缺口 | C++14 std 行为 | cxx14 现状 | 影响 | 证据 | 建议 |
|---|---|---|---|---|---|---|
| P1-1 | `integral_constant` 的 `operator value_type()` / `operator()()` 缺 `noexcept` | `constexpr operator value_type() const noexcept`、`constexpr value_type operator()() const noexcept` | C++11+ 档仅 `constexpr`（`type_traits.hpp:68/75`，宏 `CXX14_TT_CXX11_CONSTEXPR` 定义于 `detail/platform/compiler/type_traits_language.hpp:72-81`），`noexcept(...)` 为 0 | 泛型代码用 `noexcept(t())` 做分发时与 std 不一致（属性级，无运行期语义/UB 风险） | `tt_meta2.cpp` 2 项 MISMATCH；`tt_attrs2.cpp` 2 项 | 在 type_traits.hpp 内由 `#if CXX14_TT_CXX11` 最小区域补 `noexcept`（C++98 档零改动）；配套断言应落在 `tests/cxx14/type_traits/`（不在本任务写作用域） |
| P1-2 | `declval<T>` 标准模式仍返回 `T&` | `T&&`（xvalue） | `detail::declval_result<T>::type = remove_reference<T>::type&`（`type_traits.hpp:2011-2050`） | 引用类别相关 SFINAE 与 std 有偏差；全库 SFINAE 面受影响，契约 A52/§7 #15 已登记「不在本轮范围」 | `tt_meta2.cpp` / `tt_cv_matrix.cpp` / `tt_attrs2.cpp` 共 3 项 | 保持现状（登记边界） |

## 7. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/meta \
      -B /home/wpx/桌面/tmp/cxx14-111-build/meta-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-111-build/meta-tt -j4 \
      --target cxx14_test_unit_type_traits_const_volatile_mutable_test \
               cxx14_test_unit_type_traits_aligned_test \
               ...（type_traits 全部 unit/cxx14/regression 目标）
ctest -R "type_traits" --output-on-failure
```

结果：`ctest -R "type_traits"` **23 项全通过**（含新增 1 TU / 10 TEST，以及既有 unit / regression / C++14 标准模式用例；`cxx14_module_type_traits` 标签 23 项、`cxx14_regression` 2 项、`cxx14_std14` 10 项均 0 失败）。构建日志 `/home/wpx/桌面/tmp/cxx14-111-build/meta-tt-build.log`、`meta-tt-cvbuild.log`。

新测试跨档自检（`-fsyntax-only`，不改变注册矩阵）：g++ `-std=c++98/c++11/c++14`、clang++ `-std=c++98/c++14` 全部通过。

## 8. 未纳入本轮

- 无内建老编译器（GCC 4.4–9，无 `__has_builtin`）的回退路径近似：用 `-D'__has_builtin(x)=0'` 模拟后 cv 维度 1859 项出现 198 项差异，均为契约 §2.2/§7 #1/#10/#14 已登记的能力档近似（trivial/nothrow/析构族保守假阴性为主），不属于 1.1.1 const/volatile/mutable 主题，未改动。
- `tests/negative/type_traits/**`（不在本任务写作用域）未新增负向用例；C 类缺失接口的既有 46 条负向用例保持通过。
