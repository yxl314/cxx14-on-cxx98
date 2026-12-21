# iterator 模块 1.1.6 审查报告

- 模块：iterator（聚合头 `iterator.hpp`；`detail/iterator/addressof.hpp` 仅转发平台 addressof）
- 任务：`task-108`（owner worker-3，1.1.6 审查线程池）
- 分支 / 基线提交：`ver116/integration` @ `2874aec40b58312245180798fcce5c66e794d1f5`（只读）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.6 其它 worker 模块已有并发改动；本次仅改下列 3 个文件：
  - `include/cxx14/iterator/iterator.hpp`（+26/−12）
  - `tests/cxx14/iterator/iterator_cxx14_constexpr_test.cpp`（新增，482 行）
  - 新增本报告 `docs/验证/1.1.6/iterator.md`
- 结论：**P0 = 9 项（已落实）**——8 处公开接口缺 `constexpr`（数组 `begin/end/cbegin/cend`、泛型 `cbegin/cend`、`istream_iterator()`、`istreambuf_iterator()`），另 `istream_iterator` 手写拷贝构造按 N4140 24.6.1.1/5 应为平凡拷贝构造，已删除手写构造改由编译器隐式生成；**P1 = 0**；**B = 4 项**（§5）；**P2 = 1 项**（API 快照文档过期，§5）；`auto` 公开返回 0 处；返回类型审计无 P0。

## 1. 范围与基线

本模块对应 C++14 标准 [iterator.range] 24.7、[iterator.operations] 24.4.4、[iterator.iterator]（reverse/move/insert/stream 适配器）与 [stream.iterators] 24.6 的常量表达式接口：

- range access：容器 `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、数组 `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`、`std::valarray` 互操作 `begin/end/cbegin/cend`；
- 迭代器操作：`distance`/`advance`/`next`/`prev`；
- 适配器：`reverse_iterator`/`make_reverse_iterator`、`move_iterator`/`make_move_iterator`、`back_insert_iterator`/`front_insert_iterator`/`insert_iterator` 及 `back_inserter`/`front_inserter`/`inserter`；
- 流迭代器：`istream_iterator`、`ostream_iterator`、`istreambuf_iterator`、`ostreambuf_iterator`；
- 标签/traits：`iterator_tags`、`iterator_traits` 特化、`iterator_category_t`、`normalize_iterator_tag`（无函数体，不涉及 `constexpr`/返回类型）。

基线编译环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`；GCC 6.4 参考源码 `third_party/gcc-6.4/include/c++/6/`（只读对拍，不在宿主编译）。本库面向 C++98 载体（`CXX14_TYPEOF` 三档 range 探测、无 `decltype`/`auto` 返回），C++14 常量表达式能力经 `CXX14_DETAIL_CONSTEXPR`（C++14 下为 `constexpr`，C++98/11 下为空）条件启用；`noexcept` 经 1.1.5 的 `CXX14_DETAIL_NOEXCEPT` 体系保持不动。

C++14 规范依据（N4140，经 timsong-cpp n4140 在线文本逐条核对）：
- [iterator.range] 24.7：容器 `begin(C&)/begin(const C&)/end(C&)/end(const C&)` 与 `rbegin/rend/crbegin/crend` **非** `constexpr`；数组 `begin(T(&)[N])`/`end(T(&)[N])` 为 `constexpr ... noexcept`；泛型 `cbegin(const C&)`/`cend(const C&)` 为 `constexpr auto ... noexcept(noexcept(std::begin/std::end(c)))`；数组 `rbegin/rend` 非 `constexpr`；标准无数组 `cbegin/cend` 重载（由泛型 `cbegin/cend` 承接）。
- [iterator.operations] 24.4.4：`advance`/`distance`/`next`/`prev` 在 C++14 均**非** `constexpr`。
- [istream.iterator] 24.6.1.1：`istream_iterator()` 在 `T` 为 literal 类型时**必须**为 `constexpr` 构造（/1）；`istream_iterator(const istream_iterator&) = default`，`T` 为 literal 类型时必须为**平凡拷贝构造**（/5）、析构平凡（/7）。
- [istreambuf.iterator] 24.6.3：所有特化必须有**平凡拷贝构造、`constexpr` 默认构造（`noexcept`）、平凡析构**。
- [stream.iterators] 其余构造/操作、[reverse.iterators]、[move.iterators]、[insert.iterators] 在 C++14 无 `constexpr` 要求。

## 2. 常量表达式指派（constexpr/auto/返回类型审计）

