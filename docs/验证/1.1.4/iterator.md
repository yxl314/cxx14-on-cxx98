# 1.1.4 iterator：explicit / safe-bool / 隐式转换 / move-only 审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（explicit / safe-bool / 隐式转换 / move-only） |
| 模块 | iterator（单公开头 `include/cxx14/iterator/iterator.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/iter-memory` / `ver114/iter-memory`（基于 1.1.3 `4a0f6002`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/stl_iterator.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`、`bits/range_access.h`、`bits/stl_iterator_base_types.h` |
| 审计维度 | explicit 构造与复制列表初始化、safe-bool（隐式 bool/int/指针转换缺失）、隐式转换（跨 const 适配器转换/赋值、实参/赋值/算术/比较/差值转换、流迭代器与比较）、move-only（适配器可拷贝性、move-only 元素经 tag 载体的解引用/插入路径、move-only 底层迭代器、tag 载体 safe-bool 边界） |
| 结论 | **P0 = 0**：explicit 构造/非 explicit 构造、隐式转换、safe-bool、move-only 可用性与 GCC 6.4 逐项一致；多编译器（g++-4.4/4.8/5/7/9/15 + clang++-17/22）C++98 档 90 用例 0 非预期偏离；C++14 档花括号/`nullptr` 32 用例 0 偏离。P1/B = 4 类（6 行，tag 载体边界：move_iterator reference 及 copy-init/宿主类型后果、插入器右值 move-only/宿主容器、tag 无 bool 转发、move-only 底层迭代器与 GCC 6.4 同限）；P2 = 3（测试缺口→本轮补；现代 libstdc++ 比较重载与参考 6.4 差异说明；契约 #22 文字待同步） |
| 测试 | 新增 `tests/unit/iterator/conversion_safety_test.cpp`（7 TEST，纯 C++98，GLOB 自动注册；g++-4.4/4.8/5/7/9/15 + clang-22 语法通过） |
| 源码改动 | **无**（`include/cxx14/iterator/iterator.hpp` 未改；未发现 explicit/隐式转换/safe-bool/move-only P0） |
| 结果 | iterator 单元 14/14 PASS（新增 TU 7/7）；全量 ctest **308/308 PASS**；iterator 负向 7/7 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法的 explicit/safe-bool/隐式转换/move-only 用法在 cxx14 被拒绝，或 C++14 禁止的隐式转换/可拷贝性在 cxx14 被接受；trait 与声明矛盾。具体判据：
    - explicit 构造可被隐式转换（或非 explicit 构造不可隐式转换）；
    - 迭代器/适配器出现 `operator bool`/`operator int`/指针等不安全隐式转换，或 `if (it)`/`bool b = it` 被接受；
    - C++14 合法的跨类型/实参/赋值/算术隐式转换被拒；
    - 适配器被错误改成 move-only，或 move-only 元素/迭代器在 C++14 可用的路径在 cxx14 不可用（且非已登记 tag 载体）。
  - **P1**：已登记的 C++98 载体边界（`tag<T>` 替代 `T&&`、`cxx14::move` 显式标记、C++98 copy-init 需可访问拷贝构造等）与其可观察后果。
  - **P2**：文档化边界、测试/契约缺口、参考实现与宿主新版本实现差异说明。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = 无此维度（如迭代器 safe-bool 类型）。
- **对照方式（四轨）**
  1. **转换 trait 对拍（C++14 模式）**：`is_convertible`/`is_constructible` 43 项（显式/非显式构造、跨 const 转换、safe-bool/整型转换、move-only 底层迭代器移动/拷贝），std GCC 6.4 vs cxx14：**0 偏离**；
  2. **C++98 目标档编译矩阵**：90 个用例 × 7 个 C++98 编译器（g++-4.4、g++-4.8、g++-5、g++-7、g++-9、g++-15、clang++-22）+ cxx14 模式（g++-15 -std=c++14）；std 侧为 g++-15 + vendored GCC 6.4（C++14）作 oracle；
  3. **C++14 语法矩阵**：花括号初始化/`nullptr`/explicit 列表初始化 32 用例 ×（g++-15、clang++-17、clang++-22）vs GCC 6.4 oracle；
  4. **C++98 运行期压测**：新增测试 TU 7 TEST（拷贝/搬空/隐式写入/混合比较/代理写穿透/move-only 元素插入）。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/it114/matrix/matrix_final.txt`：C++98 矩阵 90 用例（9 个文档化 B 用例 + 81 个 parity）；
  - `/tmp/it114/matrix14/matrix14.txt`：C++14 花括号/`nullptr` 矩阵 32 用例；
  - `/tmp/it114/conv.cpp`：转换/显式/safe-bool/move-only trait 对拍 43 项；
  - `/tmp/it114/traits98.cpp`：cxx14 目标档转换 trait 值。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | explicit 构造、非 explicit 流迭代器构造、跨 const 适配器转换、实参/算术/比较隐式转换、safe-bool 缺失、适配器可拷贝性、move-only 元素 tag 路径全部与 GCC 6.4 一致；C++14 禁止的隐式（如 `rev<int*> r = a;`、`if (r)`、`bool b = it`、`insert_iterator` 单参、`reverse_iterator` 两参）全部同档拒绝。多编译器 0 非预期偏离 |
