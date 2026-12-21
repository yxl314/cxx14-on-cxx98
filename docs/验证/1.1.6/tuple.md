# tuple 模块 1.1.6 审查报告

- 模块：tuple（公开聚合头 `include/cxx14/tuple/tuple.hpp`：`tuple`/`tuple<>`、`_Head_base`/`_Tuple_impl`、`get`、`make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`、比较六件套、`ignore`、`piecewise_construct`、pair 互操作构造）
- 任务：`task-106`（owner worker-5，1.1.6 审查线程池）
- 分支 / 基线提交：`ver116/integration` @ `2874aec40b58312245180798fcce5c66e794d1f5`（只读；未 commit / 未切分支）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.6 之前平台与其它 worker 模块已有大量并发改动；本次仅改/新增下列 3 个文件：
  - `include/cxx14/tuple/tuple.hpp`（+344 / −299；4392 → 4437 行）
  - `tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp`（新增，709 行）
  - `docs/验证/1.1.6/tuple.md`（新增，本报告）

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0**（C++14 应 constexpr 且可实现却缺失，导致常量求值失败） | **292 处 / 1 文件**（`tuple.hpp`）；含 291 处既有声明补标 + 1 处新增 `make_tuple` 转发 helper 的 constexpr `get`；另 `make_tuple` 8 个元数体转发重写、`ignore` 2 处按 LWG 2773 补标 | 已修复；新增 1 TU（96 条可执行 `static_assert`，源文件 97 处含 `:27` 注释 + 148 断言 + 5 TEST）；基线红 → 修复后绿（`before.cpp` g++ 29 errors → 0、clang++ 7 errors → 0）；既有单测/C++14 测试/负向/门禁全绿 |
| **P1** | **0** | 无 C++98 可近似但本轮未做的 A 类残留 |
| **P2** | **3** | 新增常量表达式专项 TU（已完成）；`docs/test-contract/tuple.md:10` 公开头行数（3309 → 4437）文档债（未改，登记）；`docs/验证/1.1.5/tuple.md` 行号引用随 1.1.6 行号偏移陈旧（未改，登记） |
| **B 类边界** | **7 组** | `make_tuple` 非平凡可复制类实参经 tag/move 载体、右值 get/tag 载体返回 `T&`、C++98/C++11 模式、EBO 空元素比较、非字面元素、标准非 constexpr 接口保持不标、>8 元与 allocator-extended 构造既有边界（§5） |
| **C 类（未验证）** | 0 | 四轨证据均本机实测；三机/MSVC/GCC 6.4 实机由 1.1.6 收尾统一执行 |

- **P0 判定依据**：C++14 标准 [tuple] 要求为 `constexpr` 的构造/`get`/`make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`/比较/`piecewise_construct`/`ignore`（LWG 2773）在基线中全部未标 `constexpr`，且 `make_tuple` 即使补标仍因元素转发经 `cxx14::move` 的 `tag<_M>` 非字面载体会失败；`before.cpp` 基线报 `the type 'const cxx14::tuple<int, long int>' of 'constexpr' variable 't1' is not literal`（g++ 15）等 29 errors、`constexpr variable cannot have non-literal type 'const tuple<int, long>'`（clang++ 22）等 7 errors。
- 修复后 `make_tuple` 对平凡可复制实参（标量、指针、枚举、空类、平凡类）可常量求值；非平凡可复制类实参（`pair`、嵌套 `tuple`、用户非平凡类）仍走 `cxx14::move`/tag 载体而不可常量求值，属 move 载体 B 边界（§5 B-1），已登记并用 std 对拍探针确认。
- 验证：新 TU g++/clang++ 均 5/5 PASS；既有 `tests/unit/tuple` 13 TU / 88 TEST（g++ C++98）与 `tests/cxx14/tuple` 6 TU / 24 TEST（g++ 与 clang++ C++14）全 PASS；header-only 8/8 组合 PASS；负向 21/21 PASS；purity 16/16、契约 5/5、test_includes/license/platform/layer 门禁全绿；`git diff --check` rc=0（§7）。

## 1. 范围与基线

本模块对应 C++14 标准（N4140）**[tuple]** 20.4 全部常量表达式接口，以及其与 [pairs]/[utility] 的互操作面：

- [tuple.tuple] 20.4.2.1：`tuple` 构造/赋值；[tuple.cnstr] 的 `constexpr` 构造（默认、逐元素、`const&`、转换、pair 互操作、tag 移动载体）；
- [tuple.elem] 20.4.2.6：`get<__i>` 的 `&`/`const&`/tag 载体形态、`get<_Tp>` 的 `&`/`const&` 形态；
- [tuple.helper] 20.4.2.5：`tuple_size` / `tuple_element`（C++14 已由 `integral_constant` 常量表达，本轮补常量表达式对拍）；
- [tuple.creation] 20.4.2.4：`make_tuple`（0–8 元）、`tie`（0–8 元）、`forward_as_tuple`（0–8 元）、`tuple_cat`（0–8 元 45 重载 + 内部 helper，共 55 处）；
- [tuple.rel] 20.4.2.7：`==`/`!=`/`<`/`<=`/`>`/`>=` 与 `__tuple_compare::__eq`/`__less`；
- [pair.piecewise] 20.3.5：`piecewise_construct_t` 默认构造与 `piecewise_construct` 常量对象（`tuple.hpp` 侧与 `utility.hpp` 共用宏守卫 `CXX14_PIECEWISE_CONSTRUCT_DEFINED`）；
- [tuple.creation] 20.4.2.4/5-6 + LWG 2773（Making `std::ignore` constexpr）：`_Swallow_assign` 与 `ignore`。

