# iterator 模块 · 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报与真实性）** |
| 模块 | `iterator`（`include/cxx14/iterator/iterator.hpp`（单头，公开实现与 range 访问 helper 均在本头）；`tests/unit/iterator/**`、`tests/cxx14/iterator/**`、`tests/regression/iterator/**`、`tests/negative/iterator/**`） |
| worktree / 分支 | 审计：`/home/honor/桌面/tmp/cxx14-115-worktrees/iterator` / `ver115/iterator`（基线 `84acc17ae`）；测试落地：`/home/honor/桌面/tmp/cxx14-iron-worktrees/g3` / `ver115/iron-g3`（基线 `b81b27b5f`）；最终态主仓 `/home/honor/桌面/code/cxx14-on-cxx98`（`ver115/integration`，`a947fd5f5`；库侧异常规范统一 `c35c77914`） |
| 基线 | 1.1.4 `84acc17ae` |
| 参考 | C++14 标准 N4140 `[iterator.range]` 24.7、`[istreambuf.iterator]` 24.6.3、`[ostreambuf.iterator]` 24.6.4、`[stream.iterators]` 24.6.1/24.6.2、`[reverse.iterators]` 24.5.1、`[move.iterators]` 24.5.3、`[insert.iterators]` 24.5.2、`[iterator.operations]`；vendored GCC 6.4 `third_party/gcc-6.4/include/c++/6/{iterator,bits/stl_iterator.h,bits/stl_iterator_base_funcs.h,bits/stl_iterator_base_types.h,bits/stream_iterator.h,bits/streambuf_iterator.h,bits/range_access.h}`（逐条核对，契约选择基准）；标准强制项另与本机 g++ 13.3 `-std=c++14` 的 `std` 严格对拍 |
| 编译器 / 矩阵 | 本机 g++ 13.3.0 / clang++ 18.1.3，严格档 `-std=c++98`（unit/regression）与 `-std=c++14`（cxx14 TU），`-Wall -Wextra -Werror -pedantic-errors`；其余平台矩阵由总验证轮统一执行 |
| 结论 | **P0 = 10（已落实）**：`istreambuf_iterator` 3 个构造、`ostreambuf_iterator` 2 个构造与 `failed()`、数组 `begin`/`end`/`cbegin`/`cend` 共 10 处无条件不抛声明，当前以 `CXX14_DETAIL_NOEXCEPT` 表达（C++98 展开 `throw()`，C++11+/MSVC 展开 `noexcept`；`iterator.hpp:58` include，10 处行号见 §2.1）。**P1 = 0**；**B = 1**（容器泛型 `cbegin/cend` 条件 `noexcept` 省略，`:2043`/`:2058`）；**P2 = 3 项登记**（现代 libstdc++ C++17 强化 20 项按 C++14 基线直接断言/契约选择；C++98 类类型 trait 精确性边界；探针/文档留档）。C 类 C++17 设施不实现，既有负向 7 文件（runner 9 项）；无新增负向。 |
| 测试 | cxx14：`iterator_cxx14_a5_noexcept_test.cpp`（370 行、3 TEST、89 `static_assert`、40 EXPECT）；`iterator_cxx14_exact_traits_test.cpp`（163 行、1 TEST、20 `static_assert`、8 EXPECT）；`iterator_cxx14_range_sfinae_test.cpp`（86 行、1 TEST、5 `static_assert`、7 EXPECT）。unit：`noexcept_spec_test.cpp`（100 行、4 TEST、31 EXPECT）；`conversion_safety_test.cpp`（608 行、7 TEST、133 EXPECT）；`traits_test.cpp`（510 行、9 TEST、121 EXPECT）。regression：`hunt_ex_b9_b6_test.cpp`（376 行、2 TEST、37 EXPECT）。模块 **20 个目标**：15 unit + 2 regression + 3 cxx14；负向 7 文件/9 项 |
| 源码改动 | `include/cxx14/iterator/iterator.hpp`：10 处 P0 声明加异常规范（当前由 `CXX14_DETAIL_NOEXCEPT` 承载，`:58` include `noexcept_spec.hpp`）；无行为/布局/签名改动，无其他 include/宏增删 |
| 结果 | 两编译器严格档：iterator **20/20 PASS**（15 unit + 2 regression + 3 cxx14），0 警告 0 错误；与 algorithm 合计 **43/43 PASS**；负向 iterator **9/9 PASS**。按 lead 指令未跑全量 327 |

## 1. 审计口径与关键事实

### 1.1 P 级与判定口径

- **P0**：C++14 无条件 `noexcept`（或标准 `noexcept(true)` 的析构/拷贝）被 N4140/GCC 6.4 明确要求而本库缺失，且体内确无可抛操作 → 必须补，统一以 `CXX14_DETAIL_NOEXCEPT` 表达（C++98 展开 `throw()`，C++11+/MSVC 1900+ 展开 `noexcept`；C++98 模式不引入 C++11 关键字）。
- **P1**：可静态确认但要改语义/签名/布局的项 → 登记不改。
- **B（条件 noexcept 不可表达）**：N4140 要求 `noexcept(条件)`，而 C++98 无 `noexcept` 运算符/`decltype`，无法写条件异常规范 → 登记，不得写成无条件规范（否则违 A/B 真实性红线）。
- **P2**：现代 libstdc++（GCC 13）按 C++17 强化的、但 N4140 与 GCC 6.4 均未声明的 noexcept；C++98 语言边界/文档留档。
- **C**：C++17 及以后设施（既有 `size/empty/data` 非成员、`initializer_list` range 重载）→ 既有负向测试覆盖，本版不新增实现。

### 1.2 公开面 noexcept 载体盘点（N4140 与 GCC 6.4 逐条核对）