| P1/B | 4 类 | ① `move_iterator::reference` 载体（类→`tag<T>`、标量→`T`、cv 类→cv 引用、代理→代理；1.1.1/1.1.2 已登记）：move-only 元素 `T x = *mi` 拷贝初始化在 C++98 需可访问拷贝构造 → 拒绝（直接初始化 `T x(*mi)` 可用）；宿主 C++14 类型（`std::string`/`std::unique_ptr`）非 tag-aware → 解引用不可直接消费；② 插入器 `operator=` 的 tag 载体：move-only 临时量 `*in = T()` 拒绝（需左值 + `cxx14::move`/rvalue 载体）；宿主 std 容器不接受 tag；③ `tag`/`rvalue` 无 bool 转发：`if (cxx14::move(smart))`、`if (*move_iterator<smart*>)` 拒绝（std 接受），`reverse_iterator` 解引用返回引用故 `if (*r)` 可用；④ move-only 底层迭代器：GCC 6.4 与 cxx14 同限（构造按值拷贝、工厂拒绝；C++14 迭代器要求 CopyConstructible），无偏离 |
| P2 | 3 | ① 1.1.4 专项测试缺口 → **本轮补** `conversion_safety_test.cpp`（7 TEST）；② 现代 libstdc++（GCC 15）把 `istream_iterator`/`istreambuf_iterator` 比较改为隐藏友元，允许 `it == stream`（GCC 6.4 模板重载拒绝；cxx14 与参考 6.4 一致，标准文本亦为函数模板）；③ 契约 #22 仍写 1.1.0 的 `tag<Counted>` 旧边界（1.1.1 已修为 `const T&`），写范围外，记录待同步 |
| N/A | 2 | 迭代器/适配器无 `operator bool`（safe-bool 不适用；按「不得有隐式 bool」审计）；`= delete` 特殊成员不属本轮（1.1.3 已审，适配器全可拷贝） |

## 3. explicit 构造矩阵

### 3.1 C++98 目标档（7 编译器 + cxx14m，与 GCC 6.4 oracle 逐项一致）