审计位点总量：`grep -c CXX14_DETAIL_CONSTEXPR include/cxx14/tuple/tuple.hpp` = **292**。

基线编译环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`（libstdc++ 15 作 C++14 对拍 oracle）；GCC 6.4 参考源码 `third_party/gcc-6.4/include/c++/6/tuple`、`bits/stl_pair.h`、`bits/utility.h`（只读对拍，不在宿主编译）。本库面向 C++98 载体（`tag<T>`/`rvalue<T>`/`_Inherited` EBO 等），C++14 常量表达式能力经共享平台头 `include/cxx14/detail/platform/compiler/constexpr_spec.hpp`（1.1.6 新增，本任务只读引用、未修改）的 `CXX14_DETAIL_CONSTEXPR` 启用：C++14+ 下为 `constexpr`，C++98/C++11 下为空。

## 2. 常量表达式指派审计（constexpr/auto/返回类型）

### 2.1 审计方法与判定

四轨证据：

1. **GCC 6.4 逐 API/逐段对照**：`third_party/gcc-6.4/include/c++/6/tuple`（及 `bits/stl_pair.h` 的 `piecewise_construct`、`bits/utility.h` 的 `ignore`）中 `constexpr` 站点逐行核对；C++14 标准文本 N4140 定「应 constexpr」；C++14 标准非 constexpr（`swap`、`operator=`）与 GCC 6.4 未实现的 DR（LWG 2773）单独归类。
2. **libstdc++ 15 std oracle 探针**：`/tmp/cxx14-116-worker5/probe2.cpp`（157 行：构造 0–8 元、转换、pair 互操作、`get` 全形态、`tie`/`forward_as_tuple`、`make_tuple` 0–8 元、`tuple_cat`、比较、`tuple_size`/`tuple_element`、piecewise，与 `std::` 对拍/等价断言）、`probe1.cpp`（40 行常量表达式赋值/构造主路径）、`ignore_probe2.cpp`/`ignore_probe3.cpp`（`ignore` 常量语义）、`std_b_probe.cpp`（`std::make_tuple(pair/nested tuple)` 常量求值确认）、`cx_b_probe.cpp`（平凡类实参可常量求值确认）。
3. **基线先红后绿**：`/tmp/cxx14-116-worker5/before.cpp`（28 行：`constexpr tuple<> e0; constexpr tuple<int,long> t1(1,2L); t2 = t1; ... make_tuple/tuple_cat/tuple<int&>`）在基线头（`before_old_gcc.log` / `before_old_clang.log`）分别报 **29 / 7 errors**；修复后同文件两编译器 0 errors、rc=0。
4. **GCC 6.4 / 标准边界项登记**：`swap`、`operator=`、`get<T>(tag<tuple>)` 不提供、`forward_as_tuple` 右值等保持既有行为（§5）。

判定口径（沿 brief）：P0 = 公开 API 在 C++14 应 `constexpr`、当前实现可常量求值却被静默去掉（或 C++14 下编译/求值失败、或返回类型/auto 错误、或 C++98 回归）；P1 = C++98 可近似但本轮未做；B = C++98 载体边界；P2 = 测试/契约/文档。

### 2.2 逐族审计表

| # | 接口/内部件 | 位置（修后，`tuple.hpp` 行号） | 标准 / GCC 6.4 依据 | 基线状态 | 处置 | 类 |
|---|---|---|---|---|---|---|
| 1 | `_Head_base` 3 特化：构造 11 + `_M_head` 6（17） | 1025–1108（1027/1029/1035/1040/1045/1047；1053/1055/1059/1064/1069/1071；1087/1090/1097/1102/1104） | `[tuple.cnstr]`；GCC 6.4 `tuple:95–145` constexpr | 无 | 补标 | A |
| 2 | `_Tuple_impl` 8 元数特化：构造 56 + `_M_head` 16 + `_M_tail` 14（86） | 1110–1910（1115–1817 各元数块） | `[tuple.cnstr]`；GCC 6.4 `tuple:180–...` constexpr | 无 | 补标 | A |
| 3 | 内部转发 helper `tuple_forward` / `__tuple_forward_arg_get`（7） | 906/913/928/931/938/944/952 | 支撑 `get`/`make_tuple` 常量求值（GCC 6.4 内部件） | 无 | 补标 | A（内部支撑） |
| 4 | 内部 `tuple_impl_at` 取头 helper 2 + `__make_tuple_forward` 的 `get` 1（3） | 3434/3441；3486 | 同上 | 无 / 不存在 | 补标 2；新增 1 | A（内部支撑） |
| 5 | `class tuple` 主模板构造（默认、逐元素、`const&`、转换、pair 互操作、tag 移动/赋值） | 2003–3333（共 71 处） | `[tuple.cnstr]` 20.4.2.1；GCC 6.4 `tuple:660–830` constexpr | 无 | 补标 | A |
| 6 | `class tuple<>` 默认/拷贝构造 | 3349/3350 | `[tuple.cnstr]`；GCC 6.4 `tuple:865` | 无 | 补标 | A |
| 7 | 公开 `get`：前向声明 5 + 定义 5（index `&`/`const&`/tag、by-type `&`/`const&`） | 1949/1957/1965/1974/1983；3696/3710/3724/3737/3751 | `[tuple.elem]` 20.4.2.6/1-5；GCC 6.4 `tuple:1258–1305` constexpr | 无 | 补标 | A |
| 8 | `make_tuple` 0–8 元 9 重载 | 3507–3570（3507 空元 + 3512–3570 八元） | `[tuple.creation]` 20.4.2.4/1；GCC 6.4 `tuple:1389` constexpr | 无 constexpr；且内层元素构造全经 `cxx14::move` 的 `tag<_M>` 非字面载体 → **全部调用的常量求值失败** | **P0-1**：补标 + 新增 `__make_tuple_forward`（3468–3500）重写 8 处转发 | **P0** |
| 9 | `tie` 0–8 元 9 重载 | 3574–3627 | `[tuple.creation]` 20.4.2.4/2；GCC 6.4 `tuple:1536` constexpr | 无 | 补标 | A |
| 10 | `forward_as_tuple` 0–8 元 9 重载 | 3634–3687 | `[tuple.creation]` 20.4.2.4/7；GCC 6.4 `tuple:1396` constexpr | 无 | 补标 | A |
| 11 | `__tuple_compare::__eq`/`__less` 递归 + 终止特化（4） | 3378/3384/3395/3397 | `[tuple.rel]`；GCC 6.4 `tuple:1313–1335` constexpr | 无 | 补标 | A |
| 12 | 比较六件套 `==`/`!=`/`<`/`>`/`<=`/`>=`（6） | 3805/3822/3839/3856/3873/3890 | `[tuple.rel]` 20.4.2.7；GCC 6.4 `tuple:1622–1643` constexpr | 无 | 补标 | A |
| 13 | `tuple_cat` 0–8 元 45 重载 + 内部 helper（55） | 3903–4426 | `[tuple.creation]` 20.4.2.4/9；GCC 6.4 `tuple:1742–...` constexpr | 无 | 补标 | A |
| 14 | `piecewise_construct_t` 显式默认构造 + `piecewise_construct` 常量对象（2） | 114/117 | `[pair.piecewise]` 20.3.5；GCC 6.4 `bits/stl_pair.h:76–80` 隐式/constexpr | 无 | 补标（保留 `static` 内部链接与 `explicit`） | A |
| 15 | `_Swallow_assign::operator=` + `ignore` 常量对象（2） | 3456/3462 | **LWG 2773**（C++14 DR）：`ignore` 与赋值算子 constexpr；libstdc++15 `bits/utility.h:286–309` 为 constexpr（`operator=` 另带 noexcept）；GCC 6.4 `tuple:1558–1564` 无 constexpr（未实现 DR） | 无 | **P0-2**：补标；**不加 noexcept**（维持 1.1.5 契约/既有测试 `EXPECT_FALSE(noexcept(cx::ignore = 1))`） | **P0** |
| 16 | 标准非 constexpr 或既有 B 保持项：`tuple` 成员/自由 `swap`、`operator=`；`get<T>(tag<tuple>)` 不提供；`forward_as_tuple` 右值不支持；>8 元；allocator-extended 构造 | `swap`/`operator=` 各重载 | C++14 非 constexpr（C++17/20 才加）；GCC 6.4 同 | 无 | 不改（§5 B-2/B-6/B-7） | B/— |

合计：17+86+7+3+71+2+10+9+9+9+4+6+55+2+2 = **292**。

### 2.3 `auto` / `decltype` / 尾置返回类型审计

`grep -nE '\bauto\b|decltype' include/cxx14/tuple/tuple.hpp` 仅命中注释 `tuple.hpp:53`（「`auto`/`decltype` 按 C++98 改写」）1 处；**代码中 0 处** `auto`、`decltype`、`decltype(auto)` 或尾置返回类型。所有公开接口均为显式返回类型，C++14 常量表达式属性不改变任何返回类型。

### 2.4 返回类型与接口形态不变性

- `get<__i>`/`get<_Tp>`：返回 `tuple_ref<T>::type` / `tuple_cref<T>::type`（即 `T&`/`const T&`）；右值/tag 载体返回元素引用 `T&`（既有 C++98 载体边界，std 为 `T&&`，§5 B-2），与 `docs/test-contract/tuple.md` 及既有测试一致。
- `make_tuple`：返回 `tuple<__decay_and_strip<_M>::__type...>`；`tie`/`forward_as_tuple`：返回 `tuple<T&...>`；`tuple_cat`：返回拼接后的 `tuple<...>`；比较：`bool`；`ignore`：`const _Swallow_assign` 对象，`operator=` 返回 `const _Swallow_assign&`；`piecewise_construct`：`const piecewise_construct_t` 对象。
- 未新增/删除公开重载，未改形参形态、`explicit` 性、`const` 性、`noexcept` 标注与 C++98 载体替换规则；`make_tuple` 的转发重写仅是实参到元素构造的传递路径变化（平凡可复制实参传 `const _M&`，其余仍 `cxx14::move`），元素类型不变。

## 3. P0 修复详情

统一做法：对 C++14 标准/GCC 6.4 明确为 `constexpr` 的站点补 `CXX14_DETAIL_CONSTEXPR`；只改声明属性与 `make_tuple` 转发路径，不改函数体语义、不新增公开接口；`swap`/`operator=` 等标准非 constexpr 项保持不标。

### 3.1 292 处 constexpr 站点总览

- 顶部新增 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`（`tuple.hpp:6`）。
- 291 处既有声明补标（分布：`_Head_base` 17、`_Tuple_impl` 86、内部 get 转发 helper 9、`class tuple` 71、`tuple<>` 2、公开 get 前向 5、`__tuple_compare` 4、`piecewise` 2、`ignore` 2、`make_tuple` 9、`tie` 9、`forward_as_tuple` 9、公开 get 定义 5、比较 6、`tuple_cat` 55）+ 1 处新增转发 helper 的 constexpr `get`（`3486`）。
- 注释：`tuple.hpp` 头部/各段补 1.1.6 常量语义说明；`ignore`/`make_tuple` 处补 LWG 2773 与载体边界说明。
- 改动量：`git diff --stat -- include/cxx14/tuple/tuple.hpp` = **1 file changed, 344 insertions(+), 299 deletions(-)**；`git diff --check` rc=0。

