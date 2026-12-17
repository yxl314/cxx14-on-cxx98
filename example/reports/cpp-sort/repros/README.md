# cpp-sort 移植：cxx14 缺陷/缺口最小复现（1.1.0 快照）

- **适用版本**：`cxx14_on_cxx98` **1.1.0**
- **快照日期**：**2026-12-17**
- **项目**：cpp-sort 1.17.3（上游 pin `54a0587bb87d5345a94b207479ee8e5e026d9966`）
- **结果**：16 个最小复现 **7 PASS / 9 FAIL**（g++ 15.2 与 clang++ 22.1 双跑一致）

编译方式（每个文件独立）：

```bash
g++ -std=c++14 -I<repo>/include -fsyntax-only rXX_*.cpp
# 本次实测命令示例：
# g++ -std=c++14 -I/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include -fsyntax-only <file>
```

分类：
- **A**：本库真实缺陷（行为与 std 不一致，C++14 消费方会实际踩到）。
- **B**：C++11/14 语言模型边界（C++98 实现无法等价表达）。
- **C**：本库不提供的 API/语言设施。

**状态口径**：`PASS`/`FAIL` = `-fsyntax-only` 退出码；**「已修复」项 PASS 表示缺陷消失**；`r03` 的 FAIL 是 **A5 已修复的证据**（原 false-positive 断言前提消失，复现文件按原意编译失败）；`r14`/`r16` 的 PASS 为**说明性**（分别证明 `iterator_traits` 仍返回宿主 tag、字符串路径保留宿主）。

| 文件 | 分类 | 说明 | 当前状态 |
|---|---|---|---|
| r01_remove_reference_rvalue.cpp | A | `remove_reference<int&&>` 不剥右值引用；`is_reference`/`decay`/`add_rvalue_reference` 同源 | **PASS（已修复）** |
| r02_is_integral_char16_32.cpp | A | `is_integral<char16_t/char32_t>` 为 false（cpp-sort `is_ska_sortable` 实测踩到） | **PASS（已修复）** |
| r03_mem_fn_not_sfinae.cpp | A | `cxx14::mem_fn` 非 SFINAE 友好，污染 detection idiom（cpp-sort 用宿主 `std::mem_fn`） | **FAIL（A5 已修复：false-positive 前提消失，属预期）** |
| r04_iter_swap_tag_semantics.cpp | B | `cxx14::iter_swap` 走 tag 移动模型，代理迭代器（association）语义与 `std::iter_swap` 不同 | **FAIL（B6 边界仍存在；公开归一入口已提供）** |
| r05_move_tag_cannot_forward.cpp | B | `cxx14::move` 返回 tag，无法穿 C++14 完美转发链（本项目用语言级 cast 取代） | **FAIL（B1 仍存在）** |
| r06_tuple_not_variadic.cpp | B | `cxx14::tuple` 是 8 参定长 + null_type 填充，无法表达 `tuple<T&&...>`/`forward_as_tuple` | **FAIL（B4 仍存在）** |
| r07_begin_requires_typedefs.cpp | B | `cxx14::begin/end` 要求嵌套 `iterator`/`const_iterator` typedef | **PASS（已修复：B9 成员兜底）** |
| r08_algorithm_requires_tag_assign.cpp | B | cxx14 算法内部按 tag 赋值元素；宿主类型（`std::string`）无 tag 入口 | **FAIL（B2 仍存在）** |
| r09_make_unique_returns_carrier.cpp | C | `cxx14::make_unique` 返回 `rvalue<unique_ptr<T>>` 工厂载体，不是 `unique_ptr<T>` | **FAIL（C1 仍存在）** |
| r10_swap_scalar.cpp | C | `cxx14::swap` 泛型重载仅类类型；标量/指针需宿主 `std::swap` | **FAIL（C1 仍存在）** |
| r11_emplace_takes_const_refs.cpp | B | `cxx14` 容器 emplace 为 0~8 元 const& 定长重载，不能转发非 const 引用 | **PASS（已修复：B8 核心；残余 ≤8 元上限）** |
| r12_initializer_list_absent.cpp | C | cxx14 容器无 `initializer_list` 构造（C++11 语言类型，库不提供） | **FAIL（C2 仍存在）** |
| r13_integral_constant_not_constexpr.cpp | C | `integral_constant::operator()` 非 constexpr，常量表达式语境不可用 | **PASS（已修复：B5/C3）** |
| r14_iterator_tag_two_sets.cpp | B | cxx14 迭代器 tag 与宿主 std tag 是两套类型（本项目在 cpp-sort 侧做单向归一） | **PASS（说明性；B10① 仍为边界）** |
| r15_chrono_not_literal.cpp | B | `cxx14::chrono::duration` 非字面类型/不与 `std::chrono` 互通（度量测试保留宿主 chrono） | **FAIL（B10② 仍存在）** |
| r16_string_not_covered.cpp | C | 本库不提供 `std::string/basic_string`（cpp-sort 的字符串路径保留宿主） | **PASS（说明性；C5）** |

> **统计**：**7 PASS / 9 FAIL**；PASS 含「已修复证据」（r01/r02/r07/r11/r13）与「说明性」（r14/r16），FAIL 含「边界仍存在」（r04–r06/r08–r10/r12/r15）与「已修复后复现前提消失」（r03）。详见 `../PORTING.md` §6。
