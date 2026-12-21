# utility 模块 1.1.6 审查报告

- 模块：utility（聚合头 `utility.hpp`、`index_sequence.hpp`、容器支撑层 `pair.hpp` 的 C++14 常量语义面）
- 任务：`task-105`（owner worker-3，1.1.6 审查线程池）
- 分支 / 基线提交：`ver116/integration` @ `c02ce8ca458a462503f0405936b0025dcae48540`（只读）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.6 之前平台与其它 worker 模块已有并发改动；本次仅改下列 3 个文件：
  - `include/cxx14/utility/utility.hpp`（+34/−23）
  - `include/cxx14/detail/container/pair.hpp`（+73/−59）
  - `tests/cxx14/utility/utility_cxx14_constexpr_test.cpp`（新增，332 行）
  - 新增本报告 `docs/验证/1.1.6/utility.md`

## 1. 范围与基线

本模块对应 C++14 标准 [utility]、[pairs]、[tuple.helper]/[tuple.spec] 中与 `pair` / `pair` 的 `tuple` 接口 / `piecewise_construct` / `integer_sequence` 相关的常量表达式接口：

- 公开 `get` 9 重载（`tuple_size`/`tuple_element` 下 3 个 index 重载 + 4 个 by-type 重载 + 2 个 tag 载体 by-type 重载）；
- `pair` 构造 10 个、`make_pair`、6 个关系比较；
- `piecewise_construct_t` / `piecewise_construct` 常量对象；
- `integer_sequence` / `make_integer_sequence` / `index_sequence` / `make_index_sequence` / `index_sequence_for` / `seq_at`。