| API 组 | N4140 条款 | GCC 6.4 参考位置 | 标准异常规范 | 本库当前 | 结论 / 登记 |
|---|---|---|---|---|---|
| `istreambuf_iterator` 默认/`istream&`/`streambuf*` 构造 | [istreambuf.iterator] 24.6.3 | `bits/streambuf_iterator.h:102,112,116` `_GLIBCXX_USE_NOEXCEPT` | 无条件 `noexcept` | 3 处 `CXX14_DETAIL_NOEXCEPT`（`:1638`/`:1642`/`:1646`） | **P0×3**（已落实） |
| `istreambuf_iterator` 拷贝构造、析构 | 24.6.3 p1/p2（trivial copy ctor、trivial dtor） | 同文件 `:106` `noexcept = default`、`:108` `~... = default` | `noexcept = default`（平凡） | 未显式声明；隐式成员 `noexcept(true)`（实测 copy=1、dtor=1） | **A 已满足**，不改 |
| `ostreambuf_iterator` `ostream&`/`streambuf*` 构造 | [ostreambuf.iterator] 24.6.4 | `bits/streambuf_iterator.h:241,245` | 无条件 `noexcept` | 2 处 `CXX14_DETAIL_NOEXCEPT`（`:1764`/`:1768`） | **P0×2**（已落实） |
| `ostreambuf_iterator::failed() const` | 24.6.4 | `:275` | 无条件 `noexcept` | `:1798` `CXX14_DETAIL_NOEXCEPT` | **P0×1**（已落实） |
| `ostreambuf_iterator` 拷贝/析构 | 隐式 | 隐式 | 平凡 `noexcept(true)` | 未显式声明；隐式 `noexcept(true)`（copy=1、dtor=1） | **A 已满足**，不改 |
| `istreambuf_iterator` 其余成员（`equal`/`operator*`/`++`/`operator==/!=`） | 24.6.3 | 同文件无 noexcept | 无 | 无 | A（标准无要求；A5 负向/运行期断言锁定） |
| `ostreambuf_iterator` 其余成员（`operator=`/`*`/`++`/`_M_put`） | 24.6.4 | 同文件无 noexcept | 无 | 无 | A |
| `istream_iterator` 全部构造/操作 | [stream.iterators] 24.6.1 | `bits/stream_iterator.h` 0 处 noexcept | 无 | 无（默认构造 `!noexcept`；`(istream&)`/copy/`*`/`++` 无规范） | A；现代 std 强化见 §3.2（P2-1） |
| `ostream_iterator` 全部构造/操作 | [stream.iterators] 24.6.2 | 同上 0 处 | 无 | 无（2 构造/拷贝/`*`/`++` 无规范；`operator=` 无） | A；现代强化见 §3.2（P2-1） |
| 数组 `begin(T(&)[N])`、`end(T(&)[N])` | [iterator.range] 24.7（`constexpr ... noexcept`） | `bits/range_access.h`（GCC 6.4 实现漏标注 noexcept，N4140 明确要求） | 无条件 `noexcept` | 2 处 `CXX14_DETAIL_NOEXCEPT`（`:2002`/`:2032`） | **P0×2**（按 N4140 补，不照抄 GCC 6.4 漏标） |
| 数组 `cbegin/cend(const T(&)[N])` | [iterator.range] 24.7（条件 `noexcept`；对数组条件恒真） | `bits/range_access.h`（GCC 6.4 仅泛型条件版，无数组重载；本库数组重载直接返回指针，条件恒真） | 恒真 `noexcept` | 2 处 `CXX14_DETAIL_NOEXCEPT`（`:2048`/`:2063`） | **P0×2**（已落实） |
| 容器泛型 `cbegin(const C&)`、`cend(const C&)` | [iterator.range] 24.7 | `bits/range_access.h:116,127` `noexcept(noexcept(begin(c)))` | **条件** `noexcept` | 无（`:2043`/`:2058`，直接 `typename C::const_iterator`） | **B-1**（C++98 不可表达；§4） |
| 容器泛型 `begin/end/rbegin/rend/crbegin/crend` | [iterator.range] 24.7 | `bits/range_access.h` 无 noexcept | 无 | 无 | A（A5 负向断言 0=0） |
| 数组 `rbegin/rend/crbegin/crend` | [iterator.range] 24.7 | `bits/range_access.h` 无 noexcept（N4140 数组 rbegin/rend 亦无） | 无 | 无 | A；现代 std 强化见 §3.2（P2-1） |
| `std::valarray` 互操作 `begin/end/cbegin/cend` | N4140 [iterator.range] 无 valarray 条目 | `bits/range_access.h` 前向声明无 noexcept | 无 | 无 | A；现代强化见 §3.2（P2-1） |
| `reverse_iterator` 全部成员与 `make_reverse_iterator` | [reverse.iterators] 24.5.1 | `bits/stl_iterator.h` 97–220 无 noexcept | 无 | 无 | A；现代强化见 §3.2（P2-1） |
| `move_iterator` 全部成员与 `make_move_iterator` | [move.iterators] 24.5.3 | `bits/stl_iterator.h` 无 noexcept | 无（平凡成员拷贝隐式 `noexcept(true)`） | 无显式规范；lvalue/rvalue 拷贝 `noexcept=1`、转换构造 `=0`（直接断言锁定，§2.2/§3.1） | A（契约值） |
| `back/front/insert_iterator` | [insert.iterators] 24.5.2 | 无 noexcept | 无 | 无 | A（A5 负向断言） |
| `distance/advance/next/prev` | [iterator.operations] | `bits/stl_iterator_base_funcs.h` 无 noexcept | 无 | 无 | A（A5 负向断言） |
| `__normal_iterator` 及其比较/算术自由函数 | libstdc++ 内部设施 | `bits/stl_iterator.h:858–968` 多 `_GLIBCXX_NOEXCEPT` | （内部，非公开） | 按 C 类不提供 `std::iterator` 基类/内部设施 | 不适用；既有负向 `neg_iterator_base_not_provided.cpp` 锁定 |

