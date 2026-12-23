# functional 模块 1.1.9 审查报告（声明 / 链接 / ODR）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.9 / 声明与链接（task 队列 217–236） |
| 模块 | `functional`（8 个公开头 + 2 个内部头：`detail/container/functional.hpp`、`detail/container/functional_hash.hpp`；聚合头 `<cxx14/functional/functional.hpp>`） |
| 任务 | task-223（1.1.9 functional 声明与链接审查） |
| 分支 / 基线 | `ver119/integration`；起点 `1df01f22`（1.1.8 收口），当前 HEAD `966ce70c`（T0 落盘：placeholders 外部链接、less 统一、1.1.9 基线文档） |
| 审查日期 | 2026-12-23 |
| 结论 | **P0 = 5 处（均在模块内修复，无公开签名破坏）；P1 = 0；新增 B 行 0（B 仍 16）；§8 新增边界 3 条（C++98 语言载体）；C 2 / D 2 不变；T0 落盘复核通过（不计本任务 P0）** |
| 测试 | `tests/cxx14/functional/` 8 TU / 40 TEST → **9 TU / 45 TEST**（新增 5-TU `decl_link` 族：主 331 行 + tu2 117 + tu3 104 + tu4 38 + tu5 32）；负向 **23 → 29**（新增 6 条，均 `NEG-STD: c++14`）；`tests/unit/functional/` 15 TU / 113 TEST（含 T0 新增 2-TU `placeholders_odr_test`） |
| 验证 | 本机 g++ 15.2.0 / clang++ 22.1.2：严格档 `decl_link` 5-TU 链接运行 5/5 × 2 编译器；`ctest -R "functional\|tuple_invoke"` 30/30（175 TEST）；负向 29/29 × 2 编译器；契约对账 5/5（A/B 56 条、标记 203 个/23 文件）；纯度 16/16；包含粒度 0 违规；许可头 0 违规（本模块）；平台守卫 10 项 0 FAIL |
| 文件清单 | 修改：`include/cxx14/detail/container/functional_hash.hpp`（+35/−13；三机验证追加 `__hash_enabled` +15/−4，合计 +50/−17）、`include/cxx14/functional/reference_wrapper.hpp`（+14）、`include/cxx14/functional/result_of.hpp`（+7）、`docs/test-contract/functional.md`（→480 行 + 追加记录）；新增：`tests/cxx14/functional/functional_cxx14_decl_link_test{,_tu2,_tu3,_tu4,_tu5}.cpp`、`tests/negative/functional/` 6 条（见 §6）、本报告 |
| 构建 / 验证目录 | `/home/wpx/桌面/tmp/cxx14-119-build-w118b-7`（CMake/Ninja `cmake/`、gtest 静态库 `gtest/`、`obj/libs.o`、日志 `tmp/`）；out-of-tree 探针 `tmp/probes/`、`tmp/standalone/` |

> 说明：当日本地工作区曾于 08:39 被外部清空，lead 以 `966ce70c` 重建；我已将 3 个头的修复、5-TU 测试与 6 条负向在新工作区重放，**本报告全部验证均为重建后真实执行**。T0（`bind.hpp` 外部声明、`src/libs.cpp` 29 定义、README/CMake 口径、`placeholders_odr_test*`）由 lead 落盘，`include/cxx14/functional/bind.hpp`、`src/libs.cpp`、`function_objects.hpp`、`detail/container/functional.hpp`、`tests/unit/functional/placeholders_odr_test*` 不在本任务写域，本报告只做只读复核。

## 0. 结论摘要

