# range-v3 0.12.0 → cxx14_on_cxx98 移植验证报告（1.1.0 快照）

- **适用版本**：`cxx14_on_cxx98` **1.1.0**
- **快照日期**：**2026-12-17**
- **项目**：range-v3 0.12.0（header-only，上游 pin `a81477931a8aa2ad025c6bda0609f38e09e4d7ec`；`test/` 245 个测试 TU / ctest 255 用例）
- **验证环境**：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、CMake 4.2.3、`CMAKE_BUILD_TYPE=Release`、`-std=c++14`、x86-64 Linux（8 逻辑核，`-j2`）；交叉核对 `clang++ 22.1.2`（复现/探针）
- **当前结果**：移植树 **0 error / 5 warning（全部 `range/v3/detail/variant.hpp:327 -Wmaybe-uninitialized`）**，**ctest 255/255 PASS**（0.99 s @ `-j2`）；原版树基线同为 0 error / 5 warning（`variant.hpp:325`）、255/255（0.88 s）；最小复现/正向探针 g++ 与 clang++ 双跑 **pass=10 fail=0**
- **本库**：`cxx14_on_cxx98`（`#include <cxx14/...>`，`<repo>/include`）
- **消费方标准**：保持 `-std=c++14`（不强行 C++98）
- **承担约束**：构建/日志全部在桌面 tmp（`/home/wpx/桌面/tmp/cxx14-110-reports-run/`，未用系统 `/tmp`）

## 0. 结论摘要

| 指标 | 结果 |
|---|---|
| 配置（g++ 15.2，Release，`-std=c++14`） | **通过（rc=0）** |
| 全量构建（干净目录、全新配置；移植树） | **通过：0 error / 5 warning**（全部 `variant.hpp:327`，与基线同源同文）；`-j2` 配置+构建墙钟 **236.7 s** |
| `ctest -j2`（移植树） | **255/255 通过，0 failure，无静默跳过**；`real 0.99 s` |
| 原版树基线对照（`third_party/example/range-v3`，宿主 std） | **0 error / 5 warning / ctest 255/255 PASS**（`variant.hpp:325`；`real 0.88 s`） |
| 替换规模 | 库头 **102 个**（101 改 + 1 新增 compat）；树内计数 **853 处**（`cxx14::` 353 + `ranges::cxx14_port::` 500）；4 个测试文件 tag 改写 |
| 问题复现（r01–r06 + r04b + r07/r08/r09） | **g++/clang++ 双跑 pass=10 fail=0**：r01/r02/r03/r04 已修复；r04b 绕行可用；r05（B2）/r06（B3）仍开放；r07/r08/r09 正向探针通过 |
| B6/B9 新公开 API | **range-v3 移植侧无需改动**（r09 双编译器通过；range-v3 用自带 `ranges::begin/end` 与宿主 std tag 体系） |
| compat 适配层 | **249 行**；g++ 255/255 全绿 |

**结论**：range-v3 0.12.0 在「消费方保持 C++14、库头设施整组换 cxx14」的口径下**可配置、可构建、可测试通过**：g++ 15.2 **0 error / 5 条与基线同源告警、ctest 255/255**；最小复现/正向探针 g++ 与 clang++ 双跑 **pass=10 fail=0**。

**当前有效结论**：

