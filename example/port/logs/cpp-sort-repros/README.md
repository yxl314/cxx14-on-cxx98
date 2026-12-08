# cpp-sort 移植验证：最小复现（本库 cxx14_on_cxx98 接口能力边界）

每个 `rN_*.cpp` 是独立 TU，编译方式：

```bash
g++ -std=c++14 -isystem <repo>/include -fsyntax-only rN_xxx.cpp
```

`*.log` 是对应编译输出（`COMPILE-FAILS` 即预期失败，用于固化边界；`COMPILES` 为证据文件）。

| 文件 | 预期 | 边界 |
|---|---|---|
| r1_move_tag.cpp | 编译失败 | move 返回 tag<T>，非 T&&（C++11 语义边界） |
| r2_forward.cpp | 编译失败 | forward 无引用折叠/完美转发（C++11 语义边界） |
| r3_less_void.cpp | 编译失败 | `cxx14::less<>` 语法不可用（less 无默认模板实参，C++11 特性） |
| r3b_less_sentinel.cpp | 编译失败 | cxx14 透明比较器与 std::less<> 是不同类型，不能作类型哨兵 |
| r4_integral_constant.cpp | 编译失败 | integral_constant 缺 constexpr operator()/转换（C++11 语义边界） |
| r5_begin_member_only.cpp | 编译失败 | begin/end 依赖嵌套 iterator/const_iterator typedef（覆盖缺口） |
| r6_iterator_category.cpp | 编译通过（证据） | cxx14 tag 与 std tag 两套类型 |
| r6b_tag_dispatch.cpp | 编译失败 | 宿主 std tag 分派的代码遇到 cxx14 tag 失配 |
| r7_alias_template.cpp | 编译失败 | 无 alias template（`*_t`/`*_v`，C++98 语法约束） |
| r8_pair_get.cpp | 编译失败 | cxx14::get 不接受 std::pair（pair/tuple 必须成对替换） |
| r9_unique_ptr.cpp | 编译失败 | cxx14::unique_ptr 的移动入口是 tag 载体，std::move 不消费 |
| r10_swap_scalar.cpp | 编译失败 | cxx14::swap 泛型重载只覆盖类类型 |
| r11_make_unique_carrier.cpp | 编译通过（证据） | make_unique 返回 rvalue<T> 载体而非 unique_ptr<T> |
| r12_exchange.cpp | 编译失败 | cxx14::exchange 返回按值需可拷贝 T（std 只要求可移动） |
| r13_is_integral_char_types.cpp | 编译失败 | is_integral 不覆盖 char16_t/char32_t（实测 std=1/cxx14=0） |
| r14_reverse_iterator_type.cpp | 编译通过（证据） | cxx14::reverse_iterator 与 std::reverse_iterator 是两套类型 |
| comparator-sentinel.log | 证据日志 | 把 counting_sorter 的 std::greater<> 换成 cxx14::greater<void> 后，宿主 std::greater<> 调用失配 |
| begin-end-span.log | 证据日志 | 把 std::begin/end 换成 cxx14 后，tests 的 span（只有 begin()/end() 成员）编译失败 |
| is_integral_probe.txt | 证据输出 | char16_t/char32_t 的 std vs cxx14 判定差异实测结果 |

编译命令中的 `<repo>` 指本库根（cxx14-on-cxx98，pin 提交 c7982dc）。