| 维度 | 结论 |
|---|---|
| P0 修复 | **5**：P0-1 `hash<T>` 禁用主模板泄漏 `result_type`/`argument_type`；P0-2 `hash<const int>` 等 cv 限定整型误入启用面；P0-3 禁用 `hash<T>` 声明面偏离 GCC 6.4 `__hash_enum<T,false>`（可默认构造/拷贝/析构）；P0-4 `<cxx14/functional/result_of.hpp>` 单独包含不暴露 `cxx14::result_of`；P0-5 缺 GCC 6.4 `functional:483/486` 的 deleted 右值重载（C++11+ `cref(42)` 绑定临时量） |
| T0 落盘复核 | **通过、无遗漏**：`bind.hpp:113-141` 29 个 `extern const _Placeholder<N>`；`src/libs.cpp:35-63` 29 个外部定义（`nm` 见 29 个 `R cxx14::placeholders::_N`）；无 `libs.o` 链接失败、带 `libs.o` 跨 TU 地址一致（见 §3.2） |
| less 统一复核 | 通过：`detail/container/functional.hpp:61` 主模板 `cxx14::less`，`:164` `using ::cxx14::less;` 进 `detail::container`；`function_objects.hpp:191` 仅 `less<void>` 透明特化；1.1.9 `functional:2/3` 行口径已同步 |
| 声明/链接/ODR | 8 公开头 standalone 严格编译 48/48（g++/clang++ × c++98/11/14，`-O2 -Wall -Wextra -Werror -pedantic-errors`）+ 公开名正例 12/12；5-TU 跨 TU 地址/值/typeinfo 一致；`nm` 探针无头文件强符号泄漏 |
| 负向 | 新增 6 条（`NEG-STD: c++14`），全套 29/29 × 2 编译器通过 |
| 未回退 | 1.1.6/1.1.7/1.1.8 既有结论（含 `hash` 禁用可调用面 1.0.7 A 修正、B 边界 #43/#49/#53 等）全部保持；`tests/unit` 113 TEST、`tests/cxx14` 45 TEST、`regression` 13 TEST、`integration` 4 TEST 均通过 |
| 未执行 | 三机（centos6/win11/macos）、GCC 6.4 实机、全量 ctest、`-m32`、sanitizer/coverage、MSVC（见 §9） |

## 1. 范围、口径与 P 级定义

- **范围**：`functional` 模块（8 公开头 + `detail/container/functional_hash.hpp`、`detail/container/functional.hpp` 的 functional 相关面）的**声明与链接**：公开名/默认实参/`explicit`/`noexcept`/`static` 成员/`using` 导出/外部链接对象/内联与 ODR/跨 TU 地址与 typeinfo；对照 `接口属性审查范围.md` §6。
- **基准**：C++14 标准 + `third_party/gcc-6.4/`（`libstdc++-v3/include/bits/functional_hash.h`、`include/c++/6/functional`、`bits/stl_function.h`、`bits/refwrap.h`）；宿主 `std::` 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
- **P 级**：**P0** = 公开 API 的声明/链接/ODR 与 C++14/GCC 6.4 不一致且可观察（含公开头单独包含不可用、放错 `extern`/内联/静态声明）；**P1** = C++98/旧编译器边界、GCC 6.4 与宿主/平台差异、不可观察实现差异（登记 B）；**P2** = 契约/测试/报告同步。
- **审计方法**：`git diff` 与头文件逐行对照 GCC 6.4；out-of-tree 探针（`$B/tmp/probes/`、`$B/tmp/standalone/`）验证声明面/可构造性/链接/可见性；2-TU 与 5-TU 链接测试锁 ODR；负向用例锁拒绝面；`nm`/`objdump` 查符号；门禁脚本复核。
- **写域**：`include/cxx14/functional/**`、`include/cxx14/detail/container/functional_hash.hpp`、`tests/cxx14/functional/**`、`tests/negative/functional/**`、`tests/unit/functional/**`、`docs/test-contract/functional.md`、`docs/验证/1.1.9/functional.md`。未改 `bind.hpp`、`src/libs.cpp`、`function_objects.hpp`、`detail/container/functional.hpp`、`tests/unit/functional/placeholders_odr_test*`（T0/lead）。

## 2. 声明与链接对照（C++14 规范 / GCC 6.4）

