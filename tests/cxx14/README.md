# tests/cxx14/ —— C++14 标准模式测试（标准版本分支）

本目录存放**只在 C++14 标准模式下编译/运行的测试**，当前覆盖 `type_traits`
（标准版本分支精确性）、1.0.7 A 复审新增的 `functional`/`bitset`/`move`
（分类 A 行与 `std` 同类设施的可观察语义对拍）与 1.1.5 异常规范轮的
`typeindex`（无条件 `noexcept` / 映射 `throw()` 与 `std` 对拍）。它与其他四类
测试**并列**，不改变它们的语义：

```text
tests/unit/<module>/<topic>_test.cpp        单元测试（纯 C++98 / gtest）
tests/integration/<topic>_test.cpp          集成测试（纯 C++98 / gtest）
tests/regression/<module>/hunt_r*_...       回归测试（纯 C++98 / gtest）
tests/negative/<module>/*.cpp               「必须编译失败」负向用例
tests/cxx14/<module>/<topic>_cxx14_<x>_test.cpp
                                            C++14 标准模式测试（gtest；type_traits 精确性
                                            + 1.0.7 A 复审 functional/bitset/move 对拍
                                            + 1.1.5 typeindex 异常规范对拍）
```

## 为什么需要这一类测试

本库主体是**纯 C++98 实现**（单元/集成/回归/负向都在 C++98 单一口径下验证，
多机矩阵仍以 C++98 版为主）。`type_traits` 模块额外实现了**标准版本分支**
（platform 层 `#if __cplusplus >= 201103L`；旧 MSVC 的 `__cplusplus` 恒为
`199711L`，标准档需配合 `_MSVC_LANG`）：在 C++11/14 标准模式下改用编译器内建
trait，语义与 `std` 精确对齐——这些能力**只有在 C++14 标准模式下编译时才存在**，
C++98 单一口径的 unit 测试无法验证它们。

另有一类用途：分类 A 行的**语义等价**需要同一实参下与 `std` 同类设施对拍
（1.0.7 A 复审的 `functional` 函数对象/`reference_wrapper`/`mem_fn`/`function`/
`hash`、`bitset` 成员与位运算、`move` 的 trivial move 与 swap）——这些对拍同样
只在 C++14 标准模式下可写（C++98 的 `std` 没有对应设施）。

因此本目录的测试：

- **编译标准固定为 C++14 标准模式**：`-std=c++14`（MSVC `/std:c++14` 或默认
  C++14 模式）。构建时由 `tests/CMakeLists.txt` 在**源文件级**追加
  `COMPILE_FLAGS "-std=c++14"`，它排在构建矩阵的全局 `-std=c++98` 与目标级
  `-std=c++98` 之后，实测在 GCC/Clang 上后者被覆盖（同一条编译命令里
  `-std=c++98 ... -std=c++14`，最后者生效）；严格旗标
  （`-pedantic-errors -Wall -Wextra -Werror`）保持不变。
- **只经公开头使用本库**：对应模块聚合头（如 `<cxx14/type_traits/type_traits.hpp>`、
  `<cxx14/functional/functional.hpp>`、`<cxx14/bitset/bitset.hpp>`、
  `<cxx14/move/move.hpp>`）或伞头 `<cxx14/cxx14.hpp>`；禁止 detail/细头
  （与 unit 同一纪律）。
- **与 `std` 对拍**：C++14 标准模式下可直接用 `std::` 同类 trait 做
  `static_assert` 精确对拍（`::cxx14::trait<...>::value == ::std::trait<...>::value`
  或 `::type` 类型身份一致），这是本目录存在的核心目的。

## 命中条件与旧编译器

- `CXX14_ENABLE_CXX14_TESTS`（cache `STRING`，默认 `AUTO`）：
  - `AUTO`：configure 时自动探测；支持 C++14 标准模式才注册本目录；
  - `ON`：强制注册（探测失败则 configure 直接 `FATAL_ERROR`，避免生成必红构建）；
  - `OFF`：不注册（老编译器矩阵/模拟旧环境用）。
