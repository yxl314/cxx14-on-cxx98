# tests/cxx14/ —— C++14 标准模式测试（标准版本分支）

本目录存放**只在 C++14 标准模式下编译/运行的测试**，当前仅覆盖
`type_traits` 模块。它与其他四类测试**并列**，不改变它们的语义：

```text
tests/unit/<module>/<topic>_test.cpp        单元测试（纯 C++98 / gtest）
tests/integration/<topic>_test.cpp          集成测试（纯 C++98 / gtest）
tests/regression/<module>/hunt_r*_...       回归测试（纯 C++98 / gtest）
tests/negative/<module>/*.cpp               「必须编译失败」负向用例
tests/cxx14/<module>/<topic>_cxx14_<x>_test.cpp
                                            C++14 标准模式测试（gtest，仅 type_traits）
```

## 为什么需要这一类测试

本库主体是**纯 C++98 实现**（单元/集成/回归/负向都在 C++98 单一口径下验证，
多机矩阵仍以 C++98 版为主）。`type_traits` 模块额外实现了**标准版本分支**
（platform 层 `#if __cplusplus >= 201103L`；旧 MSVC 的 `__cplusplus` 恒为
`199711L`，标准档需配合 `_MSVC_LANG`）：在 C++11/14 标准模式下改用编译器内建
trait，语义与 `std` 精确对齐——这些能力**只有在 C++14 标准模式下编译时才存在**，
C++98 单一口径的 unit 测试无法验证它们。

因此本目录的测试：

- **编译标准固定为 C++14 标准模式**：`-std=c++14`（MSVC `/std:c++14` 或默认
  C++14 模式）。构建时由 `tests/CMakeLists.txt` 在**源文件级**追加
  `COMPILE_FLAGS "-std=c++14"`，它排在构建矩阵的全局 `-std=c++98` 与目标级
  `-std=c++98` 之后，实测在 GCC/Clang 上后者被覆盖（同一条编译命令里
  `-std=c++98 ... -std=c++14`，最后者生效）；严格旗标
  （`-pedantic-errors -Wall -Wextra -Werror`）保持不变。
- **只经公开头使用本库**：`<cxx14/type_traits/type_traits.hpp>` 或伞头
  `<cxx14/cxx14.hpp>`；禁止 detail/细头（与 unit 同一纪律）。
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
  链入测试目标，不单独注册 CTest。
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

## 初始用例与待补对拍（TODO）

初始用例（在当前 main 上即 PASS，不依赖 `fix/type-traits-builtins` 合并）：

| 文件 | 覆盖 |
|---|---|
| `type_traits/type_traits_cxx14_infra_test.cpp` | 基础设施自检：C++14 标准模式、C++14 语言设施、公开聚合头可用 |
| `type_traits/type_traits_cxx14_composite_property_test.cpp` | 判定类：`is_same/is_void/is_pointer/is_array/is_arithmetic/is_integral/is_floating_point/is_fundamental/is_scalar/is_object/is_compound/is_const/is_volatile/is_reference/is_lvalue_reference/is_rvalue_reference/is_function/is_member_*/is_class/is_union/is_enum/is_abstract/is_polymorphic/is_empty/is_base_of/is_convertible/is_*constructible/is_destructible` 与 `std` 精确对拍 |
| `type_traits/type_traits_cxx14_transform_other_test.cpp` | 变换/载体：`remove_*/add_const/add_volatile/add_cv/add_pointer/add_lvalue_reference/make_signed/make_unsigned/decay/extent/rank/aligned_storage/aligned_union/integral_constant` 与 `std` 对拍 |

**待补对拍**（`fix/type-traits-builtins`（标准版本分支改造）合并后由本目录补充；
在此之前不得把这些项写成断言，否则在当前 main 上会红）：

- **A1**：右值引用形态 —— `remove_reference<int&&>`、`add_rvalue_reference<T>`、
  `decay<int&&>`、`is_reference<int&&>`、`is_rvalue_reference<int&&>` 等与 `std`
  精确一致（当前 main 的库按 C++98 单一语义实现，右值引用类别不等价）；
- **A2**：`char16_t` / `char32_t` 的 `is_integral` 等整型判定与 `std` 一致；
- **A3**：`is_nothrow_destructible`（含引用/函数/数组等边界）与 `std` 一致；
- **A4**：move 族 trait（`is_move_constructible` / `is_move_assignable` /
  `is_nothrow_move_*` 等）在 C++14 标准模式下与 `std` 精确一致；
- **B5**：`integral_constant` 的 `constexpr` 求值语义（`constexpr` 变量/函数
  实参上下文）与 `std` 一致。

补齐时沿用本 README 的命名/标签/编译标准约定，并在上表追加文件与覆盖说明。