> 当前 `include/cxx14/iterator/iterator.hpp` 全头共 **10 处** `CXX14_DETAIL_NOEXCEPT`（即 §2.1 的 10 处 P0），另仅 `:58` 一处 `noexcept_spec.hpp` include；无显式条件异常规范、无 `throw()` 字面写法。

### 1.3 规范载体与声明边界

- **`CXX14_DETAIL_NOEXCEPT`**（`include/cxx14/detail/platform/compiler/noexcept_spec.hpp`，30 行）：`:23-28` 定义——`(defined(_MSC_VER) && _MSC_VER >= 1900) || (__cplusplus >= 201103L)` 时展开 `noexcept`，否则展开 `throw()`。C++98 模式保持 `throw()`（无 C++11 关键字）；C++11/14 模式改用 `noexcept`，以保证 MSVC 等实现上「违约 terminate」语义与 GCC/Clang 一致。二者对无条件不抛声明在 `noexcept(expr)`/`is_nothrow_*` 上的可观察语义一致。
- **拷贝/析构隐式满足**：未为 `istreambuf_iterator`/`ostreambuf_iterator` 的拷贝构造或析构显式添加声明；二者隐式 `noexcept(true)`，实测 C++14 `noexcept(copy)=1`、C++98 `is_nothrow_copy_constructible=1`、`is_nothrow_destructible=1`。不显式改写可保持既有平凡性（`is_trivially_copy_constructible` 等）。
- **无行为/布局/签名改动**：10 处声明只在函数声明尾添加异常规范；异常规范不参与重载决议，C++14 及以前不改变函数类型；无数据成员/基类/布局变化。
- **未加规范的成员（有意保持无规范）**：`operator*`、`operator++`、`operator=`、`equal`、比较/交换运算、reverse/move/insert/stream 迭代器、`make_*`、`distance/advance/next/prev`、valarray 重载、容器泛型 range access、数组 `rbegin/rend/crbegin/crend`、`__range_*` 辅助。它们体内有用户/宿主可抛调用，或标准本无 `noexcept`；补标会构成「声称不抛但实际可抛」的假 A，并可能在 C++14 下 `std::terminate`。A5 的 44 条 `!noexcept(...)` 负向断言与 trait 断言共同防止误加。

## 2. P0 修复清单与声明载体

### 2.1 10 处 P0 声明

| # | 位置（当前行号） | 声明 | 体内可抛性核对 | GCC 6.4 / N4140 依据 |
|---|---|---|---|---|
| 1 | `iterator.hpp:1638` | `istreambuf_iterator() CXX14_DETAIL_NOEXCEPT` | 仅初始化指针 `0` 与 `int_type`（`traits_type::eof()`，标量） | GCC6.4 `:102`；24.6.3 |
| 2 | `iterator.hpp:1642` | `istreambuf_iterator(istream_type& __s) CXX14_DETAIL_NOEXCEPT` | 宿主 `__s.rdbuf()`（C++98 `basic_ios::rdbuf()` 不抛）+ 标量初始化 | GCC6.4 `:112`；24.6.3 |
| 3 | `iterator.hpp:1646` | `istreambuf_iterator(streambuf_type* __s) CXX14_DETAIL_NOEXCEPT` | 仅指针/标量初始化 | GCC6.4 `:116`；24.6.3 |
| 4 | `iterator.hpp:1764` | `ostreambuf_iterator(ostream_type& __s) CXX14_DETAIL_NOEXCEPT` | 宿主 `__s.rdbuf()` + 指针比较 `!_M_sbuf` | GCC6.4 `:241`；24.6.4 |
| 5 | `iterator.hpp:1768` | `ostreambuf_iterator(streambuf_type* __s) CXX14_DETAIL_NOEXCEPT` | 仅指针/标量初始化 | GCC6.4 `:245`；24.6.4 |
| 6 | `iterator.hpp:1798` | `bool failed() const CXX14_DETAIL_NOEXCEPT` | 返回 `bool` 成员 | GCC6.4 `:275`；24.6.4 |
| 7 | `iterator.hpp:2002` | `begin(_Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT` | 返回数组首指针（不抛） | N4140 24.7；GCC6.4 漏标注 |
| 8 | `iterator.hpp:2032` | `end(_Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT` | 指针算术 `__arr + _Nm`（不抛） | N4140 24.7；GCC6.4 漏标注 |
| 9 | `iterator.hpp:2048` | `cbegin(const _Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT` | 返回 `const` 首指针（不抛） | N4140 24.7 条件恒真；GCC6.4 无数组重载 |
| 10 | `iterator.hpp:2063` | `cend(const _Tp (&__arr)[_Nm]) CXX14_DETAIL_NOEXCEPT` | 指针算术（不抛） | 同上 |

> 上述 10 处为无条件不抛声明，当前规范载体为 `CXX14_DETAIL_NOEXCEPT`；C++98 展开 `throw()`，C++11+ 展开 `noexcept`。`iterator.hpp:58` 为配套 include（`<cxx14/detail/platform/compiler/noexcept_spec.hpp>`）。

### 2.2 防误加与 P0 复核

- **编译期正向/标准强制项**：A5 中 25 条 `noexcept(...)` 正向/标准强制项 parity 断言（istreambuf 构造、ostreambuf 构造、`failed()`、数组 begin/end/cbegin/cend 等）+ `exact_traits` 的 5 条 streambuf nothrow 直接断言与 5 条 `std` parity；`iterator_cxx14_exact_traits_test.cpp` 另覆盖适配器构造性与 move-only 约束。
- **编译期负向/防误加**：A5 44 条 `!noexcept(...)` 负向断言（reverse/move/insert/stream、数组 rbegin/rend/crbegin/crend、valarray、容器 range、B-1 容器 cbegin/cend、操作符文法等）+ 2 条 move-only 负向 trait 断言。
- **运行期**：C++98 `noexcept_spec_test.cpp` 4 TEST（平凡拷贝/析构 `EXPECT_TRUE`、`ostreambuf` 无默认构造 `EXPECT_FALSE` 与 streambuf/数组/容器 range 行为）；C++14 A5 3 TEST、exact_traits 1 TEST、range_sfinae 1 TEST 覆盖 streambuf 读写、数组/容器 8 个 range 函数、适配器构造与 B9 非 range SFINAE。