- **自动探测**（`tests/CMakeLists.txt`）：GCC/Clang 用
  `check_cxx_source_compiles` + `-std=c++14` 真编译一段 C++14 代码，且要求
  `__cplusplus >= 201402L`（g++ 4.9 的 `__cplusplus` 仍是 `201300L`，判不支持）；
  MSVC 不带 `-std` 旗标做同样的 C++14 语法探测（VS2015+ 通过；标准档由
  `/std:c++14` 或默认模式给出，旧 MSVC 的 `__cplusplus` 不可作依据）。
  不支持的编译器（如 CentOS6 g++ 4.4 / clang 3.4）**自动不注册本目录**，
  默认构建与 `ctest` 保持全绿（数量回落到基线）。
- 注册结果写入构建目录 cache 内部变量 `CXX14_STD14_TESTS_ENABLED`；
  `fake_green_guard` 用它做**条件对账**（未注册时不会把本目录源误报成
  “源未登记”，注册时必须一对一登记）。

## 标准档自检（证据链）

编译器/语言标准探测宏**不写进测试源码**（`tests/` 的纯净度纪律保持零例外：
R2 禁 `__cplusplus`/`_MSVC_LANG` 等探测宏与预处理分支）。标准档事实源放在
**CMake 配置层**：`tests/CMakeLists.txt` 按编译器注入编译宏

```text
CXX14_TEST_STD_LEVEL = __cplusplus     # GCC / Clang
CXX14_TEST_STD_LEVEL = _MSVC_LANG      # MSVC（旧 MSVC 的 __cplusplus 恒 199711L）
```

`type_traits_cxx14_infra_test.cpp` 里 `static_assert(CXX14_TEST_STD_LEVEL >= 201402L)`
在编译期断言该 TU 确实以 C++14 标准模式编译；同时该 TU 使用 C++14 语言设施
（泛型 lambda / 变长模板常量）兜底——任何旧标准档下都直接编译失败，不会出现
“静默按 C++98 编译还全绿”的假象。

**标准版本分支自检（C++98 档边界）**：各 TU 统一断言平台层唯一标准版本守卫
（`detail/platform/compiler/type_traits_language.hpp`）归一化出的
`CXX14_TT_CXX11 == 1`（见共享头 `tests/support/cxx14_std14_checks.hpp`）——证明精确路径
已启用；C++98 档 `CXX14_TT_CXX11 == 0` 的近似语义由
`tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 在 `-std=c++98` 锁定
（本目录不注册 C++98 构建）。测试源码仍不写 `#if` 标准版本分支。

**精确路径能力探针（A3/A4 能力分档）**：A3 析构族与 A4 move 族的精确性依赖
编译器内建（Clang/MSVC 的 `__is_destructible`/`__is_nothrow_*` 等）或 GCC 4.7+
标准模式的表达式探针。`tests/CMakeLists.txt` 在 configure 期 include 公开聚合头
真编译探测后，向本目录 TU 注入（0/1）：

```text
CXX14_TEST_TT_A3_EXACT          # 1 = 析构族精确路径可用
CXX14_TEST_TT_A4_MOVE_EXACT     # 1 = __is_constructible + __is_assignable 可用
CXX14_TEST_TT_A4_NOTHROW_EXACT  # 1 = __is_nothrow_constructible/_assignable 可用
```

`1` 时对拍断言必须与 `std` 逐值一致；`0` 时该档按契约
`docs/test-contract/type_traits.md` §7 #13/#14 降级为近似，对应断言退化为恒过
（**不硬编码近似值**，避免把已登记的 B 类边界判成缺陷）。测试源码用常量表达式
分档，不写 `#if` 分支。实测矩阵：g++ 15.2 / clang 22.1 / g++ 14 三项均 1；
g++ 11.5 的 A4 nothrow 族为 0（GCC 11 无 `__is_nothrow_*` 内建，契约边界）。