| 面 | C++14 规范 | GCC 6.4 基准 | 本库 1.1.9 状态 |
|---|---|---|---|
| `hash<T>` 启用面 | [unord.hash] 仅对可哈希类型启用；`result_type`/`argument_type` | `bits/functional_hash.h:60-76` 主模板仅枚举启用（`__hash_enum<T,true> : __hash_base<size_t,T>`）；`:98-135` 整型/指针/浮点非 cv 显式特化 | 启用面与 GCC 6.4 对齐；`hash<int>/<E>/<int*>/<float>/<double>/<long double>` 具备 `result_type`/`argument_type` 与 `operator()`；cv 限定整型不启用（P0-2） |
| `hash<T>` 禁用面 | 标准仅要求"未启用"；禁用特化成员未规定 | `__hash_enum<T,false>`：无基类/无 typedef/无 `operator()`；私有移动构造 + 私有析构（`:57-63`） | 1.1.9 镜像 GCC 6.4：无 typedef/无 `operator()`、私有移动构造（C++98 私有形参）+ 私有析构（P0-1/P0-3） |
| `hash<T>` 值 | 实现定义（同一运行内确定） | FNV-1a `_Hash_impl`/`_hash_bytes`，seed `0xc70f6907UL`；整型 `static_cast<size_t>` | 一致（整型值 + FNV 结构；不承诺跨实现稳定） |
| `ref`/`cref` | [refwrap]：`ref(T&) noexcept`、`cref(const T&) noexcept`、`ref(const T&&) = delete`、`cref(const T&&) = delete`、wrapper 重载 | `functional:473-498`；deleted 右值重载 `:483/486` | 1.1.9 补齐 deleted 右值重载（C++11+；P0-5）；C++98 见 §8 #15 |
| `placeholders::_1.._29` | [func.bind.place]：`extern const _Placeholder<N> _N`，库提供定义 | `bind.hpp` 声明 + `src/c++11/placeholders.cc` 定义 | T0 落盘：`bind.hpp:113-141` extern 声明 + `src/libs.cpp:35-63` 29 定义；跨 TU 地址一致（T0 复核） |
| `result_of` | [meta.trans.other]；C++14 公开名 `std::result_of` | `bits/result_of.h`/`type_traits`（聚合于 `<functional>`/`<type_traits>`） | `cxx14::result_of` 由 `functional.hpp:35/43` 与 `result_of.hpp:868` 导出；独立头 P0-4 修复 |
| `invoke` | C++14 标准无公开 `std::invoke`（C++17 引入） | `functional:258-266` 仅 `__cplusplus > 201402L` 提供 | 本库公开 `cxx14::invoke`（`invoke.hpp:1421` `using`）为扩展，已在既有 B 行登记，不判 P0 |
| `function` 特殊成员 | [func.wrap.func.con] 等 | `functional:1500+`；`_M_max_size/_M_max_align` 为内部静态常量（`:1532-1533`） | 同名私有静态常量 `function.hpp:2746-2747`（未使用，无 ODR 需求）；公开声明面既有审计已锁（#36/#41/#43/#49） |
| 默认实参/`explicit`/`noexcept` | 各条款 | 按 GCC 6.4 逐项 | 既有 1.1.6/1.1.7/1.1.8 已核；1.1.9 重扫 `reference_wrapper`、`mem_fn`、`bind`、`invoke`、`hash`、`function` 无新偏差 |
| `using` 导出 | — | — | `functional.hpp` 49 行聚合导出；`detail/container/functional.hpp:361-379` 19 个 `using` 进容器面；`using ::cxx14::less`（`:164`）；`function_objects.hpp` 透明特化；未发现命名空间污染/`using namespace`/`using std::` |
| 外部链接/内联对象 | [basic.def.odr] | placeholders 外链；`std::ignore`/`piecewise_construct` 等常量外链 | 仅 placeholders 为库级外链；`detail` 内 `const` 对象为内联/内部链接（`nm`: `r`）；无头文件强符号 |

## 3. 审计方法与原始证据

### 3.1 工具与探针（全部本机真实执行）