### 3.2 P0-1 `make_tuple` 常量求值（`__make_tuple_forward`，`tuple.hpp:3468–3500`）

- **基线问题**：`make_tuple` 的 8 个元数体重写前为 `return __result_type(cxx14::move(__a0), ...)`；`cxx14::move(_M&)` 返回 `tag<_M>`，而 `tag<T>` 的 `_M_ptr` 为 `mutable` 且取址经 `cxx14::addressof`（`reinterpret_cast` 链），在 C++98 载体模型下不是字面类型（move 模块报告登记 B）。`_Head_base` 的 `const tag<_UHead>&` 构造调 `__h.get()`，故即使给 `make_tuple` 自身补 `constexpr`，`constexpr auto t = make_tuple(1, 2L)` 仍因元素构造路径含非字面 `tag` 而失败（`before.cpp` 29/7 errors 中即含 `make_tuple`/`tuple_cat` 行）。
- **修复**：新增 `detail::__make_tuple_forward<_M, bool _Trivial = is_trivially_copyable<_M>::value && !move_detail::is_tag_impl<_M>::value>`：
  - `_Trivial == false`（非平凡可复制类、tag/rvalue 载体、非平凡类）：`type = tag<_M>`，`get(_M&)` 仍返回 `cxx14::move(__a)`，保留移动入口与既有语义；
  - `_Trivial == true`（标量、指针、枚举、空类、平凡类等）：`type = const _M&`，`static CXX14_DETAIL_CONSTEXPR type get(const _M&) noexcept { return __a; }`，拷贝与移动位等价，可在常量表达式求值；
  - `tag<_X>`/`rvalue<_X>` 偏特化保留 move，避免载体被平凡判定误伤。
  8 个 `make_tuple` 元数体统一改为 `detail::__make_tuple_forward<_MN>::get(__aN)`。
