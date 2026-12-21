# 1.1.6 bitset 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | bitset（公开头 1 个 `include/cxx14/bitset/bitset.hpp`，1494 行；本轮改该头 +36/−34、`docs/test-contract/bitset.md`（266 行）、新增 C++14 测试 TU 与本报告） |
| 任务 | `task-111`（owner worker-4，1.1.6 审查线程池） |
| 参考 | C++14 N4140 `[template.bitset]`/`[bitset.cons]`/`[bitset.members]`/`[bitset.operators]`/`[bitset.hash]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bitset`（1594 行；`_GLIBCXX_CONSTEXPR` 站点：78/82/94/98/102/106/114/128、377/382/389/393/397/401/409/423、523/527/533/537/541/545/563/567、669/677、861/866、1056、1158、1291）；宿主 libstdc++ 15 `/usr/include/c++/15/bitset`（`:95,132,419,451,564,703,711,726,739,946` 等作对照，不作基线） |
| 结论 | **P0 = 1**（A-BITSET-1.1.6-001：GCC 6.4 的 C++14 `constexpr` 站点 32 处被整体剥除，已修复并由编译期/运行期测试锁定）；P1-B 新增 1 项（B #56：C++14 `constexpr` 子集、C++11 档不可承诺）；P2：新 TU、契约计数同步、本报告 |
| 测试 | 新增 `tests/cxx14/bitset/bitset_cxx14_constexpr_test.cpp`（1 TU / 5 TEST / 73 条可执行 `static_assert`，源文件 74 处含 `:327` 注释）；`tests/cxx14/bitset/` 合计 5 TU / 19 TEST；`tests/unit/bitset/` 11 TU / 95 TEST 未改动；负向 3 条未改动 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 5/5 PASS（两编译器 0 告警）；基线探针红 → 修复后 g++/clang++ 编译+运行 rc=0；C++98/C++11/C++14 多模式运行探针 6/6 rc=0；bitset ctest 16/16 PASS（11 unit + 5 cxx14；task-148 在持久路径复跑 16/16）；负向 3/3 PASS；契约/purity/include/license/layout/platform/api 门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（g++ 15.2.0 / clang++ 22.1.2，clang 默认使用 libstdc++ 15）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机编译运行；MSVC 与 32 位/多机数据不在本轮 worker 范围。本轮结论只基于本机真实执行的命令；1.1.5 报告中的五机数据不在本轮复测范围。

## 1. 审计口径与范围

- 审计对象：
  - 公开头 1 个：`include/cxx14/bitset/bitset.hpp`（1494 行）。全部接口矩阵集中在 `_Base_bitset<_Nw>`/`_Base_bitset<1>`/`_Base_bitset<0>`、`_Sanitize_val`、`bitset<_Nb>`、`reference`、`_Find_first/_Find_next`、自由位运算/比较/流运算符、`hash<bitset<_Nb>>`/`hash<bitset<0>>`。
  - 只读依赖（本轮未改）：`include/cxx14/detail/platform/compiler/constexpr_spec.hpp`（`CXX14_DETAIL_CONSTEXPR` 定义，经 `noexcept_spec.hpp`/`platform.hpp` 间接带入）；`include/cxx14/container/container.hpp`（`__hash_base`/`_Hash_impl`）；`include/cxx14/error/error.hpp`（抛出点）；`include/cxx14/cstdint.hpp`（`detail::uint64_t` 即 `::uint64_t`，B #29）。
  - 测试与契约：`docs/test-contract/bitset.md`、`tests/unit/bitset/`（11 TU/95 TEST）、`tests/cxx14/bitset/`（新增前 4 TU/14 TEST）、`tests/negative/bitset/`（3 条）、`tests/regression/bitset/`（空目录）。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准要求 `constexpr`（或参考实现本可常量求值）却缺失/被静默去掉；标准无 `constexpr` 而实现多标；`auto`/尾置返回类型使公开返回类型与标准/GCC 6.4 不一致；返回类型被简化/改变但不影响 ABI 或语义。
  - **P1-B**：标准无 `constexpr`，但实现依赖宿主扩展或标准档位行为，需登记边界。
  - **P2**：文档（契约/报告）与测试缺口。