## 命名与标签

- 文件名：`tests/cxx14/<module>/<module>_cxx14_<topic>_test.cpp`，例如
  `tests/cxx14/type_traits/type_traits_cxx14_infra_test.cpp`；
- CTest 目标：`cxx14_test_cxx14_<module>_<...>`（GLOB 自动注册，重新 `cmake` 即生效）；
- 标签：`cxx14_public;cxx14_std14;cxx14_module_<module>`：
  - `cxx14_public` 让覆盖率构建（`ctest -L cxx14_public`）编译并运行本目录 TU，
    使 type_traits 的标准版本分支实现进入覆盖率统计；
  - `cxx14_std14` 是本目录的专属标签，`ctest -L cxx14_std14` 只跑 C++14 标准模式测试；
  - `cxx14_module_type_traits` 与 unit/regression 的模块标签口径一致。
- 辅助 TU 规则与 unit 相同：同目录 `<stem>_*.cpp`（不以 `_test.cpp` 结尾）自动
  链入测试目标，不单独注册 CTest；共享断言工具放
  `tests/support/cxx14_std14_checks.hpp`（仓库共享测试辅助头约定），以
  `"support/cxx14_std14_checks.hpp"` 形式包含。
- 本目录不参与契约行覆盖统计：契约对账（`check_contract_refs.py`）只扫
  `tests/unit/**` 与 `tests/integration/**`；本目录用例在需要时可写 `CONTRACT`
  注释说明来源，但不作机器对账要求。

## 常用命令

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release        # 默认 AUTO：支持则自动注册
cmake --build build -j3
ctest --test-dir build -L cxx14_std14                 # 只跑 C++14 标准模式测试
ctest --test-dir build -L cxx14_public                # 公开面（含本目录，覆盖率用）