- **效果**：`make_tuple` 0–8 元（整数/字符/短整型/无符号等标量、const 左值、平凡类）全部可常量求值，并与 `std::make_tuple` 对拍（新 TU `MakeTieForwardAsTupleMatchStd`）；`cx_b_probe.cpp` 验证 `struct pod_like { int x; }` 的 `make_tuple` 可常量求值。
- **边界**：非平凡可复制类实参（`pair<int,long>`、嵌套 `tuple`、用户提供非平凡拷贝/移动的类）仍走 `tag`/move 载体，不能常量求值；`std_b_probe.cpp` 证明 std 对 `std::make_tuple(std::pair(1,2L))` 与嵌套 `make_tuple` 可常量求值 → 登记 B-1（§5），并在新 TU 注释与本报告说明，不伪造覆盖。

### 3.3 P0-2 `ignore` 的 LWG 2773 常量语义（`tuple.hpp:3450–3462`）

- **依据**：LWG 2773「Making `std::ignore` constexpr」（C++14 DR）要求 `ignore` 及其 `operator=` 可用于常量表达式；宿主 libstdc++ 15 `bits/utility.h:286–309` 已实现（`constexpr ... operator=(const _Tp&) const noexcept` + `_GLIBCXX17_INLINE constexpr _Swallow_assign ignore{}`）；GCC 6.4 `tuple:1558–1564` 尚未实现（无 `constexpr`）。本库对标准 DR 对齐。
- **修复**：`_Swallow_assign::operator=` 加 `CXX14_DETAIL_CONSTEXPR`（返回 `const _Swallow_assign&`）；`ignore` 改为 `static CXX14_DETAIL_CONSTEXPR const _Swallow_assign ignore = _Swallow_assign();`（保留 `static` 内部链接与 `const`）。**刻意不加 `noexcept`**：1.1.5 已登记「std::ignore 赋值未列为 noexcept（标准未规定）」并以既有测试 `tuple_cxx14_noexcept_test.cpp:248` 的 `EXPECT_FALSE(noexcept(cx::ignore = 1))` 锁定，本报告沿用。
- **效果**：修复前探针 `constexpr bool test_cx() { return (cxx14::ignore = 1, true); }` 在 g++/clang++ 均报 `error: call to non-'constexpr' function 'const cxx14::_Swallow_assign& cxx14::_Swallow_assign::operator=(const _Tp&) const ...'`；修复后 `ignore_probe2.cpp`/`ignore_probe3.cpp` 两编译器 rc=0；新 TU 增 `static_assert(cx_ignore_assign_constexpr(), ...)`、`constexpr auto k_ignore_copy = cx::ignore;`、字面/const 类型断言与 `EXPECT_FALSE(noexcept(cx::ignore = 1))` 运行期占位写穿。