| # | 用例 | C++14（GCC 6.4） | cxx14（全部编译器） | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `reverse_iterator<int*> r(a)` / `r = a` | 直接构造接受；拷贝初始化**拒绝** | 一致 | A | `neg_rev_copy_init`/`pos_rev_direct`；`is_convertible`/`is_constructible` |
| 2 | `move_iterator<int*> m(a)` / `m = a` | 直接接受；拷贝初始化拒绝 | 一致 | A | `neg_move_copy_init`/`pos_move_direct` |
| 3 | `back_insert_iterator<Vec> b(v)` / `b = v` | 直接接受；拷贝初始化拒绝（explicit） | 一致 | A | `neg_back_copy_init`/`pos_back_direct` |
| 4 | `front_insert_iterator<List> f(l)` / `f = l` | 直接接受；拷贝初始化拒绝 | 一致 | A | `neg_front_copy_init`/`pos_front_direct` |
| 5 | `insert_iterator<Vec>`（2 参） | 直接接受；单参 `= v` 拒绝 | 一致 | A | `neg_insert_copy_init`/`pos_insert_direct`/`neg_insert_1arg`/`neg_insert_3arg` |
| 6 | `insert_iterator` 两参拷贝初始化 `i = {v, v.begin()}`（C++14） | 接受（非 explicit） | 接受 | A | `matrix14`: `insert_copy_list`/`insert_direct_list` |
| 7 | back/front 花括号 direct-list（C++14） | 接受；copy-list `= {v}` 拒绝 | 一致 | A | `matrix14`: `back_direct_list`/`front_direct_list`/`back_copy_list`/`front_copy_list` |
| 8 | reverse/move 花括号 direct-list / copy-list / `nullptr`（C++14） | direct-list 接受；copy-list 与 `= nullptr` 拒绝 | 一致 | A | `matrix14`: 8 用例全同 |
| 9 | 流迭代器（4 类）非 explicit：`= in`/`= out`/`= in.rdbuf()`/`= 0` | 全部接受 | 一致（含 `istreambuf/ostreambuf = 0` 经 `streambuf*`） | A | `pos_istream_copy_init` 等 6 项；`matrix14` 5 项 |
| 10 | 流迭代器拒绝非法实参：`istream_iterator = 0`、`= int变量`、`istreambuf = int变量`、`ostream = nullptr` | 全部拒绝 | 一致 | A | `neg_istream_zero`/`neg_istream_intvar`/`neg_istreambuf_intvar`/`matrix14` |
| 11 | 多余实参：`reverse_iterator(a,1)`、`move_iterator(a,1)`、`istream_iterator(in,1)`、`ostream_iterator(out,",",1)`、`istreambuf_iterator(sb,1)` | 全部拒绝（无默认实参越权） | 一致 | A | `neg_rev_2arg`/`neg_move_2arg`/`neg_istream_2arg`/`neg_ostream_3arg`/`neg_istreambuf_2arg` |
| 12 | 宿主 std 流/容器实参：`istringstream`→`istream&`、`list`/`vector` 容器 | 接受（派生/标准转换） | 一致 | A | 矩阵 `pos_istream_copy_init` 等 |

### 3.2 转换 trait 对拍（C++14 模式，43 项，0 偏离）

- 显式：`is_convertible<int*, reverse_iterator<int*>>=false`、`is_constructible=true`；`is_convertible<int*, move_iterator<int*>>=false`；back/front/insert 容器/两参构造同理；
- 非显式：`is_convertible<istream&, istream_iterator<int>>=true`、`<ostream&, ostream_iterator<int>>=true`、`<istream&, istreambuf_iterator<char>>=true`、`<streambuf*, istreambuf_iterator<char>>=true`、`<ostream&, ostreambuf_iterator<char>>=true`、`<streambuf*, ostreambuf_iterator<char>>=true`；
- 跨 const：`is_convertible<reverse_iterator<int*>, reverse_iterator<const int*>>=true`、move 同理；
- 反方向（`const`→非 const）std 与 cxx14 的 `is_convertible` 均为真（模板构造声明不受约束），实际构造均因 `current` 不可转换而编译失败——行为一致（见 §4 #9）。

## 4. 隐式转换矩阵

| # | 用例 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | 跨 const 转换构造/赋值：`rev<const int*> c = rev<int*>(…)`、`c = rev<int*>(…)`；move 同理 | 接受 | 一致 | A | `ImplicitConversionsInExpressions`；矩阵 `pos_rev_const`/`pos_rev_assign_conv`/`pos_move_*` |
| 2 | 反方向 `rev<int*> c = rev<const int*>(…)` / `move<int*> c = move<const int*>(…)` | 拒绝（body 不可转换） | 一致 | A（否定） | `neg_rev_unconst`/`neg_move_unconst` |
| 3 | 跨指针类型 `rev<long*> c = rev<int*>(…)` | 拒绝 | 一致 | A（否定） | `neg_rev_cross_ptr`/`neg_move_cross_ptr` |
| 4 | 适配器混合比较/差值（`int*` vs `const int*`）：`==`/`!=`/`<`、`r - c`、`m - c` | 接受 | 一致 | A | `ImplicitConversionsInExpressions`；矩阵 5 项 |
| 5 | 算术隐式转换：`r + 2.5`、`2.5 + r`、`r[2.5]`、`m + 2.5`、`2.5 + m`、`m[1.5]` | 接受（double→difference_type） | 一致 | A | 同上；矩阵 `pos_rev_plus_double` 等 5 项 |
| 6 | `next(it, 2.5)` / `advance(it, 1.5)` | 接受（→difference_type） | 一致 | A | 同上；矩阵 `pos_next_double`/`pos_advance_double` |
| 7 | 写入实参转换：`*back_inserter(vector<long>) = 5`；`*insert_iterator(vector<long>) = 6`；`*ostream_iterator<int> = 5.7`；`*ostreambuf_iterator<char> = 65` | 接受 | 一致 | A | `ImplicitConversionsInExpressions`；矩阵 4 项 |
| 8 | 解引用到算术类型：`istream_iterator<int>`→`long`；`istreambuf_iterator<char>`→`int` | 接受 | 一致 | A | 同上；矩阵 2 项 |
| 9 | 比较中隐式转换：`istreambuf_iterator == (streambuf*)0`、`istream_iterator == istringstream`、`istreambuf_iterator == 0` | 全部**拒绝**（GCC 6.4 模板 `operator==` 对第二实参推导失败） | 一致（全部拒绝） | A（参考 6.4） | 矩阵 `pos_istreambuf_eq_nullbuf`/`pos_istream_eq_stream`；`neg_istreambuf_eq_zero` |
| 10 | `rev<int*> r = 1`、`r = nullptr`（C++14）、`istream_iterator = nullptr` | 拒绝 | 一致 | A | 矩阵 `neg_rev_copy_init` 类；`matrix14` |
| 11 | 插入器/适配器 `operator=` 可转换值链式 `*out++ = v`、`*back = 5` | 接受 | 一致 | A | 既有 `stream_iterators_test`/`insert_iterators_test` + 新 TU |
| 12 | 工厂函数：`make_reverse_iterator`/`make_move_iterator`/`back_inserter`/`inserter` 实参推导与拷贝初始化 | 接受（含拷贝初始化 `back_insert_iterator b = back_inserter(v)`） | 一致 | A | 矩阵 `pos_back_inserter_factory_copy_init` |

