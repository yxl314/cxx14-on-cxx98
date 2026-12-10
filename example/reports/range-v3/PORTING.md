# range-v3 0.12.0 → cxx14 全量移植报告（worktree v2）

- 任务：**task-3**（`port-range-v3`），worktree `/home/wpx/桌面/tmp/main-project/cxx14-port-v2`（分支 `example/port-v2`）
- 项目：**range-v3 0.12.0**（header-only，`test/` 245 个测试 TU / ctest 255 用例）
- 本库：`cxx14_on_cxx98`（`#include <cxx14/...>`，`<worktree>/include`）
- 消费方标准：**保持 `-std=c++14`**（不强行 C++98）
- 纪律：只改 `example/range-v3/**`、写 `example/reports/range-v3/**`；未改本库 `include/`、`tests/`、`tools/`、顶层 CMake；未 `git commit`；未编译/测试本仓。
- 资源约束：全流程单核串行（`cmake --build -j1`、`ctest -j1`），构建/日志/探针均在
  `/home/wpx/桌面/tmp/.comment-clean/port-range-v3/`（**未使用系统 /tmp**；早期唯一的 /tmp 基线日志已迁移到工作区，见 §5）。

## 0. 结论摘要

| 指标 | 基线（宿主 std 树） | 移植后（cxx14 树） |
|---|---|---|
| 配置（g++ 15.2，Release，`-std=c++14`） | 通过 | 通过 |
| 全量构建（245 测试 TU + 库目标） | 通过，0 error / **5 warning** | 通过，**0 error / 5 warning（同源同文，仅行号 325→327）** |
| `ctest -j1` | **255/255 通过** | **255/255 通过，0 failure，无静默跳过** |
| 替换规模 | — | **102 个库头**（共 318）+ 4 个测试文件；**843 处** std 设施 → `cxx14::` / `ranges::cxx14_port::`；diff **105 文件 +995/−794** |

**结论**：range-v3 0.12.0 在「消费方保持 C++14、库头设施整组换 cxx14」的口径下可构建、可测试通过：
**type_traits 族（含 integral_constant/true_type/false_type 整组）、functional 比较器、memory
（allocator/addressof）、utility（declval 引用形式）、布尔/dispatch trait** 共 **843 处**替换为 cxx14；
**255/255 测试通过、0 error、0 新增 warning**，行为与基线一致。

**未完成项（阻塞/范围，见 §8/§9）**：移动语义 tag 模型未全量落地（`std::move/forward` 870/27 处
仍是宿主 std）、容器/iterator/tuple/smart_ptr 未换（tag 身份与宿主 std 交界）、C++11 变参模板与
完美转发属语言特性。这些是**上报的阻塞项**，不是静默跳过。

## 1. 环境与基线

| 项 | 值 |
|---|---|
| 编译器 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| CMake | 4.2.3 |
| 构建类型 | Release（range-v3 测试默认 `-O3 -Ofast -DNDEBUG -pedantic-errors`） |
| 标准 | `-std=c++14`（`RANGES_CXX_STD=14`） |
| 本库注入 | `-DCMAKE_CXX_FLAGS="-isystem <worktree>/include"` |
| 基线构建目录 | `/home/wpx/桌面/tmp/.build-rv3`（工作区内、不在仓库内；基线采集早于单核约束，`-j8`） |
| 移植构建目录 | `/home/wpx/桌面/tmp/.comment-clean/port-range-v3/build` |

基线（未修改的 worktree 树）实测：**0 error / 5 warning / ctest 255/255 PASS**。
5 条 warning 全部为 `range/v3/detail/variant.hpp:325 -Wmaybe-uninitialized`（宿主 GCC 对 variant
union 的既有告警，与移植无关）。

## 2. 替换口径与实际实施

用户裁决口径：用本仓 18 个模块**完全替换** range-v3 用到的相关设施，同一设施不得 std/cxx14 混用；
移动语义用本仓 tag/rvalue 模型；本仓没有的（C++11 变参/完美转发语言特性、string/iostream/
initializer_list 等）允许保留宿主 std 并列明；库缺陷只报告不修。

