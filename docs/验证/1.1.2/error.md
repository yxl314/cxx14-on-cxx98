# 1.1.2 属性修复验证 · error

> 版本轮次：**1.1.2 / ref 限定（左右值调用、ref-qualified 边界）**
> worktree：`/home/wpx/桌面/tmp/cxx14-112-worktrees/error`（分支 `ver112/error`，基线 1.1.1 `b232d8dd`）
> 模块：`include/cxx14/error/**`、`tests/unit/error/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§2.2/§2.12、P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`
> 构建目录：`/home/wpx/桌面/tmp/cxx14-112-build/error-tt`（`-j4` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现 ref/左右值相关 P0：C++14 std 的 error 族**没有任何 ref-qualified / volatile 成员**（vendored GCC 6.4 与本机 libstdc++ 声明核对），cxx14 同样没有；右值（临时）对象上全部观察者（`value/category/message/default_error_condition/hash_code`、safe-bool、`code()/what()`、`nested_ptr()` 等）与无 ref 限定的修改成员（`assign/clear/operator=`）均可调用；ref 绑定边界与 std 同一语言规则（临时只绑 `const&`）；未发现硬错误/悬垂返回等缺陷 |
| P1 | 3 | ① `std::move(cxx14::exception_ptr)` 走拷贝（源不置空），与 std `exception_ptr` move 置空语义不同——库扩展以 `tag<exception_ptr>` 为载体（契约 #6 B），C++11+ 习惯写法有静默差异；② `tag<T>` 载体传入非 tag-aware 的泛型 API（`throw_with_nested`/`make_exception_ptr`/`rethrow_if_nested`）会**编译通过但把 tag 载体本身当成对象**（动态类型改变；tag 内部指针指向栈对象，存在悬垂风险），属库扩展使用面硬化缺口；③ 右值 move-only 异常经 `throw_with_nested`：std C++14 的 `_Nested_exception(_Except&&)` 支持搬入，C++98 的 throw 表达式要求可访问拷贝构造 → 不支持（契约 #15 签名 B/C++98 语言边界） |
| P2 | 0 | 无；新增 1 个测试 TU（7 TEST）锁定左右值调用/ref 边界/右值异常路径 |

`include/cxx14/error/**` **无源码改动**（P0=0；P1 均为已文档化 B 边界或扩展使用面硬化建议，改动需同步契约文档，不在本任务写作用域）。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/error/value_category_test.cpp` | 新增 | 左右值调用 / ref 边界 / 右值异常路径专项测试（7 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.2/error.md` | 新增 | 本报告 |

## 3. ref-qualified 边界核对

| 类型 | C++14 std 声明（GCC 6.4 / 本机 libstdc++） | cxx14 现状 | 级别 |
|---|---|---|---|
| `error_category` | 成员：`name() const`、`message(int) const`、`default_error_condition(int) const`、`equivalent(...) const`、比较 `const`；**无 ref-qualified** | 同（`system_error.hpp:252-279`） | — |
| `error_code` / `error_condition` | 观察者全部 `const`；`assign/clear/operator=` 无 ref-qualifier；**无 ref-qualified** | 同 | — |
| `system_error` | `code() const`、`what() const`（继承）；**无 ref-qualified** | 同 | — |
| `exception_ptr` | 观察者 `operator bool/operator!` `const`；`swap` 取左值引用；C++11 **move 构造/赋值**是值类别入口（非 ref-qualified 成员） | `operator!/__safe_bool` `const`；`swap(exception_ptr&)`；move 构造/赋值由 `exception_ptr(const tag<exception_ptr>&)` / `operator=(const tag<exception_ptr>&)` 载体替代（契约 #6 B） | B（文档化） |
| `nested_exception` | `nested_ptr() const`、`rethrow_nested() const`；`throw_with_nested(T&&)`、`rethrow_if_nested(const E&)` | `nested_ptr() const`、`rethrow_nested() const`；`throw_with_nested(const _Tp&)`、`rethrow_if_nested(const _Ex&)`（契约 #15/#16 B） | B（文档化） |

结论：不存在「std 有 ref-qualified 成员而 cxx14 缺失」的 P0；cxx14 若误加 `&&` 限定会使右值调用失效——本测试以「右值可调用全部成员」锁定该边界。

## 4. 左右值调用矩阵（新增测试覆盖，纯 C++98）

