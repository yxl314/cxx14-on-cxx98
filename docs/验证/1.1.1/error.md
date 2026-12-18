# 1.1.1 属性修复验证 · error

> 版本轮次：**1.1.1 / 属性族 const-volatile-mutable（error 模块）**
> worktree：`/home/wpx/桌面/tmp/cxx14-111-worktrees/error`（分支 `ver111/error`，基于 1.1.0 `11c465f3` 新建独立 worktree）
> 模块：`include/cxx14/error/**`、`tests/unit/error/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§2.1/§2.11/§3、P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`
> 构建目录：`/home/wpx/桌面/tmp/cxx14-111-build/error-tt`（`-j4` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 要求 const 可用而 cxx14 不可用」「const 重载缺失」；全部观察者（error_code/error_condition/system_error/error_category/exception_ptr/nested_exception）均为 const 成员，const 对象与 const& 上可调用；6 个 const 成员函数指针（`error_code` 4 个 + `error_condition` 2 个，如 `int (error_code::*)() const`）取址/经 const 对象调用成功；`catch (const T&)` + const& 上的 `rethrow_if_nested`/`nested_ptr` 可用 |
| P1 / B 边界 | 1 类 | 安全 bool（`_Bool_type` / `__safe_bool`）允许 `bool b = const t;` 隐式转 bool，而 C++14 `explicit operator bool` 不允许 —— 契约 #7/#22 已登记为 B（C++98 无法表达 explicit 转换函数）；反向（隐式转 int）已验证禁止 |
| P2 | 1（已补） | const 对象/const 引用/safe-bool const 的测试覆盖缺口：新增 `tests/unit/error/const_api_test.cpp`（10 个 gtest 用例） |
| 无问题项 | — | volatile / mutable：error 公开类型无 mutable 数据成员、无 std 要求的 volatile 观察者；`const` 不影响类型恒等性（`remove_cv<const error_code>` 等已验证） |

`include/cxx14/error/**` **无源码改动**（P0=0；safe-bool 的 B 边界为 C++98 语言限制，非可修缺陷）。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/error/const_api_test.cpp` | 新增 | const 对象/const 引用/const 成员/safe-bool const 专项测试（10 个 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/error.md` | 新增 | 本报告 |

## 3. const 对象 / const 引用 API 矩阵（P0 专项）

探针 `error_const_api.cpp`：44 项 const 调用/取址检查，g++15 `-std=c++98/14`、clang22 `-std=c++98` 全部编译通过；运行 44/44 通过（探针早期自设的 `category <` 期望已按「指针序实现定义」修正，非库缺陷）。

| # | 场景 | C++14 要求 | cxx14 现状 | 级别 | 证据 |
|---|---|---|---|---|---|
| 3.1 | `const error_code`：`value/category/default_error_condition/message` | const 成员可用 | 可用（`system_error.hpp:325-335` 均 `const`） | — | 探针 3 项；新测试 `ErrorConst.ErrorCodeConstObservers` |
| 3.2 | `const error_condition`：`value/category/message` | const 成员可用 | 可用（`system_error.hpp:403-411`） | — | 新测试 `ErrorConst.ErrorConditionConstObservers` |
| 3.3 | `const system_error`：`code()/what()`；经 `const std::exception&` 观察 | const 成员可用 | 可用（`code() const throw()`；`what()` 继承宿主 `runtime_error` const） | — | 新测试 `ErrorConst.SystemErrorConstApi` |
| 3.4 | `const error_category&`（含自定义派生类）：`name/message/default_error_condition/equivalent(int,cond)/equivalent(code,int)` 的虚 const 分派 | 全部 const 成员 | 全部 const 虚函数（`system_error.hpp:252-266`） | — | 新测试 `ErrorConst.ConstErrorCategoryVirtuals` |
| 3.5 | `const exception_ptr`：bool 上下文、`==/!=`、与空指针常量四方向比较 | const 观察者 | 可用（`operator!` / `operator __safe_bool` 均 `const`，`exception.hpp:188-191`） | — | 新测试 `ErrorConst.ExceptionPtrConstSafeBool`；探针 12 项 |
| 3.6 | `const nested_exception`：`nested_ptr()`；`rethrow_if_nested(const E&)`；`throw_with_nested(const E&)` | const 成员/const 实参 | 可用（`nested_ptr() const`、`rethrow_nested() const`） | — | 新测试 `ErrorConst.NestedExceptionConstApi`；探针 `error_const_nested.cpp` 12/12 |
| 3.7 | const 成员函数指针：`int (error_code::*)() const` 等取址 + 经 const 对象调用 | 成员为 const | 6 个成员指针全部取址/调用成功 | — | 新测试（`value_pmf`/`category_pmf`/`message_pmf`/`cond_pmf`）；探针 6 项 |
| 3.8 | `catch (const T&)` 中读取 `what()/code()/nested_ptr()` | 可用 | 可用 | — | 新测试 `NestedExceptionConstApi` 运行期嵌套往返 |
| 3.9 | 非 const 修改接口不得经 const 对象调用（`assign/clear/swap`） | 禁止 | 禁止（成员非 const，编译期拒绝） | — | 编译探针（未纳入提交测试：负向目录不在本任务写作用域） |
| 3.10 | `const` 对象输出：`ostream << const error_code&` | const& 形参 | `operator<<` 取 const& | — | 新测试 `ConstObjectStreamOutputAndCvIdentity` |

