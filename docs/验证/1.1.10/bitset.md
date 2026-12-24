# bitset 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

> 轮次：1.1.10（类型、成员与模板属性复核）；任务：**task-248**（owner: `w118b-5`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver1110/integration`（HEAD `c64f4bf7` = 暂停快照 `02d60606` 后的复工点；基线 `main` `b591ff97`，1.1.9 发布源码 `cc587924`，T1 文档 `c5450a44`）。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/bitset`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义的对照；实现定义项锁 GCC 6.4。
> 结论：**P0 = 0、P1 = 0（新增 B4 内部助手/carrier 边界登记，非缺陷）、P2 = 3（测试与 4 条负向、契约 §15/§0/§1.2/§3/§7/§8、本报告）**；库实现**零改动**（`include/cxx14/bitset/**` 无 diff；`bitset.hpp` 1494 行）；cxx14 8 测试 TU + 1 辅助 TU / 36 TEST → **9 测试 TU + 2 辅助 TU（11 TU）/ 42 TEST**；unit 11 TU / 95 TEST → **12 TU / 99 TEST**；负向 10 → **14**；契约 56 行（A 51 / B 5 / C 0 / D 0）不变，§1.2 B 边界 3 → 4 行；标记 219 个/16 文件 → **223 个/17 文件**；本机 g++ 15.2.0 / clang++ 22.1.2 严格档、负向、独立 CMake/Ninja ctest **21/21** 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/bitset/bitset.hpp`（1494 行）公开类型 `bitset<N>`/`reference`/`hash` 的类型属性、数据成员/变量模板、类级 `final`、成员访问与 cv 限定、模板默认实参/偏特化/显式实例化/`extern template`/成员模板与 SFINAE 边界；1.1.5–1.1.9 结论不回退（B #3/#29/#53/#54、B1–B3 维持）。
- **P0 = 0（证伪尝试未发现库缺陷）**：公开类型 13 组（`bitset<0/1/8/32/33/63/64/65/100/128>`、`reference`、`hash<bitset<8>>`、`hash<bitset<0>>`）的 24 项标准 trait 对拍宿主 std 在 `x86_64`/`-m32` × 两编译器全 `SAME`（测试断言 + 探针；聚合性仅本机探针以 `__is_aggregate` 验证，仓库测试不依赖该内建，非聚合由负向 #11 行为锁）；布局（`x86_64`：`bitset<65>` 16/8、`reference` 16/8、`hash` 1/1；`-m32`：12/4、8/4、1/1）与 1.1.8 B1 一致；成员访问（私有继承 `_Base_bitset<WORDS(N)>`、`reference` 私有 ctor、`hash` 友元）与 GCC 6.4 同形；模板面 `_Nb` 无默认实参、`to_string` 8 重载族、`_Sanitize_val` 默认实参与偏特化、C++14 `extern template`/显式实例化跨 TU 合并均实测正确。
- **P1 = 0**：无新增 P1 缺陷；内部助手三处差异（`_Base_bitset<0>::_M_getword` 非 const 可抛维持 1.1.5 P2-1 漂移、`bitset::_M_do_sanitize` 无 `noexcept`、`_Sanitize_val` 多标 `noexcept` 且 C++98 可用）与 `detail::uint64_t` 构造载体归 §1.2 **B4** 登记，公开面无差异、不改库。
- **P2 = 3**：①新增 C++14 测试 1 个（6 TEST，另辅助 TU 1 个）与 C++98 单元测试 1 个（4 TEST）、负向 4 条；②契约 §0/§1.2 B4/§3 11–14/§7 #13/§8/§15 与计数/标记同步；③本报告。
- **测试**：cxx14 **9 测试 TU + 2 辅助 TU（11 TU）/ 42 TEST**（a_review 3、align_attr_tls 5、constexpr 5、conversion 3、linkage 8、noexcept 5、special_members 3、type_member_template 6、virtual_final 4）；unit **12 TU / 99 TEST**（新增 `type_member_test.cpp` 4 TEST）；负向 **14**；新测试 4 个 `// CONTRACT` 标记（`bitset:1/:2/:3/:52`），标记总数 223 个/17 文件。
- **验证**：严格档两编译器直接编译运行 cxx14 9 个二进制/42 TEST、unit 12 个二进制/99 TEST 全 PASS；负向 g++/clang++ 均 **14/14 PASS**；契约对账 5/5 PASS；纯度 16/16 PASS；`check_test_includes.py --repo .` PASS（1613 条 include/允许 21 头/0 detail（集成后复跑；本轮早期 1598））；独立 CMake/Ninja `ctest -R bitset` **21/21 PASS**；属性对拍探针 13 行 + 28 行 `SAME`；x64/`-m32` 探针 4/4 rc=0；头矩阵 10/10 PASS；license `bad=0`；`git diff --check` rc=0。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §7（1.1.10 专章：类型、成员与模板属性；P 级定义与写域；在仓库根目录）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/bitset.md`。1.1.10 不重做 1.1.8/1.1.9 既有审计域（除直接回归），本轮只读复核 + 补类型/成员/模板测试与负向。
- **基线**：HEAD `c64f4bf7`（`chore: record 1.1.10 pause snapshot and resume entry`；工作树中其它模块有未提交改动，bitset 库文件无改动）；`02d60606` 为 1.1.10 进行中快照；`c5450a44` 为 T1 文档；`b591ff97` 为 1.1.9 发布源码。
- **写域**：`include/cxx14/bitset/**`、`tests/{unit,cxx14,negative}/bitset/**`、`docs/test-contract/bitset.md`、`docs/验证/1.1.10/bitset.md`。未改 `include/cxx14/detail/platform/**`、共享平台头、其它模块、CMake、`docs/验证/1.1.10/README.md`；未 commit/未切分支/未 push。
- **基准口径**：GCC 6.4 `include/c++/6/bitset` 为唯一统一参考（`_Base_bitset` :71-140、`_Base_bitset<1>` :372-375、`_Base_bitset<0>` :519-520、`_Sanitize` :647-657、`_Sanitize_val` :667-683、`bitset` :746-751、`reference` :798-803、`to_ullong` :1173-1176、`to_string` :1189-1248、`_Find_first/_Find_next` :1363/:1374、`hash` :1561-1577）；宿主 std（libstdc++ 15）仅作 C++14 标准强制可观察语义补充；实现定义项锁 GCC 6.4。
- **基线测试**（改动前，取自 1.1.9 报告并在本轮复跑确认）：cxx14 8 测试 TU + 1 辅助 TU（9 TU）/ 36 TEST PASS；unit 11 TU / 95 TEST PASS；负向 10/10 PASS；契约 56 行（A 51/B 5/C 0/D 0）、B 边界 3 行、标记 219 个/16 文件；纯度 16 项 PASS。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**（`wc -l include/cxx14/bitset/bitset.hpp` = 1494；`grep` 于仓库根）：
   - 属性/扩展：`CXX14_NORETURN`/`[[`/`__attribute__`/`__declspec`/`noreturn`/`deprecated`/`carries_dependency` **0 命中**；`alignas`/`alignof`/`max_align_t`/`aligned_storage`/`operator new`/`malloc`/`free(`/`thread_local`/`__thread` **0 命中**（1.1.8 结论维持）。
   - 类型/成员：`final` 0、`CXX14_DETAIL_FINAL` 0；`^class`/`^struct` 为 `bitset`（`bitset.hpp:732`）、`reference`（`:771`）、`hash` 主模板（`:1465`）与 `hash<bitset<0>>` 特化（`:1477`）等；`static` 共 **42** 处，全部为静态成员函数/类内静态常量（`_S_init_hi_word` 等），**无静态数据成员**；`extern`/`extern "C"`/`export` 0；`extern template`/显式实例化 0；变量模板 0；`friend` 声明 3 处（`:764` `template<typename> friend struct hash;`、`:773` `friend class bitset;`、`:833` `friend class reference;`）。
   - 模板：默认模板实参仅 `:707 template<size_t _Nb, bool = (_Nb < CXX14_BITSET_BITS_PER_ULL)>`（内部 `_Sanitize_val`）；`bitset` 类模板为 `template<size_t _Nb> class bitset : private _Base_bitset<CXX14_BITSET_WORDS(_Nb)>`（`:732`，**无** `_Nb` 默认实参）；偏特化仅 `_Base_bitset<1>`/`<0>`、`_Sanitize<0>`、`_Sanitize_val<true>`/`<false>`、`__check_position<0>`、`__shift_position<0>`、`hash<bitset<0>>` 全特化（与 GCC 6.4 同）。
   - 条件编译：仅 include guard（`:22`/`:1494`）与 `:63-65` `#if CXX14_COMPILER_GNU_BEFORE_4006` 包裹 `#pragma GCC diagnostic ignored "-Wtype-limits"`；无 `#if __cplusplus`/平台身份分支（多标准头矩阵 10/10 佐证）。
2. **类型属性探针**（`/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/probe_bitset.cpp` 与 `probe_members.cpp`；`g++ 15.2.0`/`clang++ 22.1.2`，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：
   - `probe_bitset`：13 组公开类型（`bitset<0/1/8/32/33/63/64/65/100/128>`、`reference<8>`、`hash<bitset<8>>`、`hash<bitset<0>>`）对拍宿主 std 全部输出 `SAME`（两编译器各 13 行）；24 项标准 trait（`is_standard_layout`、`is_trivial`、`is_trivially_copyable`、`is_trivially_destructible`、`is_empty`、`is_polymorphic`、`is_abstract`、`is_final`、`is_literal_type`、`is_default_constructible`、`is_copy_constructible`、`is_move_constructible`、`is_copy_assignable`、`is_move_assignable`、`is_destructible`、`is_nothrow_destructible`、`is_nothrow_move_constructible`、`is_constructible<C, unsigned long long>`、`is_convertible<unsigned long long, C>`、`is_convertible<C, bool>` 等）+ 聚合性（`__is_aggregate`，**仅探针**）逐项相等。
   - 内部类型属性：`_Base_bitset<0>` triv=0/tc=1/tdc=0/empty=1/sz=1/al=1；`_Base_bitset<1>` sz=8/al=8；`_Base_bitset<2>` sz=16/al=8（x64）；`_Sanitize<0>/<1>`、`_Sanitize_val<8>/<8,true>/<64>/<64,true>/<65>`、`__check_position<8>/<0>`、`__shift_position<8>/<0>` 均 triv=1/tc=1/empty=1/agg=1/lit=1/sz=1/al=1；`base_of<_Base_bitset<1>, bitset<8>>`=1、`base_of<_Base_bitset<2>, bitset<100>>`=1、非基类对拍=0。
   - `probe_members`：构造/可转换矩阵与 std 全同（`bitset<8>`、`bitset<0>`：default/int/ulong/ull/double/bool/cstr/wcstr/str/wstr 等 constructible 值逐项相等；`ref: def=0 copy=1 assignbool=1 assignref=1 convbool=1`）；23 项公开成员/自由函数/hash noexcept 对拍全 `SAME`（输出 28 行 `SAME`）；成员指针 `size/all/to_ulong/test` 类型一致，`to_ullong` ours=0 / std=1（返回型差异，B #29 既有；见 §3）；`to_string` 返回型/重载族 `s=1 w=1 char=1 wchar=1` 两编译器一致。
   - 探针设计说明：`std::is_aggregate` 为 C++17 trait，C++14 探针改用编译器内建 `__is_aggregate`（两编译器严格档通过）；`std::is_literal_type` 在 C++14 为正式 trait（到 C++17 才弃用）。**`__is_aggregate` 只出现在 scratch 探针，不进入仓库测试**（测试断言 24 项标准 trait；非聚合由负向 #11 行为锁），故三机/旧 GCC 不存在该内建的可移植性问题。
3. **x64 / i386 ABI 对拍探针**（`/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/bitset_tmt/m32probe.cpp`；g++/clang++ × `-m32`/x64，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：**4/4 build+run rc=0**；输出 `ptr=8 ulong=8 b8=8 b65=16 ref=16 hash=1 std_b65=16 align_b65=8`（x86_64）、`ptr=4 ulong=4 b8=4 b65=12 ref=8 hash=1 std_b65=12 align_b65=4`（-m32）；`bitset<0/8/65>`、`reference`、`hash` trait 与宿主 std 全同；尺寸与 GCC 6.4 基线/1.1.8 B1 一致。
4. **GCC 6.4 逐项对照**：
   - `_Base_bitset<_Nw>`（GCC :71-140）与本库（`:133-433`）：`_WordT = unsigned long`、`_M_w[_Nw]` 公有数据成员、默认与 64 位值构造、`_M_getword/_M_hiword/_M_do_find_first/_M_do_find_next` 等同形；`_Base_bitset<1>`（GCC :372-375 ↔ ours `:434-570`）单字存储；`_Base_bitset<0>`（GCC :519-520 ↔ ours `:571-688`）无数据成员。
   - `bitset`（GCC :746-751 ↔ ours `:732`）：`private _Base_bitset<CXX14_BITSET_WORDS(_Nb)>` 继承；`reference`（GCC :798-803 ↔ ours `:771-834`）数据 `_WordT* _M_wp; size_t _M_bpos;` 私有；`reference(bitset&, size_t)` 在 GCC 6.4 为 public 历史扩展、本库为 private（1.1.3 P0 修复，宿主 15 亦 private；负向 #14 锁本库私有）；`hash` 主模板（GCC :1561-1568 ↔ ours `:1465-1475`）空继承 `__hash_base`，`hash<bitset<0>>` 全特化（GCC :1573-1579 ↔ ours `:1477-1484`）恒 0。
   - 成员函数签名：`size()/all()/any()/none()/test(pos)` 等 const 限定、`begin/end` 无关；`to_ulong/to_ullong` 溢出 `overflow_error`；`to_string` 8 重载（见 §4）；`_Unchecked_*` 标 `noexcept`（GCC `_GLIBCXX_NOEXCEPT` 同；C++98 展开空）。
5. **模板实例化证据**（`tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp` + `_test_tu2.cpp`）：
   - 主 TU 对 8 个实例化声明 `extern template`（`bitset<65>`、`hash<bitset<65>>`、`_Base_bitset<2>`、`_Sanitize_val<8>`、`_Sanitize_val<64>`、`to_string<wchar_t, char_traits<wchar_t>, allocator<wchar_t>>()`、`to_string<wchar_t, char_traits<wchar_t>>()`、`to_string<wchar_t>()`），TU2 给出显式实例化定义 + 地址返回函数；跨 TU 地址相等、`bitset<65>` 行为（构造/查询/溢出/串）一致。
   - `nm -C`（TU2 目标文件）：弱 `W cxx14::` **87**（g++）/ **84**（clang++）；强 `T cxx14::` **0**；显式实例化 `bitset<65>`/`hash<bitset<65>>`/`_Base_bitset<2>`/`_Sanitize_val<8,true>`/`<64,false>` 为 `W`；`hash<bitset<0>>` 为全特化（不可显式实例化，设计边界，未纳测试；由 `hash_0` 运行期用例与 1.1.9 2-TU 覆盖）。
   - 试错记录：`hash` 模板的成员指针探针不能写 `typename C::reference`（`hash` 无该成员）；`std::is_constructible<std::bitset<N>::reference, ...>` 在 clang 上因两侧同为 false 触发 `-Wtautological-compare`（已移除该对拍项，改由 `probe_bitset` 的 `reference` 组 24 trait + `probe_members` 对拍）。
6. **属性/成员探针的局限（诚实声明）**：C++14 无标准 `is_aggregate`，聚合性仅由本机探针以 `__is_aggregate` 内建判定（两编译器一致）；仓库测试不依赖 `__is_aggregate`，非聚合由负向 #11 行为锁；`final` 依赖 C++14 `std::is_final`（本轮严格档两编译器均支持，MSVC 2015+ 亦支持）；MSVC 未实机运行（三机矩阵覆盖）。

### 2.2 逐项结论（对照 1.1.10 审计维度）

| 维度 | 证据 | 结论 |
|---|---|---|
| 公开类型属性（A） | 13 组 × 24 项标准 trait 全 `SAME`（测试断言 + 探针；两编译器，x64/`-m32`）；聚合性仅探针 SAME（`__is_aggregate`） | 未发现缺口；`bitset` 非聚合（负向 #11 行为锁）、非 final、非多态、非字面类型；`reference` 非默认构造；`hash` 空类 1/1 |
| 布局 / 对齐（1.1.8 B1 维持） | `x86_64`：`bitset<65>` 16/8、`reference` 16/8、`hash` 1/1；`-m32`：12/4、8/4、1/1；`m32probe` 4/4 | 与 GCC 6.4 源基准一致；无 over-aligned |
| 数据成员 / 变量模板（B） | `static` 42 处全为函数/类内常量；无 static 数据成员/变量模板/命名空间对象；`_Base_bitset` 存储与 GCC 同 | A/B 类无缺陷；`_M_w` 布局归 B1（既有） |
| 成员访问 / cv 限定 | `bitset` 私有继承 `_Base_bitset`（负向 #13）；`reference` 私有数据与私有 ctor（负向 #14）；`size()/requested?` const（`size() const`、`all/any/none/test/count` const；`begin/end` 属其他模块） | 与 GCC 6.4 同形；1.1.7 非多态/非 final 维持（负向 #4/#5） |
| 类级 `final`（C） | `final` 0、`CXX14_DETAIL_FINAL` 0；公开类型均无 final；GCC 6.4 `bitset` 亦无 final | 1.1.7 配置不变；不新增 final |
| 模板属性（D） | `_Nb` 无默认实参（负向 #12）；`_Sanitize_val` 默认实参与偏特化、`to_string` 8 重载族；`extern template`/显式实例化/成员模板跨 TU 合并；C++98 无 `extern template`（B） | 与 GCC 6.4 同形；`hash<bitset<0>>` 全特化不可显式实例化（边界） |
| 内部助手 noexcept（B4） | `_Base_bitset<0>::_M_getword` 非 const 可抛（1.1.5 漂移维持）；`_M_do_sanitize` 无 `noexcept`；`_Sanitize_val::_S_do_sanitize_val` 多标 `noexcept` 且 C++98 可用；C++98 无 `_Sanitize_val`（GCC）→ 本库有 | 公开调用方（`set/flip/<<=/>>=`）均 `noexcept` 同；仅内部名可观察；§1.2 B4 登记，不改库 |
| `to_ullong` 返回型（B#29） | 成员指针 `to_ullong` ours=0/std=1；返回 `detail::uint64_t` | 既有 B 行，1.1.10 不调整 |
| `hash` C++98 可用性 | `hash<bitset<N>>` 在 C++98 亦提供（`std::hash` 仅 C++11+）；1.1.9 #52 既有 | 既有边界，不新增 |

## 3. P0 判定与修复

**P0 = 0：未发现需要修改库代码的标准属性/成员/模板缺陷；`include/cxx14/bitset/**` 零改动。**

证伪/排查记录（均未构成 P0）：

1. **`_Base_bitset<0>::_M_getword(size_t)` 非 const 无 `noexcept`**：GCC 6.4 `bitset:557` 标 `_GLIBCXX_NOEXCEPT` 却调用会抛的 `__throw_out_of_range`；本库 `bitset.hpp:605-609` 保持可抛（1.1.5 §4.2 P2-1 已登记为参考漂移、不跟随 GCC）。仅直接命名内部结构体做 `noexcept(...)` 时可见（ours=false / GCC=true）；公开 `_Unchecked_set/reset/flip/test` 在 `bitset<0>` 上两者均标 `noexcept`，越界均 terminate，公开可观察行为一致。**维持既有口径，不改库**（改则推翻 1.1.5 结论且无公开收益）；B4 登记。
2. **`bitset::_M_do_sanitize()`（private，`:758`）无 `noexcept`**：GCC 6.4 `bitset:775` 有 `_GLIBCXX_NOEXCEPT`；本库该函数仅由 `set()`/`flip()`/`operator<<=`/`operator>>=` 等已标 `noexcept` 的公开函数调用，外部不可命名；无公开可观察差异 → B4 登记，不改库（加 `noexcept` 无公开收益且改内部助手分类）。
3. **`_Sanitize_val`（`:707-723`）多标 `noexcept` 且 C++98 可用**：GCC 6.4 `bitset:667-683` 仅在 `__cplusplus >= 201103L` 提供、`_S_do_sanitize_val` 无 `noexcept`；本库在 C++98 亦提供（64 位值构造全档统一 + B#3 载体），并标 `CXX14_DETAIL_NOEXCEPT`（C++98 展开空）——“内部同源助手同标”为 1.1.5 既定口径；仅内部名可观察 → B4 登记，不改库。
4. **`_Base_bitset` 值构造载体 `detail::uint64_t`**：GCC 6.4 为 `unsigned long`（C++98）/`unsigned long long`（C++11+）；本库统一 `detail::uint64_t`（B#3 既有），`bitset(detail::uint64_t)` 的 `noexcept` 与 std 对拍一致；非新缺陷。
5. **`bitset<N>` 聚合性**：探针 `__is_aggregate` 实测 0（用户 ctor + 私有基类/受保护成员），`bitset<8> b = {1UL, 2UL}` 两编译器均编译失败（负向 #11）→ 非缺陷；仓库测试不依赖 `__is_aggregate`。
6. **`bitset<>` 缺 `_Nb`**：`_Nb` 无默认实参（与 GCC 6.4 同形），负向 #12 锁定；非缺陷。
7. **`bitset<0>` 特化**：无数据成员（与 GCC 6.4 同）、`all()=true/none()=true`、`test/set(0)` 运行期抛 `out_of_range`、`hash<bitset<0>>` 恒 0；未发现类型属性偏差。
8. **`to_ullong` 返回型**（B#29）与 **`hash` C++98 可用性**（#52）为既有边界，非 1.1.10 新缺陷；1.1.10 不调整公开签名。

## 4. 测试变更

1. **新增 C++14 类型/成员/模板测试**：`tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp`（final8 收口后 878 行，6 TEST，严格档 0 告警；三机预验证后删除对 `std::bitset::_Find_*` 与实现定义类型属性的宿主对拍、固定 GCC 6.4 基线，并补 LLP64 `to_ulong` 高位保护，见 §8）+
   `bitset_cxx14_type_member_template_test_tu2.cpp`（78 行，辅助 TU，无 `TEST()`；按 CMake `<stem>_test.cpp` + `<stem>_test_*.cpp` 自动链接）。TEST 覆盖：
   - `PublicTypeTraitsFollowGcc64Baseline`（`CONTRACT: bitset:1`）：`bitset<0/8/65>`、`reference`、`hash<8>`、`hash<0>` 的类型属性矩阵；标准强制项与宿主 std 对拍，实现定义项（`reference` 平凡拷贝/析构、`hash` 平凡性、`bitset` 平凡性等）按 final 收口固定为 GCC 6.4 基线值（见 §8）；不含聚合 trait——C++14 无标准 `is_aggregate`，非聚合由负向 #11 行为锁。
   - `MemberTypesCvQualificationAndSignatures`（`CONTRACT: bitset:2`）：`bitset<8>::reference`/`hash`/成员函数指针类型、const 限定、`to_ullong` 返回型 B#29 边界说明、`to_string` 成员指针族。
   - `PartialSpecializationsAndDefaultsResolve`（`CONTRACT: bitset:3`）：`_Sanitize_val` 默认实参与偏特化、`_Sanitize<0>`、`__check_position/__shift_position` 全特化、`_Base_bitset<0>`/`<1>`/`<2>` 存储与 `_M_getword` 运行期语义、`bitset<65>` 高半字。
   - `InternalHelperNoexceptClassificationLocked`（`CONTRACT: bitset:3`）：`noexcept(_Base_bitset<0>()._M_getword(0)) == false`、`noexcept(_Sanitize_val<8>::_S_do_sanitize_val(...))` true、`noexcept(bitset<8>(...))` 与 std 一致、`noexcept(_M_do_sanitize)` 不可命名（仅内部 `bitset` 成员内，测试通过 friend/派生不可达——实际锁定公开调用方 `noexcept` 对拍 + base0 getword 分类；不直接调用私有）。
   - `ExplicitInstantiationLinksAcrossTus`（`CONTRACT: bitset:52`）：8 个 `extern template` 地址跨 TU 相等、TU2 显式实例化定义与值行为一致。
   - `TemplateOverloadFamilyAndSfinaeBoundaries`：`to_string` 8 重载族可调用性/返回型（`char` 非模板 vs 模板 `_CharT` 推导）、`bitset` 构造族（`const char*` 带 pos/n/zero/one、`std::string`、`std::wstring` 限定）、`bitset` 与 `reference`/`hash` 的转换边界。
2. **新增 C++98 单元测试**：`tests/unit/bitset/type_member_test.cpp`（334 行，`-std=c++98` 严格档 0 告警，4 TEST）：
   - `PublicTypeTraitsFollowGcc64BaselineInCxx98Mode`：`cxx14` 自有 trait（`is_standard_layout`/`is_trivial`/`is_trivially_copyable`/`is_trivially_destructible`/`is_empty`/`is_default_constructible`/`is_copy_constructible`/`is_copy_assignable`/`is_move_constructible`/`is_move_assignable`/`is_constructible`/`is_convertible<bool>` 等；C++98 无 `is_final`/`is_literal_type`，亦无聚合 trait，非聚合由负向 #11 行为锁）+ `bitset<0/8/65>`、`reference`、`hash` 分类；`to_ullong` 返回 `cxx14::detail::uint64_t`。
   - `TemplateDefaultsAndPartialSpecializationsInCxx98Mode`：`_Sanitize_val` 默认实参与偏特化（`_S_do_sanitize_val` 掩码结果）、`_Sanitize<0>`、`_Base_bitset<0>` 无数据、`bitset<65>` 行为；`to_string` 8 重载在 C++98 的可用性。
   - `InternalTypeMembersAndRuntimeShape`：`_Base_bitset<_Nw>`/`<1>` 存储、`_M_getword` 运行期（含 `bitset<0>` 越界抛 `out_of_range`）、`bitset<65>` 高半字、`to_ullong` 往返。
   - `HashAndMemberSignaturesInCxx98Mode`：`hash` 在 C++98 的可用性/`hash<bitset<0>>` 恒 0、`size/all/any/none/count/test` 与 `to_ulong/to_ullong/to_string` 的成员/签名、`to_ullong` 为 `detail::uint64_t`。
3. **新增负向 4 条**（`tests/negative/bitset/`，均单 `NEG-EXPECT` 措辞无关 + `NEG-LINE`）：
   - #11 `neg_bitset_not_aggregate_cxx14.cpp`（`NEG-STD: c++14`；`cxx14::bitset<8> b = {1UL, 2UL};`；g++ 报 `could not convert '{1, 2}' ...`，NEG-EXPECT 含 `could not convert` 后 PASS）。
   - #12 `neg_bitset_template_argument_required.cpp`（`cxx14::bitset<> b;` → `wrong number of template arguments`）。
   - #13 `neg_bitset_base_is_private.cpp`（`bitset<8>` 转 `_Base_bitset<1>*` → `private`/`inaccessible`）。
   - #14 `neg_bitset_reference_private_ctor.cpp`（`cxx14::bitset<8>::reference r(b, 0);` → `private`/`inaccessible`）。
4. **复用既有覆盖（不重复新增）**：1.1.8 `align_attr_tls`（布局/对齐/属性/TLS）、1.1.7 `virtual_final`（非多态/非 final/`hash`）、1.1.6 `constexpr`、1.1.9 `linkage`（2-TU/53 字段地址表/默认实参/32 行覆盖）、1.1.5 `noexcept`/`special_members`。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **B4（本轮新增，§1.2）**：内部助手异常规范与 C++98 可用性/构造载体差异——(a) `_Base_bitset<0>::_M_getword(size_t)` 非 const 保持可抛，维持 1.1.5 §4.2 P2-1 漂移（GCC 6.4:557 `_GLIBCXX_NOEXCEPT`）；(b) `bitset::_M_do_sanitize()`（private，:758）无 `noexcept`（GCC 6.4:775 有）；(c) `_Sanitize_val::_S_do_sanitize_val`（内部助手，:709-722）标 `CXX14_DETAIL_NOEXCEPT` 且 C++98 亦提供（GCC 6.4:669-683 仅 C++11+ 且无 `noexcept`）；(d) `_Base_bitset` 值构造载体 `detail::uint64_t`（B#3 延续）。公开调用方（`set/flip/<<=/>>=`）均 `noexcept` 与 GCC 6.4 同；仅内部名可观察。
- **B #3**：`bitset(unsigned long long)` 构造载体 `detail::uint64_t`（C++98 无 `long long`）；LP64/ILP32/LLP64 语义一致（1.0.5/1.0.8 登记，本轮 `-m32` 探针与 2-TU 维持）。
- **B #29**：`to_ullong()` 返回 `detail::uint64_t`（GCC 6.4 `unsigned long long`）；语义一致；C++98 档仍提供（GCC 6.4 仅 C++11+）。
- **B #53/#54**：`_Find_first/_Find_next` 为 SGI 扩展；`_Find_next(pos)` 无默认实参。
- **B1–B3（1.1.8）**：布局/对齐锁 GCC 6.4（非 over-aligned）；标准属性 0 消费点；TLS 无公开 API（C++98 无 `thread_local`）。
- **C 类**：无新增。**P1 = 0**：无新增 P1 缺陷。
- **模板显式实例化边界（B）**：`extern template`/显式实例化为 C++11+ 设施，C++98 不提供；`hash<bitset<0>>` 全特化不可显式实例化（标准 [temp.expl.spec] 语义；GCC 6.4 亦为全特化）。
- **GCC 6.4 C++98 差异（既有）**：`hash<bitset>` 在 GCC 6.4 仅 C++11+ 提供，本库 C++98 亦提供（#52 既有）；`_Sanitize_val` 在 GCC 6.4 仅 C++11+（B4）。

## 6. P2 与契约/报告同步

1. **新增测试/负向**：如 §4（cxx14 2 文件、unit 1 文件、负向 4 文件）。
2. **契约同步**（`docs/test-contract/bitset.md`，457 → 547 行）：
   - §0：测试目录计数（unit 12 TU/99 TEST；cxx14 11 TU/42 TEST，2 个辅助 TU；负向 14 条）；完成状态追加 1.1.10 交付。
   - §1.2：新增 B4 行（B 边界 3 → 4 行）。
   - §3：标题 10 → 14；新增 #11–#14 行；运行器证据追加 1.1.10（14 项，FAIL 0 项）。
   - §7：新增 #13（1.1.10 类型/成员/模板属性边界）。
   - §8：新增 1.1.10 验收项。
   - §15：新增全节（15.1 结论 / 15.2 类型属性 / 15.3 成员 / 15.4 模板 / 15.5 内部助手 / 15.6 测试契约对照 / 15.7 验证 / 15.8 风险 / 15.9 文件）。
   - A/B 契约行 56 条不变（A 51/B 5/C 0/D 0）；标记 219/16 → 223/17（新增 4 个 `// CONTRACT` 标记，位于 cxx14 新测试：`bitset:1`、`:2`、`:3`×2、`:52`）。
3. **报告**：本文件 `docs/验证/1.1.10/bitset.md`（9 节 + §0 摘要）。
4. **`docs/验证/1.1.10/README.md`**：索引行由 lead/T1 统一更新（不在本模块写域，未改；当前仍显示“待处理”）。

## 7. 验证命令与结果（真实执行）

环境：`/home/wpx/桌面/tmp/cxx14-111-base` @ `ver1110/integration` `c64f4bf7`；g++ 15.2.0、clang++ 22.1.2；`B=/home/wpx/桌面/tmp/cxx14-1110-build-w118b-5`；gtest 1.8.1 由 `third_party/googletest` 自建（`$B/gtest_own/`：`libgtest_{g,clang}_c++{98,14}.a`、`libgtest_main_...`）；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests`（gtest 头 `-isystem`、链接 `src/libs.cpp`）；探针/日志位于 `/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/` 与 `$B/bitset_tmt/full`。共享构建串行经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2`。

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 C++14 测试 | 严格档直接编译 `bitset_cxx14_type_member_template_test.cpp` + `_tu2.cpp` + `src/libs.cpp` + gtest（g++/clang++） | 编译 0 告警；**6/6 PASS** × 2（`bitset_cxx14_type_member_template_test.{g,clang}.run`） |
| 全量 cxx14 严格档 | 9 个测试 TU（linkage 与 type_member_template 各链入 `_tu2.cpp`）逐 TU 严格档编译运行 | g++ **42 TEST 全 PASS**；clang++ **42 TEST 全 PASS**；日志 `$B/bitset_tmt/full/bitset_cxx14_*.run` 无 `FAILED` |
| C++98 单元全量 | 12 个 `tests/unit/bitset/*_test.cpp`，`-std=c++98` 严格档（g++/clang++） | g++ **12 TU / 99 TEST PASS**；clang++ 同；新增 `type_member_test` **4/4 PASS** × 2 |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++`；`--cxx clang++` | 均 **14 项，FAIL 0 项**（新增 4 条含 `NEG-STD: c++14` #11） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module bitset` | 5/5 PASS；A/B 行 **56**、B 边界 **4**、标记 **223 个/17 文件** |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module bitset --gate` | 16/16 PASS（R1–R16 违规 0） |
| 测试 include | `python3 tools/check_test_includes.py --repo .` | PASS（1613 条 cxx14 include、允许 21 头、0 细粒度/detail；集成后复跑，并行写入使计数自 1598 增长） |
| 独立 CMake/Ninja | `cmake -S . -B $B/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`（rc=0）；`ninja -C $B/cmake -j2 <21 个 bitset 测试目标>`（rc=0，46 步）；`ctest --test-dir $B/cmake -R bitset -j2 --output-on-failure` | **21/21 PASS**（0.09 s；`cxx14_module_bitset` 21、`cxx14_public` 21、`cxx14_std14` 9；unit 12 + cxx14 9） |
| 头矩阵 | 仅 include `bitset.hpp`，g++/clang++ × `c++98/11/14/17/20`，`-O2 -Werror -pedantic-errors -c` | **10/10 rc=0** |
| 属性对拍探针 | `probe_bitset_{g++,clang++}`、`probe_members_{g++,clang++}` | 13 行 `SAME`（公开类型）+ 28 行 `SAME`（成员/noexcept/构造矩阵）；两编译器一致 |
| x64/i386 探针 | `$P/bitset_tmt/m32probe.cpp`，g++/clang++ × x64/`-m32` 严格档 | **4/4 build+run rc=0**；尺寸见 §2.1-3 |
| 显式实例化符号 | `nm -C` TU2 目标文件（`-O2`） | 弱 `W cxx14::` 87（g++）/84（clang++）；强 `T cxx14::` **0** |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1290 derived=68 self=1222 bad=0`（集成后复跑；本轮早期 1279/68/1211） |
| 差异检查 | `git diff --check`；`git status --short -- include/cxx14/bitset` | `git diff --check` rc=0；bitset 库无 diff/无改动 |

## 8. 跨模块风险与遗留

- **三机可移植性（已核查，无 `__is_aggregate` 风险）**：仓库测试**不**使用 `__is_aggregate`（`grep -rn '__is_aggregate' tests/ include/` 仅命中既有负向注释）；`__is_aggregate` 仅出现于 scratch 探针 `probe_bitset.cpp`（本机两编译器验证），不入仓库、不参与三机构建。C++14 测试使用的 `std::is_final`/`std::is_literal_type` 在 MSVC 2015+/libstdc++/libc++ 的 C++14 档均提供；centos6 的 GCC 4.4/Clang 3.4 不编译 C++14 测试（源文件级 `-std=c++14` 仅在支持 C++14 的配置构建，C++14 TU 自动裁减）。故三机风险仅为常规 MSVC/libc++ 行为差异（三机矩阵覆盖），不涉及 `__is_aggregate`；库头无任何内建依赖。
- **libc++/macOS 差异（预验证修复）**：AppleClang 17 预验证发现本测试的 `std_observable_parity` 曾以 `std::bitset::_Find_first/_Find_next` 作宿主 oracle；该成员是 GCC 6.4/libstdc++ 保留的 SGI 扩展，libc++ 的 `std::bitset` 不提供，导致 AppleClang 构建失败。已删除这 3 条宿主对拍（非库缺陷；`_Find_*` 为既有 B#53/#54 扩展边界），cxx14 自身 `_Find_first/_Find_next` 语义由 `tests/unit/bitset/bitset_members_test.cpp`（FindFirst/FindNext）与 `tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp` 成员断言/签名断言锁定；测试计数不变（cxx14 11 TU/42 TEST）。其余 libc++ 差异：`std::hash<std::bitset<N>>` 在 libc++ 可能为 C++11+ 且数值实现不同（本测试只对拍 trait/类型，不比对 hash 数值）；`probe_members` 的 `to_ullong` 成员指针差异不受影响。
- **final 收口修订（宿主 std 实现定义 oracle 去化，`cc508d85`）**：在删除 `_Find_*` 后，三机预验证仍发现本测试把宿主 `std::` 的实现定义 trait 当作 oracle：AppleClang/libc++ 的 `std::bitset<N>::reference` 平凡拷贝/移动构造/析构为 `1/1/1`、libstdc++（GCC 6.4/15）为 `0/0/0`，`std::hash<std::bitset<N>>` 与 `std::bitset` 的平凡性亦随宿主库不同。按「实现定义项锁 GCC 6.4」原则修订：① `std_type_trait_parity` 删除对 `reference` 的 `is_trivially_copy_constructible`/`is_trivially_move_constructible`/`is_trivially_destructible` 宿主对拍；② 改为固定断言 `bitset<N>` 平凡拷贝/移动构造与平凡析构（GCC 6.4、即 cxx14 期望值），`reference` 固定断言「可拷贝/移动构造/赋值、nothrow、非平凡析构/非平凡赋值/非平凡可拷贝、非空、非 literal」，并对 `trivially copy/move constructible` 按 LWG 2116 实现差异**不作固定**（GNU/Clang=0，不排除其它实现=1）；③ `hash<bitset<8>>`/`hash<bitset<0>>` 固定断言平凡拷贝/移动构造与平凡析构（GCC 6.4 空仿函数），不再依赖宿主 `std::hash` 属性；④ 增补 `_Base_bitset<0/1/2>` standard-layout 精确断言（C++98 老编译器只能以 `__is_pod` 近似，矩阵在 C++14 档锁定）；⑤ **LLP64 `to_ulong` 高位保护（final5 `ae7739b7` + final8 `cc508d85` 花括号）**：`std_observable_parity` 中 `c1.to_ulong()==s1.to_ulong()` 仅在 `N <= sizeof(unsigned long)*8` 时比较——win11 MSYS2（LLP64）`unsigned long` 为 32 位，`bitset<N>`（N=33/65 等）高位放不下时 `to_ulong()` 按标准抛 `overflow_error`，完整 64 位值仍由 `c1.to_ullong()==s1.to_ullong()` 对拍覆盖（LP64 下仍全覆盖）；保护体以 `{ }` 包裹 `EXPECT_EQ`，避免 `EXPECT_EQ` 宏展开的 if/else 在 `if (...)` 后触发 `-Werror=dangling-else`（GCC14/win MSYS2 严格档）。库头 0 改动，测试计数不变（cxx14 11 TU/42 TEST）；本机 g++ 15.2.0/clang++ 22.1.2 严格档复验 6/6 TEST PASS；三机结果见 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告）。
- **既有边界延续**：`to_ullong` 返回型（B#29）、`bitset(detail::uint64_t)` 载体（B#3）、C++98 `hash` 提供（#52）、内部助手分类（B4）、`_Base_bitset<0>::_M_getword` 漂移（1.1.5 P2-1）——均不属 1.1.10 修复范围。
- **`hash<bitset<0>>` 全特化**：不可显式实例化；本轮未纳入 `extern template` 测试（设计边界，与 GCC 6.4/标准一致）。
- 未改共享平台头、`include/cxx14/detail/**`、`tests/CMakeLists.txt`、其它模块、`docs/验证/1.1.10/README.md`；未 commit/切分支/push。
- `docs/验证/1.1.10/README.md` 的 bitset 行仍为“待处理”，由 lead/T1 统一收口更新（本模块写域外）。

## 9. 未执行声明与结论

- **未执行（本报告范围）**：全量 `ctest`、`coverage_report.py`（本轮无库代码改动）、mutation、ASan/UBSan、`-m32` 完整 gtest 套件（仅 `m32probe`/头矩阵探针）、C++17/20 运行态（仅头矩阵编译）、centos6 GCC 4.4/5.4 实机；三机矩阵（macOS AppleClang 17/Homebrew GCC 14.4、win11 MSVC 等）由 lead 统一在 `docs/验证/1.1.10-three-machine.md` 记录（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告），本报告不重复记录三机结果。
- **已执行**：§7 表全部本机真实命令；新测试运行日志与 ctest 日志位于 `$B/bitset_tmt/full/`、`$B/bitset_ctest.log`、`$B/bitset_ninja_build.log`；探针二进制与源码位于 `/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/`；未虚构结果。
- **结论**：bitset 模块 1.1.10 类型/成员/模板属性审查 **P0=0、P1=0（B4 边界登记）、P2=3 已全部完成**；`include/cxx14/bitset/**` 零改动；公开类型属性/成员/模板面与 GCC 6.4 及宿主 std 对拍一致；新增正/负向测试、契约 §15、9 节报告已交付；遗留仅既有 B 边界与三机覆盖（测试不依赖 `__is_aggregate`，无该内建可移植性风险）。