> **参考实现说明（#9）**：GCC 6.4（本库对照参考）中 `istream_iterator`/`istreambuf_iterator` 的比较是命名空间级函数模板，第二实参 `std::istringstream`/`streambuf*` 无法参与推导 → `it == in` 拒绝；现代 libstdc++（GCC 15，隐藏友元）接受该写法。cxx14 与参考 GCC 6.4 一致（P2 记录，不按现代实现改），且 C++14 标准 [istream.iterator] 的非成员比较亦为函数模板，故 6.4 行为符合标准文本。

## 5. safe-bool 矩阵

| # | 项 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `is_convertible<X, bool>`：reverse/move/back/front/insert/istream/ostream/istreambuf/ostreambuf | 全 `false` | 全 `false` | A | `NoImplicitBoolOrIntegralConversions`；trait 对拍 |
| 2 | `is_convertible<X, int>` / `<X, int*>`：reverse/move/istreambuf | 全 `false` | 全 `false` | A | 同上 |
| 3 | `bool b = it;` / `if (it)` / `!it` / `it ? 1 : 0` / `int i = it` | 全部拒绝 | 一致（全部拒绝） | A（否定） | 矩阵 12 项 `neg_*_to_bool`/`neg_rev_if`/`neg_rev_not`/`neg_rev_ternary`/`neg_rev_to_int` |
| 4 | 显式布尔接口：`istream_iterator::_M_equal`、`istreambuf_iterator::equal`、`ostreambuf_iterator::failed()`、`==`/`!=` | 返回 `bool`，可 `if`/`EXPECT_*` | 一致 | A | `NoImplicitBoolOrIntegralConversions`；1.1.3 `PublicImplementationSurface` |
| 5 | 无 `operator bool` / safe-bool 成员（类型本身） | 无 | 无 | N/A（审计确认） | 源码对照（`iterator.hpp` 无转换运算符） |
| 6 | tag 载体 safe-bool：`is_convertible<tag<int>, bool>`、`<tag<movable>, bool>`、`<movable&, tag<movable>>` | `tag` 为 cxx14 扩展；`std::move` 结果保留 `T&&` 可观察 bool | 全 `false`（tag 无转换、tag 构造 explicit） | B（载体） | 同上；`b_move_object_safebool` 等 |

## 6. move-only 矩阵

### 6.1 适配器可拷贝性（非 move-only）

| # | 类型 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | reverse/move/back/front/insert/stream 迭代器（含 move_iterator 套 move-only 元素） | 全部可拷贝构造/拷贝赋值；无 move-only 适配器 | 一致 | A | `AdaptersCopyableAndNotMoveOnlySealed`；trait 对拍 |
| 2 | 拷贝/赋值运行期语义 | 保留 base/容器/流状态 | 一致 | A | 同上 |

### 6.2 move-only 元素经适配器（tag 载体）