- **严格编译/链接**：`$B/tmp/decl_link_strict.log`（g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`；5 TU + `obj/libs.o` + `gtest/libgtest.a`）。
- **独立头**：`$B/tmp/standalone_headers.log` → `standalone_headers: total=48 fail=0`（8 头 × 2 编译器 × 3 标准）+ `standalone_public_names: total=12 fail=0`（公开名正例）。
- **C++98/11/14 行为探针**：`$B/tmp/probes_boundary.log`（T0 符号/链接、`ref`/`cref`/禁用 hash 在 3 标准 × 2 编译器、C++98 trait 近似）。
- **声明面/trait 探针**：`$B/tmp/probes/`（`p_cref.cpp`、`p_ref.cpp`、`p_hash_traits.cpp`、`p_hash_copy.cpp`、`p_hash_def.cpp`、`hash_probe.cpp`、trait 矩阵矩阵、typeinfo 跨 TU、enum cv、嵌套 `ref(ref(x))` 等）。
- **T0 探针**：`$B/tmp/probes/t0_ph.cpp`（nm `U cxx14::placeholders::_1/_2/_29`）、无 `libs.o` 链接失败、带 `libs.o` 三地址打印、`nm -C $B/obj/libs.o` 29 个 `R`。
- **负向**：`tools/run_negative_tests.py --repo . --module functional --cxx {g++,clang++}`（29/29）。
- **门禁**：`check_contract_refs.py`、`check_test_includes.py`、`test_purity.py`、`check_license_headers.py`、`platform_guard.py`。

### 3.2 T0 落盘复核（只读）

```
===== T0: libs.o symbols =====
29
0000000000000000 R cxx14::placeholders::_29
===== T0: placeholder TU =====
nm t0_ph.o: U cxx14::placeholders::_1 / _2 / _29
link WITHOUT libs.o: link_rc=1  (undefined reference to cxx14::placeholders::_1 ...)
link WITH libs.o:    link_rc=0  (0x5af5e22338b7 0x5af5e22338b6 0x5af5e223389b — 三次取址稳定)
```

- `bind.hpp:113-141` 29 条 `extern const _Placeholder<N> _N;` 与 `src/libs.cpp:35-63` 29 条定义逐一对应；`src/cxx14/functional/` 无重复定义；`tests/unit/functional/placeholders_odr_test.cpp` + `_tu2.cpp` 以 2-TU 锁地址/值/typeinfo。**结论：T0 无遗漏、无回退**（修复归属 task-215，不计入本任务 P0）。
- `less` 统一：`detail/container/functional.hpp:61` `struct less`（主模板 `cxx14::less`）；`:164` `using ::cxx14::less;`；`function_objects.hpp:191` 仅 `less<void>`；契约 `functional:1/2/3` 行同步。**通过**。

### 3.3 `hash` 声明面探针（修复前 → 修复后）

修复前（`p_hash_traits`/`hash_probe`）：

| 探针 | 修复前（ours） | GCC 6.4 / std |
|---|---|---|
| `hash<NonEnum>` 有 `result_type`/`argument_type` | **有**（`__hash_base` 经主模板继承） | 无（`__hash_enum<T,false>` 无基类） |
| `hash<const int>` 的 `operator()` 可用 | **可用**（`is_integral<const int>` 为真） | 不可用（未见非 cv `hash<const int>` 特化；`__hash_enum<const int,false>`） |
| `hash<NonEnum>` 默认构造/拷贝/析构 | **可/可/可**（空基类） | 不可/不可/不可（私有移动构造 + 私有析构） |
| `hash<const E>`（枚举） | 可用（`is_enum<const E>` 真） | 可用（GCC 主模板 `__hash_enum<const E>` 走 `is_enum`） |
| `decltype(hash<int>{}(42))` | `size_t` | `size_t` |
| `ref(42)`/`cref(42)`（C++11+） | `ref` 拒绝；**`cref` 接受**（`const int&` 绑定临时量） | 均拒绝（deleted `functional:483/486`） |

修复后（`hash_probe`/`hash_traits`；g++/clang++ × c++11/c++14）：

```
g++ c++14:
  hash<int>: result_type=size_t argument_type=int callable=1 value=42
  hash<E>:   callable=1 value=3
  hash<const int>: callable=0 result_type?=0 argument_type?=0
  hash<NonEnum>: callable=0 result_type?=0 argument_type?=0 default=0 copy=0 dtor=0
  hash<const E>: callable=1 value=3
  hash<int*>: callable=1 value=...
  hash<double>: callable=1
  hash<float>: callable=1
  hash<long double>: callable=1
  ref(42): deleted; cref(42): deleted