## 3. 参考对照矩阵与契约选择

### 3.1 108 表达式 + 7 trait 核对（最终态）

探针目录 `/home/honor/桌面/tmp/cxx14-115-probes/iterator/`（不入库）：`gen_probe.py` 生成 108 行同一表达式在 `cxx14::` 与 `std::` 下的 `noexcept(...)` 对比，另 7 行 nothrow trait 对比。最终核对结果：

| 类别 | 表达式行 | trait 行 | 本库直接断言值 | GCC 6.4 / N4140 基线 | 现代 libstdc++（GCC 13，C++17 强化） | 登记 |
|---|---:|---:|---|---|---|---|
| P0 覆盖（streambuf 构造 / `failed` / 数组 range 等） | 16 | 5 | 与标准一致（streambuf 构造/`failed` 为 `true`、nothrow trait 推论一致；`ostreambuf_iterator` 无默认构造） | 与标准一致（GCC 6.4 数组 `begin/end` 漏标注由 N4140 补正） | 一致 | 标准强制项（A/P0 已落实；A5 + exact_traits 直接断言/parity） |
| 标准未规定 20 项（§3.2） | 19 | 1 | 0（非 noexcept） | 0（无 noexcept） | 1（C++17 强化） | **标准未规定/契约选择** |
| 其余无差异项 | 73 | 1 | 0 | 0 | 0 | A（A5 负向断言锁定） |

### 3.2 20 项「标准未规定/契约选择」（现代 libstdc++ 强化，不跟随）

| 组 | 行数 | 本库直接断言值 | 现代 libstdc++（GCC 13） | N4140 / GCC 6.4 基线 |
|---|---:|---|---|---|
| 数组 `rbegin/rend`（非常量/常量） | 4 | 0 | 1 | 24.7 与 GCC6.4 均无 noexcept（`crbegin/crend` 两侧 0=0） |
| `valarray` `begin/end/cbegin/cend` | 4 | 0 | 1 | N4140 无 valarray 条目；GCC6.4 前向声明无 noexcept |
| `reverse_iterator` 默认/1 参/拷贝/转换拷贝/`base()` | 5 | 0 | 1 | 24.5.1 与 GCC6.4 全无 noexcept（`*`/`->`/`[]`/`++`/`--`/`+`/`-` 两侧 0=0） |
| `istream_iterator` 默认构造 | 1 | 0 | 1 | 24.6.1 与 GCC6.4 无 noexcept（`(istream&)`/copy/`*`/`++` 两侧 0=0） |
| `ostream_iterator` 2 构造/拷贝/`*`/`++` | 5 | 0 | 1 | 24.6.2 与 GCC6.4 无 noexcept（`operator=` 两侧 0=0） |
| `is_nothrow_default_constructible<istream_iterator<int>>` | 1 | 0 | 1 | 与上同（trait 行） |

现代 std 的强化属 C++17 之后修订（P0031R0 的 `constexpr`/`noexcept` 范围访问与迭代器、P0881 等）；本库目标为 C++14，**不跟随**，避免把 C++17 语义混入 C++14 档。20 项全部以 cxx14 侧直接断言 `!noexcept(cxx14::...)` 锁定，并登记为「标准未规定/契约选择」；C++14 TU 不再对宿主 `std` 比对本组。

### 3.3 C++98 档可观测性与 trait 精确性

- C++98 无 `noexcept` 运算符与 `is_nothrow_*`，故 `noexcept(expr)` 断言与类类型 nothrow trait 精确值统一放在 `tests/cxx14/iterator/`；C++98 侧只保留可在 C++98 严格成立的本库契约直接断言（隐式平凡拷贝/析构、`ostreambuf` 无默认构造）与运行期行为测试。
- C++98 断言语句（含跨行）中 `std::` 出现 **0 次**（`std` 仅作输入数据/类型别名来源，见 §5.3）。
- 对 GCC 5–12 等支持 C++11+ 的编译器，C++14 nothrow trait 的精确性由 type_traits 1.1.5 表达式探针 `CXX14_TT_NOTHROW_EXPR_PROBE=1`（`CXX14_TT_EXPR_SFINAE_SAFE && CXX14_TT_CXX11`）保证：以 `noexcept(T(declval<Args>()...))` 精确判定；GCC 4.4–4.9 无 C++14 模式，本模块 cxx14 TU 由构建层语言能力门决定不注册（非跳过）。

## 4. P1 / B 登记

- **P1：0 项**。
- **B-1（条件 noexcept 不可表达，1 项）**：容器泛型 `cbegin(const C&)`/`cend(const C&)`（`iterator.hpp:2043`/`:2058`）。N4140 24.7 为 `noexcept(noexcept(std::begin/std::end(c)))`；本库与 GCC 6.4 一样以 `typename C::const_iterator` 直接实现（C++98 无 `decltype`/条件异常规范，且需保持 C++98 可编译），无法表达条件规范。当前 `noexcept(cxx14::cbegin(vec)) == false`：对「`begin` 不抛」的容器为保守假阴性（现代 std/`vector` 为 `true`）；对可抛 `begin` 的容器与标准一致（`false`）。登记不改；A5 以直接断言 `!noexcept(cxx14::cbegin/cend(...))` 固化 B 现状（不写成 A），不依赖宿主 `std`。待目标语言档支持 `decltype`+条件 `noexcept` 后再对齐。
- **未登记为 P0 的非无条件项**：`istreambuf/ostreambuf` 的 `operator*`/`++`/`=`/`equal` 等标准无 noexcept；数组 `rbegin/rend/crbegin/crend` 标准无；reverse/move/insert/stream iterator 标准无；均属「无要求」而非缺失。
- **C 类**：C++17 `size/empty/data` 非成员与 `initializer_list` range 重载不实现，`tests/negative/iterator/` 7 文件（runner 9 项）既有负向继续覆盖；本版无新增负向（P0 为补声明，无禁止 API 项；`throw()` 误加面由 A5 的 44 条负向直接断言约束）。