实施方式（可重放，脚本见 `scripts/`）：
1. **词法遮蔽**（注释/字符串等长替换为空白）后整词替换 `std::X` → `cxx14::X`；
2. 跳过 `namespace std { ... }` 块（range-v3 对 `std::tuple_size/tuple_element/hash` 的偏特化
   必须留在宿主 std）；
3. `declval` **只替换单引用形式** `declval<T&>`（与 std 精确等价）；非引用形式 61 处保留宿主
   （返回 `T&` ≠ `T&&`，B 类边界，登记 §8）；
4. 每个被改头文件在 include guard 后插入 `#include <range/v3/detail/cxx14_compat.hpp>`
   （幂等），该适配层是**消费方 glue**（见 §7），不属于 cxx14 库；
5. 少量对象字面量常量语境（`npos()`、`reverse_find_index<Tags,T>()`、`single_pass_t<Adapt>()`）
   改为 `::value`（§8 B1 的消费方绕行）；
6. 测试树只做 **tag 身份改写**（4 个测试文件的 `std::true_type/false_type/integral_constant`
   → `ranges::cxx14_port::*`），测试逻辑未改、未跳过。

## 3. 替换规模

统计口径：`include/` 树（318 个 `.hpp`）中被替换的 std 限定名出现次数；`cxx14::` = 本仓 facility，
`ranges::cxx14_port::` = compat 层（精确 trait / tag 组）。

- **102 个库头**被改（占 318 的 32.1%）；4 个测试文件 tag 改写；1 个新增 compat 头。
- 替换总数 **843**：`cxx14::` **344** 处 + `ranges::cxx14_port::` **499** 处。

| 设施 | 处数 | 设施 | 处数 |
|---|---:|---|---:|
| `declval`（引用形式） | 130 | `true_type` / `false_type` | 91 / 82 |
| `is_nothrow_constructible` | 65 | `integral_constant` | 37 |
| `addressof` | 28 | `is_reference` | 27 |
| `enable_if_t`（alias） | 24 | `is_nothrow_assignable` | 22 |
| `remove_reference` | 19 | `is_nothrow_move_constructible` | 19 |
| `is_object` | 18 | `is_lvalue_reference` | 13 |
| `allocator` | 13 | `remove_cv` | 12 |
| `is_integral` | 12 | `is_nothrow_default_constructible` | 11 |
| `is_void` | 10 | `is_nothrow_copy_constructible` / `is_assignable` | 10 / 10 |
| `less/equal_to/greater/plus…`（比较器） | 9 | `is_convertible` / `decay` / `is_function` / `add_*` | 其余 |

被替换文件分布（Top）：`range/v3/view` 43、`range/v3/utility` 15、`range/v3/iterator` 9、
`range/v3/algorithm` 6、`range/v3/action` 6、`range/v3/range` 5、`range/v3/detail` 5、
`concepts` 3、`meta` 2。

## 4. 构建与测试（真实输出）

命令（单核串行）：

```bash
cmake -S example/range-v3 -B <build> -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 \
  -DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-isystem <worktree>/include"
cmake --build <build> -j1
ctest --test-dir <build> -j1
```

结果：

```
$ cmake --build <build> -j1        # 清空 build 目录后的最终全量构建
[100%] Built target range.v3.example.view.filter
BUILD rc=0            # 0 error / 5 warning

$ ctest --test-dir <build> -j1
100% tests passed, 0 tests failed out of 255
Total Test time (real) =   2.57 sec
CTEST rc=0            # 255/255
```

- 覆盖：245 个测试 TU（algorithm/action/iterator/functional/numeric/range/utility/view/
  experimental + 回归/示例），255 个 ctest 用例；**无静默跳过**（没有改动任何 `#if 0`/disable/
  测试过滤；4 个测试文件只改 tag 类型名，测试断言与数据未变）。