### 3.4 `piecewise_construct`（`tuple.hpp:107–118`）

`tuple.hpp` 按 GCC 6.4 同时可见 `<tuple>`/`<utility>` 的 `piecewise_construct_t`/`piecewise_construct`（与 utility 模块共用宏守卫 `CXX14_PIECEWISE_CONSTRUCT_DEFINED`）；为 `piecewise_construct_t` 显式默认构造与 `piecewise_construct` 常量对象补 `CXX14_DETAIL_CONSTEXPR`。与 worker-3 的 `utility.hpp` 同款修复（其报告 `docs/验证/1.1.6/utility.md` 已记录）。

### 3.5 保持不标项（标准/既有契约）

- `tuple` 成员 `swap`/`operator=`、自由 `swap`：C++14 非 constexpr（GCC 6.4 亦无），不改。
- `tag`/rvalue 载体的 `move` 路径、`get<T>(tag<tuple>)` 不提供、`forward_as_tuple` 右值不支持：既有 C++98 载体 B/负向契约，不改、不删测试。
- `tuple<>::swap` 既有 `throw()` 等 1.1.5 标注全部保留；`noexcept` 面零改动。

### 3.6 常量求值真实性核对

- 所有新增 `constexpr` 函数体均为 C++14 允许的常量求值操作：成员/引用初始化、`get`/`_M_head`/`_M_tail` 引用转发、`tuple_cat` 的 `get` + 构造、比较的递归 `==`/`<`、`ignore` 返回 `*this`、`piecewise` 空体；`make_tuple` 平凡路径只返回 `const _M&`。
- 新 TU 96 条可执行 `static_assert`（源文件 97 处含 `:27` 注释）真实在编译期对这些路径求值（非法路径会编译失败，如基线红所示），不是运行时断言伪装；非平凡类/tag 路径不写 `static_assert`，避免制造假 B 覆盖。

## 4. 测试

### 4.1 新增 `tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp`（709 行）

遵循 `tests/cxx14/README.md` 与 1.1.5/1.1.6 测试铁面口径：
- 仅含公开聚合头 `<cxx14/tuple/tuple.hpp>` + std 头（`<cstddef>`/`<tuple>`/`<type_traits>`/`<utility>`）+ gtest；无平台/编译器宏、无 `#if` 语义分支、无 `cxx14::detail::` 访问、无 `using namespace std`、无 `GTEST_SKIP`；文件头 SPDX `GPL-3.0-or-later WITH GCC-exception-3.1`；`cxx14_std_mode_selfcheck` 用 `constexpr decltype(auto)` 自检 C++14 模式。
- 规模：**5 TEST / 96 条可执行 `static_assert`（源文件 97 处含 `:27` 注释）/ 148 gtest 断言 / 16 个 CONTRACT 标记**（覆盖 tuple 契约行 1,2,3,6,9,10,11,14,15,16,17,18,21,22,23,28）。
- 覆盖：
  - `LiteralAndEmptyTupleMatchStd`：`tuple<>`/字面类型/`tuple_size`/`tuple_element` 与 std 对拍、平凡性、EBO 尺寸/布局与 std 对拍、空元素比较（空元素 `empty_a`/`empty_b` 用自由 `operator==` 规避多空基类二义，§5 B-4）；
  - `ConstructionAndGetMatchStd`：默认构造、逐元素构造 0–8 元（含 const 左值、转换构造）、pair 互操作构造（`const pair&` 与 tag/pair 移动载体）、index `get` / by-type `get`（`&`/`const&`/tag 载体）与返回类型/值对拍；
  - `MakeTieForwardAsTupleMatchStd`：`make_tuple` 0–8 元 + `const` 实参 + 左值 decay 语义对拍；`tie` 绑定/写穿/跨类型赋值；`forward_as_tuple` 引用转发/写穿；`ignore` 常量断言与占位写穿、`noexcept` 保持 false；
  - `TupleCatAndCompareMatchStd`：`tuple_cat` 0–8 元与空 tuple 组合、六比较短路与字典序（含空/单元素/前缀/相等）；
  - `ConversionPairAndPiecewiseMatchStd`：转换构造、pair 互操作、`piecewise_construct_t` 构造与 `piecewise_construct` 对象类型/同一性、`non_literal_elem` 字面类型判定与 std 对拍。