- 标准与参考实现基线：
  - **C++14 N4140**：`[bitset.cons]` `constexpr bitset() noexcept;`、`constexpr bitset(unsigned long long) noexcept;`；`[bitset.members]` `constexpr bool operator[](size_t) const;`（非 const 重载为 `reference`，非 constexpr）、`constexpr size_t size() const noexcept;`、`constexpr bool test(size_t) const;` 在 C++14 标准中**不是** `constexpr`（只要求可抛 `out_of_range`）；`count/all/any/none`、`set/reset/flip`、位运算/移位、比较、`to_ulong/to_ullong/to_string`、流 I/O 在 C++14 均非 `constexpr`。`_Unchecked_test` 为 SGI 扩展（标准不要求；GCC 6.4 标 `_GLIBCXX_CONSTEXPR`）。
  - **GCC 6.4**（`third_party/gcc-6.4/include/c++/6/bitset`）：`_GLIBCXX_CONSTEXPR` 在 C++11 及以上为 `constexpr`（`third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/c++config.h:96-102`），故上述站点在 C++11/C++14 两档均可用。全文件 `_GLIBCXX_CONSTEXPR|constexpr` 命中恰为：general `_Base_bitset` 的默认/值构造与 `_S_whichword/_S_whichbyte/_S_whichbit/_S_maskbit` 及 const `_M_getword/_M_hiword`（`:78,82,94,98,102,106,114,128`）；`_Base_bitset<1>` 同组（`:377,382,389,393,397,401,409,423`）；`_Base_bitset<0>` 同组（`:523,527,533,537,541,545,563,567`）；`_Sanitize_val` 两个特化（`:669,677`）；`bitset()`/`bitset(unsigned long long)`（`:861,866`）；`_Unchecked_test`（`:1056`）；const `operator[]`（`:1158`）；`size()`（`:1291`）。`count/all/any/none/test/set/reset/flip`、成员/自由位运算与移位、比较、`to_ulong/to_ullong/to_string`、流 I/O、`_Find_first/_Find_next`、`hash`、`reference` 全族均无 constexpr。
  - **libstdc++ 15 宿主对照**：constexpr 面与 C++14/GCC 6.4 同向（`_Base_bitset` 值构造 `:95/:419/:564`、`_M_getdata` `:132/:451`、`bitset(unsigned long long)` `:946` 等）；本机探针/测试的 `std::bitset` 对拍仅作逐位结果 oracle，不以其新增的更高版本 constexpr 面要求本库。
- 属性族基线：1.1.5 基线 `bitset.hpp` 共 1492 行，**0 处 `constexpr`**（C++98 词汇移植时被整体去掉）、0 处 `auto`/尾置返回；`CXX14_DETAIL_CONSTEXPR` 在 C++14+ 展开为 `constexpr`、C++98/C++11 档为空（`include/cxx14/detail/platform/compiler/constexpr_spec.hpp:25,27`）；`bitset.hpp` 已 include `noexcept_spec.hpp` 与 `platform.hpp`，两者均带入 `constexpr_spec.hpp`，本轮未新增 include。

## 2. 规范清单与 API 矩阵

### 2.1 `constexpr` 面（`include/cxx14/bitset/bitset.hpp`，1494 行）

