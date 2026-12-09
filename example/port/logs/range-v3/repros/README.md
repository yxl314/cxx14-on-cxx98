# range-v3 移植发现的最小复现（g++ 15.2 / -std=c++14）

编译/运行：`bash run.sh`（可 `CXX14_INCLUDE=<repo>/include` 覆盖本库头路径）。
结果见 `results.txt`：`PASS` = 编译+运行成功；`COMPILE-FAIL` = 现场（预期/观察到的差异）。

| 文件 | 类别 | 现状 | 内容 |
|---|---|---|---|
| `r01_is_nothrow_destructible.cpp` | **A（已修** cadd60b） | PASS | 非平凡但 noexcept 的析构被 cxx14 判 false；改用析构表达式 SFINAE 探针后与 std 一致 |
| `r02_rvalue_ref_traits.cpp` | **A（已修** cadd60b） | PASS（MISMATCH 0 条） | `remove_reference/decay/is_reference/is_rvalue_reference/is_function/add_*` 对 `T&&` 补齐后与 std 一致 |
| `r03_declval_noexcept.cpp` | A（**已修** e2b5b94） | PASS | `cxx14::declval` 补 noexcept 后与 std 一致 |
| `r04_is_integral_char_types.cpp` | A（**已修** 5a3d849） | PASS | `char16_t/char32_t` 的 is_integral/is_unsigned |
| `r05_is_nothrow_move_unique_ptr.cpp` | A（**已修** 5a3d849） | PASS | move-only 类型的 is_nothrow_move_* 原先误判 false |
| `r06_integral_constant_constexpr.cpp` | B（C++98 语义边界） | COMPILE-FAIL | `integral_constant` 转换/`operator()` 非 constexpr |
| `r07_tag_dispatch_identity.cpp` | B（类型身份） | COMPILE-FAIL | cxx14 trait 实例不能当宿主 `std::true_type/false_type` tag 用 |
| `r08_is_move_constructible_moveonly.cpp` | B（C++98 近似） | COMPILE-FAIL | move-only 类型 is_move_constructible 判 false |
| `r09_unique_ptr_tag_move.cpp` | B（移动 tag） | COMPILE-FAIL | `cxx14::unique_ptr` 不消费 `std::move` |
| `r10_pair_tuple_identity.cpp` | B/C（类型身份/互操作） | COMPILE-FAIL | cxx14::pair 与 std::pair 两套类型；cxx14::get 不接受 std::pair |
| `r11_alias_template_gap.cpp` | C（缺 API） | COMPILE-FAIL | 无 `cxx14::enable_if_t` 等 alias 模板 |
| `r12_iterator_tag_identity.cpp` | B（类型身份） | PASS（打印两套 tag） | `iterator_traits<T*>` 类别是 cxx14 tag |
| `r13_allocator_interop.cpp` | 正向（已替换） | PASS | `cxx14::allocator` 可作宿主 std 容器分配器 |
| `r14_tuple_interop_gap.cpp` | C（缺互操作） | COMPILE-FAIL | `std::tuple_size<cxx14::pair<...>>` 无偏特化 |

说明：
- “A = 本库真实缺陷/覆盖缺口（行为与 std 不同，会改变消费方语义）”；
  “B = C++98 语言/类型身份边界（设计上不承诺与 std 双向互操作）”；
  “C = 缺 API（alias 模板、互操作偏特化）”。
- A 类全部已修（v8.3.1：`e2b5e94` declval noexcept、`5a3d849` is_nothrow_move/char16、
  `cadd60b` 右值引用 trait 与 is_nothrow_destructible）；r01–r05 现均 PASS。
- B/C 项为 C++98 语言/类型身份/设计边界与缺 API，**不吸收**；逐条筛选理由与
  消费方适配建议见 [`../../reports/triage-v8.3.1.md`](../../reports/triage-v8.3.1.md)。
- `results.txt` 为当前 main 实测输出（`bash run.sh` 可复跑）。