cmake -S . -B build-off -DCXX14_ENABLE_CXX14_TESTS=OFF  # 模拟旧编译器：不注册
```

## 用例清单（A1–A4/B5 已补齐）

| 文件 | 覆盖（与 `docs/test-contract/type_traits.md` 对应） |
|---|---|
| `type_traits/type_traits_cxx14_infra_test.cpp` | 基础设施自检：C++14 标准模式（`CXX14_TEST_STD_LEVEL`）、标准版本分支（`CXX14_TT_CXX11 == 1`）、C++14 语言设施、公开聚合头可用 |
| `type_traits/type_traits_cxx14_composite_property_test.cpp` | 当前已精确的判定类：`is_same/is_void/is_pointer/is_array/is_arithmetic/is_integral/is_floating_point/is_fundamental/is_scalar/is_object/is_compound/is_const/is_volatile/is_reference/is_lvalue_reference/is_rvalue_reference/is_function/is_member_*/is_class/is_union/is_enum/is_abstract/is_polymorphic/is_empty/is_base_of/is_convertible/is_*constructible/is_destructible` 与 `std` 对拍 |
| `type_traits/type_traits_cxx14_transform_other_test.cpp` | 变换/载体：`remove_*/add_*/make_signed/make_unsigned/decay/extent/rank/aligned_storage/aligned_union/integral_constant` 与 `std` 对拍 |
| `type_traits/type_traits_cxx14_a1_reference_test.cpp` | **A1**（契约 A07/A13/A17/A18/A20、§7 #2）：`remove_reference<int&&/const int&&>`、`add_rvalue_reference<T>`（引用折叠/void）、`decay<int&&>`、`is_reference/is_lvalue_reference/is_rvalue_reference<T&&>`、ref/cv 限定函数类型 |
| `type_traits/type_traits_cxx14_a2_unicode_integral_test.cpp` | **A2**（契约 A02、§7 #15）：`char16_t/char32_t` 的 `is_integral/is_arithmetic/is_fundamental/is_scalar/is_compound/is_signed/is_unsigned` 与 `make_signed/make_unsigned` 宽度映射 |
| `type_traits/type_traits_cxx14_a3_destructible_test.cpp` | **A3**（契约 §7 #5）：`is_destructible/is_nothrow_destructible` 的非平凡 noexcept 析构、`noexcept(false)` 析构、私有/删除/抽象析构、数组递归/未知界数组、void/函数/引用/标量/cv/右值引用 |
| `type_traits/type_traits_cxx14_a4_move_test.cpp` | **A4**（契约 §7 #14）：move-only / noexcept move-only / throw move-only / copy-only 的 `is_move_*`、`is_nothrow_move_*`、`is_constructible<T,T&&>`、`is_assignable<T&,T&&>`、`is_nothrow_constructible/_assignable`；另有「定义等价」无条件断言（move 族必须按 std 定义展开） |
| `type_traits/type_traits_cxx14_b5_integral_constant_test.cpp` | **B5**（契约 A29、§7 #15）：`integral_constant` 转换运算符/`operator()` 的 constexpr 常量表达式（`static_assert`、`constexpr` 变量、数组边界、非类型模板实参）、`true_type/false_type`、返回类型/value_type |
| `functional/functional_cxx14_a_review_test.cpp`、`bitset/bitset_cxx14_a_review_test.cpp`、`move/move_cxx14_a_review_test.cpp` | 1.0.7 A 复审：`functional`/`reference_wrapper`/`mem_fn`/`function`/`hash`、`bitset` 成员与位运算、`move` 的 trivial move/swap 与 `std` 对拍（详见 `docs/验证/` 对应报告） |
| `typeindex/typeindex_cxx14_spec_test.cpp` | **1.1.5 P0 异常规范**：`type_index` 10 处无条件 `noexcept`（构造/六比较/`hash_code`/`name` 与 `hash<type_index>::operator()`）映射 `throw()`、3 项派生 nothrow trait、特殊成员/hash 函子 trait 与 `std` 逐值一致；带 `throw()` 成员函数指针绑定并调用（契约 `docs/test-contract/typeindex.md` §1 A1–A12/A16；报告 `docs/验证/1.1.5/typeindex.md`） |

**契约对账**：以上 A1–A4/B5 文件即 `docs/test-contract/type_traits.md` §7 #2/#5/
#14/#15 中「标准模式由 `tests/cxx14/` 对拍」的落地点；C++98 档非回归面由
`tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 锁定。本目录不参与
`check_contract_refs.py` 的机器行覆盖统计（该门禁只扫 unit/integration），
用例头注释逐文件标注对应契约行。

## 如何新增用例

1. 在 `tests/cxx14/<module>/` 下新增 `<module>_cxx14_<topic>_test.cpp`（当前有
   `type_traits` 与 1.0.7/1.1.5 的 `functional`/`bitset`/`move`/`typeindex`；
   其它模块若要做标准模式对拍，先按「只经公开聚合头 + std 对拍」同口径评审）。
2. 包含公开聚合头 + `<gtest/gtest.h>`；需要标准能力/版本精确校验时再包含
   `"support/cxx14_std14_checks.hpp"`，用 `CXX14_STD14_TYPE_EQ` / `CXX14_STD14_VALUE_EQ`
   （无条件精确项）或 `CXX14_STD14_VALUE_EQ_IF(<能力宏>, ...)`（能力分档项）写
   `static_assert` 矩阵；也可像 `typeindex/typeindex_cxx14_spec_test.cpp` 直接用
   `static_assert(noexcept(表达式) == noexcept(std 表达式))` 与 nothrow trait 对拍。
3. 每个文件至少 1 个 `TEST()` + 1 条 `EXPECT_*`（与 unit 同一 gtest 纪律）；
   不写 `#if` 标准/平台分支、不自带 `main`、不做运行时跳过。
4. 重新 `cmake` 即可（GLOB 自动注册）；标签/目标名/编译标准沿用现有约定，无需改
   `tests/CMakeLists.txt`。若新增的能力分档维度，在 CMake configure 期加
   `check_cxx_source_compiles` 探针并按现有方式注入 0/1 宏。