审计方法：逐行对照 `iterator.hpp` + GCC 6.4 参考实现 + N4140 文本，并用宿主 `libstdc++15` 做 oracle/trait 探针（`/tmp/w3-iter/before.cpp`、`/tmp/w3-iter/traits_probe.cpp`、`/tmp/w3-iter/nx.cpp`）。

| # | 公开接口 | 位置（修后） | 标准要求 | 基线状态 | 处置 | 类 |
|---|---|---|---|---|---|---|
| 1 | `begin(T (&)[N])` | `iterator.hpp:2016` | constexpr（24.7） | 无 | 加 `CXX14_DETAIL_CONSTEXPR` | A（P0） |
| 2 | `end(T (&)[N])` | `iterator.hpp:2046` | constexpr（24.7） | 无 | 加 | A（P0） |
| 3 | 泛型 `cbegin(const C&)` | `iterator.hpp:2056` | constexpr + 条件 noexcept（24.7） | 无 | 加 `constexpr`；条件 noexcept 仍为 B-1（§5） | A（P0）/B |
| 4 | 泛型 `cend(const C&)` | `iterator.hpp:2073` | 同上 | 无 | 加 `constexpr`；条件 noexcept 仍为 B-1 | A（P0）/B |
| 5 | 数组 `cbegin(const T (&)[N])` | `iterator.hpp:2063` | N4140 无数组重载；语义等价泛型 `cbegin`（调 `std::begin(array)`，constexpr） | 无 | 加 | A/B（C++98 载体扩展） |
| 6 | 数组 `cend(const T (&)[N])` | `iterator.hpp:2079` | 同上 | 无 | 加 | A/B |
| 7 | `istream_iterator()` | `iterator.hpp:1458` | literal T 时 constexpr（24.6.1.1/1） | 无 | 加 `CXX14_DETAIL_CONSTEXPR` | A（P0） |
| 8 | `istream_iterator(const istream_iterator&)` | 隐式生成（注释 `:1466-1470`） | literal T 时平凡拷贝构造（24.6.1.1/5）、析构平凡（/7） | 手写拷贝构造，非平凡 | 删除手写构造，隐式生成（C++14 下同时平凡/constexpr/noexcept） | A（P0） |
| 9 | `istreambuf_iterator()` | `iterator.hpp:1646` | constexpr noexcept（24.6.3） | 无 constexpr（noexcept 1.1.5 已补） | 加 `constexpr`，`noexcept` 保持 | A（P0） |
| 10 | 容器 `begin/end` 4 重载 | `iterator.hpp:1996/2006/2026/2036`（返回型行） | 非 constexpr（24.7；宿主仅 C++17 `_GLIBCXX17_CONSTEXPR`） | 无 | 不改 | A（非 constexpr） |
| 11 | 容器/数组 `rbegin/rend/crbegin/crend` | `iterator.hpp:2129-2200` | 非 constexpr（24.7） | 无 | 不改（1.1.5 P2-1 现代 C++17 强化仍按 C++14 基线锁定） | A（非 constexpr） |
| 12 | `valarray` 互操作 `begin/end/cbegin/cend` | `iterator.hpp:2093-2120` | N4140 无；GCC 6.4/宿主均非 constexpr | 无 | 不改 | A（非 constexpr） |
| 13 | `distance`/`advance`/`next`/`prev` | `iterator.hpp:475/555/568/579` | 非 constexpr（24.4.4；宿主仅 C++17 强化） | 无 | 不改 | A（非 constexpr） |
| 14 | `reverse_iterator`/`make_reverse_iterator`、`move_iterator`/`make_move_iterator` | `iterator.hpp:611-916/1223-1430` | 非 constexpr（GCC 6.4 仅 `__normal_iterator` 默认构造 constexpr；`make_*` 宿主 C++17 才 constexpr） | 无 | 不改 | A（非 constexpr） |
| 15 | 插入迭代器（`back/front/insert` + `*_inserter`） | `iterator.hpp:915-1218` | 非 constexpr | 无 | 不改 | A（非 constexpr） |
| 16 | `ostream_iterator`/`ostreambuf_iterator`、`istream_iterator(istream_type&)`/`istreambuf_iterator` 其余构造与全部操作符 | `iterator.hpp:1432-1818` | 非 constexpr（24.6.2/24.6.4；24.6.1.1/3、24.6.3 其余构造） | 无 | 不改 | A（非 constexpr） |