```

- 禁用主模板 trait 与 GCC 6.4 一致（`default=0 copy=0 dtor=0 empty=1`，无 typedef、无 `operator()`）；1.1.6/1.1.7 未对该面作过相反结论（既有 1.0.7 A 修正只锁"无 `operator()`"），无回退。
- **宿主差异（登记，不判冲突）**：宿主 libstdc++（GCC 15）对 `hash<NonEnum>` 的 `std::is_trivially_copyable` 报 1（GCC 6.4 语义/我们报 0）；本库按 GCC 6.4 基准，测试不跨宿主比对该 trait（§7 探针只比可观察行为与 GCC 6.4 形状）。
- **C++98 近似（§8 #16）**：C++98 档 `is_default_constructible`/`is_destructible` 输入 trait 为近似（g++：`defC=1 copyC=0 dtor=0`；clang++：`defC=1 copyC=0 dtor=1`），但实际 `hash<S> h;` 均编译失败（g++ "no matching function"、clang++ "private"）；故 trait 断言仅 C++14 档与负向用例锁定。

### 3.4 独立头与公开名探针

```
standalone_headers: total=48 fail=0
standalone_public_names: total=12 fail=0
```

- 8 个公开头 × g++/clang++ × c++98/c++11/c++14 严格编译通过；`<cxx14/functional/result_of.hpp>` 单独包含 + `cxx14::result_of<int(int)>::type` 在 6 种组合全部通过（P0-4 修复前该探针 6/6 失败）。
- 公开名正例 12/12：`result_of`（独立头）、`reference_wrapper`/`ref`/`cref`（独立头）、`invoke`、`mem_fn`、`bind`、`placeholders::_1`、`function`/`bad_function_call`、`less`、`hash`、聚合头全量。独立头正例以 out-of-tree 探针执行（`tests/` 由 `check_test_includes.py` 禁止细粒度头包含）。

### 3.5 其他探针

- 嵌套 `ref(ref(x))` / `cref(cref(x))`：g++/clang++ 结果均 `5 5 6 6`（`int&`/`const int&`/`const int&`/`const int&` 形态），与 GCC 6.4 wrapper 重载一致。
- 跨 TU typeinfo：`typeid` 名称/地址一致性 3 组全 1；`nm` 头文件 TU：仅 `main`、探针函数、`U` placeholders 与内部 `r` 常量，无强符号泄漏。
- `enum`/cv 组合：`hash<const E>` 启用、`hash<volatile int>`/`hash<const long long>` 不启用，双向探针 20/20。

## 4. P0 判定与修复

| 编号 | 问题 | 依据 | 修复 | 测试 |
|---|---|---|---|---|
| **P0-1** | 禁用 `hash<T>` 主模板经 `__hash_base` 泄漏 `result_type`/`argument_type`（1.1.8 注释误读 `__hash_enum` 非枚举分支有基类） | GCC 6.4 `bits/functional_hash.h:55-76`：`hash<T> : __hash_enum<T>`，`__hash_enum<T,false>` 无基类，仅 `true` 分支 `: __hash_base<size_t,_Tp>` | `detail/container/functional_hash.hpp`：`__hash_base` 继承从 `hash<T>` 移入 `__hash_primary<T,true>`；`hash<T> : __hash_primary<T>` | `HashEnabledMembersAndValues`（SFINAE 断言禁用面无 typedef）；契约 #59/#60 |
| **P0-2** | `hash<const int>`/`hash<volatile int>` 等 cv 限定整型误入启用面（`is_integral<const int>` 为真） | GCC 6.4 `:98-135` 整型启用仅非 cv 显式特化；主模板只枚举 | `__hash_primary` 默认 bool 排除 `is_const`/`is_volatile`；`is_enum` 保持（`hash<const E>` 可用） | `HashEnabledMembersAndValues` + 负向 #24 `neg_functional_hash_const_int_not_constructible.cpp` |
| **P0-3** | 禁用 `hash<T>` 可默认构造/拷贝/析构，偏离 GCC 6.4 `__hash_enum<T,false>` 私有移动构造 + 私有析构 | GCC 6.4 `bits/functional_hash.h:57-63` | `__hash_primary<T,false>` 增加私有 `__hash_primary(__hash_primary&&)`（`#if CXX14_TT_CXX11`；C++98 退化为 `__hash_primary(__hash_primary&)`）+ 私有 `~__hash_primary()` | `DisabledHashDeclarationSurfaceLockedToGcc64`；负向 #25–#27（拷贝/默认构造/析构不可） |
| **P0-4** | `<cxx14/functional/result_of.hpp>` 单独包含不暴露 `cxx14::result_of`（仅 `functional.hpp` 提升） | 公开头应自足；`invoke.hpp` 等已显式导出 | `result_of.hpp:868`（`namespace cxx14` 内、detail 关闭后）加 `using detail::functional::result_of;` | `ResultOfVisibleFromAggregateHeaderAcrossTu`；独立头 `use_result_of` 6/6；契约 #53 |
| **P0-5** | C++11+ 档 `cref(42)` 绑定临时量（缺 GCC 6.4 `functional:483/486` 的 deleted 右值重载） | [refwrap] 明文 deleted 重载；GCC 6.4 `:481-486` | `reference_wrapper.hpp:423-429`：`#if CXX14_TT_CXX11` 下 `template<typename _Tp> void ref(const _Tp&&) = delete;` / `cref(const _Tp&&) = delete;` | `RefCrefLvalueAndWrapperOverloadsUsable`；负向 #28/#29 `ref(42)`/`cref(42)`；C++98 边界见 §8 #15 |