1. **A1/A3/A4/B5 已修复**：C++11/14 标准模式下 `T&&` 形态 trait、`char16_t/char32_t`、`noexcept` 析构、move 族、`integral_constant` constexpr 与 std 逐值一致 → r01/r02/r03 **NOT-REPRODUCED**、r04 **编译通过**。
2. **compat 适配层已简化**：A1/A2/A3/A4/B5 自实现的精确 trait + constexpr 派生壳已删除，改为 cxx14 别名（249 行）。
3. **仍开放边界 2 项**：B2（`std::tuple_size` 派生自 std tag，r05 仍复现）、B3（cxx14 tag 不能绑定 C++11 `T&&`，r06 仍编译失败）。
4. **trait 矩阵当前无残余差异**（`-std=c++14`，g++/clang 双编译器实测：`is_copy_constructible/is_copy_assignable/is_nothrow_copy_constructible/is_nothrow_copy_assignable` 对 `int&&` 与 std 均一致）。
5. **未完成项（范围，见 §9）**：移动语义 tag 模型未全量落地（库头 `std::move` 870 处 / `std::forward` 6 处仍是宿主 std）、容器/iterator/tuple/smart_ptr 未换（tag 身份与宿主 std 交界）、C++11 变参模板与完美转发属语言特性。这些是**上报的阻塞项**，不是静默跳过。

## 1. 环境与基线

| 项 | 值 |
|---|---|
| 编译器（主） | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| 编译器（复现交叉核对） | `clang++ 22.1.2 (Ubuntu clang 22.1.2-1ubuntu1)` |
| CMake | 4.2.3 |
| 构建类型 | Release（range-v3 测试默认 `-O3 -Ofast -DNDEBUG -pedantic-errors`） |
| 标准 | `-std=c++14`（`RANGES_CXX_STD=14`） |
| 本库注入 | `-DCMAKE_CXX_FLAGS="-isystem <repo>/include"` |
| 原版树基线目录（宿主 std） | `third_party/example/range-v3`；构建目录 `.../cxx14-110-reports-run/rv3-baseline` |
| 移植构建目录 | `.../cxx14-110-reports-run/rv3-build`（仓库外，干净新建） |

原版（宿主 std 树）实测：**0 error / 5 warning / ctest 255/255 PASS**（g++ 15.2）；5 条 warning 全部为 `range/v3/detail/variant.hpp:325 -Wmaybe-uninitialized`（宿主 GCC 对 variant union 的既有告警，与移植无关）；移植树对应 `variant.hpp:327`（compat include 插入导致 +2 行）。

## 2. 替换口径与实际实施

用户裁决口径：用本仓 18 个模块**完全替换** range-v3 用到的相关设施，同一设施不得 std/cxx14 混用；移动语义用本仓 tag/rvalue 模型；本仓没有的（C++11 变参/完美转发语言特性、string/iostream/initializer_list 等）允许保留宿主 std 并列明；库缺陷只报告不修。

实施方式（可重放，脚本见 `example/reports/range-v3/scripts/transform.py`）：
1. **词法遮蔽**（注释/字符串等长替换为空白）后整词替换 `std::X` → `cxx14::X`；
2. 跳过 `namespace std { ... }` 块（range-v3 对 `std::tuple_size/tuple_element/hash` 的偏特化必须留在宿主 std）；
3. `declval` **只替换单引用形式** `declval<T&>`（与 std 精确等价）；非引用/右值引用形式 **50 处**保留宿主（返回 `T&` ≠ `T&&`，B 类边界，登记 §8）；
4. 每个被改头文件在 include guard 后插入 `#include <range/v3/detail/cxx14_compat.hpp>`（幂等；实测 **101 个**头文件含该 include），该适配层是**消费方 glue**（见 §7），不属于 cxx14 库；
5. 少量对象字面量常量语境（`npos()`、`reverse_find_index<Tags,T>()`、`single_pass_t<Adapt>()`）改为 `::value`（§8 B1 的消费方绕行）；
6. 测试树只做 **tag 身份改写**（4 个测试文件的 `std::true_type/false_type/integral_constant` → `ranges::cxx14_port::*`），测试逻辑未改、未跳过。

## 3. 替换规模

统计口径：`include/` 树（318 个 `.hpp`，原版 317 + 新增 compat 1）中被替换的 std 限定名出现次数；`cxx14::` = 本仓 facility，`ranges::cxx14_port::` = compat 层（精确 trait / tag 组）。

