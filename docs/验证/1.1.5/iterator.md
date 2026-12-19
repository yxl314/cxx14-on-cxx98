# 1.1.5 iterator：noexcept / throw / 异常规范审计

- **模块**：`iterator`（`include/cxx14/iterator/iterator.hpp`，单头 + `CMakeLists.txt`；无 `detail/iterator/**` 拆分子头，全部实现与 range 访问 helper 均在本头内）
- **基线**：`84acc17ae`（分支 `ver115/iterator`）；本机：Ubuntu 24.04 aarch64，g++ 13.3.0，clang++ 18.1.3（仅此两编译器可用）；**G3 铁面整改**：worktree `/home/honor/桌面/tmp/cxx14-iron-worktrees/g3` / 分支 `ver115/iron-g3` / 基线 `b81b27b5f`（见 §8）
- **参考**：`third_party/gcc-6.4/include/c++/6/{iterator,bits/stl_iterator.h,bits/stl_iterator_base_funcs.h,bits/stl_iterator_base_types.h,bits/stream_iterator.h,bits/streambuf_iterator.h,bits/range_access.h}`；C++14 标准 N4140（timsong-cpp n4140）相关条款；宿主 g++13 `-std=c++14` 的 `std::` 仅作对拍 oracle，与参考/N4140 不一致的现代强化项按 P2 登记，不改参考口径。
- **交付**：本报告 + `tests/cxx14/iterator/iterator_cxx14_a5_noexcept_test.cpp` + `tests/unit/iterator/noexcept_spec_test.cpp` + `include/cxx14/iterator/iterator.hpp` 10 处声明加 `throw()`；G3 整改新增 `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp`、`tests/cxx14/iterator/iterator_cxx14_range_sfinae_test.cpp`，并重写 A5 TU（§8）。

## 1. 审计口径与 P 级定义（沿用 `接口属性审查范围.md` §3.1/§3.3 与 `docs/1.1.5计划书.md`）

- **P0**：C++14 无条件 `noexcept`（或标准 `noexcept(true)` 析构/拷贝）被参考实现/GCC 6.4 明确声明而本库缺失，且体内确无可抛操作 → 必须补，统一写 `throw()`（C++98/11+ 同一可观测口径，C++14 下 `noexcept(expr)` 为真；不引入 C++11 关键字，旧档零新警告）。
- **P1**：可静态确认但要改语义/签名/布局的项 → 登记不改。
- **B（条件 noexcept 不可表达）**：N4140 要求 `noexcept(条件)`，而 C++98 无 `noexcept` 运算符/`decltype`，无法写条件异常规范 → 登记，不得写成无条件 `throw()`（会违 A/B 真实性红线）。
- **P2**：现代 libstdc++（GCC 13）按 C++17 强化、但 N4140 与 GCC 6.4 均未声明的 noexcept；以及 C++17 设施 → 仅登记并固化参考值。
- **C**：C++17 及以后设施（既有 `size/empty/data` 非成员、`initializer_list` range 重载）→ 既有负向测试覆盖，本版不新增实现。

## 2. C++14 规范清单与对照表

### 2.1 公开面 noexcept 载体盘点（N4140 与 GCC 6.4 逐条核对）

| API 组 | N4140 条款 | GCC 6.4 参考位置 | 标准异常规范 | 修复前本库 | 审计结论 |
|---|---|---|---|---|---|
| `istreambuf_iterator` 默认/`istream&`/`streambuf*` 构造 | [istreambuf.iterator] 24.6.3 | `bits/streambuf_iterator.h:102,112,116` `_GLIBCXX_USE_NOEXCEPT` | 无条件 `noexcept` | **缺**（`noexcept(...)=0`） | **P0×3** |
| `istreambuf_iterator` 拷贝构造、析构 | [istreambuf.iterator] p1/p2（trivial copy ctor、trivial dtor） | 同文件 `:106` `noexcept = default`、`:108` `~... = default` | `noexcept = default`（平凡） | 隐式成员自动 `noexcept(true)`（实测 copy=1、dtor=1） | **A 已满足**，不改 |
| `ostreambuf_iterator` `ostream&`/`streambuf*` 构造 | [ostreambuf.iterator] 24.6.4 | `bits/streambuf_iterator.h:241,245` | 无条件 `noexcept` | **缺** | **P0×2** |
| `ostreambuf_iterator::failed() const` | 同上 | `:275` | 无条件 `noexcept` | **缺** | **P0×1** |
| `ostreambuf_iterator` 拷贝/析构 | 隐式 | 隐式 | 平凡 `noexcept(true)` | 隐式 `noexcept(true)`（copy=1、dtor=1） | **A 已满足**，不改 |
| `istreambuf_iterator` 其余成员（`equal`/`operator*`/`++`/`operator==/!=`） | 24.6.3 | 同文件无 noexcept | 无 | 无 | 保持（探针 0=0） |
| `ostreambuf_iterator` 其余成员（`operator=`/`*`/`++`/`_M_put`） | 24.6.4 | 同文件无 noexcept | 无 | 无 | 保持（探针 0=0） |
| `istream_iterator` 全部构造/操作 | [stream.iterators] 24.6.1 | `bits/stream_iterator.h` 0 处 noexcept | 无 | 无 | 保持；现代 std 强化=P2 |
| `ostream_iterator` 全部构造/操作 | [stream.iterators] 24.6.2 | 同上 0 处 | 无 | 无 | 保持；现代 std 强化=P2 |
| 数组 `begin(T(&)[N])`、`end(T(&)[N])` | [iterator.range] 24.7（`constexpr ... noexcept`） | `bits/range_access.h`（GCC 6.4 实现遗漏 noexcept，N4140 明确要求） | 无条件 `noexcept` | **缺** | **P0×2**（按标准与 `noexcept` 可观测性补，GCC6.4 漏标注不照抄） |
| 数组 `cbegin/cend(const T(&)[N])` | [iterator.range]（`cbegin/cend` 条件 `noexcept`；对数组 `std::begin/std::end` 为 `noexcept`，条件恒真） | `bits/range_access.h`（GCC6.4 仅泛型条件版，无数组重载；本库数组重载按直接返回指针实现，条件恒真） | 恒真 `noexcept` | **缺** | **P0×2** |
| 容器泛型 `cbegin(const C&)`、`cend(const C&)` | [iterator.range] 24.7 | `bits/range_access.h:116,127` `noexcept(noexcept(begin(c)))` | **条件** `noexcept` | 无 | **B**（C++98 不可表达条件规范；见 §4） |
| 容器泛型 `begin/end/rbegin/rend/crbegin/crend` | [iterator.range] 24.7 | `bits/range_access.h` 无 noexcept | 无 | 无 | 保持（探针全 0=0） |
| 数组 `rbegin/rend/crbegin/crend` | [iterator.range] 24.7 | `bits/range_access.h` 无 noexcept（N4140 数组 rbegin/rend 亦无） | 无 | 无 | 保持；现代 std 强化=P2 |
| `std::valarray` 互操作 `begin/end/cbegin/cend` | N4140 [iterator.range] 无 valarray 条目 | `bits/range_access.h` `_GLIBCXX20_CONSTEXPR` 前向声明无 noexcept | 无 | 无 | 保持；现代 std 强化=P2 |
| `reverse_iterator` 全部成员与 `make_reverse_iterator` | [reverse.iterators] 24.5.1 | `bits/stl_iterator.h` 97–220 无 noexcept | 无 | 无 | 保持；现代 std 强化=P2 |
| `move_iterator` 全部成员与 `make_move_iterator` | [move.iterators] 24.5.3 | `bits/stl_iterator.h` 无 noexcept | 无（平凡成员拷贝隐式 `noexcept(true)`） | lvalue/rvalue 拷贝 `noexcept=1`、转换构造 `=0`（与 GCC 6.4 一致） | 保持（G3 起以直接断言锁定，不作 std 对拍） |
| `back/front/insert_iterator` | [insert.iterators] 24.5.2 | 无 noexcept | 无 | 无 | 保持（探针全 0=0） |
| `distance/advance/next/prev` | [iterator.operations] | `bits/stl_iterator_base_funcs.h` 无 noexcept | 无 | 无 | 保持（探针 0=0） |
| `__normal_iterator` 及其比较/算术自由函数 | libstdc++ 内部设施 | `bits/stl_iterator.h:858–968` 多 `_GLIBCXX_NOEXCEPT` | （内部，非公开） | 本库按 C 类不提供 `std::iterator` 基类/内部设施 | 不适用；既有负向 `neg_iterator_base_not_provided.cpp` 锁定 |