结论：**P0 = 0**，不存在「非 const 版可用、const 版缺失」的公开接口。

## 4. const overload 对 / volatile / mutable

| 维度 | 检查结果 | 证据 |
|---|---|---|
| const/non-const 重载对 | C++14 `error`/`system_error` 观察者本身只有 const 版本（无成对重载），cxx14 与之一致；无「const 版缺失」 | `system_error.hpp` 全量声明比对；探针 44 项 |
| `volatile` 成员函数 | C++14 标准未给 error 族任何 volatile 观察者；cxx14 同样不提供（volatile 对象调用 const 观察者两边都不可用，语义一致） | 源码 grep：`include/cxx14/error/` 无 `volatile` 成员声明 |
| `mutable` 数据成员 | error 公开类型无 mutable 成员（std 亦无）；const 对象状态不可变 | 源码 grep：`mutable` 0 处 |
| `const` 数据成员 | 无 const 数据成员；`error_code` 以 `int + const error_category*` 存储，拷贝语义与 std 一致 | `system_error.hpp:342-345`、`:418-421` |

## 5. 安全 bool 的 const 形态与 B 边界（P1 登记）

| 项 | C++14 std | cxx14（C++98 载体） | 级别 | 证据 |
|---|---|---|---|---|
| `if (const t)` / `!const t` / `&&` / `\|\|` / 三目 / `static_cast<bool>` | `explicit operator bool() const noexcept` 可用 | `operator _Bool_type() const throw()`（error_code/error_condition，`system_error.hpp:337-342/412-417`）与 `operator __safe_bool() const throw()`（exception_ptr，`exception.hpp:190`）可用 | — | 新测试 `SafeBoolConstContexts` / `ExceptionPtrConstSafeBool`；探针全部通过 |
| `bool b = const t;` | **禁止**（explicit） | **允许**（安全 bool 成员指针 + 指针→bool 标准转换） | **B / P1**（契约 #7、#22 已登记；C++98 无 explicit 转换函数） | 新测试显式断言为 B 边界（`implicit_nonzero/implicit_zero`） |
| `int i = const t;` / `is_convertible<const t, int>` | 禁止 | 禁止（`is_convertible<const error_code,int>` = false，CI 断言） | — | 新测试断言 false |
| `static_cast<bool>(const t)` | 可用 | 可用 | — | 新测试 |
| `const t == 0`（error_code） | 禁止（std 无此比较） | 允许（成员指针与空指针常量比较；安全 bool 的已知 B 副作用，契约 #7 同族） | B | 新测试未作为正向断言；文档登记 |

## 6. 属性对拍（std 内建 trait 直接照射 cxx14 类型）

探针 `error_attrs_std.cpp`（g++15/clang22 `-std=c++11/14`）：43 项中 5 项差异**全部是安全 bool 隐式转 bool**（`is_convertible<const error_code, bool>` 等 cxx14=1 / std=0，即上表 B 边界）；其余 38 项一致，包括：

- `error_code`/`error_condition`/`exception_ptr` 的 nothrow 拷贝/移动/默认构造/析构、trivially copyable；
- const 观察者 `noexcept`：`value/category/default_error_condition`、`system_error::code/what`、`error_category::name/default_error_condition/equivalent`；
- `system_error` 的拷贝构造/析构 nothrow；
- `exception_ptr` 全成员 `throw()`（C++11+ 档 ≡ `noexcept(true)`）。

## 7. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/error \
      -B /home/wpx/桌面/tmp/cxx14-111-build/error-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-111-build/error-tt -j4 \
      --target cxx14_test_unit_error_const_api_test \
               cxx14_test_unit_error_<7 个既有目标> \
               cxx14_test_regression_error_hunt_r1_c7_01_test \
               cxx14_test_integration_<3 个既有目标>
ctest -R "error" --output-on-failure
```

结果：`ctest -R "error"` **13 项全通过**（module 9、integration 3、regression 1）；新增测试 10 TEST 全绿。新测试跨档自检（`-fsyntax-only`）：g++ `-std=c++98/14`、clang++ `-std=c++98/14` 全部通过。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module error` / `fake_green_guard`（248/248 源对账）全部 PASS。

## 8. 未纳入本轮

- 安全 bool 的 B 边界（`bool b = t;`）：C++98 无法表达 `explicit operator bool`，契约 #7/#22 已登记，不改写为假 A。
- 安全 bool 附带的 `error_code == 0` 可编译性（std 不允许）：属同一 B 载体副作用，未在正向测试中断言。
- `tests/negative/error/**`（不在本任务写作用域）未新增负向用例；既有 16 条负向用例基线通过。