## 5. P2 与测试覆盖

### 5.1 P2 登记表

| 编号 | 内容 | 处置 |
|---|---|---|
| P2-1 | 现代 libstdc++ 按 C++17 强化的 20 项（§3.2）：数组 `rbegin/rend`、valarray、reverse/istream/ostream_iterator、`is_nothrow_default_constructible<istream_iterator>` | 按 C++14/GCC 6.4 基线在 cxx14 侧直接断言（`!noexcept`），登记「标准未规定/契约选择」；不与宿主 `std` 比对本组，不跟随 P0031R0/P0881。 |
| P2-2 | C++98 无 `noexcept` 运算符与类类型 nothrow trait 精确值；GCC 5–12 的 C++14 精确性依赖 type_traits 1.1.5 表达式探针 | C++14 TU 无条件断言（A5/exact_traits）；C++98 不要求类类型 nothrow trait；跨矩阵（GCC 5/7/9/11 等）由总验证轮复核（预期全绿）。 |
| P2-3 | 探针资产（108+7 生成器与输出）在桌面 `/tmp`，不入库；`docs/API分析/` 未逐项记录异常规范口径 | 参考值已固化在 A5/exact_traits 直接断言与本报告 §2/§3；文档同步归文档维护轮，不作为本轮缺陷。 |

### 5.2 测试文件与计数

| 文件 | 行数 | TEST | 断言计数 | 覆盖 |
|---|---:|---:|---|---|
| `tests/cxx14/iterator/iterator_cxx14_a5_noexcept_test.cpp` | 370 | 3 | 89 `static_assert`：44 条 `!noexcept` 负向、25 条 `noexcept(...)` 正向/标准强制项 parity、20 条 trait（10 直接 + 10 `std` parity）；40 EXPECT（26 EQ、9 TRUE、5 FALSE） | P0 表达式与 parity、数组 range、B-1 现状、20 项契约参考值、其余负向 noexcept、streambuf 读写与数组/容器 range 行为 |
| `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp` | 163 | 1 | 20 `static_assert`：5 条 streambuf nothrow 直接断言 + 5 条 `std` parity；4 条适配器 `is_constructible` 直接断言 + 4 条 parity；2 条 move-only 负向。8 EXPECT（5 EQ、2 FALSE、1 TRUE） | streambuf nothrow trait、reverse_iterator/move_iterator 适配器构造性、move-only 负向及运行期行为 |
| `tests/cxx14/iterator/iterator_cxx14_range_sfinae_test.cpp` | 86 | 1 | 5 `static_assert`（`decltype` 非 range SFINAE 探针）+ 7 EXPECT_EQ | B9：非 range 类型 `begin/end` SFINAE 兼容性 |
| `tests/unit/iterator/noexcept_spec_test.cpp` | 100 | 4 | 31 EXPECT（5 TRUE、3 FALSE、23 EQ） | C++98 平凡拷贝/析构、`ostreambuf` 无默认构造、streambuf/数组/容器 range 行为 |
| `tests/unit/iterator/conversion_safety_test.cpp` | 608 | 7 | 133 EXPECT（55 EQ、29 FALSE、49 TRUE） | 既有转换安全；C++98 断言只依赖本库等价物（§5.3） |
| `tests/unit/iterator/traits_test.cpp` | 510 | 9 | 121 EXPECT（17 EQ、9 FALSE、95 TRUE） | 既有 trait；C++98 断言只依赖本库等价物 |
| `tests/regression/iterator/hunt_ex_b9_b6_test.cpp` | 376 | 2 | 37 EXPECT（17 EQ、1 FALSE、19 TRUE） | B9 成员 range 行为与 B6 直接断言（回归）；C++98 |
| `tests/negative/iterator/*.cpp` | — | — | 7 文件（runner 计 9 项） | 负向 API/边界（全部 PASS） |

- 模块测试目标合计 **20**：`tests/unit/iterator/` 15 个 unit 目标 + `tests/regression/iterator/` 2 个回归目标 + `tests/cxx14/iterator/` 3 个 cxx14 目标。其余既有 C++98 unit 文件只调整断言内 `std::` 依赖形态（§5.3），测试点与断言数量不变。
- 测试源码零平台/编译器条件、零能力分档宏、零 `#if`（仅 `support_iterator_fixtures.hpp` 的 include guard）、零 `GTEST_SKIP`/条件早退；C++14 TU 由构建层语言能力门注册并以 `-std=c++14` 编译。

### 5.3 C++98 断言形态（只依赖本库等价物）

C++98 断言语句（含跨行）中 `std::` 出现 **0 次**；`std` 仅作输入数据/类型别名来源。最终形态：