- **102 个库头文件涉及改动**（101 个被改 + 1 个新增 `cxx14_compat.hpp`，占 318 的 32.1%）；**4 个测试文件** tag 改写。
- 替换/适配出现总数 **853**：`cxx14::` **353** 处 + `ranges::cxx14_port::` **500** 处。
- `declval`：`cxx14::declval` 128 处（compat 层已无 declval 探针）+ 保留宿主 `std::declval` **50** 处。
- 保留宿主：库头 `std::move` **870** 处、`std::forward` **6** 处；测试面 `std::move` 182 处、`std::forward` 13 处、`std::declval` 32 处。

| 设施 | 处数 | 设施 | 处数 |
|---|---:|---|---:|
| `declval`（引用形式） | 128 | `true_type` / `false_type` | 91 / 82 |
| `is_nothrow_constructible` | 66 | `integral_constant` | 41 |
| `addressof` | 28 | `is_reference` | 28 |
| `enable_if_t`（alias） | 24 | `is_nothrow_assignable` | 23 |
| `remove_reference` | 20 | `is_nothrow_move_constructible` | 19 |
| `is_object` | 18 | `is_lvalue_reference` | 14 |
| `allocator` | 13 | `is_integral` | 12 |
| `remove_cv` | 11 | `is_nothrow_default_constructible` | 12 |
| `is_void` | 11 | `is_nothrow_copy_constructible` / `is_assignable` | 10 / 11 |
| `less/equal_to/greater/plus…`（比较器） | 9 | `is_convertible` / `decay` / `is_function` / `add_*` | 其余 |

被替换文件分布（全量，按目录）：`range/v3/view` 43、`range/v3/utility` 15、`range/v3/iterator` 9、`range/v3/algorithm` 6、`range/v3/action` 6、`range/v3/range` 5、`range/v3/functional` 4、`range/v3/detail` 4、`range/v3`（顶层）3、`concepts` 3、`meta` 2、`std/detail` 1、`range/v3/experimental/utility` 1（合计 102）。

## 4. 构建与测试

命令（单核/双核串行，构建目录只在桌面 tmp）：

```bash
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98
RUN=/home/wpx/桌面/tmp/cxx14-110-reports-run
TMPDIR="$RUN/tmp" export TMPDIR
cmake -S "$REPO/example/range-v3" -B "$RUN/rv3-build" \
  -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 -DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-isystem $REPO/include"
cmake --build "$RUN/rv3-build" -j2
ctest --test-dir "$RUN/rv3-build" -j2 --output-on-failure
```

结果（g++ 15.2，全新配置/全新构建目录）：

- 配置：**rc=0**（`-- The CXX compiler identification is GNU 15.2.0`）。
- 构建：**rc=0，0 error / 5 warning**；`-j2` 配置+构建墙钟 **236.7 s**。
- 测试：**`100% tests passed, 0 tests failed out of 255`**（`real 0.99 s` @ `-j2`）。
- 实测编译 flags（`flags.make`）：`-isystem <repo>/include -O3 -DNDEBUG -std=c++14 -Wall -Wextra … -Ofast -fstrict-aliasing -ffast-math …`，即 range-v3 测试默认严格告警档。
- 覆盖：`test/` 245 个测试 TU，`ctest` **255 个用例**；**无静默跳过**（没有改动任何 `#if 0`/disable/测试过滤；4 个测试文件只改 tag 类型名，测试断言与数据未变）。
- 移植版与基线（原版树）在同一工具链下**同为 255/255**。

**告警口径**：range-v3 测试默认开启 `-Wall -Wextra -pedantic -pedantic-errors`，即消费方严格档；该档下 **5 条 warning 与基线逐条同源同文**（全部 `range/v3/detail/variant.hpp:327 -Wmaybe-uninitialized`），cxx14 头 **0** 条。

**原版树基线对照**（`-DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 -DCMAKE_BUILD_TYPE=Release`，宿主 std）：**0 error / 5 warning（`variant.hpp:325`）/ ctest 255/255 PASS**（`real 0.88 s` @ `-j2`）。