| # | 用例 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 3 | `move_iterator<move_only*>` 直接初始化消费：`move_only x(*mi);` | 接受（`T&&` 移动；源空） | 接受（`tag<T>` 构造；源 -1） | A（B 载体） | `MoveOnlyElementsThroughAdapters`；`pos_mo_moveiter_direct` |
| 4 | `move_iterator<move_only*>` 下标消费：`move_only x(mi[1]);` | 接受 | 一致 | A（B 载体） | `MoveOnlyElementsThroughAdapters`；`pos_mo_moveiter_consume` |
| 5 | `move_only x = *mi;`（拷贝初始化） | 接受（移动构造） | **拒绝**：C++98 经 tag 转换构造出临时量后仍需可访问拷贝构造（move-only 拷贝私有） | B（P1；move 契约 #4 已登记「C++98 copy-init `T d = f()` 不可用」） | `b_mo_moveiter_copy_init`；`b_mo_cxxmove_copy_init` |
| 6 | 插入器 tag 路径：`*back_inserter(cxx 容器) = cxx14::move(x)`、front、insert、及 `copy(make_move_iterator, back_inserter)` 整链 | 接受（`T&&`） | 接受（tag 赋值 → 容器 `push_back/front/insert(tag)`） | A（B 载体） | `MoveOnlyElementsThroughAdapters`；`pos_mo_back_insert`/`pos_mo_insert_insert`/`pos_mo_front_insert`/`pos_mo_copy_chain` |
| 7 | move-only 临时量插入：`*back_inserter(v) = move_only();` | 接受（移动临时量） | **拒绝**：C++98 临时量无法绑定 `T&` 生成 tag；需左值 + `cxx14::move(x)` 或 `rvalue<T>` 载体 | B（P1；契约 #18/#19/#20 B） | `b_mo_back_rvalue_temporary` |
| 8 | 宿主 std 容器 + move-only 元素 tag 插入：`*cxx14::back_inserter(std::vector<move_only>) = cxx14::move(x)` | 接受（`std::vector::push_back(T&&)`） | **拒绝**：宿主 `std::vector` 无 `push_back(tag)`，且 tag→`move_only` 需不可访问拷贝构造 | B（P1；契约 #167 宿主 std 容器不接受 tag） | `b_stdvec_move_only_back_insert`（7 编译器全 REJECT） |
| 9 | 标量/可平凡拷贝元素：`*back_inserter(std::vector<int>) = cxx14::move(x)` | 接受（写 5） | 接受：`cxx14::move(int&)` 返回 `int`（非 tag），走 `push_back(const int&)` | A | `b_stdvec_back_inserter_int`（7 编译器全 ACCEPT，运行期值正确） |
| 10 | 宿主 C++14 类型经 `move_iterator` 消费：`std::string x(*cxx14::make_move_iterator(&s))`、`std::string x = *mi`、`x = *mi` | 接受（`std::string&&`） | **拒绝**：`std::string` 非 tag-aware（无 `string(const tag<string>&)`） | B（P1；契约 #21 B「类→tag<T> 载体」） | `b_string_moveiter_direct`/`b_string_moveiter_copy_init`/`b_string_moveiter_assign` |
| 11 | `reverse_iterator` 解引用 move-only 元素：`reverse_iterator<move_only_vec::iterator> r(v.end());` 遍历/比较 | 接受（`T&`） | 一致（`reference = T&`，不解构为 tag） | A | `pos_mo_reverse_traverse`；`MoveIteratorReferenceMappingAndTagConsumption` |
| 12 | 代理引用：`move_iterator<proxy_iterator>` 原样保留 `proxy_reference`（写穿透） | 接受（非引用分支原样保留） | 一致 | A（B 载体） | `ProxyReferencePreservedUnderMoveIterator`；矩阵 `move_iterator<vector<bool>::iterator>` 4 项 |
| 13 | `reverse_iterator` 拷贝消费 move-only：`move_only x(*r)`（`*r` 为左值） | **拒绝**（拷贝被删） | 拒绝（同 std） | A（否定） | `pos_mo_reverse_copy_deref`（std/cxx 全 REJECT，修正预期后一致） |

### 6.3 move-only 底层迭代器（与 GCC 6.4 同限）