- **公共面影响**：5 处均无公开签名破坏——P0-1/P0-2/P0-3 仅收紧禁用面（与 GCC 6.4 一致），P0-4 增加可见名，P0-5 按标准补 deleted 重载（C++11+ 源码若曾依赖 `cref(临时量)` 会转为编译错误，符合标准与 GCC 6.4）。
- **T0 不计 P0**：placeholders 外链修复属 task-215；本任务仅复核通过。
- **P1 = 0**：未发现需登记的新 B 行（既有 B 16 行覆盖 0–8 元、C++98 tag move、`function(nullptr_t)`、`result_of` 弱结果类型等）。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **B 类**：无新增（16 行不变）；B 边界 16 条不变。
- **C 类**：2 行不变（`CXX14_TT_CXX11` 等内部开关与功能面 C 类既有登记；本轮新增引用点 `reference_wrapper.hpp:423`、`functional_hash.hpp:163` 均在同一实现头内条件编译，未新增 C 类）。
- **§8 新增边界（C++98 语言载体，非 P0）**：
  - **#15 `cref(42)` C++98 仍接受右值**：C++98 无右值引用/常规 `= delete`，关闭 deleted 重载后 `cref(42)` 经 `cref(const _Tp&)` 绑定临时量；`ref(42)` 因 `_Tp&` 不绑定右值仍拒绝（探针 g++/clang++ c++98 一致）。C++11+ 已由 deleted 重载关闭（P0-5）。
  - **#16 C++98 禁用 `hash<T>` trait 近似**：实际构造/拷贝/析构在 C++98 亦编译失败（私有成员），但 `cxx14::is_default_constructible`/`is_destructible` 等 C++98 输入 trait 仅近似（g++/clang++ 对 `dtor` 探测不一致）；trait 断言仅在 C++14 档与负向锁，详见 §3.3。
  - **#17 独立头公开名验证落 out-of-tree 探针**：`tests/` 禁止直接包含细粒度头，`result_of.hpp` 独立包含导出与 8 头独立编译由探针验证（48/48 + 12/12），测试侧以聚合头 + 5-TU 锁不回退。
- **C 类 2 行、D 类 2 行**：维持，不新增。

## 6. P2 与测试补充

**新增 `tests/cxx14/functional/functional_cxx14_decl_link_test.cpp`（331 行）+ 4 个 helper TU（117/104/38/32 行）**：

| TEST | 覆盖 |
|---|---|
| `HashEnabledMembersAndValues` | 启用 `hash` 的 `result_type`/`argument_type`/值（int/枚举/指针/浮点/cv 枚举）；禁用面 SFINAE 无 typedef；`hash<const int>`/`volatile int` 不可调用 |
| `DisabledHashDeclarationSurfaceLockedToGcc64` | `hash<NonEnum>` 不可默认构造/拷贝/析构、无 `operator()`；与 GCC 6.4 形状锁定 |
| `ResultOfVisibleFromAggregateHeaderAcrossTu` | `cxx14::result_of<int(int)>::type` 经聚合头可见，跨 5 TU 结果类型一致（`static_assert`/`is_same`） |
| `RefCrefLvalueAndWrapperOverloadsUsable` | `ref`/`cref` 左值与 wrapper 重载、`is_same` 返回类型；deleted 右值面由负向锁 |
| `PlaceholdersAndInlineValuesStableAcrossTus` | 29 个 placeholder 地址跨 TU 相等（T0 外链）；`typeid`/内联值对象跨 TU 稳定；跨 TU 调用 `bind`/`mem_fn`/`function`/`hash` |

**负向新增 6 条（`tests/negative/functional/`，均 `NEG-STD: c++14`，`run_negative_tests.py` 29/29）**：

| # | 文件 | 断言 |
|---|---|---|
| 24 | `neg_functional_hash_const_int_not_constructible.cpp` | `hash<const int>` 不可启用（无匹配调用） |
| 25 | `neg_functional_hash_disabled_copy_constructible.cpp` | `hash<NonEnum>` 不可拷贝构造 |
| 26 | `neg_functional_hash_disabled_default_constructible.cpp` | `hash<NonEnum>` 不可默认构造 |
| 27 | `neg_functional_hash_disabled_destructible.cpp` | `hash<NonEnum>` 析构被删/私有 |
| 28 | `neg_functional_ref_rvalue_deleted.cpp` | `ref(42)` 命中 deleted 右值重载 |
| 29 | `neg_functional_cref_rvalue_deleted.cpp` | `cref(42)` 命中 deleted 右值重载 |