- 迭代过程中的中间失败均为**移植接口问题**（已在 `scripts/transform.py` 的 post-pass 固化），
  不是测试逻辑改动：`single_pass{}` 对象实参、`npos()/reverse_find_index` 常量语境、
  `semiregular_box` 的 tag 派发、`std::tuple_size` 与 cxx14 tag 的身份边界等。

## 5. warning 对比

| 运行 | 数量 | 来源 |
|---|---:|---|
| 基线 | 5 | 全部 `range/v3/detail/variant.hpp:325 -Wmaybe-uninitialized` |
| 移植后 | 5 | 全部 `range/v3/detail/variant.hpp:327 -Wmaybe-uninitialized` |

逐条同源同文，仅因文件头插入 compat include（+2 行）导致行号 325→327；**无新增 warning**
（0 条来自本次替换或 cxx14 头）。本库头以 `-isystem` 注入，第三方头告警按依赖处理。

## 6. 剩余宿主 std 清单（逐项理由）

> 口径允许保留宿主 std 的是「本仓没有的功能」。以下逐项说明**为什么本仓不能承接**（均为实测/语言级
> 事实，最小复现见 §8）：

| 保留项（库头中） | 处数（头/测试） | 理由 |
|---|---:|---|
| `std::move` / `std::forward` | 870 / 27 | **语言级**：本仓 move 是 tag/rvalue 载体，不能绑定 C++11 `T&&`/转发引用；range-v3 泛型管道（`Rng&&`、引用折叠）无法用 tag 表达。见 r06 |
| `std::vector/std::array/std::string/...` 容器 | 18 / 400+ | 本仓有 `cxx14::vector/array`（可运行，见 r07 探针），但 range-v3 公开 API/测试数据面是宿主容器；整组换容器会把 245 TU 的测试数据全部换掉，且本仓**无 string/iostream**，超出本轮范围（§9-2） |
| `std::pair/std::tuple/get/tie/tuple_size/tuple_element` | 88+84 / 170+42 | 宿主 std 类型身份 + `namespace std` 内偏特化是 range-v3 公开协议；本仓 tuple 定长（>N 元无特化）。见 §9-3 |
| `std::unique_ptr/shared_ptr/make_shared` | 12 / 319 | 本仓智能指针移动是 tag 形态（`cxx14::move` 可自洽，r08 探针 rc=0），但测试面 319 处 + 与容器绑定，属同一未完成组 |
| `std::iterator_traits` / iterator tag / `next/prev/distance/advance` | 9+16 / — | 两套 tag 类型体系；range-v3 迭代器需与宿主容器迭代器互操作 |
| `std::ref/reference_wrapper/function/invoke/mem_fn` | 52 / 15 | 公开 API 边界（消费方传 `std::ref`）；本仓 `cxx14::ref` 存在但整组换需改公开契约 |
| `std::string/iostream/initializer_list/numeric_limits/cstddef/bad_alloc` | 53/19/… | 语言/ABI 设施或本仓无对应公开面（`initializer_list`、`iostream`、`numeric_limits`、`size_t`） |
| `std::swap/exchange` | 4/1 | 本仓 swap 只覆盖 class/union/数组，标量缺失；exchange 要求可拷贝 |
| `std::exception/type_info/exception_ptr` | 2/4/1 | RTTI/异常是语言/ABI 边界；本仓 `error` 只有 `exception_ptr`、`typeindex` 不提供 `type_info` |
| `std::atomic/std::mutex/lock_guard` | 1/2/1 | 本仓有 atomic/mutex，但 API 形态（memory_order 实参、lock 语义）不同，且仅 3 处、收益低（§9-4） |
| C++11 变参模板 / 完美转发 / alias 模板 / 变量模板 | 语言特性 | 语言级（§9-1）；alias 模板已用 compat 层（C++14）包装 |

## 7. compat 适配层（`include/range/v3/detail/cxx14_compat.hpp`，472 行）

不是 cxx14 库的一部分，是**消费方 glue**，只包含 cxx14 伞头 + 宿主 `<tuple>`，内容包括：