| # | 用例 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 14 | `move_iterator<MoveOnlyIter> m(std::move(src))` / `reverse_iterator<MoveOnlyIter> r(std::move(src))` | 拒绝（构造按值拷贝形参；C++14 迭代器要求 CopyConstructible） | 拒绝（同 std） | A（同限） | 探针 `move_iterator<MoveOnlyIter> from moved iter` 等 |
| 15 | `is_move_constructible<move_iterator<MoveOnlyIter>>` / `is_copy_constructible` | 1 / 0 | 1 / 0 | A | trait 对拍 |
| 16 | 默认构造后移动：`move_iterator<MoveOnlyIter> m2(std::move(m))` / `reverse_iterator` 同 | 接受 / 拒绝（reverse 用户拷贝构造） | 一致 | A | 探针 |
| 17 | `make_move_iterator(std::move(m))` / `make_reverse_iterator(std::move(m))` | 拒绝 | 拒绝 | A | 探针 |

## 7. P0 判定依据

- **explicit 构造**：5 类显式构造（reverse/move/back/front + insert 两参/单参）与 4 类流迭代器非显式构造在 C++98 编译矩阵（7 编译器）、C++14 花括号/`nullptr` 矩阵（3 编译器）、转换 trait 对拍（43 项）中三方一致；无「C++14 禁止却可隐式」或「C++14 合法却不可用」。
- **隐式转换**：跨 const 转换/赋值、实参写入转换、解引用算术转换、偏移/下标/混合比较/差值/`next`/`advance` 转换、工厂函数实参推导全部一致；非法方向/非法实参/多余实参全部同档拒绝。
- **safe-bool**：迭代器/适配器无任何转换运算符，`is_convertible` 至 bool/int/指针全假；`bool b = it`/`if (it)`/`!it` 全拒；布尔语义仅经显式接口表达。
- **move-only**：适配器未被错误密封（全部可拷贝）；move-only 元素在 cxx14 原生容器/智能指针路径（tag 载体）可用（直接初始化/下标/back/front/insert/整链 `copy` 均可运行）；与 C++14 的差异全部落在已登记 tag 载体边界（B：copy-init 需可访问拷贝构造、临时量需显式标记、宿主 std 容器/类型不接受 tag），不存在 cxx14 独有缺陷。
- **结论：P0 = 0，无需修改 `include/cxx14/iterator/**`。**

## 8. P1 / B 登记（本轮未改）

| # | 差异 | C++14 | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | `move_iterator::reference` 载体：类→`tag<T>`、非类→`T`、cv 类→cv `T&`、代理→代理 | 类→`T&&`；标量→`T&&`；cv→cv `T&&` | tag/值/cv 引用/代理保留 | 契约 #21 B（1.1.1/1.1.2 P0 修复后的载体形态）；`tag<T>` 为 `T&&` 的 C++98 替代；高值/引用类别差异已登记 | §6.2；1.1.1 报告 #5-#8 |
| P1-2 | move-only 元素拷贝初始化 `T x = *mi`、`T x = cxx14::move(y)` | 接受（移动构造） | 拒绝（C++98 临时量仍需可访问拷贝构造；直接初始化可用） | move 契约 #4 已登记「C++98 copy-init `T d = f()` 不可用」；与 `tag` 载体同源 | `b_mo_moveiter_copy_init` 等 |
| P1-3 | 插入器 rvalue move-only / 宿主 std 容器 tag 互操作 | 接受（`T&&` / std 容器 `push_back(T&&)`） | 拒绝（临时量不可标记；宿主容器无 tag 重载） | 契约 #18/#19/#20/#167 B；cxx14 容器 + 左值 `cxx14::move` 路径可用 | `b_mo_back_rvalue_temporary`/`b_stdvec_move_only_back_insert` |
| P1-4 | tag/rvalue 载体无 bool 转发：`if (cxx14::move(smart))`、`if (*move_iterator<smart*>)` | 接受（`smart&&` 的 contextual bool） | 拒绝（`tag<smart>` 无 `operator bool`；借用标记不代理观察） | 移动载体设计（move 契约 #1/#28：tag 为显式借用标记，不拥有对象）；`reverse_iterator` 解引用返回引用故 `if (*r)` 正常 | `b_move_object_safebool`/`b_moveiter_deref_safebool` |
| P1-5 | 宿主 C++14 类型（`std::string`/`std::unique_ptr`）经 `move_iterator` 解引用消费 | 接受（`T&&` 移动构造） | 拒绝（宿主类型无 tag 构造） | 契约 #21 B（类→tag）；宿主类型非 tag-aware 属跨库互操作边界 | `b_string_moveiter_*` |
| P1-6 | move-only 底层迭代器构造/工厂函数 | 拒绝（迭代器需 CopyConstructible；构造按值拷贝） | 拒绝（与 GCC 6.4 完全一致） | 无偏离（A/同限）；非 cxx14 缺陷 | §6.3 |