## 5. warning 对比

| 运行 | 数量 | 来源 |
|---|---:|---|
| 原版树基线（宿主 std） | 5 | 全部 `range/v3/detail/variant.hpp:325 -Wmaybe-uninitialized` |
| 移植后（当前 include） | 5 | 全部 `range/v3/detail/variant.hpp:327 -Wmaybe-uninitialized` |

逐条同源同文，仅因文件头插入 compat include（+2 行）导致行号 325→327；**无新增 warning**（0 条来自本次替换或 cxx14 头——`grep 'include/cxx14.*warning:'` 计数为 0）。本库头以 `-isystem` 注入，第三方头告警按依赖处理。

## 6. 剩余宿主 std 清单（逐项理由）

> 口径允许保留宿主 std 的是「本仓没有的功能」。以下逐项说明**为什么本仓不能承接**（均为实测/语言级事实，最小复现见 §8）：

| 保留项（库头中） | 处数（头/测试） | 理由 |
|---|---:|---|
| `std::move` / `std::forward` | **870 / 6**（测试 182 / 13） | **语言级**：本仓 move 是 tag/rvalue 载体，不能绑定 C++11 `T&&`/转发引用；range-v3 泛型管道（`Rng&&`、引用折叠）无法用 tag 表达。见 r06 |
| `std::vector/std::array/std::string/...` 容器 | 18 / 400+ | 本仓有 `cxx14::vector/array`（可运行，见 r07 正向探针），但 range-v3 公开 API/测试数据面是宿主容器；整组换容器会把 245 TU 的测试数据全部换掉，且本仓**无 string/iostream**，超出本次移植范围（§9-2） |
| `std::pair/std::tuple/get/tie/tuple_size/tuple_element` | 88+84 / 170+42 | 宿主 std 类型身份 + `namespace std` 内偏特化是 range-v3 公开协议；本仓 tuple 定长（>N 元无特化；pair 引用元素的 tag 构造与逐元素 SFINAE 已提供，但变参仍缺）。见 §9-3 |
| `std::unique_ptr/shared_ptr/make_shared` | 12 / 319 | 本仓智能指针移动是 tag 形态（`cxx14::move` 可自洽，r08 正向探针 rc=0），但测试面 319 处 + 与容器绑定，属同一未完成组 |
| `std::iterator_traits` / iterator tag / `next/prev/distance/advance` | 9+16 / — | 两套 tag 类型体系；range-v3 迭代器需与宿主容器迭代器互操作（cxx14 算法入口已按宿主派生 tag 归一，但 range-v3 保留宿主 `std::iterator_traits`，不受影响） |
| `std::ref/reference_wrapper/function/invoke/mem_fn` | 52 / 15 | 公开 API 边界（消费方传 `std::ref`）；本仓 `cxx14::ref` 存在但整组换需改公开契约 |
| `std::string/iostream/initializer_list/numeric_limits/cstddef/bad_alloc` | 53/19/… | 语言/ABI 设施或本仓无对应公开面（`initializer_list`、`iostream`、`numeric_limits`、`size_t`） |
| `std::swap/exchange` | 4/1 | 本仓 swap 只覆盖 class/union/数组，标量缺失（`cxx14::swap(int&,int&)` 仍无匹配）；exchange 要求可拷贝 |
| `std::exception/type_info/exception_ptr` | 2/4/1 | RTTI/异常是语言/ABI 边界；本仓 `error` 只有 `exception_ptr`、`typeindex` 不提供 `type_info` |
| `std::atomic/std::mutex/lock_guard` | 1/2/1 | 本仓有 atomic/mutex，但 API 形态（memory_order 实参、lock 语义）不同，且仅 3 处、收益低（§9-4） |
| C++11 变参模板 / 完美转发 / alias 模板 / 变量模板 | 语言特性 | 语言级（§9-1）；alias 模板已用 compat 层（C++14）包装 |