基线编译环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`；GCC 6.4 参考源码 `third_party/gcc-6.4/include/c++/6/`（只读对拍，不在宿主编译）。本库面向 C++98 载体（`_M_reset`/`tag`/`_Index` 惰性区间等），C++14 常量表达式能力经 `CXX14_DETAIL_CONSTEXPR`（C++14 下为 `constexpr`，C++98/11 下为空）条件启用。

C++14 规范依据（N4140）：
- [pairs.pair] 20.3.2：`pair()`、`pair(const T1&, const T2&)`、转发 `pair(U1&&, U2&&)`、拷贝/移动 `pair(const pair&) = default` / `pair(pair&&) = default`、转换 `pair(const pair<U1,U2>&)` / `pair(pair<U1,U2>&&)` 为 `constexpr`；`pair(piecewise_construct_t, tuple<Args1...>, tuple<Args2...>)` **不是** `constexpr`；`operator=` 不是 `constexpr`。
- [pairs.spec] 20.3.6：`make_pair` 为 `constexpr`；6 个关系运算为 `constexpr`；`swap(pair&,pair&)` 不是 `constexpr`（C++14 无 `constexpr` swap）。
- [pair.piecewise] 20.3.5：`piecewise_construct_t` 的默认构造与 `constexpr piecewise_construct` 常量对象。
- [utility.arg.requirements]/[tuple.helper]：`get` 的 index/by-type 重载为 `constexpr`；`integer_sequence::size()` 在 C++14 为标准库 `constexpr` 成员函数（本库为静态成员 `size` 的既有契约，见 §5 B-3）。

## 2. 常量表达式指派（constexpr/auto/返回类型审计）

审计方法：逐行对照头文件 + GCC 6.4 参考实现 + C++14 标准文本，必要时用宿主 `libstdc++15` 的 `std::pair`/`std::get`/`std::make_pair`/`std::piecewise_construct` 做 oracle 探针（`/tmp/cxx14-116-build-worker3/std_oracle.cpp`）。

| # | 公开接口 | 位置（修后） | 标准要求 | 基线状态 | 处置 | 类 |
|---|---|---|---|---|---|---|
| 1 | `pair()` | `pair.hpp:575` | constexpr | 无 | 加 `CXX14_DETAIL_CONSTEXPR` | A |
| 2 | `pair(const T1&, const T2&)`（引用元素形参折叠 `A&` 的 C++98 载体形态） | `pair.hpp:579` | constexpr | 无 | 加 | A |
| 3 | `pair(tag<U1>, tag<U2>)` | `pair.hpp:591` | constexpr（C++14 转发构造） | 无 | 加 | A/B |
| 4 | `pair(tag<U1>, const T2&)` | `pair.hpp:602` | constexpr | 无 | 加 | A/B |
| 5 | `pair(const T1&, tag<U2>)` | `pair.hpp:614` | constexpr | 无 | 加 | A/B |
| 6 | `pair(const pair&)`（C++98 等价：元素不可拷贝时形参退化为 `pair&`） | `pair.hpp:629` | constexpr | 无 | 加 | A |
| 7 | `explicit pair(const tag<pair<_T1,_T2>>&)`（C++14 `pair(pair&&)` 的 tag 载体） | `pair.hpp:644` | constexpr | 无 | 加 | A/B |
| 8 | 隐式转换 `pair(const pair<U1,U2>&)` | `pair.hpp:660` | constexpr | 无 | 加 | A |
| 9 | 显式转换 `pair(const pair<U1,U2>&)` | `pair.hpp:675` | constexpr | 无 | 加 | A |
| 10 | `pair(const std::pair<U1,U2>&)`（std 互操作构造） | `pair.hpp:738` | 本库扩展（C++98 双类型互操作） | 无 | 加 | A/B |
| 11 | `make_pair` | `pair.hpp:762` | constexpr | 无 | 加 | A |
| 12–17 | `==`、`!=`、`<`、`<=`、`>`、`>=` | `pair.hpp:774/781/788/796/803/810` | constexpr | 无 | 加 | A |
| 18–23 | `get<I>(pair&/const pair&/pair&&)`（index） | `utility.hpp:224/232/240` | constexpr（3 重载） | 无 | 加 | A |
| 24–27 | `get<T>(pair&/const pair&/pair&&/const pair&&)`（by-type） | `utility.hpp:261/268/275/282` | constexpr（4 重载） | 无 | 加 | A |
| 28–29 | `get<T>(pair&/const pair&)`（tag 载体 by-type） | `utility.hpp:292/301` | C++14 无 tag 载体；本库 C++98 载体扩展 | 无 | 加（见 §5 B-1） | B |
| 30 | `piecewise_construct_t::piecewise_construct_t()` | `utility.hpp:71` | 可常量初始化（GCC 6.4 `stl_pair.h:76` 为 `explicit ... = default` 隐式 constexpr） | 无 | 加 `CXX14_DETAIL_CONSTEXPR`（原 `explicit ... {}`） | A |
| 31 | `piecewise_construct` 常量对象 | `utility.hpp:73-74` | constexpr | 无 | 加 `CXX14_DETAIL_CONSTEXPR`（`static ... const`，保持内部链接） | A |
| 32 | `operator=`、`pair::swap`、`swap(pair&,pair&)` | `pair.hpp:692/708/719/749` | 非 constexpr | 无 | 不改（C++17/20 才 constexpr；见 §5 B-4） | — |
| 33 | `pair(piecewise_construct_t, tuple…)` | 不提供 | 标准有、本库不提供 | 无 | 不改；负向测试保持 | — |
| 34 | `integer_sequence::size`、`seq_at::value` | `index_sequence.hpp:145/189` | 常量表达式 | 已满足（静态数据成员 + `const` 定义） | 不改；补常量表达式对拍 | B-3 |
| 35 | `make_integer_sequence`/`index_sequence`/`index_sequence_for`/`seq_at` | `index_sequence.hpp:155/164/171/181/189` | 编译期类型计算 | 已满足 | 不改 | — |
| 36 | `tag<T>` 构造/`get()`、`move`/`forward` 的 tag 路径 | `move.hpp` | 本库 C++98 载体边界 | 不可常量求值（`mutable _M_ptr` + `addressof` 非 constexpr） | 不改（worker-8 判定 B，见 §5 B-1） | B |
| 37 | `exchange` | `move.hpp` | C++14 非 constexpr | 无 | 不改（GCC 6.4 `utility:249-255` 无 constexpr；C++20 才加） | B-4 |

`auto` 审计：本模块公开接口 0 处 `auto` 返回（全部显式返回类型：`T&`/`const T&`/`T&&`/`const T&&`、`pair<…>`、`bool`、`::std::size_t`）。新增常量表达式属性不改变任何返回类型；`pair` 的 tag `get` 返回 `_M_value_type&`（即 `T&`），`std` oracle 确认 `std::get<0>(const pair&)` 返回 `const T&`，本库 `get` 返回值类型与既有契约一致。

## 3. 改动清单

### 3.1 `include/cxx14/detail/container/pair.hpp`（+73/−59）

在文件既有 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>` 下，为 19 处函数加 `CXX14_DETAIL_CONSTEXPR`：