## 9. P2（本轮处置 / 登记）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 1.1.4 explicit/safe-bool/隐式转换/move-only 专项测试缺口（既有测试未系统覆盖显式构造拒绝矩阵、safe-bool 缺失、跨 const/算术/比较转换、move-only 元素经适配器 tag 路径） | **本轮修复**：新增 `tests/unit/iterator/conversion_safety_test.cpp`（7 TEST） |
| P2-2 | 现代 libstdc++（GCC 15）把 `istream_iterator`/`istreambuf_iterator` 比较改为隐藏友元，允许 `it == stream`；GCC 6.4 模板重载拒绝，cxx14 与参考 6.4 一致（标准文本亦为函数模板） | 记录说明，不按现代实现改（参考为 GCC 6.4） |
| P2-3 | 契约 #22 仍写 1.1.0 的 `move_iterator<const 类*>::reference = tag<Counted>`（1.1.1 已修复为 `const T&`）；§6/§7 的 tag 载体边界可补「copy-init / 临时量 / 宿主类型」后果清单 | 写范围外（`docs/test-contract/iterator.md`），记录供后续契约修订 |

## 10. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/iterator/conversion_safety_test.cpp` | 新增 | explicit/safe-bool/隐式转换/move-only 专项测试（7 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.4/iterator.md` | 新增 | 本报告 |

`include/cxx14/iterator/**` **无源码改动**：P0 = 0。

## 11. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| iterator 单元 | `ctest -R unit_iterator`（构建 `-j3`、测试串行） | **14/14 PASS**（新增 TU 7/7） |
| 全量单元+集成+回归+std14 | `ctest` | **308/308 PASS** |
| iterator 负向 | `python3 tools/run_negative_tests.py --repo . --module iterator` | 7/7 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module iterator --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module iterator` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=827 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |
| 新增测试跨编译器语法 | g++-4.4/4.8/5/7/9/15、clang++-22 `-std=c++98 -fsyntax-only` | 全部 OK |
| C++98 编译矩阵 | `/tmp/it114/matrix/matrix_final.txt`（90 用例 × 7 C++98 编译器 + cxx14m） | 0 非预期偏离（9 个文档化 B 用例 std ACCEPT / cxx REJECT，其余 81 项 parity） |
| C++14 花括号/`nullptr` 矩阵 | `/tmp/it114/matrix14/matrix14.txt`（32 用例 × g++-15/clang-17/22） | 32/32 一致 |
| 转换 trait 对拍 | `/tmp/it114/conv.cpp`（43 项，C++14，GCC 6.4 oracle） | 0 偏离 |

构建目录：`/home/wpx/桌面/tmp/iter-memory-114-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j3`，串行 ctest）。

## 12. 复现（关键探针）

```sh
WT=/home/wpx/桌面/tmp/cxx14-114-worktrees/iter-memory
G64="-nostdinc++ -I $WT/third_party/gcc-6.4/include/c++/6 \
     -I $WT/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6"

# 1) 转换 trait 对拍（C++14，GCC 6.4 std vs cxx14）：43 项，0 偏离
g++ -std=c++14 $G64 -I $WT/include /tmp/it114/conv.cpp -o /tmp/conv && /tmp/conv

# 2) C++98 编译矩阵：90 用例 × g++-4.4/4.8/5/7/9/15 + clang++-22 + cxx14m
python3 /tmp/it114/matrix.py   # 结果见 /tmp/it114/matrix/matrix_final.txt

# 3) C++14 花括号/nullptr explicit 矩阵：32 用例（g++-15/clang-17/22）
python3 /tmp/it114/matrix14.py # 结果见 /tmp/it114/matrix14/matrix14.txt

# 4) 新增测试 TU 跨老编译器语法检查
for CC in g++-4.4 g++-4.8 g++-5 g++-7 g++-9 g++-15 clang++-22; do
  $CC -std=c++98 -I $WT/include -I $WT/tests -I $WT/third_party/googletest/include \
      -fsyntax-only $WT/tests/unit/iterator/conversion_safety_test.cpp
done
```
