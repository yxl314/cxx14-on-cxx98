# 函数对象模块（W1·functional）C++98 对齐说明

本文件记录 `src/include/cxx14/functional/` 对 GCC 6.4 libstdc++ `<functional>` 与
`<bits/stl_function.h>`（C++14 分支）的逐段改造、接口矩阵、C++98 词汇替换、
刻意跳过项、与 `smart_ptr` 兼容层 / 容器支撑层的合并计划，以及 el6 双编译器
验证数据。

基线：`feat/stl-concurrency`（honor 仓库）。本模块工作分支：`feat/stl-functional`。
改造原则：**保留 GCC 类名/成员名/类型擦除结构/注释文字**，只做 C++98 词汇替换
（变参→0~8 元定长、转发/移动→`cxx14::tag/rvalue/fwd`、`decltype/result_of`→
TR1 弱结果类型、`std::tuple`→定长存储、`noexcept/constexpr/=delete` 删除）。

---

## 1. 文件划分与来源行号

| 目标文件 | GCC 来源 | 说明 |
|---|---|---|
| `functional/function_objects.hpp` | `bits/stl_function.h` 全文件（1130 行，C++14 分支） | 与容器支撑层 `detail/container/functional.hpp` 合并：普通函数对象由容器层提供（同一份 GCC 源改造），本文件补充 C++14 透明形态与顶层 `less` |
| `functional/result_of.hpp` | `<functional>` 第 64-186 行 `__result_of` / `__weak_result_type` | C++98 无 `decltype`：用 TR1 口径 `_Weak_result_type` + 0~8 元函数/成员函数指针特化 |
| `functional/invoke.hpp` | `<functional>` 第 187-265 行 `__inv_unwrap` / `__invoke_impl` / `__invoke` | C++14 分支不编译公开 `invoke`（`#if __cplusplus > 201402L`）；本移植按任务要求把内部 `__invoke` 提升为公开 `cxx14::invoke` |
| `functional/reference_wrapper.hpp` | `<functional>` 第 270-500 行 `_Reference_wrapper_base` / `reference_wrapper` / `ref` / `cref` | 弱结果类型传播；`operator()` 0~8 元 |
| `functional/mem_fn.hpp` | `<functional>` 第 502-676 行 `_Mem_fn_traits` / `_Mem_fn_base` / `_Mem_fn` / `mem_fn` | 成员函数 0~8 元 × 4 cv × 变参标记；成员对象指针返回引用 |
| `functional/bind.hpp` | `<functional>` 第 679-1420 行 `_Placeholder` / `placeholders` / `is_placeholder` / `is_bind_expression` / `_Mu` / `_Maybe_wrap_member_pointer` / `_Bind` / `_Bind_result` / `bind` | 0~8 元定长；`_Bind` 序号/成员名保留；嵌套 bind 以全部调用实参调用内层 |
| `functional/function.hpp` | `<functional>` 第 1427-2239 行 `bad_function_call` / `_Nocopy_types` / `_Any_data` / `_Manager_operation` / `_Function_base` / `_Function_handler` / `function` / 比较与 swap | 类型擦除结构（`_M_manager`/`_M_invoker`/`_Any_data`/`_Function_base`）保留；0~8 元签名特化 |
| `functional/detail/arity_macros.hpp` | 新增（非 GCC 源） | 0~8 元形参/实参名宏，仅实现细节 |
| `functional/functional.hpp` | 聚合头 | 只做 include，不计入保留率 |

---

## 2. 保留 / 改写 / 跳过矩阵

### 2.1 逐段保留（类名、成员名、注释、分派语义）

- `unary_function` / `binary_function`（C++14 分支仍保留，C++17 才移除）——
  由容器支撑层 `detail/container/functional.hpp` 提供，函数对象继承关系逐字保留。
- 普通函数对象：`plus, minus, multiplies, divides, modulus, negate, less,
  greater, equal_to, not_equal_to, greater_equal, less_equal, logical_and,
  logical_or, logical_not, bit_and, bit_or, bit_xor, identity`。