## 7. compat 适配层（`include/range/v3/detail/cxx14_compat.hpp`，**249 行**）

不是 cxx14 库的一部分，是**消费方 glue**。cxx14 的 A1/A2/A3/A4/B5 在 **C++14 标准模式**（`-std=c++14`）下与 std 逐值一致，compat 不再需要自实现。

当前内容：

1. **alias 模板**（C++14 语言特性包装 cxx14 trait）：`cxx14::enable_if_t / remove_cv_t / conditional_t / common_type_t / …`（C++98 库不可能提供 alias 模板，属语言特性）。
2. **已修复项的别名**（A1/A2/A3/A4/B5）：`ranges::cxx14_port::` 下的 `integral_constant/true_type/false_type`、`is_reference/is_*_reference`、`remove_reference/add_*_reference/add_pointer/decay`、`is_convertible/is_constructible/is_assignable/is_nothrow_*`、`is_move_*/is_nothrow_move_*`、`is_void/is_arithmetic/is_default_constructible/is_nothrow_default_constructible`、`is_destructible/is_nothrow_destructible` 全部改为 **cxx14 同名 trait 的 `using` 别名**（名字保留，`transform.py` 的 POST_FIXES 重定向与库内调用点均无需改动）。
3. **copy 族 4 项（`is_copy_constructible` / `is_copy_assignable` / `is_nothrow_copy_constructible` / `is_nothrow_copy_assignable`）**：compat 保留按 std 定义的自定义实现；当前实测与 `std::` 逐值一致（g++/clang：`int&&` 四项全部相等）。
4. **宿主 std × cxx14 tag 边界适配（B2 未修复）**：`tuple_size_is<T,N>` 按值替代 `derived_from<std::tuple_size<T>, meta::size_t<N>>`（§8 r05）。

不可去项（语言/库边界，维持）：`declval` 非单引用形式保留宿主（`T&` ≠ `T&&`）、`std::move/forward` 保留宿主（tag 模型不能绑定 `T&&`）、B2 `tuple_size` 按值绕行。

**可安全简化项（供后续，不影响当前正确性）**：`scripts/transform.py` 的 POST_FIXES 里仍有 3 条改写——`single_pass_t<Adapt>()` / `reverse_find_index<Tags,T>()` / `npos()` 改为 `::value`（`cxx14::integral_constant::operator()` 已 constexpr，原式可编译）。它们语义等价；若要清理需重放 transform 并重新验证。

## 8. 缺陷/缺口（最小复现 + A/B/C 当前状态）

复现目录 `example/reports/range-v3/repros/`，一键 `bash repros/run.sh`（默认 g++；`CXX=clang++` 交叉验证），`-std=c++14 -isystem <repo>/include`。状态含义：**已修复** = 与 std 差异消失（不再复现）；**仍存在** = 差异复现；**正向探针** = 替换 + compat 绕行 / 新公开 API 可用。