| 接口（行号） | C++14 标准 / GCC 6.4 形式 | 当前实现 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|
| general `_Base_bitset<_Nw>` 构造（`:139,142`） | GCC 6.4 `:78,82` `_GLIBCXX_CONSTEXPR`/`constexpr` | `CXX14_DETAIL_CONSTEXPR _Base_bitset() ... : _M_w() {}`；值构造 `: _M_w()` + `_M_w[0]=_WordT(__val)` + `_S_init_hi_word(...)`（32 位字平台写 `_M_w[1]`） | 是（支撑 `bitset()`/`bitset(u64)` 常量求值） | 无返回 | **P0 已修** |
| general 内部助手（`:153,161,165,169,173,181,193`） | GCC 6.4 `:94,98,102,106,114,128` | `_S_init_hi_word`、`_S_whichword/_S_whichbyte/_S_whichbit/_S_maskbit`、const `_M_getword/_M_hiword` 均 `static CXX14_DETAIL_CONSTEXPR`/`CXX14_DETAIL_CONSTEXPR` | 是（const 访问链） | `void/size_t/_WordT` | **P0 已修** |
| `_Base_bitset<1>` 同组（`:439,443,447,451,455,459,467,479`） | GCC 6.4 `:377,382,389,393,397,401,409,423` | 默认 `: _M_w(0)`；值构造 `: _M_w(static_cast<_WordT>(__val))`；其余同 general | 是（单字宽度：LP64 下 N≤64、32 位字平台 N≤32；`operator[] const`/`size`/`_Unchecked_test` 常量求值） | 无返回 / `size_t` / `_WordT` | **P0 已修** |
| `_Base_bitset<0>` 同组（`:575,578,581,585,589,593,611,615`） | GCC 6.4 `:523,527,533,537,541,545,563,567` | 默认/值构造为空体；4 个 `_S_*` 与 const `_M_getword/_M_hiword` 同标（`<0>` 无 const 外 `_M_hiword`） | 是（`bitset<0>` 的 `size()==0` 常量求值；`operator[]` 不在常量求值中使用） | 无返回 / `size_t` / `_WordT` | **P0 已修** |
| `_Sanitize_val` 两特化（`:710,718`） | GCC 6.4 `:669,677` `static constexpr` | `static CXX14_DETAIL_CONSTEXPR detail::uint64_t _S_do_sanitize_val(...)` | 是（值构造常量求值中做超 N 位净化） | `detail::uint64_t`（bounded by B #3/#29） | **P0 已修** |
| `bitset()`（`:836`） | GCC 6.4 `:861` `_GLIBCXX_CONSTEXPR bitset() noexcept` | `CXX14_DETAIL_CONSTEXPR bitset() CXX14_DETAIL_NOEXCEPT {}`（基类默认构造） | 是（`constexpr bitset<N> z;`） | 构造 | **P0 已修** |
| `bitset(detail::uint64_t)`（`:839`） | GCC 6.4 `:866` `constexpr bitset(unsigned long long) noexcept` | `CXX14_DETAIL_CONSTEXPR bitset(detail::uint64_t) ... : _Base(_Sanitize_val<_Nb>::_S_do_sanitize_val(__val)) {}` | 是（`constexpr bitset<N> b(v);`、`constexpr bitset<N> f()` 返回值） | 构造；隐式转换 `u64→bitset` | **P0 已修** |
| `_Unchecked_test(size_t) const`（`:1012`） | GCC 6.4 `:1056` `_GLIBCXX_CONSTEXPR`（SGI 扩展） | `CXX14_DETAIL_CONSTEXPR bool _Unchecked_test(size_t) const CXX14_DETAIL_NOEXCEPT` | 是（`constexpr` 上下文调用） | `bool` | **P0 已修** |
| const `operator[](size_t)`（`:1105`） | GCC 6.4 `:1158` `_GLIBCXX_CONSTEXPR bool operator[](size_t) const` | `CXX14_DETAIL_CONSTEXPR bool operator[](size_t) const`，体 `return _Unchecked_test(__position);` | 是（`b[i]` 常量求值） | `bool`；非 const 重载 `:1102` 仍返回 `reference`（非 constexpr） | **P0 已修** |
| `size()`（`:1234`） | GCC 6.4 `:1291` `_GLIBCXX_CONSTEXPR` | `CXX14_DETAIL_CONSTEXPR size_t size() const CXX14_DETAIL_NOEXCEPT` | 是（`b.size()` 常量求值） | `size_t` | **P0 已修** |
| 其余全部接口 | 标准与 GCC 6.4 均非 constexpr | 保持非 constexpr（仅 1.1.5 的 `CXX14_DETAIL_NOEXCEPT` 不变） | 否（不得误标） | 见 §2.2 | 一致（不标） |

非 constexpr 清单（逐项核对 GCC 6.4 无 constexpr，保持现状）：`count/all/any/none/test`、`set/reset/flip` 与按位置重载、`~ & | ^ << >>`（成员/自由/复合赋值）、`==/!=`、`to_ulong/to_ullong/to_string`（8 重载）、`operator<<`/`operator>>` 流 I/O、`_Find_first/_Find_next`、`_Unchecked_set/_Unchecked_reset/_Unchecked_flip`、`hash<bitset>` 族、`reference` 全族、非 const `operator[]`、`_M_getdata()`、私有 `_M_*` 变异助手。

### 2.2 返回类型与 `auto` 核对

- 公开头 **0 处 `auto`/尾置返回**（`grep -nE "\bauto\b|-> *[A-Za-z_:]" include/cxx14/bitset/bitset.hpp` 无命中；仅 `this->`/`->` 成员访问不构成尾置返回）。
- 返回类型逐项与 GCC 6.4/N4140 一致，新增测试以 `std::declval` + `is_same` 编译期锁定（`ReturnTypeParity` 对应的 static_assert 块，`tests/cxx14/bitset/bitset_cxx14_constexpr_test.cpp:174-218`）：
  - const `operator[]` → `bool`；非 const `operator[]` → `B8::reference`（代理类，非引用）；`size/count/_Find_first/_Find_next` → `std::size_t`；`to_ulong` → `unsigned long`；`to_ullong` → `detail::uint64_t`（B #29 的 64 位定宽载体）；`to_string()`/`to_string<wchar_t>()` → `std::string`/`std::wstring`（模板 8 重载族）；`~ b`、`b1 & b2`、`b1 | b2`、`b1 ^ b2`、`b << n`、`b >> n` → `bitset<_Nb>`（值非引用）；`==`/`!=` → `bool`；`&= |= ^= <<= >>=`、`set/reset/flip` → `bitset&`；`all/any/none/test` → `bool`；`hash<bitset<_Nb>>::operator()` → `std::size_t`；流 `<<`/`>>` → `std::ostream&`/`std::istream&`。
  - 构造/转换关系：`bitset<uint64_t>` 为隐式（`is_convertible<u64, bitset<8>>`、`is_convertible<u64, bitset<0>>`）；`const char*`/`std::string` 构造为 `explicit`（`is_constructible` 真、`is_convertible` 假）。