1. **alias 模板**（C++14 语言特性包装 cxx14 trait）：`cxx14::enable_if_t / remove_cv_t /
   conditional_t / common_type_t / …`（C++98 库不可能提供 alias 模板，属语言特性）。
2. **库缺陷精确绕行**（报告为 A/B 类，不改库）：`ranges::cxx14_port::` 精确 trait 组
   （`T&&` 形态、move-only、noexcept 析构、constexpr integral_constant、`__is_convertible`
   等），基于 C++14 语言特性/内建实现，基类统一为本层 tag（保证整组 tag 身份自洽）。
3. **宿主 std × cxx14 tag 边界适配**：`tuple_size_is<T,N>` 按值替代
   `derived_from<std::tuple_size<T>, meta::size_t<N>>`（§8 B2）。

## 8. 库缺陷 / 缺口（最小复现 + A/B/C）

复现目录 `repros/`，一键 `bash repros/run.sh`（g++ 15.2，`-std=c++14 -isystem <repo>/include`）：

| 编号 | 类 | 内容 | 复现结果 |
|---|---|---|---|
| A1 | A（缺陷） | `cxx14::is_nothrow_destructible` 对「非平凡但 noexcept」析构判 false（GCC 无 `__is_nothrow_destructible` 内建，库近似） | `r01`：std=1 cxx14=0 → REPRODUCED |
| A2 | A（缺陷） | `T&&` 形态 trait 覆盖缺失：`remove_reference<int&&>` 仍为 `int&&`、`is_reference<int&&>`=false、`decay<int&&>` 错、`add_rvalue_reference<int>`=int& | `r02`：4 项全命中 → REPRODUCED |
| A4 | A（缺陷） | `is_nothrow_move_constructible/is_move_constructible` 是「移动即拷贝」近似 → `std::unique_ptr` 判 false | `r03`：std=1 cxx14=0 → REPRODUCED |
| B1 | B（边界，可修） | `cxx14::integral_constant` 转换运算符/`operator()` 非 constexpr → 对象字面量不能参与常量表达式（std 可以） | `r04` 编译失败（REPRODUCED），`r04b` 改 `::value` 通过 |
| B2 | B（tag 身份边界） | `std::tuple_size<std::pair>` 派生自 **std**`::integral_constant`，与 cxx14 tag 不同源 → range-v3 的 `derived_from<tuple_size<T>, meta::size_t<2>>` 恒假 | `r05`：std-base=1 cxx14-base=0 → REPRODUCED |
| B3 | B（语言级） | cxx14 tag 模型不能绑定 C++11 `T&&`：对 native `T(T&&)` 类型 `cxx14::move(x)` 不能当 `std::move` 用 | `r06` 编译失败（REPRODUCED） |

处置：A1/A2/A4/B1/B2 均为**消费方绕行**（compat 层精确实现 / 对象字面量改 `::value` /
按值比较 tag），**未改库**；建议库侧修复项：A2 加 `#if __cplusplus>=201103L` 的 `T&&` 偏特化、
A4 按 `T&&` 判定 move、A1 noexcept 析构探针、B1 C++11+ constexpr 守卫。

**正向探针**：`cxx14::vector<int>` + 迭代器 + `cxx14::sort` 在 `-std=c++14` 下编译并运行
（sum=6）；`cxx14::unique_ptr` + `cxx14::move` 自洽（rc=0）。

## 9. 阻塞项（上报，未静默跳过）

1. **移动语义 tag 模型（最大阻塞）**：`std::move` 870 处 / `std::forward` 27 处（库头）+ 182 处
   （测试）。本仓 `cxx14::move` 对非平凡类型返回 `tag<T>`，只被 cxx14 类型（有 `tag` 构造/赋值入口）
   消费；range-v3 的 `Rng&&` 转发引用、引用折叠、`std::forward` 的泛型位置是**语言特性**，
   tag 无法表达（r06 给编译错误证据）。要对本仓 tag 模型落地需：(a) 把 range-v3 全部 cursor/
   迭代器/视图改为 tag 构造（数百个类型、公开 API 变更）；(b) 测试面把 245 TU 的 182 处
   `std::move` + 319 处 `unique_ptr` 改写为 tag 调用（属改测试代码）。**需要用户裁决是否接受
   公开 API/测试面的这种侵入式改写**。