| 编号 | 库报告类/共享文档类 | 内容 | 实测（g++/clang++） | 状态 |
|---|---|---|---|---|
| r01 | A1/A3 / **共享 A3** | `cxx14::is_nothrow_destructible` 对「非平凡但 noexcept」析构 | 双编译器 `std=1 cxx14=1` → **NOT-REPRODUCED** | **已修复**（表达式探针精确） |
| r02 | A1/A2 / **共享 A1** | `T&&` 形态 trait（`remove_reference`/`is_reference`/`decay`/`add_rvalue_reference` 4 项） | 双编译器 4 项全 0 → **NOT-REPRODUCED** | **已修复**（`T&&` 偏特化） |
| r03 | A4 / **共享 A4** | `is_move_constructible`/`is_nothrow_move_constructible` 对 move-only 类型 | 双编译器 `std=1 cxx14=1` → **NOT-REPRODUCED** | **已修复**（`is_constructible<T,T&&>`） |
| r04 | B1 / **共享 B5** | `cxx14::integral_constant` 对象字面量参与常量表达式 | 双编译器**编译通过**并运行 → NOT-REPRODUCED | **已修复**（C++11+ `constexpr` 成员） |
| r04b | B1 绕行 | 改 `::value`（备用绕行，现仍可用） | 双编译器 PASS | **绕行可用**（已非必需） |
| r05 | B2 / **共享 §4.2** | `std::tuple_size<std::pair>` 派生自 **std**`::integral_constant`，与 cxx14 tag 不同源 → `derived_from<tuple_size<T>, meta::size_t<2>>` 恒假 | 双编译器 `std-base=1 cxx14-base=0` → REPRODUCED | **仍存在**（compat 按值比较绕行） |
| r06 | B3 / **共享 B1/B14** | cxx14 tag 模型不能绑定 C++11 `T&&`：对 native `T(T&&)` 类型 `cxx14::move(x)` 不能当 `std::move` 用 | 双编译器编译失败 → REPRODUCED | **仍存在**（C++98 语言边界） |
| r07 | 正向探针 | `cxx14::vector<int>` + 迭代器 + `cxx14::sort` | 双编译器 `sorted-sum=123 OK` | **通过** |
| r08 | 正向探针 | `cxx14::unique_ptr` + `cxx14::move` 自洽 | 双编译器 OK（rc=0） | **通过** |
| r09 | 正向探针 | B6/B9 新公开 API（`normalize_iterator_tag` 五形态 + `cxx14::begin/end` 成员兜底） | 双编译器 OK | **通过** |

> 验证：`CXX=g++ bash example/reports/range-v3/repros/run.sh` 与 `CXX=clang++ …`，均 `pass=10 fail=0`。

**补充对照（trait 矩阵，`-std=c++14`）**：当前 g++ 15.2 与 clang++ 22.1 实测 `is_copy_constructible<int&&>`（std=0 cxx14=0）、`is_copy_assignable<int&&>`（1/1）、`is_nothrow_copy_constructible<int&&>`（0/0）、`is_nothrow_copy_assignable<int&&>`（1/1）**均与 std 一致**；其余 trait（含 `is_integral<char16_t/char32_t>`、move 族、析构族、`T&&` 变换族）同样与 std 逐值一致，**无残余差异**。

**修复归属**：r01/r02/r03/r04 由库 type_traits 内建化修复；r05（B2 tag 身份）与 r06（B3 语言边界）仍开放，compat 层继续绕行。**库 `include/` 未改（只报告不修）**。

## 8.1 B6/B9 新公开 API 复查（range-v3 适用性）

当前库公开面：`cxx14::normalize_iterator_tag<Tag>`（tag 层）、`cxx14::iterator_category_t<Iter>`（迭代器层，带 `::type`）、`cxx14::normalize_iterator_category(it)`（值入口）——统一 tag 归一入口（共享分类 B6）；以及 `cxx14::begin/end/cbegin/…` 对「只有成员、无嵌套 typedef」的 range 的返回类型推导（共享分类 B9 成员兜底）。

**复查结论：range-v3 移植侧无需任何改动（无可安全移除的绕行，example 树 0 改）。**

| 共享文档项 | range-v3 侧现状（静态 + 实测证据） | 可用新 API 简化？ |
|---|---|---|
| **B6** 迭代器 tag 两套类型 | range-v3 **没有**自写 `normalize_iterator_tag`（`grep -rn normalize_iterator_tag example/range-v3/` = **0 处**；该绕行在 cpp-sort 侧）。range-v3 自带 `include/std/iterator` 劫持 `std::iterator_traits`，其 `detail::iter_concept_t<std::vector<int>::iterator>` 实测 = `ranges::contiguous_iterator_tag`（**派生自 std tag、不派生自 cxx14 tag**）；`ranges::begin/end` 与算法分派全按宿主 std tag，不经过 `cxx14::normalize_*` | **否**（range-v3 不在 cxx14 tag 体系内；新 API 的消费方是 cpp-sort） |
| **B9** range access 成员兜底 | range-v3 使用**自己的** `ranges::begin/end` CPO（`range/v3/range/access.hpp`：成员 `r.begin()` + ADL `begin(r)` 检测），**0 处** `cxx14::begin/end`（grep 全树 = 0；`std::begin/end` 仅出现在注释）；实测 `ranges::begin/end` 对成员-only range 本就可用 | **否**（range-v3 不经过 `cxx14::begin/end`，新 API 与其正交） |