- `reference_wrapper` 的 `_M_data`、`get`、`operator _Tp&`、`ref`/`cref`
  及 `ref(reference_wrapper)`/`cref(reference_wrapper)` 重载。
- `mem_fn` 的 `_Mem_fn_traits` / `_Mem_fn_base` / `_Mem_fn` 三层结构、
  `__maybe_type` 的等价（C++98 无 legacy 基类需求，见 §3.2）。
- `bind` 的 `_Placeholder<_Num>`、`placeholders::_1.._29`、`is_placeholder`、
  `is_bind_expression`、`_Mu` 分派规则 [func.bind.bind]/10、`_Bind` 的
  `_M_f` / `_M_bound_args` 语义、`_Bind_result`、`_Maybe_wrap_member_pointer`。
- `function` 的 `_Function_base::_Base_manager` / `_Ref_manager`、
  `_Any_data` 存取、`_Manager_operation` 四操作、`_M_manager` / `_M_invoker`、
  `bad_function_call::what()`、`target`/`target_type`、空调用抛异常。
- 保留 GCC 原文版权头与中文/英文注释（见各文件头部）。

### 2.2 词汇改写（语言设施替换，非简化设计）

| GCC 6.4 C++14 | 本移植 C++98 | 位置 |
|---|---|---|
| `_ArgTypes...` 变参模板 | 0~8 元定长特化/重载（`MAX=8`） | 全部 |
| `tuple<_Bound_args...>` 存储 | `_B0.._B(N-1)` 直接成员（`_Bind` 每元一个偏特化） | `bind.hpp` |
| `_Args&&...` 转发引用 | 可调用对象 `_Fn&` / `const _Fn&`；实参 `_A&` 左值引用；move 用 `tag<T>/rvalue<T>` | `invoke.hpp` / `function.hpp` |
| `decltype(...)` / `result_of` | `_Weak_result_type` + `_Has_result_type` SFINAE + 函数/成员指针 0~8 元特化；无 `result_type` 时 `_Weak_result_type_or_void` 退化为 `void` | `result_of.hpp` |
| `_Index_tuple` 展开 | 生成器按 0~8 元逐元展开 `operator()` | `bind.hpp` |
| `std::forward` / `std::move` | `cxx14::fwd` / `cxx14::move`（`tag<T>` 重载） | `bind.hpp` / `function.hpp` |
| `noexcept` / `constexpr` / `= delete` | 删除；`function(function&&)` 用 `tag<function>`；删除的 `reference_wrapper(_Tp&&)` 不实现 | 全部 |
| `__is_location_invariant`（`is_trivially_copyable`） | 恒 `false_type`：统一堆存储（`_Any_data`/`_Base_manager`/`_M_manager` 结构保留，仅小对象优化关闭） | `function.hpp` |
| `std::nullptr_t` 构造/赋值 | 不实现（C++98 用 `!f` / `target_type()==typeid(void)` 判空） | `function.hpp` |
| C++11 `reference_wrapper(_Tp&&) = delete` | 不声明（C++98 无右值引用，`ref(rvalue)` 因 `_Tp&` 不能绑定而编译失败，等价效果） | `reference_wrapper.hpp` |
| `operator bool` 的 explicit | 非 explicit（C++98 无 explicit 转换运算符）；`if (f)` 语义正确 | `function.hpp` |

### 2.3 刻意跳过（C++17 已移除 / C++98 不可模拟）