| 文件 | 最终断言形态 |
|---|---|
| `noexcept_spec_test.cpp` | 纯 C++98 可严格成立断言（平凡拷贝/析构 `EXPECT_TRUE`、`ostreambuf` 无默认构造 `EXPECT_FALSE`）+ 行为测试；4 TEST/31 EXPECT |
| `conversion_safety_test.cpp` | 转换目标用文件内 `host_istream_ref`/`host_ostream_ref`/`host_streambuf_ptr` 别名；9 处 `double` 字面量隐式转换改 `double` 变量传参（仍测同一标准转换，严格档 clang 0 告警）；7 TEST/133 EXPECT |
| `traits_test.cpp` | 宿主 `std` 标签/容器/流迭代器类型用 `host_*` 别名，`std::ptrdiff_t`→`cxx14::ptrdiff_t`；9 TEST/121 EXPECT |
| `hunt_r2_adaptors_test.cpp` / `hunt_r2_operations_test.cpp` | 文件内别名 + `cxx14::ptrdiff_t`；断言不变 |
| `move_iterator_test.cpp` / `reverse_iterator_test.cpp` | `cxx14::ptrdiff_t`、`host_bidirectional_category` 别名 |
| `range_access_test.cpp` | `std::string` 期望改字面量 `EXPECT_EQ("zb", text)` |
| `ref_boundary_test.cpp` | `static_cast<std::size_t>`→`cxx14::size_t` |
| `special_members_test.cpp` | `std::vector<int>` 容器→`host_int_vector` 别名、`cxx14::size_t` |
| `stream_iterators_test.cpp` | 9 条 `std::string`/`std::wstring` 期望→字面量 `"..."`/`L"..."` |
| `hunt_ex_b9_b6_test.cpp`（regression） | `std::vector/list` 输入、`std::distance`→`cxx14::distance`、类型比较用别名；B9 成员 range 行为与 B6 直接断言保留 |
| `const_qualifier`/`distance_advance`/`insert_iterators`/`hunt_r2_edge`/`hunt_r2_b_01` | 断言行原本无 `std::`（`std` 仅输入/helper 类型） |

- 全局扫描：C++98 断言语句 `std::` = **0**；测试/门控/能力/平台宏 = **0**；非 include-guard `#if` = **0**（仅 `support_iterator_fixtures.hpp` 的 include guard）。

## 6. 跨模块发现、风险与交接

1. **type_traits 与 nothrow trait 精确性**：A5 的 10 条 nothrow trait 与 `exact_traits` 的 10 条 parity/直接断言现均无条件；GCC 5–12 的 C++14 档由 type_traits 1.1.5 表达式探针精确判定（预期全绿）；C++98 档类类型 trait 不要求精确（相关断言已迁入 C++14 TU）。GCC 4.4–4.9 无 C++14 模式，不注册 cxx14 TU。跨矩阵 GCC 5/7/9/11 的 `iterator_cxx14_a5_noexcept_test` 与 `iterator_cxx14_exact_traits_test` 复核由总验证轮执行。
2. **现代 libstdc++ 与宿主 oracle**：20 项现代强化（§3.2）以直接断言锁定 C++14 基线，不再与宿主 `std` 比对；C++14 TU 只对标准强制项（streambuf 构造/`failed`、数组 begin/end/cbegin/cend、nothrow trait 推论）保留 `std` parity 或直接断言，不随 C++17 强化改变。`iter_swap`/`min/max/minmax`/`exchange` 等其它模块的未规定项归各模块报告登记（algorithm §9.2、move）。
3. **`iterator.hpp` 与其它模块的耦合**：10 处规范声明使 C++11+ 下 `istreambuf/ostreambuf` 构造、`failed()`、数组 range access 的 `noexcept(expr)`/`is_nothrow_*` 由 0 变 1；使用 `<cxx14/iterator>` 的 algorithm/container/memory/functional 等模块若存在「预期为假」的旧断言需同步复核（当前模块内未发现此类断言）。无布局/重载/行为变化。
4. **GCC 6.4 参考实现自身缺口**：数组 `begin/end` 在 GCC 6.4 `range_access.h` 漏掉 `noexcept`（N4140 明确要求）；本模块按 N4140 补 P0，不照抄缺口。其它模块（container 的 `begin/end` 等）若逐字参照 GCC 6.4，需按 N4140 核查同类漏标——建议在跨模块复核中统一确认。
5. **B-1 条件 noexcept**：容器 `cbegin/cend` 当前恒为假，使用其做 nothrow 判定的模块/测试应知为保守契约；未来语言档支持 `decltype`+条件 `noexcept` 后再转为 A。
6. **C++14 自动注册**：`tests/cxx14/iterator/` 3 个 TU 由 GLOB_RECURSE 自动注册；默认 `AUTO` 由构建层 C++14 语言能力门决定、`CXX14_ENABLE_CXX14_TESTS=ON` 强制；新增 TU 无需改 `tests/CMakeLists.txt`。
7. **负向/命名**：`tests/negative/iterator/` 7 文件（runner 计 9 项：含共享的 `algorithm/neg_sort_forward_iterator.cpp` 与 `container/neg_sequence_cbegin_const_iterator.cpp`）全部 PASS；`neg_iterator_base_not_provided.cpp` 的 `NEG-EXPECT` 以语义等价措辞覆盖 GCC/Clang 对「未知模板名」的不同诊断文本（`unknown template name` 等，不绑定编译器名）；`neg_reverse_iterator_proxy_arrow.cpp` 仅注释中性化；其余负向未改。无新增负向（P0 为补声明）。
8. **验证范围**：仅本机 g++ 13.3 / clang++ 18.1 严格档实测；全量 327 未跑（按 lead 指令）；跨平台矩阵由总验证轮执行。

## 7. 变更文件与验证

### 7.1 变更文件