- 未发现返回类型被简化/改变；无 ABI 相关改动。

## 3. P0 判定与修复

### 3.1 A-BITSET-1.1.6-001：C++14 `constexpr` 站点整体被剥除（P0，已修复）

- **现象**：1.1.5 基线 `bitset.hpp` 为 C++98 词汇移植，`GCC 6.4` 的 `_GLIBCXX_CONSTEXPR` 站点全部变成普通成员（头内 `constexpr` 出现 0 次）。在 C++14 模式下：
  - `constexpr cxx14::bitset<0> z0;`、`constexpr cxx14::bitset<8> z8;` 等默认构造报 `error: the type 'const cxx14::bitset<0>' of 'constexpr' variable 'z0' is not literal`（note：`no constexpr constructor that is not a copy or move constructor`，定位 `bitset.hpp:730`）；
  - 值构造 `constexpr cxx14::bitset<8> b8(0xABu)`、`constexpr cxx14::bitset<65> b65(...)` 同类失败；
  - 常量求值 `b[0]`、`b.size()`、`_Unchecked_test()` 不可用。
- **根因**：头文件缺少 `constexpr` 拼写；`CXX14_DETAIL_CONSTEXPR` 平台宏为 1.1.6 共享层新增（C++14+ → `constexpr`；C++98/C++11 → 空；MSVC 走 `constexpr`），bitset 尚未消费。
- **修复**（`include/cxx14/bitset/bitset.hpp`，+36/−34，仅声明加宏 + 头注释 2 行 + 改动行 7→6 空格缩进统一，**无行为代码改动**、noexcept 不变）：
  - 按 GCC 6.4 的 `_GLIBCXX_CONSTEXPR` 站点逐一补 `CXX14_DETAIL_CONSTEXPR`，共 **32 处声明**（33 次宏出现含注释 1 处；行号见 §2.1）：general base 9、`<1>` 8、`<0>` 8、`_Sanitize_val` 2、`bitset` 5；
  - `static` 成员的写法统一为 `static CXX14_DETAIL_CONSTEXPR <返回类型>`（C++98 下宏为空 → `static <返回类型>`，C++14 下 → `static constexpr`，两编译器 `-pedantic-errors` 通过）；非 static 成员为 `CXX14_DETAIL_CONSTEXPR <返回类型>`；
  - 构造函数的常量求值可行性：general/`<1>` 用成员 mem-initializer 初始化 `_M_w`（general 的 `: _M_w()` 值初始化 + 体内赋值；`<0>` 空体），C++14 constexpr 构造函数体可含循环/条件/赋值，`AT_LEAST_ONE_MEM_INITIALIZER` 约束满足；
  - 未改任何函数体语义、未新增 `noexcept`、未改 `to_ulong/to_ullong/to_string` 等可抛面（1.1.5 契约保持）；未动 `reference`/`hash`/流 I/O/`_Find_*`。
- **修复后验证**：基线探针 `/tmp/w4_bitset_probe.cpp`（`-I/tmp/w4_bitset_before/include` 红 → `-Iinclude` 两编译器编译+运行 rc=0）；新 TU 的 73 条可执行 static_assert（源文件 74 处含 `:327` 注释）与 5 个 TEST 全绿（§6）。

### 3.2 其他 P0 判定

- **auto / 尾置返回**：0 处，无 P0。
- **返回类型错误**：0 处（§2.2 编译期锁定）。
- **多标 `constexpr`**：0 处（非 constexpr 接口均保持普通函数，§2.1 非 constexpr 清单与 GCC 6.4 全文件 grep 一致）。

## 4. P1-B 登记

### 4.1 B #56（新增，登记于 `docs/test-contract/bitset.md` §1 行 56、§7 第 10 条、§10）