| 项 | 原因 |
|---|---|
| `bind1st` / `bind2nd` / `binder1st` / `binder2nd` / `not1` / `not2` / `ptr_fun` / `pointer_to_unary_function` / `pointer_to_binary_function` / `mem_fun*` / `mem_fun_ref*` | C++17 移除（任务口径：C++17 移除项不做）；C++14 分支虽仍保留，但仅作废弃接口 |
| 算术/位运算透明特化（`plus<void>` 等） | 返回类型需 `decltype(__x + __y)`，C++98 无法推导异构运算类型；比较/逻辑透明形态保留（返回 `bool`，满足关联容器异构查找） |
| `_Reference_wrapper_base` 的嵌套 `argument_type` 探测 | GCC 用表达式 SFINAE 推导嵌套 typedef；C++98 无该能力，仅保留弱 `result_type` 传播（文档化边界） |
| `_Mem_fn_traits_base<_Res,_Class,_ArgTypes...>` 的变参形参表 | 改为 `<_Res,_Class,_Arity,_Vararg>` 四参；`result_type/arity/vararg` 语义等价，`__maybe_type`（unary/binary_function 继承）无 C++98 消费者，省略 |
| `__is_location_invariant` 用户特化 | 本库为内部实现；`is_trivially_copyable` 在 C++98 不存在，统一堆存储 |
| RTTI 关闭配置下的 `target/target_type` | 本移植要求 RTTI 可用（GCC 默认）；`-fno-rtti` 不支持 |

---

## 3. 接口矩阵（对照 GCC 6.4 C++14 公开面）

### 3.1 函数对象（`bits/stl_function.h`）

| 名字 | 状态 | 备注 |
|---|---|---|
| `unary_function` / `binary_function` | 保留 | 由容器支撑层提供；C++14 分支保留，C++17 移除项未单独实现 |
| 算术/比较/逻辑/位运算 19 个 | 保留 | 全部 `operator()` 逐字 |
| `less<void>` / `greater<void>` 等比较透明 | 保留（bool 返回） | `is_transparent` 标记保留 |
| `logical_and<void>` / `logical_or<void>` / `logical_not<void>` | 保留（bool 返回） | 同上 |
| `plus<void>` 等算术/位运算透明 | 跳过 | §2.3 |

### 3.2 适配器

| 名字 | 状态 | 备注 |
|---|---|---|
| `reference_wrapper<T>` / `ref` / `cref` | 保留 | `operator()` 0~8 元；构造支持 `_Tp&` 与内部路径的 `const _Tp&`（const_cast，保持 smart_ptr 引用删除器语义） |
| `mem_fn` / `_Mem_fn` | 保留 | 成员函数 0~8 元 ×4 cv；成员对象指针 3 种对象形态；`>4` 元解析为文档化边界（traits 只特化到 4 元） |
| `bind` / `_Bind` / `_Bind_result` | 保留 | 0~8 元；占位符 `_1.._29`；嵌套 bind；占位符越界/实参不足为编译错误 |
| `is_placeholder` / `is_bind_expression` | 保留 | 占位符/`_Bind`/`_Bind_result` 的 cv 特化 |
| `placeholders::_1.._29` | 保留 | 头文件内 `const` 对象（内部链接）；GCC 原文为 `extern const` + libstdc++ .cc 定义 |
| `invoke` / `__invoke` | 公开 `invoke`（C++14 分支内部 `__invoke`） | C++14 分支无公开 `invoke`；本移植按任务要求提升为公开 API |
| `result_of` 弱结果类型 | 保留（TR1 形态） | 0~8 元函数/成员函数指针特化；无 `result_type` 函数对象按 `void` 处理（文档化） |
| `function<R(A...)>` | 保留 | 0~8 元签名特化；空调用抛 `bad_function_call`；`target/target_type`；拷贝/`tag` 移动/赋值/swap/比较 |
| `bad_function_call` | 保留 | 继承 `std::exception`，`what()` 返回 `"bad_function_call"` |
| `function` 的 `nullptr` 构造/比较 | 跳过 | C++98 无 `nullptr_t`；`!f` 等价判空 |

---

## 4. 与 `smart_ptr` 兼容层（`detail/ext_shim.hpp`）的合并计划

现状（本提交）：**ext_shim.hpp 保持基线原状**（内含最小 `reference_wrapper` 与
`cxx14::less`），函数对象模块独立包含时提供完整 `reference_wrapper` / `less`。
原因：g++ 4.4（el6 门禁）在 ext_shim 展开点之前包含函数对象头时，会因
`namespace` 从属名字规则使 smart_ptr 源文件对 `cxx14::less` 的显式特化失去主
模板可见性（`expected template-name before '<'`）。为不阻塞本任务、不引入
smart_ptr 回归，合并动作留给伞头集成（lead）执行。