- 10 个构造函数（默认/二元/3 个 tag 转发载体/拷贝/tag 移动/隐式转换/显式转换/std 互操作）——行 575、579、591、602、614、629、644、660、675、738；
- `make_pair`——行 762；
- 6 个关系比较——行 774、781、788、796、803、810；
- 2 个内部引用解包 helper `__pair_unwrap_ref`——行 340、347（使 tag 载体构造可参与常量求值）。

未改动：`operator=`、`pair::swap`、`swap(pair&,pair&)`（标准非 constexpr）；piecewise 构造（本库不提供）；比较仍为同型 `pair` 的 6 个运算符（C++14 标准 [pairs.spec] 即同型；GCC 6.4 `stl_pair.h:434-465` 同样同型，C++20 才有异构比较）。`pair.hpp` 行数 818。

### 3.2 `include/cxx14/utility/utility.hpp`（+34/−23）

- 新增 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`（使用共享平台头，未修改该头）。
- 23 处加 `CXX14_DETAIL_CONSTEXPR`：
  - 9 个公开 `get` 重载——行 224、232、240（index 3 重载）、261、268、275、282（by-type 4 重载）、292、301（tag 载体 by-type 2 重载）；
  - 6 个内部右值解包 helper——行 176、184、193、200、207、214；
  - 6 个 `__pair_get<N>` 静态成员——行 108、115、122、136、143、150；
  - `piecewise_construct_t` 默认构造——行 71（`explicit CXX14_DETAIL_CONSTEXPR piecewise_construct_t() CXX14_DETAIL_NOEXCEPT {}`）；
  - `piecewise_construct` 常量对象——行 73–74（`static CXX14_DETAIL_CONSTEXPR const piecewise_construct_t piecewise_construct = piecewise_construct_t();`，保留 `static` 内部链接）。
- 接口形态不变：`piecewise_construct_t` 仍为 `explicit` 默认构造，`piecewise_construct` 类型仍为 `const piecewise_construct_t`。
- 注释更新：头部“1.1.6”说明与 `get` 契约备注。`utility.hpp` 行数 319。

### 3.3 `tests/cxx14/utility/utility_cxx14_constexpr_test.cpp`（新增，332 行）

纯 C++14 常量表达式测试，遵循 `tests/cxx14/README.md`：
- 只含本库公开聚合头 + std + gtest + 条件 `<type_traits>`/`<utility>`（`#define CXX14_TEST_HAVE_TYPE_TRAITS` 内部宏，无平台宏、无 `#if` 语义分支、无 `cxx14::detail::` 访问、无 `using namespace std`）；
- 文件级 45 处 `static_assert`（编译期证明）+ 4 个 `TEST`（含运行时 finalization 与常量表达式结果核对）；
- 覆盖：pair 全部构造、`make_pair`、6 比较、9 个 `get` 重载（含 `const`/rvalue/类型返回验证）、`tuple_size`/`tuple_element`、`piecewise_construct` 常量性与对象同一性、`integer_sequence`/`seq_at`/`index_sequence` 常量表达式对拍、std oracle 对拍（`std::pair`/`std::make_pair`/`std::get`/`std::piecewise_construct`）；
- 反向边界（编译期断言的负向形态）：`tag` 路径不做 `static_assert` 常量求值（B-1）；不要求 piecewise 构造（标准不存在）；不要求 `swap`/`operator=` 常量求值；
- 文件头 SPDX：`GPL-3.0-or-later WITH GCC-exception-3.1`；未改动既有 `tests/cxx14/utility/utility_cxx14_noexcept_test.cpp` 与其他测试。

## 4. 验证（真实执行）

所有验证使用独立临时路径 `/tmp/cxx14-116-build-worker3`，未运行/未并发使用 `build-1.1.6`；未修改共享构建文件。命令均在仓库根 `/home/wpx/桌面/tmp/cxx14-111-base` 执行（编译产物在临时目录）。