> 说明：`include/cxx14/iterator/iterator.hpp` 修复前全头 **0 处** `noexcept`/`throw()`；修复后 10 处 `throw()`（全部 P0）。`detail/platform/compiler/*` 无 iterator 共享归属文件。

### 2.2 P0 修复清单（10 处声明，最小改动）

| # | 位置（修复后行号） | 声明 | 体内可抛性核对 | GCC 6.4 / N4140 依据 |
|---|---|---|---|---|
| 1 | `iterator.hpp:1635` | `istreambuf_iterator() throw()` | 仅初始化指针 `0` 与 `int_type`（`traits_type::eof()`，`int_type` 标量） | GCC6.4 `:102`；24.6.3 |
| 2 | `iterator.hpp:1639` | `istreambuf_iterator(istream_type& __s) throw()` | 调宿主 `__s.rdbuf()`（C++98 `basic_ios::rdbuf()` 不抛）+ 标量初始化 | GCC6.4 `:112`；24.6.3 |
| 3 | `iterator.hpp:1643` | `istreambuf_iterator(streambuf_type* __s) throw()` | 仅指针/标量初始化 | GCC6.4 `:116`；24.6.3 |
| 4 | `iterator.hpp:1761` | `ostreambuf_iterator(ostream_type& __s) throw()` | 宿主 `__s.rdbuf()` + 指针比较 `!_M_sbuf` | GCC6.4 `:241`；24.6.4 |
| 5 | `iterator.hpp:1765` | `ostreambuf_iterator(streambuf_type* __s) throw()` | 仅指针/标量初始化 | GCC6.4 `:245`；24.6.4 |
| 6 | `iterator.hpp:1795` | `bool failed() const throw()` | 返回 `bool` 成员 | GCC6.4 `:275`；24.6.4 |
| 7 | `iterator.hpp:1999` | `begin(_Tp (&__arr)[_Nm]) throw()` | 返回数组首指针（不抛） | N4140 24.7；GCC6.4 漏标注 |
| 8 | `iterator.hpp:2029` | `end(_Tp (&__arr)[_Nm]) throw()` | 指针算术 `__arr + _Nm`（不抛） | N4140 24.7；GCC6.4 漏标注 |
| 9 | `iterator.hpp:2045` | `cbegin(const _Tp (&__arr)[_Nm]) throw()` | 返回 `const` 首指针（不抛） | N4140 24.7 条件恒真；GCC6.4 无数组重载 |
| 10 | `iterator.hpp:2060` | `cend(const _Tp (&__arr)[_Nm]) throw()` | 指针算术（不抛） | 同上 |

- 其余任何成员**未加** `throw()`/`noexcept`（含 `operator*`、`operator++`、`operator=`、`equal`、比较/交换运算、reverse/move/insert/stream 迭代器、`make_*`、`distance/advance/next/prev`、valarray 重载、容器泛型 range access、数组 `rbegin/rend/crbegin/crend`、`__range_*` result 辅助）——它们体内有用户/宿主可抛调用或标准本无 noexcept；补齐即会造成“声称不抛但实际可抛”的假 A 并可能 `std::terminate`。G3 后本清单由 A5 的正向/负向直接断言与 `iterator_cxx14_exact_traits_test.cpp` 的 trait 断言锁定（§8）。
- 拷贝构造/析构未显式添加声明（`istreambuf_iterator` 拷贝隐式平凡、`ostreambuf_iterator` 无显式拷贝/析构声明）；实测 C++14 `noexcept(copy)=1`、C++98 `is_nothrow_copy_constructible=1`、`is_nothrow_destructible=1`，已满足 N4140 p1 的 `noexcept = default` 可观测语义，最小改动不重写为显式成员（避免影响 `is_trivially_copy_constructible` 等既有 trait）。

## 3. C++14 对拍矩阵与探针结果