| 文件 | 类型 | 内容 |
|---|---|---|
| `include/cxx14/iterator/iterator.hpp` | 修复（10 处声明 + 1 include） | 10 处 P0 声明加 `CXX14_DETAIL_NOEXCEPT`（C++98 展开 `throw()`、C++11+ 展开 `noexcept`）；`:58` include `noexcept_spec.hpp`；无行为/布局/签名改动 |
| `tests/cxx14/iterator/iterator_cxx14_a5_noexcept_test.cpp` | C++14 TU（新增） | 370 行、3 TEST、89 `static_assert` + 40 EXPECT（§5.2） |
| `tests/cxx14/iterator/iterator_cxx14_exact_traits_test.cpp` | C++14 TU（新增） | 163 行、1 TEST、20 `static_assert` + 8 EXPECT |
| `tests/cxx14/iterator/iterator_cxx14_range_sfinae_test.cpp` | C++14 TU（新增） | 86 行、1 TEST、5 `static_assert` + 7 EXPECT |
| `tests/unit/iterator/noexcept_spec_test.cpp` | C++98 unit（新增） | 100 行、4 TEST、31 EXPECT |
| `tests/unit/iterator/{conversion_safety,traits,hunt_r2_adaptors,hunt_r2_operations,move_iterator,reverse_iterator,range_access,ref_boundary,special_members,stream_iterators}_test.cpp` | 既有 C++98 unit | 断言内 `std::` 依赖改本库别名/字面量/字面量期望；断言数量/语义不变（§5.3） |
| `tests/regression/iterator/hunt_ex_b9_b6_test.cpp` | 既有 regression | 断言形态调整（§5.3）；保留 B9 成员 range 行为与 B6 直接断言（2 TEST/37 EXPECT） |
| `tests/negative/iterator/neg_iterator_base_not_provided.cpp`、`neg_iterator_traits_missing_typedef.cpp`、`neg_reverse_iterator_proxy_arrow.cpp` | 既有负向 | `NEG-EXPECT` 等诊断措辞中性化（语义等价）与注释中性化；测试点不变 |
| `docs/验证/1.1.5/iterator.md` | 报告 | 本文件 |

### 7.2 验证命令与结果（最终验证记录）