`auto` 审计：本模块公开 API **0 处** `auto`/`decltype(auto)`/尾置返回；range access 的返回型经 `__range_begin_result`/`__range_const_begin_result` 等 SFINAE 特征（成员 `begin()/end()` 三档探测，C++98 载体用 `CXX14_TYPEOF`）显式给出。新增常量表达式标注不改变任何返回类型。

返回类型审计（对照 N4140 与 std，详见新测试 `decltype`/`is_same` 断言）：
- 数组 `begin/end` 返回 `T*`、`cbegin/cend` 返回 `const T*`，与 std 逐项同型；非 const 数组 `begin` 返回 `int*`（非 `const int*`）；泛型 range access 与 std 同型（`decltype` 对拍）。
- 后置 `++`：`reverse_iterator`/`move_iterator`/`back_insert_iterator`/`front_insert_iterator`/`istream_iterator`/`istreambuf_iterator` 按值返回；`insert_iterator`/`ostream_iterator`/`ostreambuf_iterator` 按引用返回（`N4140 24.5.2.1/3/5、24.6.2/24.6.4` 与 GCC 6.4 一致）。`istreambuf_iterator` 后置 `++` 按标准可返回 exposition-only `proxy`，本库按既有契约按值返回 `istreambuf_iterator`（1.1.5 未改，本轮不改）。
- `make_reverse_iterator`/`make_move_iterator` 返回对应适配器值类型；`istream_iterator::operator*` 返回 `const T&`、`operator->` 返回 `const T*`（DR 2188 经 `detail::iterator::__addressof` 绕过用户重载 `operator&`）；`istreambuf_iterator::operator*` 按值返回 `char`。
- 未发现返回类型 P0。

## 3. 改动清单

### 3.1 `include/cxx14/iterator/iterator.hpp`（+26/−12；修后 2207 行，基线 2193 行）

- `:59` 新增 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`（使用共享平台头，未修改该头）。
- `:1458` `CXX14_DETAIL_CONSTEXPR istream_iterator()`（含 N4140 24.6.1.1/1 说明注释 `:1456-1457`）。
- 删除手写 `istream_iterator(const istream_iterator&)`，改由编译器隐式生成（注释 `:1466-1470` 记录 N4140 24.6.1.1/5 的平凡拷贝要求与“不与宿主 std 比该 trait”的原因）。
- `:1646` `CXX14_DETAIL_CONSTEXPR istreambuf_iterator() CXX14_DETAIL_NOEXCEPT`（noexcept 保持 1.1.5 结果）。
- `:1853-1859` 新增 range access 的 `constexpr` 分类注释（数组 `begin/end` 与泛型 `cbegin/cend` 为 constexpr；容器/数组 rbegin 系与 valarray 非 constexpr；宿主 `std::begin` C++14 非 constexpr 故泛型 `cbegin/cend` 常量求值用局部 constexpr range 验证）。
- 6 处 range access 加 `CXX14_DETAIL_CONSTEXPR`：数组 `begin` `:2016`、数组 `end` `:2046`、泛型 `cbegin` `:2056`、数组 `cbegin` `:2063`、泛型 `cend` `:2073`、数组 `cend` `:2079`。
- 未改动：容器 `begin/end/rbegin/rend/crbegin/crend`、数组 `rbegin/rend/crbegin/crend`、valarray 四重载、`distance/advance/next/prev`、`reverse/move/insert` 迭代器、`ostream/ostreambuf` 迭代器、`make_*`、`istream_iterator` 非默认构造与全部操作符、`istreambuf_iterator` 其余成员；`noexcept` 规格全部保持 1.1.5 状态；`detail/iterator/addressof.hpp` 未改。

### 3.2 `tests/cxx14/iterator/iterator_cxx14_constexpr_test.cpp`（新增，482 行）

纯 C++14 常量表达式测试，遵循 `tests/cxx14/README.md`：
- 只含本库公开聚合头 + std + gtest；无 `#if`/平台宏/`CXX14_*` 测试宏、无 `cxx14::detail::` 访问、无 `using namespace std`；文件头 SPDX `GPL-3.0-or-later WITH GCC-exception-3.1`。
- 文件级 **54 处 `static_assert`** + **5 个 TEST**（共 72 条 `EXPECT_*`/`ASSERT_*`）；
- 覆盖：数组 `begin/end/cbegin/cend` 常量求值与 std 逐项对拍、返回型 `decltype` 同型、常量求值中读写局部数组；局部 `constexpr_range`/`typedef_range` 的泛型 `cbegin/cend` 常量求值与返回型；`istream_iterator` 字面类型/`constexpr` 默认构造/平凡拷贝/平凡析构/`nothrow` 拷贝/`operator*`/`operator->`/后置 `++` 返回型；`istreambuf_iterator` 字面类型/`constexpr` 默认构造/平凡拷贝/析构/返回型；非 constexpr 适配器（reverse/move/back/front/insert/ostream/ostreambuf）后置 `++` 按值/按引用返回型与 std 值类别对拍；5 个运行期 TEST 覆盖 range access、流迭代器与各非 constexpr 适配器行为及 std 对拍。
- 反向边界（编译期断言的负向形态）：泛型 `cbegin/cend` 不要求与 `std::cbegin(容器)` 做常量对拍（宿主 `std::begin` C++14 非 constexpr，B-1）；`istream_iterator` 平凡拷贝 trait 只按标准断言、不与宿主 std 对拍（B-2）；`istreambuf_iterator` 拷贝不做常量求值（mutable 成员，B-3）；非 constexpr 接口不做 `constexpr` 断言。
- 测试自身一次真实失败并修正：`it++` 与 `copy` 共享同一 `iss`，`++copy` 已消费 "8" 使 `it++` 读 EOF；改为独立 `istringstream iss_post("7 8")` 后通过（最终测试中保留该注释）。
- 未改动既有 `tests/cxx14/iterator/*`、`tests/unit/iterator/*`、`tests/negative/iterator/*`。