合并步骤（已用局部试验验证方向，待伞头集成时执行）：

1. `detail/ext_shim.hpp`：
   - 删除 `template<typename _Tp> struct less;` 前置声明与文件后部的
     `struct less { ... }` 定义；
   - 删除最小 `reference_wrapper` 类（第 599-637 行附近）；
   - 删除 `#if __cplusplus >= 201103L ... binary_function` 兼容块
     （新模块提供 `binary_function`）。
2. 在 `src/include/cxx14/cxx14.hpp` 中把 `#include <cxx14/functional/functional.hpp>`
   放在 `#include <cxx14/smart_ptr/smart_ptr.hpp>` **之前**（与容器模块顺序一致），
   确保 smart_ptr 源文件看到 `cxx14::less` 主模板与 `cxx14::reference_wrapper`。
3. 重新编译 smart_ptr 全量测试（54 个现有测试，含
   `shared_ptr_bug_ref_deleter_test`）验证零回归；本任务已在 el6 上以
   baseline ext_shim + 新功能模块分别验证：smart_ptr 基线 `libs.cpp` 零告警
   通过，功能模块自测通过。
4. 删除 `docs/容器基础设施.md` §6 中“顶层 less 被 ext_shim 占用”的说明，
   改指向本文件 §4。

若集成时仍需直接包含 smart_ptr 头（不经伞头），建议在 `ext_shim.hpp` 尾部
（`namespace cxx14` 关闭后）包含功能对象头，并同步把 `less` 定义迁走；本任务
实测该位置在 g++ 4.4 下仍会破坏特化可见性，因此推荐步骤 2 的伞头顺序而非
ext_shim 内部包含。

---

## 5. 变参/移动/定长边界

- **元数上限**：全部 0~8 元（`MAX=8`）。超过 8 元的 `bind`/`function`/`mem_fn`
  为编译错误（负向测试 `neg_functional_bind_nine_args.cpp` 等）。
- **实参值类别**：C++98 无转发引用，`invoke` / `refwrap::operator()` /
  `mem_fn::operator()` 的实参为左值引用；右值实参需先落地为具名变量。
  这是与 GCC C++14 的公开可观察差异，已在报告与测试中注明。
- **移动**：`function(function&&)` 由 `tag<function>` 重载实现（接管
  `_M_functor/_M_manager/_M_invoker`，源置空）；`bind`/容器元素无元素级移动，
  以拷贝替代（C++98 语义，与其它模块一致）。
- **结果类型**：`bind`/`refwrap`/`invoke` 依赖 `_Weak_result_type`：函数对象应
  提供 `result_type`；函数/成员函数指针由类型本身推导；无 `result_type` 的
  函数对象按 `void` 处理（`function` 内部仍可正常存储/调用，因为其
  `_Function_handler` 用签名 `R` 而非弱结果类型）。

---

## 6. 测试

- 自测：`src/tests/functional_test.cpp`（纯 C++98，CHECK 宏）覆盖 §3 接口矩阵，
  含 0/8 元档位、透明比较、`function` 生命周期计数与空调用异常。
- 负向：`src/tests/negative/neg_functional_*.cpp` 4 个（9 元 bind、function
  签名不符、占位符实参缺失、const 对象绑定非 const 成员函数）。
- 差分（手动，C++14）：`src/tests/diff/functional_cxx14_diff.cpp` 对照
  `std::function` / `std::bind` / `std::mem_fn` / `std::ref` 的可观察行为。
- 验证命令（el6）：
  - `g++ -std=c++98 -Wall -Wextra -pedantic -Werror -I src/include src/tests/functional_test.cpp`
  - `/usr/local/bin/g++-9 -std=c++98 ...`（同一源码）
  - `valgrind --error-exitcode=9 --leak-check=full` 自测 TU
  - `src/tools/run_negative_tests.py` / `src/tools/el6_ci.py`

---

## 7. el6 验证数据（待 CI 完成后回填）

（本节由任务执行时填入：双编译器、零告警、测试/负向/布局/保真度门禁、valgrind、
smart_ptr 非回归结果。）