- **边界**：C++14 模式支持 GCC 6.4 的 `constexpr` 站点集合（默认/值构造、const `operator[]`、`size()`、`_Unchecked_test` 及内部 `_Base_bitset` 构造/静态助手/const 字访问链）；C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空，**C++11 模式不承诺 constexpr 对拍**（GCC 6.4 以 `_GLIBCXX_CONSTEXPR` 在 C++11 亦启用；1.1.6 口径以 C++14 标准模式对照）；C++98 无 constexpr 词法（宏为空）。
- **C++14 档下仍不 constexpr 的项**（与 GCC 6.4 相同，非缺陷）：`count/all/any/none/test`、`set/reset/flip`、位运算/移位、比较、`to_ulong/to_ullong/to_string`、流 I/O、`_Find_first/_Find_next`、`hash`、`reference` 全族。
- **值构造的 64 位载体**：`bitset<N>(uint64_t)` 只填低 64 位（LP64 下 `_M_w[0]` 整字；32 位 `unsigned long` 平台经 `_S_init_hi_word` 写 `_M_w[1]` 高半字），`N>64` 高位恒 0，沿用契约 #3/#29 的 64 位定宽边界；C++14 常量求值中 `bitset<129>(mk64c(0x12345678,0x9ABCDEF0))` 的 bits 4/7/31/35 置位、0/32/64/67/128 清零即该语义的证据。
- **`bitset<0>`**：constexpr 默认/值构造与 `size()` 可用；`all()` 等非 constexpr 保持 GCC 6.4 口径；`operator[]`/`set/reset/flip/test` 仍按 1.1.5 契约可抛/前置条件语义，不在常量求值中使用（`constant evaluation` 内越界未作要求）。

### 4.2 既有边界与参考漂移

- 1.1.5 的 B #3/#29（`uint64_t` 载体）、#53/#54（SGI `_Find_*` 扩展）、`_Base_bitset<0>::_M_getword` 漂移登记与 `reference`/`to_*` 可抛契约全部维持不变；本轮无新增参考漂移。
- 无 C++98 不可表达的新载体近似（`constexpr` 宏在 C++98 为空，等价于 1.1.5 基线行为）。

## 5. P2 与测试整改

- **P2-1（已做）新增 C++14 标准模式 TU**：`tests/cxx14/bitset/bitset_cxx14_constexpr_test.cpp`（355 行；5 TEST / 73 条可执行 `static_assert`（源文件 74 处含 `:327` 注释）；`// CONTRACT: bitset:56` 贴 `TEST(BitsetConstexpr, DefaultConstructionInConstantEvaluation)`；纯公开聚合头 + 标准头 + gtest；无宏/条件编译/内部名）：
  - `DefaultConstructionInConstantEvaluation`（`:221`）：宽度 0/1/8/32/33/63/64/65/100/129 默认构造常量求值 + `same_bits` 逐位对拍 `std::bitset`；`size()` 常量断言；
  - `ValueConstructionMatchesStdInConstantEvaluation`（`:246`）：`bitset<0/1/8/32/33/63/64/65/100/129>(u64)` 常量构造 + 净化样本（`bitset<8>(0x1FF)`、`bitset<33>(all ones)`）+ constexpr 工厂函数返回值 `bits_from_uint`；对拍 `std::bitset` 并断言高 64 位清零语义；
  - `ConstElementAccessAndSize`（`:277`）：`b[i]` 常量求值（含 constexpr 包装函数 `bit_at`）、`size()`；
  - `UncheckedTestInConstantEvaluation`（`:302`）：`_Unchecked_test` 常量求值（含 constexpr 包装 `unchecked_at`），并与 `operator[]` 0..128 逐位一致；
  - `ReturnTypeParity`（`:325`）：编译期 `decltype/is_same/is_constructible/is_convertible` 锁定返回类型与构造/转换关系，运行期验证代表性表达式取值（`count/to_ulong/to_ullong/to_string<wchar_t>/_Find_first/_Find_next/~ & | ^ << >> == != hash all any none test`）。
  - 宽度样本同时覆盖 `<0>`（N=0）、`<1>` 单字特化（LP64 下 1/8/32/33/63/64；32 位字平台下 1/8/32）与 general 多字路径（LP64 下 65/100/129；32 位字平台下 33/63/64/65/100/129）三条实现路径。