## 4. 验证（真实执行）

所有验证使用独立临时路径 `/tmp/w3-iter`（gtest 目标文件由 g++/clang++ 各自构建；C++98 单测用单独 `-std=c++98` 构建的 `gtest98` 目标文件），未运行/未并发使用 `build-1.1.6`；未修改共享构建文件。命令均在仓库根 `/home/wpx/桌面/tmp/cxx14-111-base` 执行（编译产物在临时目录）。

| 验证项 | 命令摘要 | 结果 |
|---|---|---|
| 修复前基线探针（HEAD 头文件） | `git archive HEAD include \| tar -x -C /tmp/w3-iter/baseline`；`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -I/tmp/w3-iter/baseline/include -fsyntax-only /tmp/w3-iter/before.cpp` | g++ **13 条 error**、exit 1；clang++ **13 条 error**、exit 1（数组 4 处 + 泛型 cbegin/cend 2 处 + `istream_iterator` 非 literal 2 处 + `istreambuf_iterator` 非 literal 1 处，及对应 `static_assert` 4 条） |
| 修复后探针（当前头文件） | `g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude /tmp/w3-iter/before.cpp -o /tmp/w3-iter/before_$CXX && ./before_$CXX` | 两种编译器均退出 0、无警告，运行期输出 OK |
| 新测试严格编译（g++ C++14） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include tests/cxx14/iterator/iterator_cxx14_constexpr_test.cpp /tmp/w3-iter/gtest/gtest-all.o /tmp/w3-iter/gtest/gtest_main.o -lpthread -o /tmp/w3-iter/constexpr_g++ && ./constexpr_g++` | 退出 0，无警告；**5/5 PASS**（首跑 4/5，修共享流测试缺陷后 5/5） |
| 新测试严格编译（clang++ C++14） | 同上，clang++ 构建 | 退出 0，无警告；**5/5 PASS** |
| 既有 `tests/cxx14/iterator/*` 运行 | `iterator_cxx14_a5_noexcept_test.cpp`（3 TEST）、`iterator_cxx14_exact_traits_test.cpp`（1 TEST）、`iterator_cxx14_range_sfinae_test.cpp`（1 TEST），g++/clang++ C++14，链接同临时目录 gtest 目标文件 | 4 TU / 10 TEST **全 PASS**（两种编译器；含 a5 对 `!noexcept(cxx14::istream_iterator<int>())` 与容器 `cbegin/cend` B-1 的既有断言） |
| 既有 `tests/unit/iterator/*` 运行（C++98） | 15 个单测 TU（distance/advance、exact traits、insert iterators、move iterator、noexcept spec、range access、reverse iterator、stream iterators 等），`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include` + `/tmp/w3-iter/gtest98` 的 `gtest-all.o`/`gtest_main.o` | 两种编译器各 15 TU 编译通过，**80 TEST 全 PASS** |
| 负向测试（C++98） | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++ --gate`；`--cxx clang++` 同 | g++ **7/7 PASS**；clang++ **7/7 PASS**；FAIL 0 |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module iterator --gate` | 16 规则全 PASS、0 违规、退出 0（扫描 21 gtest TU、7 负向、3 helper 头、31 测试源；cxx14 标准模式 4 文件） |
| C++11 运行冒烟 | `/tmp/w3-iter/smoke11.cpp`（数组/vector `begin`、`cbegin`、`distance`），`g++/clang++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` 编译并运行 | 两种编译器退出 0（`CXX14_DETAIL_CONSTEXPR` 展开为空，C++11 可编译运行） |
| 宿主 trait/std oracle 探针 | `/tmp/w3-iter/traits_probe.cpp`、`nx.cpp`（`std::is_literal_type`、`is_trivially_copy_constructible`、`is_nothrow_copy_constructible`、`noexcept(std::istream_iterator<int>())`、`constexpr std::istream_iterator/std::istreambuf_iterator`、`std::cbegin(std::array)`、`std::cbegin(数组)`） | 确认：宿主 `is_literal_type<std::istream_iterator<int>>=1`、`is_trivially_copy_constructible=0`（`bits/stream_iterator.h:86` 手写 `_GLIBCXX_CONSTEXPR` 拷贝构造，偏离 N4140 24.6.1.1/5）、`is_nothrow_copy_constructible=1`；宿主 `noexcept(std::istream_iterator<int>())` 在 C++14 为 `true`（现代 `_GLIBCXX_NOEXCEPT_IF` 强化，a5 按 1.1.5 契约仍断言 `!noexcept`）；`is_literal_type<std::istreambuf_iterator<char>>=1`、trivial_copy/nothrow_copy/trivial_dtor 均 1；宿主 `std::cbegin(数组)` 常量求值 OK、`std::cbegin(std::array)` C++14 常量求值失败（`std::begin` 非 constexpr）、`constexpr` 拷贝 `istreambuf_iterator` 失败（mutable 成员）；据此定稿测试断言与 B 登记 |
| 行数/改动量复核 | `wc -l`、`grep -c`、`git diff --numstat`、`git diff --check` | `iterator.hpp` +26/−12（2207 行）；新测试 482 行 / 54 `static_assert` / 5 TEST / 72 断言；`git diff --check` 退出 0 |

未执行：完整 `build-1.1.6` 配置/ctest（brief 要求由 lead 统一执行；新测试文件按 `tests/CMakeLists.txt` 的 `tests/cxx14/*/*_test.cpp` GLOB 自动纳入，重跑 cmake 后生效）；GCC 6.4 实机编译（宿主机无 GCC 6.4，仅源码对拍）；MSVC 实机验证由 lead 三机验证统一执行。

> 1.1.6 预验证修正（lead，2026-12-21）：MSVC x64 `/O2` 在 `copy + back_insert_iterator` + `istream_iterator` 场景同样命中 `5,5,6` 别名代码生成缺陷（原 `CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG` 仅覆盖 x86）；已将能力宏判定扩展为 MSVC 全架构（宏名保留历史后缀），详见 `docs/验证/1.1.6-three-machine.md`。

## 5. B 类（边界）与遗留

### B-1 泛型 `cbegin/cend` 的常量求值依赖与条件 `noexcept`（跨 1.1.5 遗留）

- N4140 24.7 的泛型 `cbegin/cend` 为 `constexpr auto ... noexcept(noexcept(std::begin/std::end(c)))`；常量求值要求实参 range 的成员 `begin()/end()` 自身为 `constexpr`。宿主 libstdc++ 15 的容器 `begin/end` 与 `std::begin` 在 C++14 均非 constexpr（LWG 2325 于 C++17 才加），故 `std::cbegin(容器)` 不能做常量对拍；本库测试用局部 `constexpr_range`/`typedef_range`（成员 `begin/end` 为 constexpr）验证泛型 `cbegin/cend` 可常量求值，并用 `decltype` 与 std 对拍返回型。
- 条件 `noexcept` 为 1.1.5 已登记 B-1（`docs/验证/1.1.5/iterator.md`）：C++98 无 `decltype`/条件异常规范，容器泛型 `cbegin/cend` 仍为恒假 `noexcept`，a5 测试以 `!noexcept(cxx14::cbegin/cend(...))` 固化现状；本轮仅补 `constexpr`，不动 `noexcept`。非 P0。

### B-2 宿主 `std::istream_iterator` 的平凡拷贝构造偏离与 `noexcept` 强化

- N4140 24.6.1.1/5 要求 literal T 时 `istream_iterator` 拷贝构造平凡；本库删除手写拷贝构造后由编译器隐式生成，C++14 下平凡/constexpr/noexcept，`static_assert` 直接断言 `is_trivially_copy_constructible`、`is_trivially_destructible`、`is_nothrow_copy_constructible` 为真。
- 宿主 libstdc++ 15 的 `std::istream_iterator` 仍手写 `_GLIBCXX_CONSTEXPR` 拷贝构造（`bits/stream_iterator.h:86`），`is_trivially_copy_constructible=0`，偏离标准；故该 trait 只按标准断言、不与 std 对拍（测试注释与本报告登记）。
- 宿主 `noexcept(std::istream_iterator<int>())` 在 C++14 为 `true`（现代 libstdc++ 用 `_GLIBCXX_NOEXCEPT_IF` 强化，超出 N4140/GCC 6.4）；本库保持 1.1.5 契约（默认构造无 `noexcept`），既有 a5 断言 `!noexcept(cxx14::istream_iterator<int>())` 仍通过。该现代强化归 1.1.5 P2-1 已登记项，本轮不改。

### B-3 `istreambuf_iterator` 拷贝的常量求值边界

`istreambuf_iterator` 含 `mutable` 成员（`_M_sbuf`/`_M_c`），按 C++14 常量求值规则拷贝/读取不可行；宿主 `constexpr std::istreambuf_iterator<char>` 默认构造可常量求值、拷贝常量求值失败，与本库一致。本轮验证：字面类型、`constexpr` 默认构造、平凡拷贝构造、平凡析构、`noexcept` 拷贝；不要求拷贝常量求值。非 P0。

### B-4 C++98 / C++11 行为

`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 下展开为空，所有新增属性不生效，接口签名/返回类型/`noexcept` 不变；C++98 15 个单测 TU（80 TEST）严格警告编译运行通过，C++11 冒烟通过。C++11 下 `constexpr` 语义较 C++14 严格（多返回语句/循环等限制），本库 1.1.6 的常量表达式保证以 **C++14** 模式为验收口径，不在 C++11 模式宣称常量表达式能力（brief 约定）。