| # | 场景 | 结果 | 证据 |
|---|---|---|---|
| 4.1 | 临时 `error_code`：`value/category/message/default_error_condition` | 可用，值与固定类别文本正确 | 新测试 `RvalueErrorCodeObservers` |
| 4.2 | 临时 `error_code` safe-bool：`if (临时)`、`!临时`、`static_cast<bool>` | 可用（B 载体语义与 const 对象一致） | 同上 |
| 4.3 | 临时 vs 临时 / 临时 vs 左值比较（`==/!=/<`，含类别先比较分支） | 可用且语义正确 | 同上 |
| 4.4 | 临时上调用无 ref 限定的修改成员：`error_code().clear()`、`assign()`、右值被赋值 | 编译/运行通过（与 std 同一语言规则） | 同上 |
| 4.5 | 临时 `error_condition` 全观察者 + safe-bool + 比较 | 可用 | 新测试 `RvalueErrorConditionObservers` |
| 4.6 | 临时 `exception_ptr`：safe-bool、`operator!`、`==/!=`、`==0/!=0` | 可用 | 新测试 `RvalueExceptionPtrSafeBoolAndComparisons` |
| 4.7 | 右值传 by-value 形参：`rethrow_exception(make_exception_ptr(...))` | 立即重抛，数值正确 | 同上 |
| 4.8 | 右值拷贝构造 / `const exception_ptr&` 绑定临时（生命周期延长） | 可用 | 同上 |
| 4.9 | 临时 `system_error`：`code()` 取副本、`what()` 文本、`const std::exception&` 绑定 | 可用；`what()` 含类别 message 文本 | 新测试 `RvalueSystemErrorObservers` |
| 4.10 | ref 绑定边界：prvalue 不得绑非 const 左值引用，可绑 `const&`（error_code/condition/exception_ptr/system_error 四类型） | 与 std 同一语言规则 | 新测试 `RefBindingBoundaries` |
| 4.11 | 右值异常对象 `throw_with_nested(临时)` 与左值路径可观察行为一致（catch 类型、`nested_ptr()` 非空） | 一致（可拷贝类型；std 的 `_Tp&&` 转发同样拷贝） | 新测试 `ThrowWithNestedRvalueParity` |
| 4.12 | 右值传 `rethrow_if_nested(const&)`（非 nested 动态类型/非类类型） | 无效果、无硬错误 | 同上 |
| 4.13 | `make_exception_ptr(右值/左值异常对象)` 经按值形参拷贝后重抛 | 类型与 `what()` 保持 | 新测试 `MakeExceptionPtrRvalueAndLvalue` |

探针 `error_rv_probe.cpp`：C++98 档 **32/32**、C++14 档 **37/37**（g++15 / clang22）通过；`err_rv_cases` 14 组「右值/`std::move`/tag 调用点」编译矩阵：**cxx14 与 std 14/14 编译性一致**。

## 5. P1 登记（本轮不修复）

| # | 项 | 观察/证据 | 级别/处置 |
|---|---|---|---|
| P1-1 | `std::move(exception_ptr)` 语义 | 探针 `error_tag_probe`：std `std::move` 后源为空、目标有效；cxx14 `std::move` 走拷贝（源**非空**）；`cxx14::move`（tag）后源为空（契约 #6 的库扩展语义）。C++11+ 用户若沿用 std 习惯写法会得到「拷贝而非搬空」的静默差异 | B/契约 #6 已登记（tag 载体替代 move）；标准模式测试建议在后续轮补 `std::move` 使用面说明 |
| P1-2 | tag 载体传给非 tag-aware 泛型 API | `throw_with_nested(cxx14::move(obj))` 编译通过但抛出 `_Nested_exception<tag<obj>>`（`catch (const obj&)` 捕不到，动态类型为 tag 包装；tag 内指针指向栈对象→悬垂风险）；`make_exception_ptr(cxx14::move(obj))` 保存 tag 载体；`rethrow_if_nested(cxx14::move(obj))` 静默无效果（探针输出：`caught as plain_error=0`） | P1（扩展使用面硬化）：建议后续在三个泛型入口加 `!is_tag<T>` 约束或补 tag 重载；本轮不改（新增约束/重载涉及扩展 API 与契约同步，非 P0） |
| P1-3 | 右值 move-only 异常与 `throw_with_nested` | std C++14 `_Nested_exception(_Except&&)` 支持把 move-only 右值搬入 nested 包装；cxx14 的 `throw_with_nested(const _Tp&)` 需拷贝构造，且 C++98 throw 表达式本身要求可访问拷贝构造 → move-only 异常在 C++98 档不可抛出/嵌套 | B（契约 #15「形参写死 const _Tp&」已登记 C++98 语言边界；C++98 无移动构造，不可修） |

## 6. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/error \
      -B /home/wpx/桌面/tmp/cxx14-112-build/error-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-112-build/error-tt -j4 \
      --target <error 全部 unit/integration/regression 目标 + 新增 value_category_test>
ctest -R "error" --output-on-failure
```

结果：**ctest -R error 13 项全通过**（unit 9 + integration 3 + regression 1；含新增 `value_category_test` 1 TU / 7 TEST）。新测试跨档自检（`-fsyntax-only -Wall -Wextra -Werror`）：g++ `-std=c++98/14`、clang++ `-std=c++98/14` 0 告警。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module error` / `fake_green_guard`（268/268 源对账）全部 PASS；负向用例 **16/16 PASS**。

## 7. 未纳入本轮

- P1-2 的 tag 硬化（constraint/tag 重载）与 P1-1 的 `std::move` 使用面说明：涉及扩展 API 与 `docs/test-contract/error.md` 同步，契约文档不在本任务写作用域。
- 右值 move-only 嵌套异常（P1-3）：C++98 语言不可表达（throw 需可访问拷贝构造），不伪造。
- `throw_with_nested` 数组实参 `const T*` 衰变（契约 #15 已登记窄 B 边界）未改动。