- **P2-2（已做）契约同步**：`docs/test-contract/bitset.md`（266 行）更新头行（公开头 1494 行、unit 11 TU/95 TEST、cxx14 5 TU/19 TEST、契约 56 行 A 51/B 5/C 0/D 0）、新增 §1 行 #56、§7 第 10 条、§10 全节（P0/B/测试验证）。`check_contract_refs.py --module bitset` PASS（56 行、171 标记/13 文件）。
- **P2-3（登记）1.1.5 报告计数漂移**：`docs/验证/1.1.5/bitset.md` §5 P2-4 记「1492 行、11 unit TU/101 TEST + 2 cxx14 TU」；本轮实测当前 `tests/unit/bitset/` 为 11 TU/95 TEST（本轮未改任何 unit 文件，`git status --short tests/unit/bitset` 为空），`tests/cxx14/bitset/` 本轮由 4 TU/14 TEST 增至 5 TU/19 TEST。以当前构建/运行实测为准；1.1.5 报告的 101 与 2 TU 不作追溯修改（历史报告不可变，仅在 §7/§8 登记）。契约旧值（1474 行、6 TU/54 TEST）已按本轮实测修正（该旧文本本身滞后于 HEAD 实测 1492 行/11 TU/95 TEST；当前已统一为 1494 行/11 TU/95 TEST + 5 TU/19 TEST）。
- **P2-4（已做）头注释更新**：`bitset.hpp:11,18-20` 由「C++14 constexpr 被剥除」改为「C++14 constexpr 以 `CXX14_DETAIL_CONSTEXPR` 保留（1.1.6 常量表达式轮）」，并在 B 类边界注释登记 C++11 档不可承诺；行 10/11/18 与本轮行为一致。
- **未改动**：`tests/unit/bitset/` 11 文件、`tests/cxx14/bitset/` 既有 4 文件、`tests/negative/bitset/` 3 条、`tests/CMakeLists.txt`（GLOB 自动注册新 TU）、共享平台头/版本/根文档。

## 6. 验证与证据

### 6.1 环境

| 项 | 值 |
|---|---|
| 主机 | Ubuntu 26.04.1 LTS x86_64，Linux 7.0.0-31-generic |
| 编译器 | g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0；Ubuntu clang 22.1.2（默认 libstdc++ 15） |
| Python | 3.14.4 |
| 构建目录 | 持久路径 `/home/wpx/桌面/tmp/cxx14-116-worker4`（worker-4 独占；原 `/tmp/cxx14-116-worker4` 于 14:00 配置、约 15:00 随 tmpfs 清理；task-148 在持久路径重新配置、构建并复跑 ctest 16/16） |
| 基线快照 | 原 `/tmp/w4_bitset_before/include/cxx14/bitset/bitset.hpp`（`git show HEAD` 的 1492 行版本；tmpfs 清理后未重建，可用 `git show HEAD:include/cxx14/bitset/bitset.hpp` 复现） |

**证据路径说明（task-148 收尾）**：约 15:00 本机 `/tmp`（tmpfs）被清理，原 `/tmp/w4_bitset_*` 探针/基线头副本与 `/tmp/w4_build`、`/tmp/cxx14-116-worker4` 已不在。§6.2–§6.4 的 `/tmp/...` 命令为清理前真实执行记录（原样保留为历史命令，探针文件未重建）；§6.5 的构建/ctest 已在持久目录重新配置、构建并复跑，结论一致（16/16 PASS，见 §8）。

### 6.2 基线红 → 修复绿探针（C++14）

```bash
# 基线（修复前）：/tmp/w4_bitset_before/include 覆盖 include，红
g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors \
  -I/tmp/w4_bitset_before/include -Iinclude -fsyntax-only /tmp/w4_bitset_probe.cpp
# → rc=1：error: the type 'const cxx14::bitset<0>' of 'constexpr' variable 'z0' is not literal
#   （bitset.hpp:730；bitset<8>/<65>/<1>/<33> 值构造同类）

# 修复后：g++ 与 clang++ 均编译+运行 rc=0
g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude \
  /tmp/w4_bitset_probe.cpp -o /tmp/w4_bitset_probe_gxx && /tmp/w4_bitset_probe_gxx
clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude \
  /tmp/w4_bitset_probe.cpp -o /tmp/w4_bitset_probe_clang && /tmp/w4_bitset_probe_clang
```

`/tmp/w4_bitset_probe.cpp` 覆盖：宽度 0/8/65 默认构造；值构造 8/1/33/64/65/100/129；`same_bits` 常量逐位对拍 `std::bitset`；`size()`/`operator[]`/`_Unchecked_test()` 常量求值（含 32/64/128 字边界与 `bitset<0>`）。

### 6.3 头文件多标准模式与多模式运行探针

```bash
# 仅含头 + bitset<8> 运行；g++/clang++ × c++98/c++11/c++14 共 6 组合，rc=0
for cxx in g++ clang++; do for std in c++98 c++11 c++14; do
  $cxx -std=$std -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude \
    /tmp/w4_bitset_include.cpp -o /tmp/w4_bitset_inc_${cxx}_${std} && \
    /tmp/w4_bitset_inc_${cxx}_${std}; echo "rc=$? $cxx $std"; done; done
# → 6 组 rc=0

# 运行期 API 探针（count/索引/set/宽度 0/65/100/129）：6 组合编译+运行 rc=0
/tmp/w4_bitset_cxx98_probe.cpp
```