**新公开 API 自身实测**（`repros/r09_b6_b9_public_api.cpp`，g++ 15.2 / clang++ 22.1 双通过）：

- B9：`cxx14::begin/end/cbegin/cend` 对成员-only range 返回正确类型与值（`distance==3`）；
- B6：`normalize_iterator_tag` 五形态（exact std tag / 派生宿主 tag / 本库 tag / 派生本库 tag / 非类 tag）逐项符合契约；`iterator_category_t` + `normalize_iterator_category` 双入口 OK。

**其余库改动对 range-v3 的影响**：`cxx14::pair/tuple` 元素 swap 兜底限定 `::std::swap` 只影响 cxx14 pair/tuple 元素交换；range-v3 保留宿主 `std::pair/tuple`，不走该路径 → **无影响**。全量构建/ctest 全绿（§4）。

## 9. 阻塞项（上报，未静默跳过）

1. **移动语义 tag 模型（最大阻塞）**：`std::move` **870** 处 / `std::forward` **6** 处（库头）+ **182** / **13** 处（测试）。本仓 `cxx14::move` 对非平凡类型返回 `tag<T>`，只被 cxx14 类型（有 `tag` 构造/赋值入口）消费；range-v3 的 `Rng&&` 转发引用、引用折叠、`std::forward` 的泛型位置是**语言特性**，tag 无法表达（r06 给编译错误证据）。要对本仓 tag 模型落地需：(a) 把 range-v3 全部 cursor/迭代器/视图改为 tag 构造（数百个类型、公开 API 变更）；(b) 测试面把 245 TU 的 182 处 `std::move` + 319 处 `unique_ptr` 改写为 tag 调用（属改测试代码）。**需要用户裁决是否接受公开 API/测试面的这种侵入式改写**。
2. **容器/iterator 组**：cxx14 有 `vector/array` 等（实测可运行，r07），但 range-v3 公开 API 与 245 测试 TU 的数据面是宿主容器（vector 400 处、string 215 处，本仓无 `string/iostream`）；全量换会把测试数据与公开契约一起换，且 cxx14 迭代器 tag 与宿主迭代器 tag 是两套类型。
3. **tuple/pair 组**：本仓 tuple 定长（0/2/…/10 元），无变参；宿主 `std::tuple_size/element/get` 是 range-v3 公开特化协议（`namespace std` 内），换 cxx14 需迁移该协议并改 170+42 处测试数据。pair 引用元素的 tag 构造与逐元素 SFINAE 已提供，但变参模板仍属 C++98 语言边界。
4. **atomic/concurrency/error/typeindex**：本仓有对应模块，但 `atomic` API（memory_order）、`error`（无 `exception` 类，仅 `exception_ptr`）、`typeindex`（不提供 `type_info`）形态不同，且 range-v3 使用点共 ~8 处；本次移植未替换，建议后续单独评估。
5. **C++11 变参模板 / 完美转发**：语言特性，本仓 `variadic` 是 0~8 元 typelist 宏模拟，不能承接 `template<class...Ts>` 与参数包展开（属语言级，非库缺 API）。

## 10. 可重放与产物

```
example/range-v3/include/range/v3/detail/cxx14_compat.hpp   # 消费方 glue（249 行）
example/reports/range-v3/scripts/transform.py               # 就地替换脚本（幂等，可重放）
example/reports/range-v3/repros/                            # 7 个问题复现 + 3 个正向探针 + run.sh + results.txt + README
example/reports/range-v3/logs/                              # 构建/测试日志（过程记录）
```