### P2（文档/快照债，未改）

`docs/API分析/api-surface/target/iterator.md` 为旧快照：仍列出已删除的手写 `istream_iterator(const istream_iterator& __obj)` 构造行（`iterator.hpp:1381`），且整体行号已过期（本次改动 +14 行）。该文件由离线工具 `tools/api_surface.py` 生成、非强制门禁；按 brief 不改根文档/快照，登记供 lead 统一重新生成。`docs/test-contract/iterator.md` 无 `iterator.hpp` 行号引用，本轮无需更新；1.1.5 报告为历史记录不改。

## 6. 需要 lead 处理的共享改动

无共享头/构建/根文档改动：未修改 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG；未 `git commit`/切分支/改版本。新测试文件依赖 `tests/CMakeLists.txt` 既有 `tests/cxx14/*/*_test.cpp` GLOB，lead 全量配置时自动纳入。跨模块提示：`istream_iterator` 拷贝构造由手写改为隐式后，`api_inventory` 顶层（命名空间级）API 不受影响，但 `docs/API分析/api-surface/target/iterator.md` 快照需按 §5 P2 重新生成；如需在 `docs/test-contract/iterator.md` 增补 constexpr 契约行，建议由 lead 统一处理。

## 7. 结论

- 审计确认 iterator 模块在 C++14 下遗漏的常量表达式属性共 8 处（数组 `begin/end/cbegin/cend`、泛型 `cbegin/cend`、`istream_iterator()`、`istreambuf_iterator()`），并确认 `istream_iterator` 手写拷贝构造违反 N4140 24.6.1.1/5 的平凡拷贝要求，均已按标准修复；`auto` 公开返回 0 处，返回类型审计无 P0。
- 新增/既有 cxx14 测试、C++98 单元测试、负向测试、纯度门禁与 C++11 兼容冒烟均真实执行并通过；修复前基线探针（g++/clang++ 各 13 条 error）与修复后探针（exit 0）形成前后对照，未发现回归。
- 遗留为 B 类边界（泛型 `cbegin/cend` 常量求值依赖与条件 noexcept、宿主 `istream_iterator` 平凡性/`noexcept` 强化、`istreambuf_iterator` 拷贝常量求值边界、C++98/C++11 模式）与一处 P2 API 快照文档债，均不阻塞 1.1.6。