验证 C++98/C++11 档宏为空后行为与 1.1.5 基线一致（无 `constexpr` 词法依赖、无告警）。

### 6.4 新增 TU 严格编译与运行（两编译器）

```bash
# g++：-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests \
#       -isystem third_party/googletest/include -fsyntax-only → rc=0
# clang++：同命令 → rc=0
# clang 全链（链接 gtest 静态库运行）：5/5 PASS，rc=0
clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests \
  -isystem third_party/googletest/include \
  tests/cxx14/bitset/bitset_cxx14_constexpr_test.cpp \
  /tmp/cxx14-116-worker4/tests/libcxx14_gtest_main.a \
  /tmp/cxx14-116-worker4/tests/libcxx14_gtest.a -lpthread \
  -o /tmp/w4_bitset_clang_test && /tmp/w4_bitset_clang_test
```

### 6.5 CMake 构建与 ctest（worker-4 自有目录）

```bash
cmake -S . -B /home/wpx/桌面/tmp/cxx14-116-worker4
# → task-111 当时：单元 269 个 TU，集成 17 个 TU，回归 41 个 TU，C++14 标准模式 70 个 TU
#   task-148 复跑（持久路径重新配置）：C++14 标准模式 76 个 TU，其余计数不变

ninja -j1 -C /home/wpx/桌面/tmp/cxx14-116-worker4 <chrono 18 个 + bitset 16 个目标>
# → rc=0，70 步构建成功（含 gtest 对象与 34 个测试可执行文件；task-111 当时 bitset 16 目标构建 rc=0，11 unit + 5 cxx14，无 integration bitset）

ctest --test-dir /home/wpx/桌面/tmp/cxx14-116-worker4 -R bitset -j1
# → 100% tests passed, 0 tests failed out of 16（task-148 复跑同）
#   Labels：cxx14_module_bitset 16、cxx14_public 16、cxx14_std14 5
```

| 范围 | 结果 |
|---|---|
| unit bitset（`-std=c++98`） | 11 TU / **95 TEST 全 PASS**（construct 8、convert 10、hash 3、io 4、members 19、ops 11、throw_contract 6、const 12、conv_move 5、ref 11、special_members 6） |
| cxx14 bitset（`-std=c++14`） | 5 TU / **19 TEST 全 PASS**（a_review 3、constexpr 5、conversion 3、noexcept 5、special_members 3） |
| ctest（bitset 16 项） | **16/16 PASS**，0 失败 |
| 新增 TU（两编译器） | 5/5 PASS，0 告警 |

注：`ctest -R bitset` 中 11 个 unit + 5 个 cxx14 均运行通过；`-L cxx14_std14 -R bitset` 列出 5 个（a_review/constexpr/conversion/noexcept/special_members）。

### 6.6 负向与门禁

| 门禁/命令 | 结果 |
|---|---|
| `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --module bitset --gate` | 3 项（assign_charptr、implicit_charptr、reference_default_ctor）**PASS**，FAIL 0 |
| `python3 tools/check_contract_refs.py --repo . --module bitset` | 5 项 PASS；56 条 A/B 行、171 标记/13 文件（task-148 复跑一致） |
| `python3 tools/test_purity.py --repo . --module bitset --gate` | 16 项 FAIL 0（R1..R16 全 0 违规；扫描 23 测试源文件，含 C++14 标准模式 5 个；task-148 复跑一致） |
| `python3 tools/check_test_includes.py --repo .` | PASS（1219 条 include / 21 允许头 / 0 detail；task-148 复核值） |
| `python3 tools/check_license_headers.py --repo .` | `total=935 derived=68 self=867 bad=0`（task-148 复核值；其它 worker 新增文件使总数上升） |
| `python3 tools/check_layout.py --repo .` | 合规（775 消费者/160 头；task-148 复核值） |
| `python3 tools/platform_guard.py --repo . --gate` | 10 项 FAIL 0 |
| `python3 tools/api_guard.py --repo . --gate` | PASS（违规 0，查询错误 0） |
| `git diff --check -- include/cxx14/bitset/bitset.hpp docs/test-contract/bitset.md` | rc=0；新文件 `git diff --check --no-index /dev/null ...` rc=0 |

### 6.7 变更与差异