**契约/报告同步**：`docs/test-contract/functional.md` 428→480 行：§0 行数/测试数/契约维护/计数（A40/B16/C2/D2 = 60 行），§1 #1/#2、#16、#24、#53 更新 + 新增 #59/#60，§3 负向 23→29（#24–#29）+ 1.1.9 运行证据，§7 计数与报告链接，§8 新增 #15–#17，新增 §13（13.1 审计结论与改动、13.2 测试与验证摘要、未跑项、1.1.9 快照注记）。`check_contract_refs.py --module functional`：A/B 行 56 条、标记 203 个/23 文件、5 项 PASS（0 FAIL）。

## 7. 验证命令与结果（真实执行）

环境：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2`；工作目录 `/home/wpx/桌面/tmp/cxx14-111-base`；`B=/home/wpx/桌面/tmp/cxx14-119-build-w118b-7`。

1. **严格编译运行（5-TU，g++ / clang++）**：
   ```
   g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
       -Iinclude -Itests -Ithird_party/googletest/include -c <decl_link_test + tu2..tu5>
   g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread <5 .o> \
       $B/obj/libs.o $B/gtest/libgtest.a -o $B/tmp/decl_link_g++
   ```
   结果：g++/clang++ 各 5 个 TU `CC_OK`、`LINK_OK`、`[  PASSED  ] 5 tests.`、`RUN_RC=0`（日志 `$B/tmp/decl_link_strict.log`）。
2. **CMake/ctest**：
   ```
   cmake --build $B/cmake --target cxx14_test_cxx14_functional_functional_cxx14_decl_link_test -j2
   cd $B/cmake && ctest -R "functional|tuple_invoke" --output-on-failure
   ```
   结果：`100% tests passed, 0 tests failed out of 30`；verbose 汇总 `Running 175 / PASSED 175`（30 个二进制：28 functional 模块 + 2 integration，含 `tuple_invoke`）；`BUILD_RC=0`、`CTEST_RC=0`（`$B/tmp/ctest_functional.log`、`$B/tmp/ctest_functional_verbose.log`）。
3. **负向**：
   ```
   python3 tools/run_negative_tests.py --repo . --module functional --cxx g++      → 29 项，FAIL 0（rc=0）
   python3 tools/run_negative_tests.py --repo . --module functional --cxx clang++  → 29 项，FAIL 0（rc=0）
   ```
4. **独立头/公开名探针**（out-of-tree，g++/clang++ × c++98/11/14，严格档）：
   `standalone_headers: total=48 fail=0`；`standalone_public_names: total=12 fail=0`（`$B/tmp/standalone_headers.log`）。
5. **契约/门禁**：
   - `python3 tools/check_contract_refs.py --repo . --module functional` → 5 项 PASS / FAIL 0（A/B 接口契约行 56 条；标记 203 个/23 文件）。
   - `python3 tools/check_test_includes.py --repo .` → PASS（1471 条 cxx14 include，允许 21 头，0 细粒度/detail，0 detail 测试目录）。
   - `python3 tools/test_purity.py --repo . --module functional --gate` → 16 项，FAIL 0。
   - `python3 tools/check_license_headers.py --repo .` → `bad=2`，均为 `tests/cxx14/atomic/`（非本模块；见 §8）。
   - `python3 tools/platform_guard.py --repo .` → 10 项，FAIL 0（2 条 R9 警告为既有 `win32/` 三文件）。
   - `git diff --check` → rc=0。
6. **行为探针**：`hash_probe`/`hash_traits`（g++/clang++ × c++11/c++14）；`probes_boundary.log`（T0 符号/链接、3 标准 × 2 编译器的 `ref`/`cref`/禁用 hash、C++98 trait 近似）；`enum`/cv 20/20；嵌套 `ref`/`cref` 5 5 6 6；跨 TU `typeinfo` 3/3；`nm` 头文件 TU 无强符号。

## 8. 跨模块登记、风险与遗留

1. **`check_license_headers.py --repo .` 报告 2 个坏例（非本模块）**：`tests/cxx14/atomic/atomic_cxx14_linkage_shared.hpp`、`tests/cxx14/atomic/atomic_cxx14_linkage_test_tu2.cpp` 缺 SPDX/版权头——属 atomic worker 写域，已回报 lead，本任务不代改。
2. **工作区并发改动**：`git status` 显示其他 worker 同时改 `concurrency/*`、`iterator/*`、`smart_ptr/*`、`type_traits.hpp`、`error/system_error.hpp`、`container/*`、`move/*` 等；本任务只改 functional 写域 + 报告 + 契约，未碰他人文件。`tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp` 等暂时失败与本模块无关（未纳入本次构建/ctest 目标）。
3. **T0/lead 文件**：`bind.hpp`、`src/libs.cpp`、`function_objects.hpp`、`detail/container/functional.hpp`、`tests/unit/functional/placeholders_odr_test*`、README/CMake T0 改动归 lead/task-215；本报告仅复核，不计入本任务修改面。
4. **`CXX14_TT_CXX11` 引用**：新增条件编译使用既有内部开关（type_traits 定义、未 undef），已在 `reference_wrapper.hpp:423`、`functional_hash.hpp:188` 就地注释；C 类 2 行不变、不新增。
5. **宿主与 GCC 6.4 差异**：`is_trivially_copyable<hash<NonEnum>>` 宿主 GCC 15 为 1、GCC 6.4 语义为 0（本库按 GCC 6.4）；报告与测试不把该 trait 当跨宿主断言。
6. **C++98 边界**：`cref(42)` 在 C++98 仍接受右值（§8 #15）；禁用 `hash<T>` 的 trait 探针在 C++98 仅近似（#16）。均为语言载体边界，非 P0。
7. **遗留**：无 P0/P1 遗留；`function(nullptr_t)` 等既有 B 行（#49）与 `result_of` 弱结果类型等既有口径不变。
8. **三机验证追加（centos6 GCC 4.4.7，1.1.9 收口前）**：`functional_hash.hpp` 中 `__hash_primary` 默认模板实参 `bool = is_enum || (is_integral && !is_const && !is_volatile)` 在 GCC 4.4.7 `-std=c++98 -Werror -pedantic-errors` 下触发 `-Wparentheses`（“建议在‘||’的操作数中出现的‘&&’前后加上括号”；仅在 `hash<PlainClass>` 完整实例化、`function_hash_test.cpp` 的表达式 SFINAE 探测处致命）。已落盘修复：判定移入 `detail::container::__hash_enabled<_Tp>` 的 `static const bool value`，默认实参改为 `bool = __hash_enabled<_Tp>::value`（`functional_hash.hpp:169-184`；GCC 4.4.7 实测辅助 trait 与三元两种写法均无警告，外层加括号/换序仍报；采用辅助 trait）；`__hash_primary<T,bool>` 接口/启用域/语义不变。本地复验：g++ 15.2.0 / clang++ 22.1.2 严格档 C++98 `function_hash_test` 3/3、C++14 `decl_link` 5-TU 5/5、negative functional 29/29 × 2 编译器；centos6 GCC 4.4.7 探针确认修复后该警告消失（全量结果见三机验证汇总）。

## 9. 未执行声明与结论

**未执行（本机简单验证边界，发布前三机补）**：
- 三机构建与 ctest（centos6 / win11 / macos；含 Windows/MSVC 的 `= delete`/`extern` 行为）；GCC 6.4 实机编译运行（仅源码对照）。
- 全量 ctest（本任务只跑 `functional|tuple_invoke` 30 目标/175 TEST）；`-m32` 32 位 ABI；`-fno-exceptions`/`-fno-rtti`；ASan/UBSan/TSan；覆盖率工具（`coverage_report.py --module functional --gate` 未在本任务重跑）；mutation 测试；进程级 ODR 链接（-fno-weak 等）。
- C++98 全量测试运行（仅 out-of-tree 探针与负向 C++14 档；C++98 负向按既有口径不在本任务新增运行）。

**结论**：`functional` 模块 1.1.9 声明与链接审计完成。共 **P0 5 处**（全部模块内修复并加正/负向测试与跨 TU 锁）、**P1 0**、新增 B 行 0、§8 新增 3 条 C++98 语言载体边界、T0 落盘复核通过。契约对账 5/5、纯度 16/16、包含粒度 0 违规、负向 29/29 × 2 编译器、严格 5-TU × 2 编译器 5/5、ctest 30/30（175 TEST）、独立头 48/48 + 公开名 12/12 均真实通过。1.1.6/1.1.7/1.1.8 既有结论未回退；无遗留 P0/P1。唯一跨模块发现为 atomic 新文件许可头缺失（已登记回报 lead）。
