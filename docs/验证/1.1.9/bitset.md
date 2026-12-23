# bitset 模块 1.1.9 审查报告（声明与链接）

> 轮次：1.1.9（声明/链接/ODR）；任务：**task-228**（owner: `w118b-5`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver119/integration`（HEAD `966ce70c`，`main`/1.1.8 基线 `1df01f22`，T0 `b93f05d5`）。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/bitset`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 0、P1 = 0、P2 = 4（2-TU 链接/ODR 用例、负向 2 条、契约 §13 与计数同步、本报告）**；库实现**零改动**（`include/cxx14/bitset/**` 无 diff，`bitset.hpp` 1494 行）；cxx14 7 TU/28 TEST → **8 测试 TU（9 TU 含辅助 TU `bitset_cxx14_linkage_test_tu2.cpp`）/ 36 TEST**；负向 8 → **10**；unit 11 TU/95 TEST 不变；契约 56 行（A 51 / B 5 / C 0 / D 0）与 §1.2 B1–B3 不变；本机 g++ 15.2.0 / clang++ 22.1.2 严格档与独立 CMake/Ninja ctest **19/19** 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/bitset/bitset.hpp`（1494 行）的公开声明修饰/可见性、默认实参、链接属性、跨 TU ODR/地址一致、全局命名空间泄漏；1.1.5–1.1.8 结论不回退（B #3/#29 64 位载体、B #53/#54 SGI 扩展、B1–B3 对齐/属性/TLS 边界维持）。
- **P0 = 0（证伪尝试未发现库缺陷）**：公开成员函数全部类内定义，自由运算符/流/哈希为函数模板或 `inline`；`nm -C` 辅助 TU 目标文件显示公开 `cxx14::*` 全为弱符号 `W`（50 个）、**无 `cxx14::*` 强符号 `T`**；两 TU 各自编译后链接成功，`AddressTable` 53 个成员/自由函数/哈希地址逐项相等，tu2 23 个函数往返值/溢出/默认实参行为一致；无 `static`/`extern` 定义、无 `extern template`/显式实例化、无静态数据成员、无匿名 namespace、无 `using namespace` 注入（`using` 仅 `:69-70` `using ::std::size_t/ptrdiff_t` 与 `:78-83` `detail::bitset` 内 throw 助手转发）；默认实参位置与 GCC 6.4 一致（仅构造 #4/#6/#7、`set` #22、`to_string` #30–#37）。
- **声明对照 GCC 6.4 无新增缺口**：`bitset` 无 `npos` 成员（`grep npos` 仅 3 处 `basic_string::npos`；GCC 6.4 亦无；`cxx14::bitset<8>::npos` 两编译器均编译失败，负向 #9）；`_Find_first()`/`_Find_next(size_t)` 无默认实参（GCC 6.4 `bitset:1363`/`:1374` 同形，负向 #10 锁定 `_Find_next()` 缺参）；`to_ullong()` 返回 `cxx14::uint64_t` 与 GCC 6.4 的 `unsigned long long`（`bitset:1173-1176`）差异沿用 B #29（C++98 无 `long long` 词法，历史既有），不新增契约行；`to_ullong` 在 GCC 6.4 仅 C++11+，本库 C++98/C++14 均提供（#29 B）。
- **P1 = 0**：无新增 P1；B 边界登记见 §5。
- **P2 = 4**：新增 2-TU 链接/ODR 用例（`bitset_cxx14_linkage_{test,test_tu2,shared}.{cpp,cpp,hpp}`）、负向 2 条（#9 `npos` 不存在、#10 `_Find_next` 无默认实参）、契约 §0/§3/§7 #12/§8/§13 与计数/标记同步、本报告。
- **测试**：cxx14 **8 测试 TU（9 TU 含辅助）/ 36 TEST**（a_review 3、align_attr_tls 5、constexpr 5、conversion 3、linkage 8、noexcept 5、special_members 3、virtual_final 4），unit **11 TU / 95 TEST**，负向 **10**；新 2-TU 用例 8 TEST、84 行 `EXPECT_*`、53 字段地址表、41 个 `// CONTRACT` 标记（覆盖 32 个 A/B 行）。
- **验证**：严格档直编 cxx14 全量 36 TEST、C++98 unit 全量 95 TEST 均 PASS（g++/clang++ 各一遍）；负向 10/10 PASS（两编译器）；契约对账 5/5 PASS（A/B 行 56、B 边界 3、标记 **219 个/16 文件**，原 178/15）；纯度 16/16 PASS；多标准头 10/10 PASS；独立 CMake/Ninja ctest `-R bitset` **19/19 PASS**；2-TU i386/64 ABI 探针 4/4 exit 0。
- **跨模块交接**：`python3 tools/check_test_includes.py --repo .` PASS（0 细粒度/detail include）；`check_license_headers.py --repo .` 报 `bad=2`，均在 atomic 写域（`tests/cxx14/atomic/atomic_cxx14_linkage_shared.hpp`、`..._test_tu2.cpp`），非本模块改动，见 §8。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §6（1.1.9 专章：声明修饰与可见性；链接属性/ODR/跨 TU 地址一致/头文件非 inline 强符号；负向与 2-TU 用例；C 边界登记；P 级定义；报告 9 节）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/bitset.md`。
- **基线**：`ver119/integration` HEAD `966ce70c`（`feat(1.1.9): placeholders external linkage, less unification and 1.1.9 baseline docs`）；1.1.8 基线 `1df01f22`；T0 `b93f05d5`。
- **写域**：`include/cxx14/bitset/**`、`tests/{unit,cxx14,negative}/bitset/**`、`docs/test-contract/bitset.md`、`docs/验证/1.1.9/bitset.md`。未改 `include/cxx14/detail/platform/**`、共享平台头、其它模块、CMake；未 commit/未切分支/未 push。
- **基准口径**：GCC 6.4 `include/c++/6/bitset` 为唯一统一参考；宿主 std（libstdc++ 15）仅用于标准强制可观察语义补充；实现定义项锁 GCC 6.4。
- **基线测试**（改动前，取自 1.1.8 交付并在本轮复跑确认）：cxx14 `tests/cxx14/bitset/` 7 TU / 28 TEST PASS；unit 11 TU / 95 TEST PASS；负向 8/8 PASS；契约 56 行（A 51/B 5/C 0/D 0）、B 边界 3 行、标记 178 个/15 文件；纯度 16 项 PASS。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**（`wc -l include/cxx14/bitset/bitset.hpp` = 1494；仓库根执行）：
   - 属性：`grep -nE '\[\[|__attribute__|__declspec|noreturn|deprecated|carries_dependency|CXX14_NORETURN|CXX14_DEPRECATED|CXX14_CARRIES' bitset.hpp` → **0 命中**。
   - 对齐/堆：`grep -nE '\balignas\b|\balignof\b|max_align_t|aligned_storage|operator new|operator delete|::new|malloc|free\(' bitset.hpp` → **0 命中**。
   - TLS：`grep -nE 'thread_local|__thread|THREAD_LOCAL|TLS|pthread_key|TlsAlloc|FlsAlloc' bitset.hpp` → **0 命中**。
   - 链接/导出：`^\s*extern\b`、`extern "C"`、`extern template`、`using namespace`、`using std::`（无 `::` 前缀的 std 注入）、`^\s*static\s+[A-Za-z_].*=` → **均 0 命中**；`using` 共 8 处：`:69-70` 的 `using ::std::size_t;`/`using ::std::ptrdiff_t;`（using 声明，不产生新实体/强符号）与 `:78-83` `detail::bitset` 内 6 个 throw 助手转发；`friend` 声明仅 3 处（`bitset.hpp:764` `template<typename> friend struct hash;`、`:773` `friend class bitset;`、`:833` `friend class reference;`；`:787` 为注释提及）；`static` 共 21 处，全部为静态成员函数（返回 `bool`/`void`/`size_t`/`_WordT`/`detail::uint64_t`），**无静态数据成员定义**。
2. **默认实参与 `npos`**（`grep -nE '__position = 0|__n = |__zero = |__one|__val = true|_CharT __zero|to_string\(|_Find_first|_Find_next' bitset.hpp` 逐行核对）：
   - `bitset(const basic_string&, size_t __position = 0)` :853-854（#4）；`bitset(const basic_string&, size_t, size_t)` :875（#5，无默认）；`bitset(const basic_string&, size_t, size_t, _CharT __zero, _CharT __one = '1')` :887（#6）；`bitset(const _CharT*, size_type __n = basic_string::npos, _CharT __zero = '0', _CharT __one = '1')` :905-908（#7）。
   - `set(size_t __position, bool __val = true)` :1034（#22）；`set()`/`reset()`/`reset(pos)`/`flip()`/`flip(pos)` 无默认实参（#21/#23–#26）。
   - `to_string` 重载族 #30–#37 共 8 个（4 组 × 无参/带 `__zero`，`__one` 缺省 `'1'`）：无参 `to_string()` 在 `:1134/:1156/:1170/:1186`，`to_string(_CharT __zero, _CharT __one = _CharT('1'))` 在 `:1145/:1163/:1179/:1193`；与 GCC 6.4 `bitset:1189-1248` 的 8 个重载及缺省形态一致。
   - `_Find_first()` :1292、`_Find_next(size_t __prev)` :1303，无默认实参；对照 GCC 6.4 `bitset:1363`/`:1374`（无 `__cplusplus` 守卫，SGI 扩展两档均提供）。
   - `grep -n npos` 仅 3 处：`:859`、`:907`、`:914`，全为 `basic_string<...>::npos`；无 `bitset::npos`。GCC 6.4 全文 `npos` 对照（`:891`/`:940`/`:947`）同为 `basic_string::npos`。
   - GCC 6.4 默认实参位置逐项对照：构造 `bitset:885/917/938`（#4/#6/#7）、`set:1081`（`set(pos, bool = true)`）、`to_string:1189-1248`；本实现位置与缺省值一致，未引入额外默认实参。
3. **GCC 6.4 逐项对照**（`third_party/gcc-6.4/include/c++/6/bitset`）：
   - `bitset(unsigned long long)`（GCC `:866`，`#if __cplusplus >= 201103L` 区段；C++98 档为 `bitset(unsigned long __val)` `:869`）↔ 本库 `bitset(detail::uint64_t)`（`:845`，C++98/C++14 统一载体，B #3）；
   - `to_ullong()`（GCC :1173-1176，仅 `__cplusplus >= 201103L`）↔ 本库 `to_ullong()`（`:1121-1122`，返回 `detail::uint64_t`，两档均提供，B #29）；
   - `_Find_first`/`_Find_next`（GCC :1363/:1374 无守卫）↔ 本库 `:1292`/`:1303`，无默认实参，B #53/#54；
   - `to_string` 重载族（GCC `:1189-1248`）↔ 本库 `:1134-1193`；`to_ulong` 溢出抛 `overflow_error`（GCC `_M_do_to_ulong` `:293` / 本库 `:352-356`）与 `to_ullong` 溢出（GCC `:305` / 本库 `:362-367`）语义对拍一致；
   - GCC 6.4 无 `npos` 成员、无 `bitset::npos`；本库一致。
4. **2-TU 证据**（`tests/cxx14/bitset/bitset_cxx14_linkage_test.cpp` + `bitset_cxx14_linkage_test_tu2.cpp` + `bitset_cxx14_linkage_shared.hpp`；CMake 自动按 `<stem>_test.cpp` + `<stem>_test_*.cpp` 链接，未改 CMake）：
   - 共享 `AddressTable` **53** 个精确成员指针/函数指针字段：观察与查询 6（`test/count/size/all/any/none`）、修改 6（`set_all/set_pos/reset_all/reset_pos/flip_all/flip_pos`）、下标与 `reference` 代理 7（`index/index_const` + 5 个 `reference` 成员）、转换与 `to_string` 重载族 10（`to_ulong/to_ullong` + 8 个共享 inline 包装函数指针；MSVC 不支持对重载成员函数模板 `to_string` 取成员指针，包装函数内部调用对应重载，ODR/调用覆盖不变）、复合赋值/比较/位运算成员 10（`and_assign/or_assign/xor_assign/shl_eq/shr_eq/eq/ne/complement/shl/shr`）、SGI 扩展 7（`find_first/find_next` + 5 个 `_Unchecked_*`）、自由/流/哈希 7（`op_and/op_or/op_xor/op_ostream/op_istream/hash_65/hash_0`）；主 TU 逐项 `EXPECT_TRUE(__a.f == __b.f)`（53 个断言，覆盖 #45–#47/#50–#54 与 #1/#4–#8/#21–#26/#28–#37/#43–#44）。
   - 默认实参/构造/`set`/`reset`/`flip`/`to_string` 跨 TU 结果一致；`tu2_to_ulong_overflow`/`tu2_to_ullong_overflow` 置 bit 64 后均抛 `std::overflow_error`；`tu2_stream_roundtrip` 65 位输入输出往返一致；`tu2_find_checksum` 由 `_Find_first()`/`_Find_next(3/9/60)` 得 4565；`bitset<0>` 的 `all/none/to_string/to_ulong/to_ullong/hash` 跨 TU 一致。
   - 仅公开接口：共享头与辅助 TU 只 include 聚合头 `<cxx14/bitset/bitset.hpp>` 与标准头（`<cxx14/cstdint.hpp>`、`<cstddef>`、`<iosfwd>`、`<string>`），无 `detail/`、无内部宏、无 `using`。
5. **符号/ODR 探针**（辅助 TU 目标文件 `nm -C`，`-O2`，`.../bitset_cxx14_linkage_test_tu2.cpp.o`）：
   - 公开 `cxx14::*` 符号全为弱符号 `W`（**50** 个，如 `cxx14::bitset<65ul>::count() const`、`cxx14::operator&`、`cxx14::hash<bitset<65ul>>::operator()` 等）；**`cxx14::*` 强符号 `T` 0 个**；
   - 强 `T` 仅 23 个 `bitset_linkage_test::tu2_*`（辅助 TU 自身的非模板函数）；统计 **23 `T` / 60 `W`（其中 50 个 `cxx14::`）/ 6 `t` / 4 `V`**（`V` 为 `error_category` 弱对象/typeinfo）；两 TU `-O2` 链接成功即证明 `inline` 函数/模板/类内成员无多重定义。
6. **2-TU ABI 探针**（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-5/probe32/{shared.hpp,a.cpp,b.cpp}`；g++/clang++ × `-m32`/64 位严格档）：**4/4 exit 0**；`ptr=4 sizeof(B65)=12 alignof(B65)=4 bad=0 ulong_ovf=1 ullong_ovf=1 roundtrip=1`（i386）；`ptr=8 sizeof(B65)=16 alignof(B65)=8 bad=0 ulong_ovf=1 ullong_ovf=1 roundtrip=1`（x86-64）；两 TU 的 4 个成员指针/函数地址跨 TU 相等（`bad=0`）。
7. **多标准头检查**：仅 include `bitset.hpp`，g++/clang++ × `c++98/11/14/17/20`（`-O2 -Wall -Wextra -Werror -pedantic-errors -c`）→ **10/10 PASS**，声明/链接面不因标准档改变。

### 2.2 逐项结论（对照 §6）

- **A 类（声明修饰与可见性）**：公开成员函数全部类内定义，自由/流/哈希为 `inline` 模板或 `inline` 函数；无 `static`/匿名 namespace/内部链接公开实体；无 `extern` 声明/`extern template`/显式实例化；无额外默认实参或模板默认实参（默认实参位置与 GCC 6.4 一致）；未发现 A 类缺陷。
- **B 类（链接/ODR/跨 TU）**：公开模板/内联函数为弱符号、可跨 TU 合并；53 个成员/自由函数/哈希地址两 TU 相等；覆盖默认实参族、`_Find_*`/`_Unchecked_*`、流/自由运算符/哈希；相同输入往返语义一致；无库级强符号；未发现 B 类缺陷。
- **C 类（实现定义/边界）**：`to_ullong` 返回 `detail::uint64_t`（B #29）、64 位构造载体 `detail::uint64_t`（B #3）、SGI 扩展 `_Find_first/_Find_next`/`_Unchecked_*`（B #53/#54）、`to_ullong` 在 C++98 档仍提供（GCC 6.4 仅 C++11+，历史既有 B）；无新增 C 类。
- **D 类（不提供）**：无；C++14 `std::bitset` 接口全部提供（历史 #51/#56 语义维持）。
- **全局命名空间**：无 `using namespace std`/`::` 注入；`using` 仅 `:69-70` `using ::std::size_t/ptrdiff_t`（using 声明，不新增实体）与 `detail::bitset` 内 throw 助手转发（`:78-83`）；公开名仅 `cxx14::bitset`、`cxx14::operator&/|/^`、`cxx14::operator<<`/`>>`、`cxx14::hash` 特化；负向 #9/#10 锁定不提供的成员/默认实参。
- **属性/对齐/TLS**：0 公开消费点、0 堆分配、0 TLS 载体；1.1.8 结论与 §7 #11、§1.2 B1–B3 维持不变。

## 3. P0 判定与修复

**P0 = 0：未发现需要修改库代码的声明/链接/ODR 缺陷；`include/cxx14/bitset/**` 零改动。**

证伪/排查记录（均未构成 P0）：

1. **`to_ullong()` 返回类型与 GCC 6.4 不一致**：GCC 6.4 返回 `unsigned long long`（`bitset:1173-1176`），本库返回 `cxx14::uint64_t`（`bitset.hpp:1121-1122`）。C++98 无 `long long` 词法，公开载体统一为 `detail::uint64_t`；语义（64 位往返、溢出抛 `overflow_error`）两编译器/两宽度实测一致；该差异为 1.0.5/1.0.8 已登记 B #29、§7 #1/#2，**非新缺陷**，不构成 1.1.9 P0。
2. **`to_ullong()` 在 C++98 档提供**：GCC 6.4 `to_ullong` 仅 `#if __cplusplus >= 201103L`（`:1173`）；本库 C++98/C++14 均提供（`bitset.hpp:1121`，B #29 历史既有）。C++98 负向/正向测试与 2-TU 均通过，无重载/链接冲突；非 1.1.9 P0。
3. **`bitset::npos` 缺失**：`npos` 只属于 `basic_string`（`:859/:907/:914`）；GCC 6.4 与宿主 `std::bitset` 均无该成员；负向 #9 锁定该“不存在”而不是补一个伪成员（不伪造标准外设施）。非缺陷。
4. **`_Find_next` 默认实参**：GCC 6.4 `bitset:1374` `_Find_next(size_t __prev)` 无默认实参；本库 `:1303` 同形；负向 #10 锁定。非缺陷。
5. **默认实参是否遗漏或过多**：逐项对照 GCC 6.4 `bitset:885/917/938`、`set:1081`、`to_string:1189-1248`，本库默认实参位置/缺省值一致；2-TU 用例跨 TU 验证全部缺省调用（#4–#7/#21–#26/#30–#37）；未发现遗漏。非缺陷。
6. **强符号/ODR 风险**：`nm -C` 辅助 TU 目标文件无 `cxx14::*` 强 `T`；2-TU 链接无多重定义、地址逐项相等；`bitset<0>` 特化亦一致。非缺陷。
7. **`#if __cplusplus` / 平台宏**：`bitset.hpp` 条件编译仅 include guard（`:22`/`:1494`）与 `:63-65` 的 `#if CXX14_COMPILER_GNU_BEFORE_4006` 包裹的 `#pragma GCC diagnostic ignored "-Wtype-limits"`（旧 GCC<4.6 告警压制，不改变声明/链接面）；无 `#if __cplusplus`/平台身份分支；宏面仅为既有平台头封装（`CXX14_DETAIL_CONSTEXPR`/`CXX14_DETAIL_NOEXCEPT`/`CXX14_BUILTIN_EXPECT` 等）；多标准 10/10 通过。非缺陷。

## 4. C++14 规范清单（对照）

| 规范条款 / 面 | 本库实现与声明 | 1.1.9 核对结果 |
|---|---|---|
| [bitset.cons] 构造（#2–#7） | 默认 `bitset()`、`bitset(uint64_t)`、`bitset(string, pos=0)`、`(string,pos,n)`、`(string,pos,n,zero,one='1')`、explicit `(const CharT*, n=npos, zero='0', one='1')` | 默认实参位置/缺省值与 GCC 6.4 一致；2-TU 8 个缺省调用一致 |
| [bitset.members] 观察/查询（#8–#15、#17–#20、#16、#18） | `size/count/all/any/none/test/operator[]`（const 与非 const）、`reference` 代理 | 无声明变化；`reference` 成员访问经 `friend class bitset;`（:773）与 `friend class reference;`（:833） |
| [bitset.members] 修改（#21–#27） | `set()`、`set(pos,val=true)`、`reset()`、`reset(pos)`、`flip()`、`flip(pos)`、`operator~` | #21/#23–#26 无默认实参；#22 `val=true` 与 GCC 6.4 同形；2-TU 覆盖 |
| [bitset.members] 转换（#28–#37） | `to_ulong()`、`to_ullong()`、8 个 `to_string` 重载 | `to_ullong` 返回 `detail::uint64_t`（B #29）；`to_string` 默认实参与 GCC 6.4 一致；溢出抛 `overflow_error` 实测 |
| [bitset.operators] 复合/比较/位/流（#38–#51） | `&= |= ^= <<= >>=` 成员、`~`、`== !=`、自由 `& | ^`、成员 `<< >>`、流 `<< >>` | `operator&/|/^` 为命名空间作用域 `inline` 模板（非成员），2-TU 地址相等；流/自由符号全 `W` |
| [bitset.hash]（C++11） | `cxx14::hash<bitset<N>>` 与 `hash<bitset<0>>` | 2-TU 地址相等（`hash_65`/`hash_0`）；`hash<bitset<0>>` 一致 |
| SGI 扩展（GCC 6.4 :1363/:1374、`_Unchecked_*`） | `_Find_first/_Find_next/_Unchecked_set(1/2)/reset/flip/test` | 两标准均提供（GCC 同形）；`_Find_next` 无默认实参（负向 #10）；B #53/#54 |
| C++98 档词法 | 无 `long long` 拼写；64 位载体 `detail::uint64_t` | C++98 单元 95 TEST 全 PASS；i386 `sizeof(bitset<65>)=12` |
| 头文件组织 | 单公开头 `cxx14/bitset/bitset.hpp` + 内部 `detail/*` | 无独立子头/无宏泄漏；`check_test_includes.py` PASS |

## 5. P1 / B 类边界与 C 类（登记，不改）

- **B #3**：`bitset(unsigned long long)` 构造载体为 `detail::uint64_t`（C++98 无 `long long`）；LP64/ILP32/LLP64 语义一致（1.0.5/1.0.8 登记，本轮复跑 `-m32` 与 64 位探针维持）。
- **B #29**：`to_ullong()` 返回 `detail::uint64_t`（GCC 6.4 `unsigned long long`）；语义一致；C++98 档仍提供（GCC 6.4 仅 C++11+）。
- **B #53/#54**：`_Find_first/_Find_next` 为 SGI 扩展（GCC 6.4 保留），非 C++14 标准接口；`_Find_next(pos)` 必须显式给 `prev`。
- **B1–B3（§1.2，1.1.8 登记）**：对齐/布局（`unsigned long` 存储字、非 over-aligned、`reference` 对齐/大小、`hash` 空类）；标准属性零消费点；TLS 无公开 API（仅用户侧 `thread_local cxx14::bitset<N>`）。
- **C 类**：无新增；上述 B 行在 C++98/C++14 双档与 `-m32` 均按同一语义实现，不计 C。
- **P1 = 0**：未发现需登记新 P1 的问题。

## 6. P2 与契约/报告同步

1. **新增 2-TU 链接/ODR 用例**（3 文件）：`tests/cxx14/bitset/bitset_cxx14_linkage_test.cpp`（384 行，8 TEST）、`bitset_cxx14_linkage_test_tu2.cpp`（297 行，辅助 TU，无 TEST）、`bitset_cxx14_linkage_shared.hpp`（129 行，53 字段 `AddressTable` + 23 个 tu2 函数声明）；覆盖公开地址跨 TU 一致（53 项）、构造/修改/`to_string` 默认实参族、转换与溢出、流往返、自由运算符/哈希/`_Find_*`、`bitset<0>` 边界；41 个 `// CONTRACT` 标记覆盖 32 个 A/B 行。
2. **新增负向 2 条**：`tests/negative/bitset/neg_bitset_npos_not_member.cpp`（#9）、`neg_bitset_find_next_requires_position.cpp`（#10）；均 `NEG-STD: c++14`、单条 `NEG-EXPECT`（措辞无关）+ `NEG-LINE`。
3. **契约同步**：`docs/test-contract/bitset.md` §0（9 TU/36 TEST、负向 10、完成状态）、§3（10 条 + 运行器证据）、§7 #12（声明与链接边界）、§8（1.1.9 验收项）、§13（新增 1.1.9 复核全节）；A/B 行 56、B 边界 3 行不变；标记 178/15 → 219/16。
4. **报告**：本文件 `docs/验证/1.1.9/bitset.md`（9 节）。
5. **`docs/验证/1.1.9/README.md`**：索引行 `bitset` 状态由 lead/T1 统一更新（不在本模块写域，未改）。

## 7. 验证命令与结果（真实执行）

环境：`/home/wpx/桌面/tmp/cxx14-111-base` @ `ver119/integration` `966ce70c`；g++ 15.2.0、clang++ 22.1.2；独立路径 `B=/home/wpx/桌面/tmp/cxx14-119-build-w118b-5`；gtest 由 `third_party/googletest` 现编（`$B/gtest_own/`：`libgtest_{g,clang}_c++{98,14}.a`、`libgtest_main_...`）；编译期 gtest 头用 `-isystem`（C++98 下避免 gtest 自身 `long long`/变参宏触发 `-pedantic-errors`）。

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 2-TU 用例 g++/clang++ | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/bitset/bitset_cxx14_linkage_test.cpp tests/cxx14/bitset/bitset_cxx14_linkage_test_tu2.cpp $B/gtest_own/libgtest_main_{g,clang}_c++14.a $B/gtest_own/libgtest_{g,clang}_c++14.a -pthread` | 两编译器编译 0 警告、**8/8 PASS** |
| 既有 cxx14 回归 | 全部 8 个 `tests/cxx14/bitset/*_test.cpp`（严格档，linkage 链入 `_tu2.cpp`） | g++ **8 TU / 36 TEST PASS**；clang++ **8 TU / 36 TEST PASS**（a_review 3、align_attr_tls 5、constexpr 5、conversion 3、linkage 8、noexcept 5、special_members 3、virtual_final 4） |
| C++98 单元全量 | 11 个 `tests/unit/bitset/*_test.cpp`，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -Itests/unit/bitset -isystem third_party/googletest/include` + gtest C++98 库 | g++ **11 TU / 95 TEST PASS**；clang++ **11 TU / 95 TEST PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++`；`--cxx clang++` | **10/10 PASS**（g++ 15.2.0）、**10/10 PASS**（clang++ 22.1.2）；10 项明细见 `$B/logs` 与契约 §3 |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module bitset --gate` | 16 项 FAIL 0（R1–R16 全 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module bitset` | 5/5 PASS（A/B 行 56、B 边界 3、标记 **219 个/16 文件**） |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S . -B $B/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja -C $B/cmake -j2 <19 个 bitset 测试目标>`；`ctest --test-dir $B/cmake -R bitset --output-on-failure -j2` | 配置 rc=0（280 unit/17 integration/41 regression/128 cxx14 TU）；构建 rc=0（45 步）；**19/19 PASS**（`cxx14_module_bitset` 19、`cxx14_public` 19、`cxx14_std14` 8） |
| 多标准头检查 | 仅 include `bitset.hpp`，g++/clang++ × `c++98/11/14/17/20`，`-O2 -Wall -Wextra -Werror -pedantic-errors -c` | **10/10 PASS** |
| 2-TU 符号检查 | `nm -C $B/cmake/tests/CMakeFiles/cxx14_test_cxx14_bitset_bitset_cxx14_linkage_test.dir/cxx14/bitset/bitset_cxx14_linkage_test_tu2.cpp.o` | 公开 `cxx14::*` 全 `W`（50）；`cxx14::*` 强 `T` 0；`T`=23（辅助 TU 自身）、`W`=60、`t`=6、`V`=4 |
| i386/64 2-TU ABI 探针 | `probe32/a.cpp` + `b.cpp` + `shared.hpp`，g++/clang++ × `-m32`/64 位严格档 | **4/4 exit 0**；`bad=0 ulong_ovf=1 ullong_ovf=1 roundtrip=1`；i386 `ptr=4 sizeof=12 alignof=4`、x86-64 `ptr=8 sizeof=16 alignof=8` |
| 包含/许可/差异检查 | `python3 tools/check_test_includes.py --repo .`；`python3 tools/check_license_headers.py --repo .`；`git diff --check` | includes PASS（1476 条 include、21 允许头、0 细粒度/detail）；license bad=2 均在 atomic 写域（见 §8）；`git diff --check` rc=0 |

## 8. 跨模块风险与遗留

- **MSVC 测试可移植性（非库 P0）**：2-TU 用例原对 `to_string` 8 个重载取成员指针；MSVC 对 2 参/1 参模板形态 `&bitset<65>::to_string<char, std::char_traits<char>>` 等报 C2440（overloaded-function 不能转成员指针）。改为共享头 8 个 inline 包装函数指针（`call_to_string_*`），`AddressTable` 仍 53 字段/53 断言、8 个 `to_string` 重载调用覆盖保留；库 `bitset.hpp` 不改。

- **`check_license_headers.py --repo .` bad=2**：`tests/cxx14/atomic/atomic_cxx14_linkage_shared.hpp`、`tests/cxx14/atomic/atomic_cxx14_linkage_test_tu2.cpp` 缺少自研版权/SPDX 行；属 atomic 模块写域（task-227，非本模块改动），**已交接 lead/atomic owner**；bitset 新文件 license 头自查通过。
- `docs/验证/1.1.9/README.md` 中 bitset 状态与 `docs/验证/1.1.9-three-machine.md` 由 lead/T1 统一维护；本模块不更新九机报告。
- 未改共享平台头、`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、其它模块；未 commit/切分支/push。
- `-m32` 仅 2-TU ABI 探针与头矩阵实跑，未跑完整 `-m32` gtest 套件；未在 MSVC/GCC 6.4 实机/ARM 上运行（由打 tag 前三机矩阵覆盖）。

## 9. 未执行声明与结论

- **未执行**：三机矩阵（centos6/win11/macos）、全量 `ctest`、`coverage_report.py`（本轮无库代码改动）、mutation、ASan/UBSan、`docs/验证/1.1.9-three-machine.md`。
- **已执行**：上表全部本机真实命令；结果以 `$B/logs/`（`bitset_tests.log`、`ctest_bitset.log`、`ninja_bitset.log`、`cmake_configure.log`）与探针输出为准；未虚构结果。
- **结论**：bitset 模块 1.1.9 声明与链接复核 **P0=0、P1=0、P2=4 已全部完成**；`include/cxx14/bitset/**` 零改动；2-TU 链接/ODR、负向、契约 §13、9 节报告已交付；残余仅为上述未执行项与跨模块 atomic license 2 条。