- 边界与负向形态：`make_tuple` 非平凡类实参不做 `static_assert`（B-1）；`tag` 路径不做常量求值断言（B-2）；不要求 `swap`/`operator=` 常量求值（B-6）；不要求 `get<T>(tag)`（既有负向保留）。

### 4.2 既有测试（未改动、未弱化）

- `tests/unit/tuple/*`（13 TU，C++98）：88 TEST 全 PASS（g++ C++98 严档）。
- `tests/cxx14/tuple/*`（6 TU，C++14）：24 TEST 全 PASS（g++ 与 clang++ 严档），含 1.1.5 的 noexcept/traits/const_traits/conversions/special_members 及本新增 TU。
- `tests/negative/tuple/*`：21 项全部保持（`run_negative_tests.py --module tuple` 21/21 FAIL 0）。

## 5. B 类边界登记

### B-1 `make_tuple` 非平凡可复制类实参经 tag/move 载体不可常量求值（跨模块，move 同源）

`cxx14::move`/`forward` 的 `tag`/`rvalue` 载体在 C++98 载体模型下非字面类型（`tag::_M_ptr` 为 `mutable` + `cxx14::addressof` 的 `reinterpret_cast` 链；见 `docs/验证/1.1.6/move.md` 与 1.1.5 报告 §5.4）。`make_tuple` 对非平凡可复制类（`pair<int,long>`、嵌套 `tuple`、用户非平凡拷贝/移动类）仍传 `tag<_M>` 以保留移动入口，因此不能常量求值；而 std 对 `std::make_tuple(std::pair(1,2L))`、嵌套 `std::make_tuple` 可常量求值（`std_b_probe.cpp` 实测通过）。本库平凡可复制类（含空类、`struct pod_like { int x; }`）走 `const _M&` 路径可常量求值（`cx_b_probe.cpp` 实测通过）。**非 P0 残留**：`make_tuple` 的标量/平凡实参（标准主用形态）已覆盖；非平凡类实参的常量求值受载体限制，归 B，需在 move 载体层面解决（非 tuple 模块可改）。已登记，未改 `move.hpp`。

### B-2 右值/tag 载体形态差异（既有 B，保留）

- `get<__i>(tag<tuple>)`/`get<_Tp>` 右值形态通过 `tag<tuple>` 载体返回元素引用（`T&`），std C++14 为 `T&&`；`get<T>(tag<tuple>)` 不提供（既有 K3，负向 `neg_get_type_on_tag_tuple_not_provided.cpp` 保留）；`forward_as_tuple` 右值实参不支持（既有 K1，负向 `neg_forward_as_tuple_rvalue.cpp` 保留）；`tuple_cat` 右值源用 const& 载体（既有 K2）。
- 新 TU 的常量求值均通过 `&`/`const&`/`get<__i>(tag)` 既有形态完成，未宣称标准右值形态。

### B-3 C++98 / C++11 模式