| 验证项 | 命令摘要 | 结果 |
|---|---|---|
| 新测试严格编译（g++ C++14） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -fsyntax-only tests/cxx14/utility/utility_cxx14_constexpr_test.cpp` | 退出 0，无警告（首次暴露 `EXPECT_EQ(0, seq_at<…,0>::value)` 的 `-Werror=sign-compare`，改 `static_cast<std::size_t>` 后通过） |
| 新测试严格编译（clang++ C++14） | `clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -fsyntax-only …` | 退出 0，无警告 |
| 新测试链接运行（g++ C++14） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include tests/cxx14/utility/utility_cxx14_constexpr_test.cpp /tmp/cxx14-116-build-worker3/gtest-all.o /tmp/cxx14-116-build-worker3/gtest_main.o -lpthread -o /tmp/cxx14-116-build-worker3/utility_cxx14_constexpr_gcc && ./utility_cxx14_constexpr_gcc` | 4/4 PASS |
| 新测试链接运行（clang++ C++14） | 同上，clang++ 构建 | 4/4 PASS |
| 既有 `tests/cxx14/utility/*` 运行 | `utility_cxx14_noexcept_test.cpp`（6 TEST）、`utility_cxx14_trait_parity_test.cpp`（1 TEST），g++/clang++ C++14，链接同临时目录 `gtest-all.o`/`gtest_main.o` | 7/7 PASS（两种编译器） |
| 既有 `tests/unit/utility/*` 运行（C++98） | 12 个既有单测 TU（const_volatile/ conversion/ exchange/ get/ index/ index_large/ make_pair/ pair/ pair_tag/ ref_value/ special_members/ utility_noexcept），`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include` + `gtest-all98.o`/`gtest_main.o`（gtest 作系统头避免其 C++98 告警） | 12 TU 编译通过，68 TEST 全 PASS（g++ 与 clang++） |
| 负向测试（C++98） | `tests/negative/utility/` 12 个文件，`g++/clang++ -std=c++98 -fsyntax-only -Iinclude`（期望失败编译） | g++ 12/12、clang++ 12/12 符合预期（编译失败） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module utility --gate` | 16/16 扫描通过，0 violation |
| C++98 兼容冒烟（严格警告） | `/tmp/cxx14-116-build-worker3/smoke98.cpp`（assert 版：pair 构造/比较、make_pair、get、swap、move、exchange、piecewise 常量对象），`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` 编译并运行 | 两种编译器退出 0（assert 全过，无输出） |
| C++11 运行冒烟 | 同一 `smoke98.cpp` 以 `g++/clang++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` 编译并运行 | 两种编译器退出 0（`CXX14_DETAIL_CONSTEXPR` 展开为空，行为不变） |
| std oracle 探针 | `/tmp/cxx14-116-build-worker3/std_oracle.cpp`：`constexpr std::pair`、`std::get`、`std::make_pair`、比较、`std::piecewise_construct` 同一性/地址；`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` | 两种编译器均退出 0；确认 `std::piecewise_construct` 为常量对象、`std::get<0>(const pair&)` 返回 `const int&`、piecewise pair 构造在 libstdc++15 C++14 下**不可**常量求值；据此定稿测试断言 |
| 行数/改动量复核 | `wc -l`、`grep -c CXX14_DETAIL_CONSTEXPR`、`git diff --stat -- include/cxx14/detail/container/pair.hpp include/cxx14/utility/utility.hpp`、`git diff --check` | 332 行 / 45 `static_assert` / 4 TEST；pair.hpp +73/−59（19 处代码标注 + 1 注释）、utility.hpp +34/−23（23 处代码标注 + 1 注释）；无空白错误 |

未执行：完整 `build-1.1.6` 配置/ctest（brief 要求由 lead 统一执行；新测试文件按 `tests/CMakeLists.txt` 的 `tests/cxx14/*/*_test.cpp` GLOB 自动纳入，重跑 cmake 后生效）；GCC 6.4 实机编译（宿主机无 GCC 6.4，仅源码对拍）。

## 5. B 类（边界）与遗留

### B-1 `tag<T>` 载体路径常量求值（跨模块，worker-8/move 同源）

`utility.hpp` 的 tag 载体 `get` 已标 `constexpr`，但实际常量求值经 `tag<T>` 不可行：`tag::_M_ptr` 为 `mutable` 成员（`const_volatile_test.cpp:240-275` 的 `ConstRvalueCarrierSemantics` 契约依赖 const 载体 `_M_reset()` 经 `mutable` 置空）；`tag` 取址经 `cxx14::addressof`（`reinterpret_cast` 链），GCC 6.4 `std::addressof` 亦非 constexpr（`bits/move.h:135-136`）、6.4 无 `__builtin_addressof`。故 `move` 的 tag 分支、`fwd/forward` 的 rvalue/tag 载、`move_if_noexcept` tag 真分支无法常量求值（worker-8 已在 `move.hpp` 对平凡左值/数组/const 左值/volatile 左值/函数左值及 `move_if_noexcept` false 分支标 `CXX14_DETAIL_CONSTEXPR` 并加测试；见其 task-117 回复）。

本模块处置：不尝试常量求值 tag 路径（测试仅对非 tag 的 `pair`/`get` 路径做 `static_assert`）；`get(const tag<pair>&)` 保留 `constexpr` 标注（标准语义一致，C++98 载体为扩展）；在测试注释与本报告登记。**非 P0**：`pair` 读路径 `get(pair)` 与 `get(const pair&)` 均可常量求值（已 `static_assert` 验证）。

### B-2 C++98 / C++11 行为

`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 下展开为空，所有新增属性不生效，接口签名/返回类型/`noexcept` 不变；C++98 严格警告 + 运行时冒烟与 C++11 运行冒烟均通过。C++11 下 `constexpr` 语义较 C++14 严格（如 `pair` 转换构造、多返回语句限制），本库 1.1.6 的常量表达式保证以 **C++14** 模式为验收口径，不在 C++11 模式宣称常量表达式能力（brief 约定）。

### B-3 `integer_sequence` 的 `size` 形态与标准差异

本库 `integer_sequence::size` 是静态数据成员 `static const ::std::size_t size = tuple_size<_TL>::value;`（`index_sequence.hpp:145`，类外定义在第 148–149 行），而 C++14 标准/ libstdc++ 15 是 `static constexpr size_t size()` 成员函数（GCC 6.4 `utility:299` 为 `static constexpr size_t size()`）。这是既有公开契约（`docs/test-contract/utility.md` #32–#38、`tests/unit/utility/index_sequence_test.cpp` 取 `&seq::size` 与 `seq_at<…>::value`），本轮不改（改成员形态会破坏 ODR 取址契约与 C++98 兼容，属 1.1.6 范围外）。两者在常量表达式中等价（`integer_sequence<T, I...>::size == sizeof...(I)`、`seq_at<TL, I>::value`），已在新测试中用 `static_assert` 与 `std::make_index_sequence<3>::size()` 对拍。非 P0。

### B-4 标准中非 constexpr 的接口（本轮保持不标）

- `operator=`、`pair::swap`、`swap(pair&, pair&)`：C++14 非 constexpr（C++17/20 才加），保持原样（`-Werror` 下不加 `constexpr` 标注，避免误导）。
- `exchange`：C++14 非 constexpr（GCC 6.4 `utility:249-255` 无 constexpr；libstdc++15 仅 C++20+ 为 constexpr），保持原样。
- piecewise 构造：本库不提供 `pair(piecewise_construct_t, tuple…)`（依赖 tuple 模块），负向测试 `tests/negative/utility/pair_piecewise_ctor_not_provided.cpp` 保持；`piecewise_construct_t`/`piecewise_construct` 常量对象已提供并验证。

### P2（文档债，未改）

`docs/test-contract/utility.md` 记录公开头行数为旧值（`utility.hpp` 177 行→现 319 行、`index_sequence.hpp` 198 行→现 201 行）；本轮按 brief 不动 test-contract 文档，登记 P2 供 lead 统一更新。

## 6. 需要 lead 处理的共享改动

无。本次未修改 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG；无共享文件越界修改；未 `git commit`/切分支/改版本。新测试文件依赖 `tests/CMakeLists.txt` 既有 `tests/cxx14/*/*_test.cpp` GLOB，lead 全量配置时会自动纳入。

## 7. 结论

- 审计确认 utility 模块（含 `pair` 容器支撑层）在 C++14 下遗漏的常量表达式属性共 42 处代码位点（19 处在 `pair.hpp`、23 处在 `utility.hpp`），已全部按标准补齐；无 P0 缺陷。
- 新增/既有测试、负向测试、纯度门禁与 C++98/C++11 兼容冒烟均真实执行并通过；未发现回归。
- 遗留为 B 类边界（tag 载体、C++98/C++11 模式、`integer_sequence::size` 形态差异、标准非 constexpr 接口保持不标）与一处 P2 文档行数债，均不阻塞 1.1.6。