| 文件 | 类型 | 差异 |
|---|---|---|
| `include/cxx14/bitset/bitset.hpp` | P0 修复 | 36 insertions / 34 deletions（32 处 `CXX14_DETAIL_CONSTEXPR` 声明、头注释 2 行、改动行缩进 7→6 空格）；0 行为代码改动；1492 → 1494 行 |
| `tests/cxx14/bitset/bitset_cxx14_constexpr_test.cpp` | 新增 P2 | 355 行，5 TEST / 73 条可执行 `static_assert`（源文件 74 处含 `:327` 注释）/ 1 CONTRACT 标记（untracked，未 `git add`/commit） |
| `docs/test-contract/bitset.md` | 契约同步 | task-111 交付时 34 insertions / 4 deletions（头行计数、行 #56、§7 第 10 条、§10 全节）；task-148 补充说明修订后累计 +37/−7，266 行不变 |
| `docs/验证/1.1.6/bitset.md` | 新增 | 本报告 |

本轮未改共享平台头、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、其它模块文件；无需 lead 处理的共享改动。

## 7. 跨模块、风险与交接

- **跨模块**：0 项新增。bitset 只消费 1.1.6 共享平台宏 `CXX14_DETAIL_CONSTEXPR`（`detail/platform/compiler/constexpr_spec.hpp`，由共享层提供，bitset 未改）、`container::_Hash_impl`/`__hash_base`、`detail::uint64_t`、`detail::bitset::__throw_*` 抛出点；未发现需修改其它模块或平台层的问题。
- **风险/限制**：
  1. GCC 6.4 未在本机运行（仅仓库源码对照），本机对拍使用 g++ 15.2.0 / clang++ 22.1.2 与宿主 libstdc++ 15 的 `std::bitset` 作常量求值 oracle；
  2. C++11 模式不承诺 constexpr 对拍（B #56，1.1.6 口径）；
  3. 32 位 `unsigned long` 平台（Windows LLP64 / Linux `-m32`）的 `_S_init_hi_word` 路径未在本机实机验证（仅 LP64 实跑；该路径沿用 1.1.5 值构造语义，`bitset<65>(all ones)` 在 LP64 下由 `_M_w[0]` 单字覆盖，32 位字路径为既有实现、非本轮改动）；
  4. `_Unchecked_test` 为 SGI 扩展（非标准），其 constexpr 性只按 GCC 6.4 参考对齐并登记；`std::bitset` 对拍不含该扩展；
  5. 负向/门禁为仓库级扫描，结果已记录于 §6.6；未跑全量 `build-1.1.6`（按 brief 用自有构建目录）。
- **交接**：`task-111` 完成后由 worker-4 继续领取队列中下一个 ready 的 1.1.6 任务；bitset 无遗留待办（P2-3 仅登记历史计数漂移，不改 1.1.5 报告）。

## 8. 整改历史

| 步骤 | 内容 | 结果 |
|---|---|---|
| 1 | 只读审计 `bitset.hpp`（1492 行）+ GCC 6.4 参考 + 契约/测试盘点 | 识别 P0：0 处 constexpr；确认 32 个 GCC 6.4 constexpr 站点；0 auto/返回类型问题 |
| 2 | 基线探针（`/tmp/w4_bitset_before/include`） | C++14 红：`bitset<0>` 等非字面类型、无 constexpr 构造 |
| 3 | 头文件修复：32 处 `CXX14_DETAIL_CONSTEXPR` + 注释/缩进 | 修复后探针两编译器编译+运行 rc=0；多模式 6/6 rc=0 |
| 4 | 新增 `bitset_cxx14_constexpr_test.cpp`（5 TEST / 73 条可执行 static_assert，源文件 74 处含 `:327` 注释） | 首轮 4 处期望/类型笔误修正后：clang 全链 5/5 PASS；g++ 严格编译 rc=0 |
| 5 | 自有 CMake 构建 + ctest bitset | 16/16 PASS；首轮 1 处 `cb << 1` 期望值（0x56）修正后全绿 |
| 6 | 负向 + 门禁 + 契约同步 + 本报告 | 负向 3/3 PASS；purity 16/16、contract 5/5、include/license/layout/platform/api 全 PASS；契约 56 行/171 标记 |
| 7 | 任务收尾 | 更新 `task-111` 状态并继续队列循环 |
| 8 | task-148 收尾复核（2026-12-21） | 修正 Ubuntu 版本标签、`/tmp` 证据路径说明、契约旧值/计数说明、构建与 ctest 复跑路径；持久构建复跑 bitset 16/16、chrono 18/18、concurrency 24/24；三模块 purity/contract/negative 与 repo-wide 门禁 PASS；`git diff --check` rc=0 |