重放：`python3 example/reports/range-v3/scripts/transform.py --include-dir example/range-v3/include --facilities traits,integral,functional,memory` + `--tests` 处理测试 tag。

构建目录：`/home/wpx/桌面/tmp/cxx14-110-reports-run/{rv3-build,rv3-baseline}`（仓库外）；**全流程未使用系统 /tmp**。

## 11. 验证命令与日志

```bash
# 原版树基线（宿主 std）
cmake -S third_party/example/range-v3 -B <base> -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 \
  -DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build <base> -j2 ; ctest --test-dir <base> -j2
# → 0 error / 5 warning / 255/255 PASS

# 移植后（当前 include）
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98
RUN=/home/wpx/桌面/tmp/cxx14-110-reports-run
cmake -S "$REPO/example/range-v3" -B "$RUN/rv3-build" -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 \
  -DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-isystem $REPO/include"
cmake --build "$RUN/rv3-build" -j2      # → BUILD rc=0，0 error，5 warning（variant.hpp:327）
ctest --test-dir "$RUN/rv3-build" -j2   # → 100% tests passed, 0 failed out of 255

# 最小复现 / 正向探针（双编译器）
CXX=g++     bash example/reports/range-v3/repros/run.sh   # → pass=10 fail=0
CXX=clang++ bash example/reports/range-v3/repros/run.sh   # → pass=10 fail=0

# B6/B9 新公开 API 与 range-v3 非适用性探针（需 range-v3 头路径）
g++ -std=c++14 -isystem "$REPO/include" -isystem "$REPO/example/range-v3/include" \
    <probe>/rv3_b6b9_probe.cpp -o <probe>/rv3_b6b9_probe && <probe>/rv3_b6b9_probe
# → range-v3 ranges::begin/end member-only range: OK
#    range-v3 iter_concept_t<std::vector<int>::iterator> 派生自 std tag: 1; 派生自 cxx14 tag: 0 OK
```

日志：`example/reports/range-v3/logs/`（过程归档，见 `logs/README.md`）；本次验证日志在仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/{rv3-configure,rv3-build,rv3-ctest,rv3-baseline-driver}.log`。

## 12. 与共享文档一致

本报告是 range-v3 移植的逐项目详细报告与证据来源；数字口径与 `example/README.md`、`example/移植报告.md` §3.1/§5.1 一致（255/255、0 error / 5 warning、复现/探针 pass=10、compat 249 行）。

## 13. 局限声明

- 本次实测为 g++ 15.2 / Release / x86-64 Linux（`-j2`）；clang++ 22.1 用于最小复现/正向探针与 trait 矩阵交叉核对（未做全量构建）。MSVC、macOS/libc++、32 位、旧 GCC 未在本次验证覆盖（属 infra 范围）。
- 「全量移植」按用户口径做到**可闭合的模块组**：type_traits+integral 整组、functional 比较器、memory（allocator/addressof）、utility declval 引用形式；移动语义、容器、iterator、tuple、smart_ptr 属 §9 阻塞项，**未写成交付代码**（不做「部分替换却宣称完成」的假绿）。
- 测试全过验证的是「当前替换 + compat 绕行」的行为一致性；compat 层是消费方 glue，长期应下沉为库侧 C++11+ 分支。
- **example 上游树未改**；本报告数字为当前移植树 g++ 干净构建/测试 + 原版树基线对照 + 双编译器复现/正向探针。
- **C++98 档说明**：库的语言标准分支只在 `-std=c++11/14` 打开「标准模式精确路径」；本报告验证的是 range-v3 消费方以 **C++14 标准模式**（`-std=c++14`）编译。若以 `-std=c++98` 使用本库，A1/A2/A3/A4/B5 为原 C++98 近似，不在本报告范围。