探针目录：`/home/honor/桌面/tmp/cxx14-115-probes/iterator/`（不入库）：
- `gen_probe.py` → `probe_cxx14.cpp`：108 行同一表达式在 `cxx14::` 与 `std::` 下 `noexcept(...)` 逐行对比 + 7 行 nothrow trait 对比 + 1 条 `CXX14_TT_CXX11 == 1` 自检。
- `out_g.txt`（g++13 修复前基线）：**41 DIFF / TOTAL=108**；`out_g_fixed.txt`（g++13 修复后）：**20 DIFF**；`out_c_fixed.txt`（clang++18 修复后）：**20 DIFF**，与 g++13 修复后逐行一致。
- 修复覆盖 21 行 = 16 条表达式行（istreambuf 4 + ostreambuf 4 + 数组 begin/end/cbegin/cend × {非常量, 常量} 8）+ 5 条 trait 行（`is_nothrow_default_constructible<istreambuf>`、`is_nothrow_constructible<istreambuf, istream&/streambuf*>`、`is_nothrow_constructible<ostreambuf, ostream&/streambuf*>`）。
- 修复后 `istreambuf` 8 行（default/istream&/sb*/copy/equal/*/++pre/++post）、`ostreambuf` 5 行（2 ctor/copy/failed/=/`*`/`++` 中全部探针行）、数组 begin/end/cbegin/cend、以及抛/非抛/成员容器/empty range 的通用与范围访问行均 `cxx14 == std`。
- 修复后剩余 20 条 DIFF 全为现代 libstdc++（GCC 13）按 C++17 强化项；N4140 与 GCC 6.4 均无 noexcept → **P2**，测试按参考值锁定（见 §4/§5）：

| P2 组 | 行数 | cxx14 / std(GCC13) | N4140 / GCC 6.4 口径 |
|---|---|---|---|
| 数组 `rbegin/rend`（非常量/常量） | 4 | 0 / 1 | 24.7 与 GCC6.4 均无 noexcept（`crbegin/crend` 两侧 0=0） |
| `valarray` `begin/end/cbegin/cend` | 4 | 0 / 1 | N4140 无 valarray 条目；GCC6.4 前向声明无 noexcept |
| `reverse_iterator` 默认/1 参/拷贝/转换拷贝/`base()` | 5 | 0 / 1 | 24.5.1 与 GCC6.4 全无 noexcept（`*`/`->`/`[]`/`++`/`--`/`+`/`-` 两侧 0=0） |
| `istream_iterator` 默认构造 | 1 | 0 / 1 | 24.6.1 与 GCC6.4 无 noexcept（`(istream&)`/copy/`*`/`++` 两侧 0=0） |
| `ostream_iterator` 2 构造/拷贝/`*`/`++` | 5 | 0 / 1 | 24.6.2 与 GCC6.4 无 noexcept（`operator=` 两侧 0=0） |
| `is_nothrow_default_constructible<istream_iterator<int>>` | 1 | 0 / 1 | 同上（trait 行） |

> 现代 std 的 20 项强化属 C++17 P0031R0（`constexpr` + `noexcept` 范围访问/迭代器）/P0881 等后 C++14 修订；本库目标为 C++14，**不跟随**，避免把 C++17 语义混入 C++14 档。冻结参考值于 C++14 TU（`!noexcept(cxx14::...)` 断言 + 注释），现代 std 若继续扩大强化不影响本库参考口径。

### 3.1 旧编译器能力分档与 C++98 档核对

- 本机无真实 GCC 4.4.7/4.8.5/5.4/7/9/11 与 MSVC（任务禁止 ssh 远程）；旧档结论基于 `third_party/gcc-6.4` 参考文本、`include/cxx14/detail/platform/compiler/type_traits_probe.hpp` 分档规则与 1.1.4 多机记录，标注“未本机实测”。
- `throw()` 为 C++98 标准异常规范（P0 声明均不抛）；`__cplusplus >= 201103L` 档 `throw()` 等价 `noexcept(true)`（GCC/Clang 自 4.7/3.0 起；C++14 `noexcept(expr)` 为真，已由 g++13/clang18 `-std=c++14` 实测 16 行）。
- 修复后 C++98 探针（g++13 与 clang18 `-std=c++98` 实测 `base_cxx98.cpp`，两编译器输出一致）：
  - `istreambuf_iterator<char>`：`is_nothrow_default_constructible` 0→**1**、`is_nothrow_constructible<..., istream&>` 0→**1**、`<..., streambuf*>` 0→**1**、copy=1、dtor=1；
  - `ostreambuf_iterator<char>`：默认构造 0（类无默认构造，与 std 一致）、copy=1、dtor=1、`<..., ostream&>` 0→**1**、`<..., streambuf*>` 0→**1**；
  - 分档路径：GCC 4.4–4.9/经典档经 `__has_nothrow_constructor`/`__has_nothrow_*` 观测 `throw()`（预期同 g++13 C++98；MSVC 全内建同口径）；GCC 5–12 C++14 档由 type_traits 1.1.4 回退/内建观测（见 §6 风险 1）；Clang 3+/GCC10+ 逐项探测。
- 严格旗标语法检查（新增 2 TU，`-Wall -Wextra -Werror -pedantic-errors`）：g++13 / clang18 在 `-std=c++98`（unit）与 `-std=c++14`（cxx14 TU，带 CMake 注入能力宏）均 **0 诊断**；公开头 `-std=c++98` 严格检查 2/2 OK；无新增警告。
- **G3 整改（2026-12-19）**：本节旧编译器能力分档与 C++14 门控宏（`CXX14_EXPECT_TRAIT_*`、`CXX14_STD14_VALUE_EQ_IF`、`CXX14_TT_CXX11`、`CXX14_TT_EXACT_OR`、`CXX14_TEST_*` 等）已全部删除；C++98 测试只保留可在 C++98 严格成立的本库契约直接断言，5 项类类型 nothrow trait 与 6 项适配器构造/move-only trait 迁入 `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp` 无条件断言（§8）。

## 4. P1 / B 登记边界（登记不改）

- **P1：0 项**。
- **B（条件 noexcept 不可表达）：1 项**——容器泛型 `cbegin(const C&)`/`cend(const C&)`：N4140 24.7 为 `noexcept(noexcept(std::begin/std::end(c)))`；本库与 GCC 6.4 一样以 `typename C::const_iterator` 直接实现（C++98 无 `decltype`/条件异常规范，且需保持 C++98 可编译），无法表达条件规范。当前实现无 noexcept（`noexcept(cxx14::cbegin(vec))=0`），对“`begin` 不抛”的容器（现代 std/vector 为 `noexcept=true`）是保守假阴性；对可抛 `begin` 的容器与标准一致（`noexcept(...)=0`）。登记不改，待 `decltype`+条件 noexcept 成为目标语言档后再对齐；既有 C++14 TU 断言 `!noexcept(cxx14::cbegin/cend(...))` 固化 B 现状（不写成 A）；G3 后该项为直接断言，不依赖宿主 `std`。
- 未登记为 P0 的非无条件项：`istreambuf/ostreambuf` 的 `operator*`/`++`/`=`/`equal` 等标准无 noexcept；数组 `rbegin/rend/crbegin/crend` 标准无；reverse/move/insert/stream iterator 标准无；均为“无要求”，不是缺失。
- 既有 C 类（C++17 `size/empty/data` 非成员、`initializer_list` range 重载）不实现，`tests/negative/iterator/` 7 项既有负向继续覆盖；本版无新增负向（P0 为**补**声明，无“删除/禁止某 API”项；`throw()` 的负向面已由正向上界与“不得误加”的 C++14 `!noexcept(...)` 断言共同约束）。

## 5. P2 与测试补充

### 5.1 新增/修改文件

| 文件 | 类型 | 内容 |
|---|---|---|
| `include/cxx14/iterator/iterator.hpp` | 修复（10 行替换，+10/-10；1.1.5 首轮） | 10 处 P0 声明加 `throw()`；无行为/布局/签名改动（`throw()` 不参与重载决议与布局）；无新增 include/宏。G3 未改头文件 |
| `tests/cxx14/iterator/iterator_cxx14_a5_noexcept_test.cpp` | C++14 TU（1.1.5 新增；G3 重写） | G3 后 370 行：89 条 `static_assert`（44 条 `!noexcept` 负向、25 条 `noexcept(...)` 正向/标准强制项 parity、20 条 trait） + 40 条运行期 EXPECT + 3 TEST。覆盖：P0 表达式与 std parity、数组 begin/end/cbegin/cend、B 现状、20 条 P2 参考值、reverse/move/insert/stream/valarray/`make_*` 负向 noexcept、streambuf 读写与数组/容器 range 运行期行为；删除全部能力分档宏与 `support/cxx14_std14_checks.hpp` |
| `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp` | 新增 C++14 TU（G3） | 163 行；1 TEST、20 条 `static_assert`、8 条运行期 EXPECT。承接 C++98 中无法严格成立而迁出的 5 条 streambuf nothrow trait + 6 条适配器构造/move-only trait：5 条 streambuf nothrow 直接断言 + 5 条 `std` parity；4 条适配器 `is_constructible` 直接断言 + 4 条 parity；2 条 move-only 负向断言（另配运行期 EXPECT） |
| `tests/cxx14/iterator/iterator_cxx14_range_sfinae_test.cpp` | 新增 C++14 TU（G3） | 86 行；1 TEST、5 条 `static_assert`、7 条运行期 EXPECT。承接原 `hunt_ex_b9_b6_test.cpp` 被 `#if CXX14_TT_CXX11` 门控的 B9 非 range `begin/end` SFINAE 探针，改用 `decltype` 无条件精确断言 |
| `tests/unit/iterator/noexcept_spec_test.cpp` | C++98 unit TU（1.1.5 新增；G3 整改） | 4 TEST / 31 条 EXPECT（G3 前 36 条含 5 条门控类类型 trait；5 条迁入 exact_traits TU）。保留平凡拷贝/析构与 `ostreambuf` 无默认构造等可严格成立断言 + 行为测试 |
| `tests/unit/iterator/conversion_safety_test.cpp` | 既有 C++98 unit（G3 整改） | 7 TEST / 133 条 EXPECT（断言数不变）；6 条门控 trait 迁入 exact_traits TU；`is_convertible` 目标改用文件内 `host_istream_ref`/`host_ostream_ref`/`host_streambuf_ptr` 别名；9 处 `double` 字面量→整型隐式转换改为 `double` 变量传参（严格档 clang `-Wliteral-conversion`，仍测同一标准转换） |
| `tests/unit/iterator/traits_test.cpp` | 既有 C++98 unit（G3 整改） | 9 TEST / 121 条 EXPECT（断言数不变）；宿主 `std` 迭代器标签/容器/流迭代器类型改 `host_*` 别名、`std::ptrdiff_t`→`cxx14::ptrdiff_t`；断言语义不变 |
| `tests/unit/iterator/hunt_r2_adaptors_test.cpp`、`hunt_r2_operations_test.cpp`、`move_iterator_test.cpp`、`reverse_iterator_test.cpp`、`range_access_test.cpp`、`ref_boundary_test.cpp`、`special_members_test.cpp`、`stream_iterators_test.cpp`、`hunt_r2_edge_test.cpp`、`const_qualifier_test.cpp`、`distance_advance_test.cpp`、`insert_iterators_test.cpp` | 既有 C++98 unit（G3 整改） | 去断言内宿主 `std::` 依赖或中性化注释：`host_*` 别名、`cxx14::ptrdiff_t`/`cxx14::size_t`、字面量期望；断言数量与语义不变（无断言删除）；`hunt_r2_b_01_test.cpp` 断言行原本无 `std::`，未改 |
| `tests/regression/iterator/hunt_ex_b9_b6_test.cpp` | 既有 regression（G3 整改） | 删除 `#if defined(CXX14_TT_CXX11)` 分支、`CXX14_TEST_RANGE_BEGIN_SIZE/END_SIZE` 宏与 6 条门控探针断言（迁入 range_sfinae TU）；C++98 保留 B9 成员 range 行为与 B6 直接断言（2 TEST/37 EXPECT）；`std::distance` 对拍改 `cxx14::distance`；容器/标签改 `host_*` 别名 |
| `tests/negative/iterator/neg_iterator_base_not_provided.cpp`、`neg_reverse_iterator_proxy_arrow.cpp` | 既有负向（G3 整改） | `NEG-EXPECT` 增补 `unknown template name`（GCC/Clang 同一“未知模板名”语义的不同诊断措辞，无语义放宽；不绑定编译器名）；注释中性化 |
| `docs/验证/1.1.5/iterator.md` | 报告（更新） | 本文件；新增 §8 G3 铁面整改、§9 两编译器复核 |

> C++14 TU 命名/位置遵循 `tests/cxx14/README.md`（`tests/cxx14/<module>/<module>_cxx14_<topic>_test.cpp`，GLOB 自动注册；CTest 名 `cxx14_test_cxx14_iterator_iterator_cxx14_<topic>_test`；unit 自动注册为 `cxx14_test_unit_iterator_<name>_test`）。G3 后测试源码无 `#if` 平台/标准版本分支、无任何能力分档宏；C++14 TU 由 CMake 源码级 `-std=c++14` 编译。

### 5.2 不变式覆盖

- 正向 P0：A5 中 25 条 `noexcept(...)` 正向/标准强制项 parity 断言（istreambuf/ostreambuf 构造、`failed()`、数组 begin/end/cbegin/cend）+ 10 条 streambuf nothrow trait 直接断言 + 10 条同项 `std` parity；C++98 `noexcept_spec_test.cpp` 保留 4 条 `EXPECT_TRUE`（平凡拷贝/析构）+ 1 条 `EXPECT_FALSE`（ostreambuf 无默认构造）。
- 负向/防误加：A5 44 条 `!noexcept(...)` 断言（reverse/move/insert/stream、数组 rbegin/rend/crbegin/crend、valarray、容器 range、B 容器 cbegin/cend、操作符）确保不会把无条件 `throw()` 乱加到可抛/标准无 noexcept 的 API；`iterator_cxx14_exact_traits_test.cpp` 2 条 move-only 负向；C++98 unit 既有负向断言不变。
- 行为：streambuf 读写、数组/容器 8 个 range 函数返回值与解引用（C++14 + C++98 双层）；`iterator_cxx14_exact_traits_test.cpp` 8 条运行期 EXPECT；`iterator_cxx14_range_sfinae_test.cpp` 7 条运行期 EXPECT。

## 6. 验证命令与结果

> 以下 6.1 为 1.1.5 首轮审计阶段记录（历史）；G3 铁面整改后的复核见 6.2 与 §8/§9。

### 6.1 首轮审计阶段（历史）

```bash
# 配置（新构建目录，位于桌面 tmp，不入库）
cmake -G Ninja -S /home/honor/桌面/tmp/cxx14-115-worktrees/iterator \
      -B /home/honor/桌面/tmp/cxx14-115-builds/iterator \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DCXX14_ENABLE_CXX14_TESTS=AUTO
# → C++14 标准模式测试注册 14 个 TU；精确性探针：A3=1 A4_move=1 A4_nothrow=1
#   （配置目录 cxx14-115-builds/iterator 为 1.1.5 新建；行数 14 含本模块新增 1 个）

# 构建新增 2 target + 既有 iterator unit 全量（15 个 unit target + 1 个 cxx14 target）
ninja -C /home/honor/桌面/tmp/cxx14-115-builds/iterator -j2 \
  tests/cxx14_test_cxx14_iterator_iterator_cxx14_a5_noexcept_test \
  tests/cxx14_test_unit_iterator_noexcept_spec_test
ctest --test-dir /home/honor/桌面/tmp/cxx14-115-builds/iterator \
      -R "unit_iterator|iterator_iterator_cxx14" --output-on-failure
# → 100% tests passed, 0 tests failed out of 16
#   （15 unit：14 既有 + 新增不可抛/行为 4 tests；1 cxx14 A5：3 tests；标签 cxx14_module_iterator=16）

# 负向（既有 7 个 iterator 负向；本版无新增）
python3 tools/run_negative_tests.py --filter iterator
# → 9 项（含 iterator 目录 7 项），FAIL 0 项

# 严格旗标语法检查（新增 TU；gtest 为 -isystem，能力宏按 CMake 注入）
g++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors \
  -DCXX14_TEST_TT_A4_NOTHROW_EXACT=1 -DCXX14_TEST_TT_A3_EXACT=1 -DCXX14_TEST_TT_A4_MOVE_EXACT=1 \
  -I include -I tests -isystem third_party/googletest/include -isystem third_party/googletest \
  -fsyntax-only tests/cxx14/iterator/iterator_cxx14_a5_noexcept_test.cpp   # 0 诊断
clang++ -std=c++14 ... 同上                                              # 0 诊断
g++ -std=c++98 -Wall -Wextra -Werror -pedantic-errors -I include -I tests \
  -isystem third_party/googletest/include -isystem third_party/googletest \
  -fsyntax-only tests/unit/iterator/noexcept_spec_test.cpp               # 0 诊断
clang++ -std=c++98 ... 同上                                              # 0 诊断
g++/clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -fsyntax-only strict98.cpp # 2/2 OK

# 仓库门禁
python3 tools/test_purity.py --repo . --module cxx14             # 8 项，FAIL 0
python3 tools/check_license_headers.py --repo .                  # total=854 bad=0
python3 tools/check_test_includes.py --repo .                    # PASS（1052 条 cxx14 include，21 头）
python3 tools/check_contract_refs.py --repo . --module cxx14     # 5 项，FAIL 0
```

- **探针**：`/home/honor/桌面/tmp/cxx14-115-probes/iterator/` —— `gen_probe.py` 生成 `probe_cxx14.cpp`；`out_g.txt`（修复前 41/108 DIFF）、`out_g_fixed.txt` / `out_c_fixed.txt`（修复后 20/108，两编译器逐行一致）；`base_cxx98.cpp`（C++98 修复前后 trait 值）；`strict98.cpp`（严格 C++98 头编译）。
- **构建环境限制**：仅 g++13.3 / clang18 本机可测；旧编译器（GCC 4.4/4.8/5.4/7/9/11、Clang 3.4/3.8、MSVC）为静态推演，需跨机矩阵复核（预期全部 PASS：P0 为 `throw()` 标准异常规范，无条件且体不抛；C++98 unit 所锁 trait 走既有经典/探针档）。
- **未跑全量 327 测试**（任务要求仅模块相关）；既有 iterator 15 个 unit target + 本模块 C++14 target 全绿。

### 6.2 G3 铁面整改复核（当前，2026-12-19）

环境：Ubuntu 24.04 aarch64，`g++ 13.3.0`、`clang++ 18.1.3`、CMake 3.28.3；构建目录 `/home/honor/桌面/tmp/cxx14-iron-g3-build-gcc`、`/home/honor/桌面/tmp/cxx14-iron-g3-build-clang`（out-of-tree，不入库）。与 algorithm 共用同一 worktree/分支/提交。

```bash
WT=/home/honor/桌面/tmp/cxx14-iron-worktrees/g3
cmake -G Ninja -S "$WT" -B /home/honor/桌面/tmp/cxx14-iron-g3-build-gcc \
      -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_CXX14_TESTS=ON \
      -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror -pedantic-errors"
ninja -C /home/honor/桌面/tmp/cxx14-iron-g3-build-gcc -j2 $(cat /tmp/g3_targets.txt)
# 43 个 algorithm/iterator 目标（37 unit + 4 cxx14 + 2 regression）；0 警告 0 错误

ctest --test-dir /home/honor/桌面/tmp/cxx14-iron-g3-build-gcc \
      -R "unit_algorithm_|unit_iterator_|cxx14_algorithm_|cxx14_iterator_|regression_iterator_" \
      --output-on-failure -j2
# 100% tests passed, 0 tests failed out of 43

python3 tools/run_negative_tests.py --repo "$WT" --cxx g++ --jobs 2 --filter iterator
# 9 项，FAIL 0；clang++ 同（修 NEG-EXPECT 后）
```

- **GCC 严格档**：43 目标构建 0 警告 0 错误；ctest **43/43 PASS**，其中 iterator **20/20**（15 unit #160–#174 + 2 regression #315–#316 + 3 cxx14 #342–#344）；负向 iterator **9/9 PASS**。
- **Clang 严格档**（`CXX=clang++` 同 flags）：43 目标构建 0 警告 0 错误；ctest **43/43 PASS**、iterator 20/20 PASS；负向 iterator **9/9 PASS**（修 `neg_iterator_base_not_provided.cpp` 的 `NEG-EXPECT` 前为 8/9，见 §8.2）。
- 严格档修复：`conversion_safety_test.cpp` 既有 9 处 `double` 字面量→整型隐式转换触发 clang `-Wliteral-conversion`，改为 `double` 变量传参后两编译器 0 警告（语义仍为 double→difference_type/char/int 标准转换）。
- 仓库工具自检（本分支旧版，参考）：license total=894 derived=68 self=826 bad=0；`check_test_includes` PASS（1126 条 cxx14 include，21 头）；`test_purity` 8 项 FAIL 0；`check_contract_refs` 23 项 FAIL 0。
- 6.1 首轮探针（`/home/honor/桌面/tmp/cxx14-115-probes/iterator/`）不随 G3 重跑；其中 20 条 P2 参考值已固化在 A5 的直接断言中。

## 7. 跨模块发现与风险

1. **type_traits 与 nothrow trait 断言（G3 后无条件精确）**：G3 前 A5 的 10 条 nothrow trait 对拍用 `CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT, ...)` 分档（cap=0 退化恒真）。G3 已删除全部分档 vs 条件断言：`iterator_cxx14_exact_traits_test.cpp` 5 条 streambuf nothrow 直接断言 + 5 条 `std` parity、4+4 适配器 `is_constructible` 直接断言/parity 及 A5 的 10 条 trait 断言现均为无条件。G3 基线 `b81b27b5f` 已含 type_traits 1.1.5：`CXX14_TT_NOTHROW_EXPR_PROBE=1`（`CXX14_TT_EXPR_SFINAE_SAFE && CXX14_TT_CXX11`）使 GCC 5–12 的 C++11+ 档用 `noexcept(T(declval<Args>()...))` 表达式探针精确判定 nothrow，故 GCC 5–12 的 C++14 档预期全部精确通过；GCC 4.4–4.9 无 C++14 模式，不注册本 TU。仍请在五机的 GCC 5/7/9/11 复核 `iterator_cxx14_a5_noexcept_test` 与 `iterator_cxx14_exact_traits_test`（预期全绿）。C++98 档这些类类型 trait 仍为近似（故 G3 已把相关断言迁入 C++14 TU）。
2. **现代 libstdc++ 强化与 std oracle**：宿主 g++13/clang18 的 `std` 在 iterator 族上有 20 行 C++17 强化（数组 rbegin/rend、valarray、reverse_iterator、istream_iterator 默认构造、ostream_iterator 多项）。G3 后这些项全部改为直接断言 `!noexcept(cxx14::...)`（N4140/GCC 6.4 参考值），不再对拍宿主 `std`；C++14 TU 仅对标准强制项（streambuf 构造/`failed`、数组 begin/end/cbegin/cend、nothrow trait 推论）保留 `std` parity，不随 C++17 强化漂移。
3. **iterator.hpp 与其它模块的耦合**：本次仅 10 处异常规范声明 + 无布局/签名/行为变化；`throw()` 在 C++98/C++11+ 均为同一函数类型（不涉示例化符号/ABI 变化）。但使用 `<cxx14/iterator>` 的 `algorithm`/`container`/`memory`/`functional` 等模块若对 `istreambuf_iterator`/`ostreambuf_iterator`/数组 range 结果做 `is_nothrow_*` 断言，合并后将从 0 变 1（正向收紧，符合 C++14 标准）；若其它模块测试中有“预期为假”的旧断言需同步复核（本模块未发现此类断言）。
4. **GCC 6.4 参考实现自身缺口**：数组 `begin/end` 在 GCC 6.4 `range_access.h` 漏掉 `noexcept`（N4140 明确要求）；本模块按标准补 P0 并标注，不照抄参考实现缺口。若其它模块（container 的 `begin/end`、array 等）也逐字照抄 GCC6.4，需同样对照 N4140 确认是否漏标注——建议 lead 在跨模块复核中排查。
5. **B 类 `cbegin/cend` 条件 noexcept**：与 1.1.4 既有边界一致；使用 `cxx14::cbegin/cend` 做 nothrow 判定的模块/测试应知当前恒为假（GCC6.4 实现同样仅条件宣告，但实参为容器成员 `begin` 不抛时 std 为真，本库为保守）。C++14 TU 已以直接断言固化 B 现状（G3 后不依赖宿主 std），后续若目标语言升级到支持 `decltype`+条件 `noexcept` 再转为 A。
6. **C++14 目录自动注册**：新增 `tests/cxx14/iterator/` 由 GLOB_RECURSE 自动注册（GCC 4.4/4.8 等无 C++14 模式自动不注册，不引入新红）；unit 新 TU 自动注册。无需修改 `tests/CMakeLists.txt`。
7. **负向/命名**：既有 7 项 iterator 负向（`ls tests/negative/iterator` 为 7 个文件；runner 含共享项计 9 项）GCC/Clang 均 PASS；G3 只修 `neg_iterator_base_not_provided.cpp` 的 `NEG-EXPECT` 语义措辞覆盖与 `neg_reverse_iterator_proxy_arrow.cpp` 注释，未改测试点。P0 为补声明类修复，不涉及禁止 API；防误加面由 C++14 TU 的 44 条 `!noexcept(...)` 编译期断言覆盖。

> **五机汇总轮补充（2026-12-19；已被 §8 G3 铁面整改取代）**：`tests/unit/iterator/noexcept_spec_test.cpp` 5 条类类型 trait `EXPECT_TRUE`（原 40/44/46/53/55）曾改用 `CXX14_EXPECT_TRAIT_TRUE`（旧编译器近似档跳过；现代档精确）。G3 已删除该门控：5 条迁入 `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp` 无条件断言，其余 31 条 EXPECT 与 C++14 断言不变。

## 8. 铁面测试整改（G3，2026-12-19）

按仓库根 `docs/铁面测试规范.md` 与 lead 指令（task-65）整改：测试不得出现平台/编译器相关内容、不得 skip/分档/弱化；C++14 标准强制项严格对拍/直接断言，标准未规定项统一直接断言并登记为契约选择；旧编译器无法在 C++98 严格成立的类类型 trait/`decltype` 断言迁入 `tests/cxx14/`，不保留能力闸门。

### 8.1 范围与基线

- worktree `/home/honor/桌面/tmp/cxx14-iron-worktrees/g3`，分支 `ver115/iron-g3`，基线 `b81b27b5f`；与 algorithm 共用同一提交。
- 仅改 `tests/{unit,cxx14,regression,negative}/iterator/**` 与本报告；**未改** `include/cxx14/**`、`tests/CMakeLists.txt`、`tests/support/**`、`tests/README.md`、`tools/**`、其他模块。
- 测试面 `#if`（除 include guard）清零；平台/编译器/能力/分档宏清零；skip/条件断言/提前 return/弱化宏清零；C++98 断言语句（含跨行）`std::` = 0。

### 8.2 门控/分档清除与迁移对照

| 原测试（C++98/regression） | 原门控（G3 前） | 处置 | 迁移/替代位置 |
|---|---|---|---|
| `tests/unit/iterator/noexcept_spec_test.cpp` 5 条 streambuf `is_nothrow_*` | `CXX14_EXPECT_TRAIT_TRUE`（旧编译器对“非拷贝单参构造”只能保守 false，无法 C++98 严格成立） | 删除门控与 5 条 C++98 断言；同文件保留 4 TEST / 31 条 C++98 可严格成立断言 + 行为测试 | `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp`：5 条无条件直接断言 + 5 条 `std` parity |
| `tests/unit/iterator/conversion_safety_test.cpp` 4 条适配器 `is_constructible` + 2 条 move-only `is_copy_*` | `CXX14_EXPECT_TRAIT_TRUE/FALSE` | 删除 6 条门控断言 | `iterator_cxx14_exact_traits_test.cpp`：4 条适配器 `is_constructible` 直接断言 + 4 条 `std` parity；2 条 move-only 负向直接断言 + 2 条运行期 `EXPECT_FALSE` |
| `tests/regression/iterator/hunt_ex_b9_b6_test.cpp` B9 非 range SFINAE 探针 | `#if defined(CXX14_TT_CXX11)` + `CXX14_TEST_RANGE_BEGIN_SIZE/END_SIZE`（`sizeof` 探针依赖 `decltype`，C++98 不能严格成立） | 删除 `#if` 块、宏与 6 条门控探针断言；C++98 保留 B9 成员 range 行为与 B6 直接断言（2 TEST/37 EXPECT） | `tests/cxx14/iterator/iterator_cxx14_range_sfinae_test.cpp`：5 条 `decltype` 无条件 `static_assert` + 7 条运行期 EXPECT |
| `tests/cxx14/iterator/iterator_cxx14_a5_noexcept_test.cpp` 10 条 nothrow trait | `CXX14_STD14_VALUE_EQ_IF` + `#include "support/cxx14_std14_checks.hpp"` + `CXX14_TEST_TT_TRAIT_EXACT` 自检 | 全部删除；10 条改无条件直接断言 + `std` parity；`std` 对拍只保留 N4140 强制项 | 同文件重写（89 `static_assert` + 40 EXPECT + 3 TEST） |

- 全模块（algorithm + iterator）删除的门控/支持宏引用行共 33 行（去重）：`CXX14_TEST_*` 18 处（`CXX14_TEST_STD_LEVEL` 1、`CXX14_TEST_TT_A4_NOTHROW_EXACT` 10、`CXX14_TEST_RANGE_*` 6、`CXX14_TEST_TT_TRAIT_EXACT` 1）、`CXX14_STD14_VALUE_EQ_IF` 10 处、`CXX14_EXPECT_TRAIT_*` 11 处、`CXX14_TT_CXX11` 2 处（含 1 处注释）、`support/cxx14_trait_exact.hpp` 2 处、`support/cxx14_std14_checks.hpp` 1 处；无平台/编译器宏。
- 负向：`tests/negative/iterator/neg_iterator_base_not_provided.cpp` 的 `NEG-EXPECT` 增补 `unknown template name`（GCC 报 `expected template-name`，Clang 报 `unknown template name 'iterator'`；同一“未知模板名”语义，不绑定编译器名）；`neg_reverse_iterator_proxy_arrow.cpp` 注释中性化；其余负向未改。

### 8.3 C++98 断言去 `std::`（别名/字面量期望，断言语义与数量不变）

| 文件 | 原断言内宿主依赖 | G3 处置 |
|---|---|---|
| `noexcept_spec_test.cpp` | 无（仅删 5 条门控） | 4 TEST / 31 EXPECT |
| `conversion_safety_test.cpp` | `::std::istream&`/`::std::ostream&`/`::std::streambuf*` 作转换目标 | 文件内 typedef `host_istream_ref`/`host_ostream_ref`/`host_streambuf_ptr`；另 9 处 `double` 字面量隐式转换改 `double` 变量传参（clang 严格档 `-Wliteral-conversion`，仍测同一标准转换，语义不变） |
| `traits_test.cpp` | 宿主 `std` tag（5 种）、`char_traits`、`vector/list/deque` 迭代器、`istream_iterator`、`std::ptrdiff_t` | `host_*` 别名 + `cxx14::ptrdiff_t`；9 TEST / 121 EXPECT 不变 |
| `hunt_r2_adaptors_test.cpp` / `hunt_r2_operations_test.cpp` | `std::vector`/`std::list` 输入、`std` tag、`ptrdiff_t` | 文件内别名 + `cxx14::ptrdiff_t`；断言不变 |
| `move_iterator_test.cpp` / `reverse_iterator_test.cpp` | `std::ptrdiff_t`、`std::bidirectional_iterator_tag` | `cxx14::ptrdiff_t`、`host_bidirectional_category` 别名；断言不变 |
| `range_access_test.cpp` | `EXPECT_EQ(std::string(...), ...)` | 改字面量 `EXPECT_EQ("zb", text)` |
| `ref_boundary_test.cpp` | `static_cast<std::size_t>` | `cxx14::size_t` |
| `special_members_test.cpp` | `std::vector<int>` 容器、`std::size_t` | `host_int_vector` 别名、`cxx14::size_t`；断言不变 |
| `stream_iterators_test.cpp` | 9 条 `std::string`/`std::wstring` 期望 | 改字面量期望（`"..."`/`L"..."`）；断言数不变 |
| `hunt_ex_b9_b6_test.cpp` | `std::vector`/`std::list`/`std::distance`/`is_same<..., std::...>` | 别名 + `cxx14::distance`；B6 直接断言保留；6 条门控探针迁出 |
| `const_qualifier`/`distance_advance`/`insert_iterators`/`hunt_r2_edge`/`hunt_r2_b_01` | 断言行无 `std::`（`std` 仅作输入/helper 类型） | 未改 |

### 8.4 计数与不变式

| 文件 | TEST | static_assert | 运行期 EXPECT | 说明 |
|---|---:|---:|---:|---|
| `tests/cxx14/iterator/iterator_cxx14_a5_noexcept_test.cpp` | 3 | 89 | 40 | 44 条 `!noexcept` 负向；25 条 `noexcept(...)` 正向/标准强制项 parity；20 条 trait（10 直接 + 10 std parity） |
| `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp`（新） | 1 | 20 | 8 | 5+5 streambuf nothrow 直接/parity；4+4 适配器 constructible 直接/parity；2 move-only 负向 |
| `tests/cxx14/iterator/iterator_cxx14_range_sfinae_test.cpp`（新） | 1 | 5 | 7 | B9 非 range SFINAE（`decltype` 精确 sizeof 探针） |
| `tests/unit/iterator/noexcept_spec_test.cpp` | 4 | 0 | 31 | 5 条门控迁出；纯 C++98 可严格成立断言 + 行为 |
| `tests/unit/iterator/conversion_safety_test.cpp` | 7 | 0 | 133 | 6 条门控迁出；其余断言不变 |
| `tests/unit/iterator/traits_test.cpp` | 9 | 0 | 121 | 仅别名/`ptrdiff_t` 替换，断言不变 |
| `tests/regression/iterator/hunt_ex_b9_b6_test.cpp` | 2 | 0 | 37 | 6 条门控探针迁出；B6 直接断言保留 |
| 其余既有 C++98 iterator unit / regression / negative | 不变 | 不变 | 不变 | 仅去 `std::` 别名/字面量期望（9 个文件）；`neg_*` 2 文件注释/`NEG-EXPECT` 调整 |

- 全局扫描：C++98 断言语句（含跨行）`std::` = **0**；门控/能力/平台宏 = **0**；非 include-guard `#if` = **0**（仅 `tests/unit/iterator/` 下 support 头的 include guard）。
- C++14 测试中 `std` 仅用于标准强制项 parity 与输入数据；`noexcept` 直接断言不依赖宿主 `std`。

### 8.5 验证命令与结果（G3 复核）

与 algorithm 共用 §9.5 的构建目录与命令（`cxx14-iron-g3-build-gcc` / `...-clang`）：

- **GCC 严格档**：43 目标构建 0 警告 0 错误；ctest 43/43 PASS（iterator 20/20：15 unit #160–#174、2 regression #315–#316、3 cxx14 #342–#344）；负向 iterator **9/9 PASS**。
- **Clang 严格档**：43 目标构建 0 警告 0 错误；ctest 43/43 PASS；负向 iterator **9/9 PASS**（先 8/9，补 `NEG-EXPECT` 后 9/9）。
- 严格档修复：`conversion_safety_test.cpp` 9 处 `double` 字面量→整型转换触发 clang `-Wliteral-conversion`，改 `double` 变量传参；两编译器严格档 0 警告。
- 仓库工具自检（本分支旧版，参考）：license total=894 derived=68 self=826 bad=0；`check_test_includes` PASS；`test_purity` 8 项 FAIL 0；`check_contract_refs` 23 项 FAIL 0。

### 8.6 契约选择与风险

- **标准未规定项直接断言**：`move_iterator` 拷贝（noexcept=1）与转换构造（=0）、`reverse_iterator`/stream iterator/insert iterator 各成员、容器 `cbegin/cend`（B 登记）等非 N4140 强制项，G3 一律直接断言“与 GCC 6.4 参考一致的契约值”，不再对拍宿主 `std`（保留字面值注释）；标准强制项（streambuf 构造/`failed`、数组 range、`is_nothrow_*` 推论）保留 `std` parity 或直接断言。
- **旧编译器 trait 精确性**：G3 基线 `b81b27b5f` 已含 type_traits 1.1.5 表达式探针（`CXX14_TT_NOTHROW_EXPR_PROBE=1`，GCC 5–12 C++11+ 档），故 C++14 TU 的 nothrow trait 无条件断言预期在 GCC 5–12 精确成立；C++98 档该类类型 trait 仍为近似，已不在 C++98 测试中要求（迁移至 C++14 TU）。仍需五机 GCC 5/7/9/11 复核 `iterator_cxx14_a5_noexcept_test`、`iterator_cxx14_exact_traits_test`。
- **跨模块不变量**：G3 未改头文件；10 处 `throw()` P0 与 §2 清单不变；A5 中 P0 表达式断言保持（G3 后为直接断言 + 强制项 parity）。
- 未跑全量 327；跨机由 lead/gate 统一复核。

## 9. 两编译器复核结果（G3，2026-12-19）

| 项目 | GCC 13.3.0 严格档 | Clang 18.1.3 严格档 |
|---|---|---|
| 构建目录（out-of-tree，不入库） | `/home/honor/桌面/tmp/cxx14-iron-g3-build-gcc` | `/home/honor/桌面/tmp/cxx14-iron-g3-build-clang` |
| 编译旗标 | `-std=c++98`/`-std=c++14`（CMake 源码级），`-Wall -Wextra -Werror -pedantic-errors` | 同左（`CXX=clang++`） |
| 模块目标构建（43：37 unit + 4 cxx14 + 2 regression） | 成功，0 警告 0 错误 | 成功，0 警告 0 错误 |
| ctest（algorithm 23 + iterator 20） | 43/43 PASS | 43/43 PASS |
| 其中 iterator（15 unit + 2 regression + 3 cxx14） | 20/20 PASS | 20/20 PASS |
| 负向 `--filter algorithm`（11 项） | 11/11 PASS，FAIL 0 | 11/11 PASS，FAIL 0 |
| 负向 `--filter iterator`（9 项） | 9/9 PASS，FAIL 0 | 9/9 PASS，FAIL 0（补 `NEG-EXPECT` 后） |
| 仓库工具自检（旧版工具，参考） | license 894/68/826/bad=0；includes PASS；purity 8/FAIL 0；contract 23/FAIL 0 | 同左 |

> 结论：G3 后 algorithm/iterator 两模块测试面已无平台/编译器分支、无 skip/分档/能力宏、无 C++98 断言内 `std::` 依赖；两编译器严格档构建与 43 目标 ctest 全绿，负向 20 项全 PASS。剩余风险仅五机旧编译器对 C++14 nothrow trait 的精确性复核（type_traits 1.1.5 表达式探针已就位）。