`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 展开为空：新增属性不生效，接口/返回类型/`noexcept`/行为不变；header-only 严格编译 g++/clang++ × c++98/c++11/c++14/c++17 = 8/8 PASS。C++11 的 constexpr 语义限制更严，本库 1.1.6 的常量表达式保证以 **C++14** 模式为验收口径，不在 C++11 模式宣称常量表达式能力。

### B-4 EBO 空元素比较二义性（载体/布局边界）

`tuple<empty_a, empty_b>` 因 `_Tuple_impl` 公开继承 EBO 空基类，成员 `operator==` 在 C++14 宿主下产生二义（GCC 6.4 同样继承 EBO；libstdc++15 在 C++14 下因 `__has_cpp_attribute(__no_unique_address__)` 为真改用具名成员 `_M_head_impl` 规避）。新 TU 对空元素使用自由 `operator==` 并对 `sizeof`/布局与 std 对拍；属于既有 EBO 设计形态，登记不改（`_Head_base` EBO 是既有契约，1.1.5 已锁定）。

### B-5 非字面元素类型

`tuple<non_literal_elem>` 不能声明 `constexpr` 变量；新 TU 用 `std::is_literal_type`（及 `is_trivially_copyable` / 可构造 trait）与 std 对拍，确认本库判定与 std 一致（`non_literal_elem` 为非字面类型），不伪造常量求值。

### B-6 标准非 constexpr 接口保持不标

- `tuple` 成员 `swap`/自由 `swap`、`operator=` 各重载：C++14 非 constexpr（C++17/20 才加），保持无 `constexpr`。
- `ignore` 赋值未加 `noexcept`（C++14 标准未规定；1.1.5 已登记并以 `EXPECT_FALSE(noexcept(cx::ignore = 1))` 锁定）；本轮仅补 `constexpr`。

### B-7 >8 元与 allocator-extended 构造（既有边界）

tuple 元数上限 0–8（>8 元为文档化边界）；allocator-extended 构造（`uses_allocator`）按 1.1.5 已有说明不提供；`apply` 等 C++17 接口不实现。本轮未改。

## 6. P2 与测试/文档

- **P2-1 新增常量表达式专项 TU**（已完成）：`tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp`（709 行 / 5 TEST / 96 条可执行 `static_assert`（源文件 97 处含 `:27` 注释）/ 148 断言 / 16 契约标记）；经 `tests/CMakeLists.txt` 既有 `tests/cxx14/*/*_test.cpp` GLOB 自动纳入，重跑 cmake 后生效。
- **P2-2 契约文档行数债（已由 worker-7 task-124 同步）**：`docs/test-contract/tuple.md:10` 原记录 `include/cxx14/tuple/tuple.hpp`（3309 行）；基线实测 4392 行，1.1.6 后 4437 行；现契约已同步为 4437 行、契约 42 行（A 28 / B 11 / C 1 / D 2；A/B 39 行与实现一致），`check_contract_refs.py --module tuple` 5/5 PASS；本 TU 新增 tuple:16 标记。
- **P2-3 1.1.5 报告行号引用陈旧**：`docs/验证/1.1.5/tuple.md` 等既有文档中的 `tuple.hpp` 行号（如 1876/3572 等）基于 1.1.6 前文件；本轮在文件顶部新增 include 与多处注释后行号整体偏移（+45 行净增）。按写域未改 1.1.5 文档，登记。
- 契约覆盖对账（真实输出）：`check_contract_refs.py --repo . --module tuple` → 5 项 PASS、0 FAIL；契约文件 1 个；A/B 接口契约行 39 条（A 28 / B 11；C 1、D 2 不计 A/B）；契约标记 88 个（12 个文件，含新 TU 16 个）。

## 7. 变更文件与验证证据

### 7.1 变更文件

- 修改：`include/cxx14/tuple/tuple.hpp`（+344 / −299）：新增 `#include <.../constexpr_spec.hpp>`（第 6 行）；292 处 `CXX14_DETAIL_CONSTEXPR`（291 处补标 + 1 处新 helper `get`）；新增 `detail::__make_tuple_forward`（3468–3500）与 8 处 `make_tuple` 转发重写；`ignore`/`piecewise` 常量语义；常量语义注释。
- 新增：`tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp`（709 行）；`docs/验证/1.1.6/tuple.md`（本报告）。
- 未改：`tests/unit/tuple/*`、既有 `tests/cxx14/tuple/*`、`tests/negative/tuple/*`、`docs/test-contract/tuple.md`、`move.hpp`、`utility.hpp`、`detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG。
- 并发工作树说明：`git status --short` 另含其它 worker 的模块改动与未跟踪产物（含根目录 `a.out`，非本任务编译产出，本任务所有编译均以 `-o /tmp/cxx14-116-worker5/...` 或 `-fsyntax-only` 输出到临时目录）；本任务未触碰这些文件。

### 7.2 验证命令与结果（全部真实执行；临时目录 `/tmp/cxx14-116-worker5`）

测试链接对象：`gtest-all.o` / `gtest_main.o`（由 `third_party/googletest` 预编译到 `/tmp/cxx14-116-worker5/`）；严格编译旗标统一 `-O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include`（C++14 测试）与 `-std=c++98`（C++98 单测）。

| 验证项 | 命令摘要 | 结果 |
|---|---|---|
| 新 TU 编译运行（g++ C++14） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/tuple/tuple_cxx14_constexpr_test.cpp /tmp/cxx14-116-worker5/gtest-all.o /tmp/cxx14-116-worker5/gtest_main.o -lpthread -o /tmp/cxx14-116-worker5/final/new_gcc && /tmp/.../new_gcc` | 编译 rc=0，运行 **5/5 PASS** |
| 新 TU 编译运行（clang++ C++14） | 同上，clang++ | 编译 rc=0，运行 **5/5 PASS** |
| 既有 `tests/unit/tuple/*`（g++ C++98） | `g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include tests/unit/tuple/*.cpp ... -o unit_gcc && ./unit_gcc` | 13 TU 编译 rc=0；**88 tests / 13 test cases PASS** |
| 既有 `tests/cxx14/tuple/*`（g++ C++14） | `g++ -std=c++14 ... tests/cxx14/tuple/*.cpp ... -o cx_gcc && ./cx_gcc` | 6 TU 编译 rc=0；**24 tests / 6 test cases PASS** |
| 既有 `tests/cxx14/tuple/*`（clang++ C++14） | 同上，clang++ | 6 TU 编译 rc=0；**24 tests / 6 test cases PASS** |
| header-only 严格矩阵 | `/tmp/cxx14-116-worker5/header_only.cpp`（仅 `#include <cxx14/tuple/tuple.hpp>`），g++/clang++ × c++98/c++11/c++14/c++17 `-fsyntax-only -Wall -Wextra -Werror -pedantic-errors -Iinclude` | **8/8 PASS** |
| 常量表达式探针（g++/clang++ C++14） | `probe1.cpp`、`probe2.cpp`、`ignore_probe2.cpp`、`ignore_probe3.cpp`（`-std=c++14 -Wall -Wextra -pedantic-errors -Iinclude`，编译+运行/语法检查） | 全部 rc=0（两编译器） |
| 基线先红后绿 | `before.cpp`（28 行常量表达式用例）基线日志 `before_old_gcc.log` / `before_old_clang.log`；修复后同文件两编译器 `-fsyntax-only` | 基线 **g++ 29 errors / clang++ 7 errors** → 修复后 **0 errors、rc=0**（两编译器） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module tuple --gate` | **16 项，FAIL 0**（扫描 gtest TU 23、负向 21、helper 头 3，合计 47；C++14 标准模式目录 6） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module tuple` | **5 项，FAIL 0**；39 A/B 行、88 标记/12 文件 |
| 负向用例 | `python3 tools/run_negative_tests.py --repo . --module tuple` | **21 项，FAIL 0**（未删/未弱化） |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1214 条 include / 21 头 / 0 细粒度） |
| 许可证头 | `python3 tools/check_license_headers.py --repo .` | total=931 derived=68 self=863 **bad=0** |
| 平台守卫 | `python3 tools/platform_guard.py --repo .` | **10 项，FAIL 0** |
| 层守卫 | `python3 tools/layer_guard.py --repo .` | PASS（160 头、0 违规、0 悬空） |
| diff 卫生 | `git diff --check -- include/cxx14/tuple/tuple.hpp` | rc=0 |

未执行（如实声明）：完整 `build-1.1.6` cmake 配置/构建/ctest（brief 要求由 lead 统一执行，避免与其它 worker 并发；新 TU 由既有 GLOB 自动纳入）；`tests/regression/tuple`、`tests/integration` 的 tuple 相关 TU（本轮未跑，1.1.5 已覆盖）；GCC 6.4 实机与 MSVC（宿主机无；仅 GCC 6.4 源码对拍）。

### 7.3 探针与日志（`/tmp/cxx14-116-worker5/`，不入库）

`before.cpp` + `before_old_gcc.log`（29 errors）/`before_old_clang.log`（7 errors）；`probe1.cpp`（40 行）、`probe2.cpp`（157 行，std 对拍）、`ignore_probe2.cpp`/`ignore_probe3.cpp`、`std_b_probe.cpp`、`cx_b_probe.cpp`、`b_probe.cpp`/`b_probe2.cpp`、`header_only.cpp`；`final/` 下为新测试/单测构建与运行日志、8 组 header-only 日志、守卫日志。

## 8. 跨模块发现与需要 lead 处理的事项

- **共享平台头** `include/cxx14/detail/platform/compiler/constexpr_spec.hpp`：本任务仅 `#include` 使用（`tuple.hpp:6`），未修改；宏语义（C++14+ 为 `constexpr`，C++98/11 为空）与报告口径一致。
- **move 模块载体边界（B-1）**：`cxx14::move`/`forward` 的 `tag`/`rvalue` 载体非字面类型，导致非平凡类实参 `make_tuple` 不能常量求值；本轮不改 `move.hpp`，已登记，供 move owner（worker-8）与 lead 知悉。`make_tuple` 的标量/平凡类主路径已常量求值。
- **utility 模块协同**：`piecewise_construct_t`/`piecewise_construct` 在 `tuple.hpp` 与 `utility.hpp` 共用宏守卫 `CXX14_PIECEWISE_CONSTRUCT_DEFINED`，两侧均补 constexpr（worker-3 已修 `utility.hpp`/`pair.hpp`）；新 TU 的 pair 互操作与 piecewise 断言依赖这两个模块的 1.1.6 常量语义，集成分支合并后成立。
- **契约/文档**：按 brief 未改 `docs/test-contract/tuple.md`（计数已由 worker-7 task-124 同步）、1.1.5 报告、根文档、`tests/CMakeLists.txt`、`detail/platform/**`、`cxx14.hpp`、`version.hpp`、README/CHANGELOG；无需要 lead 代改的 tuple P0 共享文件。P2 文档债（§6）中契约行数已由 task-124 落实，api-surface 快照待 lead 统一处理。
- 未发现需要越界修改共享文件的 P0；未执行 `git commit`/切分支/改版本。

## 9. 结论

- tuple 模块 1.1.6 审计确认并修复 P0：292 处 `constexpr` 站点（含 `make_tuple` 转发重写与 `ignore` 的 LWG 2773 常量语义），无 P1 残留；`tuple.hpp` 公开 API 在 C++14 下可按标准参与常量表达式（标量/平凡类实参、全部构造/get/make_tuple/tie/forward_as_tuple/tuple_cat/比较/piecewise/ignore）。
- 新增 1 TU 覆盖 5 大 TEST 组（96 条可执行 `static_assert` + 148 断言），既有单测/测试/负向/门禁全部真实执行并通过；基线红（29/7 errors）→ 修复后 0 errors 的先红后绿证据成立。
- 遗留为 B 类 7 组（主要为 `make_tuple` 非平凡类实参的 tag 载体边界、右值载体形态、C++98/C++11 模式、EBO 比较、非字面元素等）与 3 项 P2 文档/测试事项，均不阻塞 1.1.6 集成。