环境：Ubuntu 24.04 aarch64，`g++ 13.3.0`、`clang++ 18.1.3`、CMake 3.28.3；构建目录 `/home/honor/桌面/tmp/cxx14-iron-g3-build-gcc`、`/home/honor/桌面/tmp/cxx14-iron-g3-build-clang`（out-of-tree，不入库）。验证在测试落地树（`ver115/iron-g3`，`a8e45c86e` + `f01189196`）执行；该树与当前集成树 `tests/{unit,cxx14,regression,negative}/{algorithm,iterator}` 逐字节一致。集成侧头文件以 `CXX14_DETAIL_NOEXCEPT` 表达规范（C++98 展开 `throw()`，C++11+ 展开 `noexcept`；§1.3），对 `noexcept(...)`/nothrow trait 的可观察语义与测试预期一致。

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
# iterator：9 项，FAIL 0；algorithm：11 项，FAIL 0
```

- **GCC 严格档**：43 目标构建 **0 警告 0 错误**；ctest **43/43 PASS**，其中 iterator **20/20**（15 unit + 2 regression + 3 cxx14）；负向 iterator **9/9 PASS**、algorithm **11/11 PASS**。
- **Clang 严格档**（`CXX=clang++` 同 flags）：43 目标构建 **0 警告 0 错误**；ctest **43/43 PASS**（iterator 20/20）；负向 iterator **9/9 PASS**、algorithm **11/11 PASS**（`neg_iterator_base_not_provided.cpp` 的 `NEG-EXPECT` 覆盖 GCC/Clang 同一语义诊断，无语义放宽）。
- 严格档告警：`conversion_safety_test.cpp` 9 处 `double` 字面量→整型隐式转换改 `double` 变量传参后，两编译器 `-Werror` 下 0 警告（语义仍为 double→`difference_type`/`char`/`int` 标准转换）。
- C++98/C++14 模式由 CMake 源码级 `-std=c++98` / 构建层 C++14 语言模式注册（`-std=c++14`）施加；`tests/cxx14/**` 经 GLOB 自动注册（默认 `AUTO` 按语言能力探测，构建时 `CXX14_ENABLE_CXX14_TESTS=ON` 强制）。集成侧 `tests/CMakeLists.txt` 由铁面门禁提交 `46c7a7697` 收口（构建基线集中在 `cmake/cxx14_cmake_compat.cmake`，无测试侧宏注入/分档）；本模块测试文件未改，目标名/数量不变。

### 7.3 仓库工具自检

在测试落地分支的旧版工具口径下（参考）：`check_license_headers` total=894 derived=68 self=826 bad=0；`check_test_includes` PASS（1126 条 cxx14 include，21 头）；`test_purity` 8 项 FAIL 0；`check_contract_refs` 23 项 FAIL 0。集成后 `tests/CMakeLists.txt` 与 `tools/test_purity.py` 已由 lead 更新为铁面最终口径，测试源码侧事实见 §8.1。

## 8. 测试侧铁面口径与最终验证（2026-12-19）

### 8.1 最终口径

- 测试侧**零平台/编译器宏、零能力分档、零 `#if`（include guard 除外）、零跳过/放宽**：`tests/unit/iterator`、`tests/regression/iterator`、`tests/negative/iterator`、`tests/cxx14/iterator` 不引用 trait 精确性/标准等级/编译器分支宏，不含 `GTEST_SKIP` 或条件早退；标准模式仅由构建层对 `tests/cxx14/**` 施加 `-std=c++14`。
- **C++14 标准对拍/直接断言统一在 `tests/cxx14/iterator/`**（3 TU）：标准强制项（streambuf 构造/`failed`、数组 range、nothrow trait 推论、适配器构造性与 move-only 约束、B9 SFINAE）以直接断言和/或 `std` parity 锁定；标准未规定项（§3.2 的 20 项、move_iterator 拷贝/转换构造、reverse/stream/insert 成员等）以 cxx14 直接断言锁定并登记「标准未规定/契约选择」，不以宿主 `std` 为 oracle。
- **C++98 单测只做本库契约直接断言**：断言语句中 `std::` 0 次（`std` 仅输入数据/别名来源），由 `noexcept_spec_test.cpp`（4 TEST/31 EXPECT）、`conversion_safety_test.cpp`（7 TEST/133 EXPECT）、`traits_test.cpp`（9 TEST/121 EXPECT）、regression `hunt_ex_b9_b6_test.cpp`（2 TEST/37 EXPECT）等承担；断言未删未弱化。
- B-1 以 cxx14 直接断言 `!noexcept(cxx14::cbegin/cend(...))` 固化现状，不写成 A、不依赖宿主 `std`。
- 负向用例 7 文件（runner 9 项）全部 PASS、未删未弱化；无新增负向。

### 8.2 标准强制项对拍与契约登记项

| 项 | 标准 / 参考基线 | 最终测试处置 | 登记 |
|---|---|---|---|
| `istreambuf_iterator` 3 构造、`ostreambuf_iterator` 2 构造、`failed()` | C++14 24.6.3/24.6.4 无条件 `noexcept`（GCC 6.4 同） | A5：直接断言 + `std` parity（25 项正向/parity 组） | 标准强制项（P0 已落实，A） |
| 数组 `begin/end/cbegin/cend` | C++14 24.7 无条件/恒真 `noexcept`；GCC 6.4 `begin/end` 漏标注由 N4140 补正 | A5：直接断言 + `std` parity | 标准强制项（P0 已落实，A） |
| 平凡拷贝/析构隐式 `noexcept(true)`、streambuf nothrow trait | C++14 强制语义/推论 | C++98 `noexcept_spec_test.cpp` 平凡拷贝/析构 `EXPECT_TRUE`、`ostreambuf` 无默认构造 `EXPECT_FALSE`；`exact_traits` 5 直接 + 5 `std` parity | 标准强制项（A） |
| 适配器 `is_constructible`、move-only `is_copy_*`、B9 非 range SFINAE | C++14 强制语义/约束（24.5/24.7） | `exact_traits`：4 直接 + 4 parity + 2 负向直接 + 8 EXPECT；`range_sfinae`：5 `static_assert` + 7 EXPECT | 标准强制项（A） |
| 容器泛型 `cbegin/cend` | C++14 24.7 条件 `noexcept`；C++98 不可表达 | A5 直接断言 `!noexcept(cxx14::cbegin/cend(...))` | **B-1**（条件规范省略；§4） |
| 20 项现代强化（数组 rbegin/rend、valarray、reverse/istream/ostream_iterator、`is_nothrow_default_constructible<istream_iterator>`）及其余标准未规定成员 | C++14 未规定；GCC 6.4 均无 noexcept | A5 44 条 `!noexcept` 负向 + 20 项参考值直接断言；不与宿主 `std` 比对 | **标准未规定/契约选择**（§3.2） |
| C++17 设施（`size/empty/data` 非成员、`initializer_list` range 重载） | C++17 起 | 不实现；既有负向 7 文件/9 项 | C 类 |

### 8.3 最终计数与两编译器复核

| 检查 | GCC 13.3 | Clang 18.1 |
|---|---|---|
| iterator 目标构建（20：15 unit + 2 regression + 3 cxx14） | 0 警告 0 错误 | 0 警告 0 错误 |
| `ctest` iterator（20） | 20/20 PASS | 20/20 PASS |
| 与 algorithm 合计（43） | 43/43 PASS | 43/43 PASS |
| 负向 iterator / algorithm | 9/9 PASS；11/11 PASS | 9/9 PASS；11/11 PASS |

日志与构建目录在 `/home/honor/桌面/tmp/cxx14-iron-g3-build-{gcc,clang}`（out-of-tree，不入库）。

### 8.4 整改历史（已废止）

- 1.1.5 首轮：10 处 P0 以 `throw()` 字面书写；A5 初始版本含 `CXX14_STD14_VALUE_EQ_IF`、`CXX14_TEST_TT_TRAIT_EXACT`、`CXX14_TEST_TT_A4_NOTHROW_EXACT` 等门控与 `support/cxx14_trait_exact.hpp`、`support/cxx14_std14_checks.hpp`；`noexcept_spec_test.cpp` 的 5 条类类型 trait 用 `CXX14_EXPECT_TRAIT_TRUE`；`conversion_safety_test.cpp` 的 4+2 条 trait 用 `CXX14_EXPECT_TRAIT_*`；`hunt_ex_b9_b6_test.cpp` 的 B9 探针置于 `#if defined(CXX14_TT_CXX11)` 与 `CXX14_TEST_RANGE_BEGIN_SIZE/END_SIZE` 下。五机二轮（`d74c9f92e`/`412c94f85`）曾为旧档 trait 精确性与宿主差异加闸门/适配（含 1 条 `NEG-EXPECT` 仅列 GCC 诊断措辞）。
- `a8e45c86e`（G3）：A5 重写为 370 行、89 `static_assert` + 40 EXPECT、3 TEST（删除全部门控宏与 support 头，20 项参考值改直接断言，标准强制项保留 parity）；新增 `exact_traits`（163 行、20 `static_assert` + 8 EXPECT）与 `range_sfinae`（86 行、5 `static_assert` + 7 EXPECT）；`noexcept_spec_test.cpp` 缩为 31 条可严格成立断言（5 条类类型 trait 迁出）；`conversion_safety_test.cpp` 6 条门控 trait 迁出、9 处 `double` 字面量改变量、`host_*` 别名；`traits_test.cpp` 等文件的 C++98 断言内 `std::` 依赖改别名/字面量；`hunt_ex_b9_b6_test.cpp` 删 `#if`/宏/6 条门控探针，保留 2 TEST/37 EXPECT；`neg_iterator_base_not_provided.cpp` 的 `NEG-EXPECT` 改为中性语义措辞覆盖（`unknown template name` 等）；`f01189196`（R11）整理 include。
- 集成侧 `c35c77914`：10 处 `throw()` 统一为 `CXX14_DETAIL_NOEXCEPT`（`:58` include `noexcept_spec.hpp`；C++98 展开 `throw()`、C++11+/MSVC 1900+ 展开 `noexcept`），可观察语义等价；测试文件未改。
- 上述历史处置不改变最终测试语义；最终状态以 §8.1–§8.3 为准。