2. **容器/iterator 组**：cxx14 有 `vector/array` 等（实测可运行），但 range-v3 公开 API 与
   245 测试 TU 的数据面是宿主容器（vector 400 处、string 215 处，本仓无 `string/iostream`）；
   全量换会把测试数据与公开契约一起换，且 cxx14 迭代器 tag 与宿主迭代器 tag 是两套类型。
3. **tuple/pair 组**：本仓 tuple 定长（0/2/…/10 元），无变参；宿主 `std::tuple_size/element/get`
   是 range-v3 公开特化协议（`namespace std` 内），换 cxx14 需迁移该协议并改 170+42 处测试数据。
4. **atomic/concurrency/error/typeindex**：本仓有对应模块，但 `atomic` API（memory_order）、
   `error`（无 `exception` 类，仅 `exception_ptr`）、`typeindex`（不提供 `type_info`）形态不同，
   且 range-v3 使用点共 ~8 处；本轮未换，建议下轮单独评估。
5. **C++11 变参模板 / 完美转发**：语言特性，本仓 `variadic` 是 0~8 元 typelist 宏模拟，
   不能承接 `template<class...Ts>` 与参数包展开（属语言级，非库缺 API）。

## 10. 可重放与产物

```
example/range-v3/include/range/v3/detail/cxx14_compat.hpp   # 新增 glue（472 行）
example/reports/range-v3/scripts/transform.py               # 就地替换脚本（幂等，可重放）
example/reports/range-v3/repros/                            # 6 个最小复现 + run.sh + results.txt
example/reports/range-v3/logs/                              # 替换统计/构建/ctest 日志（见 §11）
```

重放：`python3 example/reports/range-v3/scripts/transform.py --include-dir example/range-v3/include
--facilities traits,integral,functional,memory` + `--tests` 处理测试 tag。

## 11. 验证命令与日志

```bash
# 基线（宿主 std 树）
cmake -S example/range-v3 -B <base> ... ; cmake --build <base> -j1 ; ctest --test-dir <base> -j1
# → 0 error / 5 warning / 255/255 PASS

# 移植后
cmake -S example/range-v3 -B <build> ... -DCMAKE_CXX_FLAGS="-isystem <worktree>/include"
cmake --build <build> -j1      # → BUILD rc=0，0 error，5 warning（variant.hpp:327）
ctest --test-dir <build> -j1   # → 100% tests passed, 0 failed out of 255
```

日志（工作区内，非 /tmp）：`logs/build-full.log`（最终全量构建，0 error/5 warning）、
`logs/ctest.log`（255/255）、`logs/configure.log`、`logs/baseline-{build,ctest}.log`（基线）、
`logs/replace-stats-phase1.json`（替换统计）。构建目录 `/home/wpx/桌面/tmp/.comment-clean/port-range-v3/`
不在仓库内；**全流程未使用系统 /tmp**（更早的 /tmp 探针已清理）。

## 12. 局限声明

- 本报告数字为 g++ 15.2 / Release / x86-64 Linux；未做 clang/多平台矩阵（属 infra 范围）。
- 「全量移植」按用户新口径做到**可闭合的模块组**：type_traits+integral 整组、functional 比较器、
  memory（allocator/addressof）、utility declval 引用形式；移动语义、容器、iterator、tuple、
  smart_ptr 属 §9 阻塞项，**未写成交付代码**（不做"部分替换却宣称完成"的假绿）。
- 测试全过验证的是「当前替换 + compat 绕行」的行为一致性；compat 层是消费方 glue，长期应下沉为
  库侧 C++11+ 分支（§8 建议）。
