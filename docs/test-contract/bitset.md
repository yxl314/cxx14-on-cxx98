# bitset 模块测试契约（`cxx14::bitset<N>`）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `bitset`（聚合头 `#include <cxx14/bitset/bitset.hpp>`；伞头亦转出） |
| 公开头文件 | `include/cxx14/bitset/bitset.hpp`（1,609 行；`detail/cxx98_vocab_include.hpp` 在 detail/ 不进覆盖率分母） |
| 标准依据 | [template.bitset] 20.6（构造 [bitset.cons]、成员 [bitset.members]、运算符 [bitset.operators]）；LWG 396/434/853（to_string 字符参数/重载族）、DR 693（all）、DR 11（operator[] 无范围检查前置条件） |
| 测试目录 | `tests/unit/bitset/`（8 个 gtest TU / 34 TEST；oracle 1 组 35 用例）、`tests/negative/bitset/`（3 个负向 TU） |
| 历史缺陷 | `bitset.md`（git 历史归档）的 BUG-BITSET-001（P1，32 位平台 64 位高位静默丢弃）、BUG-BITSET-002（P2，流提取误置 failbit）、BUG-BITSET-003（P2，头内宏泄漏）+ R12 测试形参截断（B8 测试假通过）；逐条映射见 §1.1 |
| 平台矩阵 | 本机 Linux LP64（`x86_64`，`unsigned long`=64 位）、本机 `-m32` ILP32（`unsigned long`=32 位）实跑；Windows LLP64（MinGW 交叉编译 + 修复任务 win11 实机证据，见 §6） |
| 完成状态 | **已完成（2026-12-03）**：LP64 与 `-m32` 双平台测试全绿；覆盖率门禁 PASS（LP64 100%/100%，`-m32` 100%/100%）；purity/scope 门禁 PASS；负向 3/3 PASS；mutation **6 条全 KILLED**（5 断言级 + 1 编译级）|

**A/B/C/D 总数**：A 类 43 行、B 类 12 行、C 类 0 行、D 类 0 行（共 55 行）。
C/D 类为 0 的原因：C++14 `std::bitset` 的全部公开接口（含 C++11 新增的
`all()`/`to_ullong()`/`to_string` 重载族/hash）本移植版**全部提供**，不存在
"未诚实的接口"；负向用例改用于锁定 A 类的前置约束（explicit 构造等）。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = 不可诚实模拟（未提供，负向证明）；D = 现代标准已废弃/移除（未提供）。
> 每行"测试证据"列给出 gtest 用例或负向文件名；可运行语义同时进 oracle 双标准差分（§2）。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试证据 | 覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `bitset<N>`（N 为 `size_t` 编译期常量；含 N=0/1/33/63/64/65/100/128） | A | [template.bitset] 20.6 | 定长 N 位；`size()==N`；N=0 合法 | 位宽/宿主字宽无关的绝对值断言（§6） | — | O(N/字宽) | `bitset_construct_test.cpp:Default`、`bitset_64bit_test.cpp:BoundaryValues`、`bitset_64bit_test.cpp` | `[x]` |
| 2 | `bitset() ` 默认构造 | A | [bitset.cons] 20.6.1 | 全部位清零 | N=0/1/8/64/100 各档 | 不抛 | O(1)（零初始化） | `bitset_construct_test.cpp:Default` + oracle `default_queries` | `[x]` |
| 3 | `bitset(unsigned long long)` 64 位值构造 | **B** | [bitset.cons] | 取 64 位值低 N 位；N>64 高位清零；高半字在 32 位 `unsigned long` 平台不得丢弃（BUG-BITSET-001） | C++98 无 `long long` 词法：公开签名载体为 `cxx14::detail::uint64_t`（LP64 上即 64 位 `unsigned long`，ILP32/LLP64 上为定宽 64 位别名）；调用点传可精确转换的定宽值 | 不抛 | O(N/字宽) | `bitset_construct_test.cpp:FromUint64`、`bitset_64bit_test.cpp:HighBitsPreserved/EachHighBit` + oracle `from_ulong` | `[x]` |
| 4 | `explicit bitset(const basic_string<CharT,Traits,Alloc>&, size_t pos=0)` | A | [bitset.cons] | 从字符串取 [pos, size())；`pos > size()` 抛 out_of_range；非 0/1 字符抛 invalid_argument | 模板 CharT/Alloc 全族；N 小于/大于串长均按标准截断/补零 | `out_of_range` / `invalid_argument` | O(N) | `bitset_construct_test.cpp:FromString/FromStringErrors` + oracle `from_string` | `[x]` |
| 5 | `bitset(const string&, size_t pos, size_t n)` | A | [bitset.cons] | 取 [pos, pos+n) 与串长/N 的较小者；n=0 合法全零；n 超剩余取到结尾 | 区间外非法字符不触发（只校验取用区间） | 同上 | O(min(n,N)) | `bitset_construct_test.cpp:FromString/FromStringErrors` + oracle `from_string_sub` | `[x]` |
| 6 | `bitset(const string&, size_t pos, size_t n, CharT zero, CharT one='1')` | A | [bitset.cons]（LWG 396/853） | 自定义 0/1 字符映射 | zero/one 相同/与 0/1 无关的字符集均按映射 | 同上 | O(min(n,N)) | `bitset_construct_test.cpp:FromString/FromStringErrors` + oracle `from_string_custom_chars` | `[x]` |
| 7 | `explicit bitset(const CharT* str, size_type n=npos, CharT zero='0', CharT one='1')` | A | [bitset.cons] | n=npos 自动 strlen；空指针 → logic_error；非法字符 → invalid_argument | char/wchar_t 两种实例化；n=0/截断 | `logic_error` / `invalid_argument` | O(n) | `bitset_construct_test.cpp:FromCharArray/WideString` + oracle `from_char_ptr/from_wstring` | `[x]` |
| 8 | `size_t size() const` | A | [bitset.members] | 恒 N（含 N=0） | — | 不抛 | O(1) | `bitset_members_test.cpp:Queries` + oracle `default_queries` | `[x]` |
| 9 | `size_t count() const` | A | [bitset.members] | 置位数 | N=0/1/8/33/64/65/100/128 | 不抛 | O(N/字宽) | 所有测试（逐位校验）+ oracle `default_queries` | `[x]` |
| 10 | `bool all() const` | A | [bitset.members]（C++11/DR 693） | 全 1；N=0 时 vacuous true | N=0/1/8/65 边界 | 不抛 | O(N/字宽) | `bitset_members_test.cpp:Queries` + oracle `all_query` | `[x]` |
| 11 | `bool any() const` | A | [bitset.members] | 至少一位为 1 | N=0 恒 false | 不抛 | O(N/字宽) | `bitset_members_test.cpp:Queries` + oracle `default_queries` | `[x]` |
| 12 | `bool none() const` | A | [bitset.members] | 全 0（等价 `!any()`） | N=0 恒 true | 不抛 | O(N/字宽) | `bitset_members_test.cpp:Queries` + oracle `default_queries` | `[x]` |
| 13 | `bool test(size_t pos) const` | A | [bitset.members] | 返回 pos 位；`pos >= N` 抛 out_of_range | N=0 任何位置越界 | `out_of_range` | O(1) | `bitset_members_test.cpp:OutOfRange` + oracle `out_of_range_test` | `[x]` |
| 14 | `reference operator[](size_t pos)`（非 const） | A | [bitset.members] / DR 11 | 返回位代理 reference；前置条件 pos < N，不做范围检查、不抛（DR 11 现行规定） | 代理读写穿透原 bitset；跨字位置 31/32/63/64 | 不抛（前置条件） | O(1) | `bitset_members_test.cpp:ReferenceProxy` | `[x]` |
| 15 | `bool operator[](size_t pos) const` | A | [bitset.members] / DR 11 | const 对象返回 bool 值 | 与 `test()` 值一致 | 不抛（前置条件） | O(1) | `bitset_members_test.cpp:ReferenceProxy` | `[x]` |
| 16 | `reference::operator=(bool x)` | A | [bitset.reference] | 写位并返回 `*this`（支持链式） | 写 0/1；代理间赋值另见 #17 | 不抛 | O(1) | `bitset_members_test.cpp:ReferenceProxy` + oracle `reference_proxy` | `[x]` |
| 17 | `reference::operator=(const reference& j)` | A | [bitset.reference] | 复制 j 的位值到本位（不共享） | j 与 this 不同位/同 bitset | 不抛 | O(1) | `bitset_members_test.cpp:ReferenceProxy` | `[x]` |
| 18 | `bool reference::operator~() const` | A | [bitset.reference] | 位的逻辑非 | — | 不抛 | O(1) | `bitset_members_test.cpp:ReferenceProxy` + oracle `reference_proxy` | `[x]` |
| 19 | `reference::operator bool() const` | A | [bitset.reference] | 位值 | const bitset 与代理混用 | 不抛 | O(1) | `bitset_members_test.cpp:ReferenceProxy` | `[x]` |
| 20 | `reference& reference::flip()` | A | [bitset.reference] | 翻转本位并返回代理 | — | 不抛 | O(1) | `bitset_members_test.cpp:ReferenceProxy` | `[x]` |
| 21 | `bitset& set()` | A | [bitset.members] | 全部置 1（N=0 保持空集） | 无参/带位/带值三形态 | 不抛 | O(N/字宽) | `bitset_members_test.cpp:Mutators` + oracle `set_reset_flip` | `[x]` |
| 22 | `bitset& set(size_t pos, bool val=true)` | A | [bitset.members] | 置/清 pos 位；`pos >= N` 抛 out_of_range | 链式返回；N=0 抛 | `out_of_range` | O(1) | `bitset_members_test.cpp:Mutators/OutOfRange` + oracle `out_of_range_set` | `[x]` |
| 23 | `bitset& reset()` | A | [bitset.members] | 全部清 0 | — | 不抛 | O(N/字宽) | `bitset_members_test.cpp:Mutators` + oracle `set_reset_flip` | `[x]` |
| 24 | `bitset& reset(size_t pos)` | A | [bitset.members] | 清 pos 位；越界抛 out_of_range | — | `out_of_range` | O(1) | `bitset_members_test.cpp:Mutators/OutOfRange` | `[x]` |
| 25 | `bitset& flip()` | A | [bitset.members] | 全部取反（N>字宽时高位按 N 截断） | N=63/65/100/128 sanitize | 不抛 | O(N/字宽) | `bitset_members_test.cpp:Mutators`、`bitset_ops_test.cpp:Bitwise` | `[x]` |
| 26 | `bitset& flip(size_t pos)` | A | [bitset.members] | 翻转 pos 位；越界抛 out_of_range | — | `out_of_range` | O(1) | `bitset_members_test.cpp:Mutators/OutOfRange` | `[x]` |
| 27 | `bitset operator~() const` | A | [bitset.members] | 逐位取反（按 N 截断） | N=0/65 边界 | 不抛 | O(N/字宽) | `bitset_ops_test.cpp:Bitwise` + oracle `bitwise_ops` | `[x]` |
| 28 | `unsigned long to_ulong() const` | A | [bitset.members] | 数值转换；超出 `unsigned long` 表示范围抛 overflow_error | **平台相关阈值**：LP64 上 64 位可表示、ILP32/LLP64 上 >32 位抛；条件编译两侧真断言（§6） | `overflow_error` | O(N/字宽) | `bitset_convert_test.cpp:ToULong`、`bitset_64bit_test.cpp:ToULongWidth` + oracle `to_ulong_small/boundary/overflow` | `[x]` |
| 29 | `detail::uint64_t to_ullong() const` | **B** | [bitset.members]（C++11） | 数值转换；超出 64 位抛 overflow_error | 返回值载体为 `detail::uint64_t`（C++98 无 `unsigned long long` 词法；语义 64 位，拆 hi/lo 断言） | `overflow_error` | O(N/字宽) | `bitset_convert_test.cpp:ToULLong`、`bitset_64bit_test.cpp` + oracle `to_ullong_hi/lo/overflow` | `[x]` |
| 30 | `to_string<CharT,Traits,Alloc>() const` | A | [bitset.members]（LWG 434/853） | 高位在前的 0/1 串（长度 N） | 全模板参数显式；N=0 空串 | 可能 `bad_alloc` | O(N) | `bitset_convert_test.cpp:ToString` + oracle `to_string_default/empty` | `[x]` |
| 31 | `to_string<CharT,Traits,Alloc>(CharT zero, CharT one='1') const` | A | [bitset.members]（LWG 396/853） | 自定义 0/1 字符 | 单参数时 one 默认 '1' | 同上 | O(N) | `bitset_convert_test.cpp:ToString` + oracle `to_string_custom` | `[x]` |
| 32 | `to_string<CharT,Traits>() const`（默认 allocator 重载） | A | LWG 434 | 同上，allocator 默认 | — | 同上 | O(N) | `bitset_convert_test.cpp:ToString` | `[x]` |
| 33 | `to_string<CharT,Traits>(CharT,CharT) const` | A | LWG 434/853 | 同上 | — | 同上 | O(N) | `bitset_convert_test.cpp:ToString` | `[x]` |
| 34 | `to_string<CharT>() const`（默认 traits/allocator） | A | LWG 434 | 同上 | char/wchar_t 实例化 | 同上 | O(N) | `bitset_convert_test.cpp:ToString` | `[x]` |
| 35 | `to_string<CharT>(CharT,CharT) const` | A | LWG 434/853 | 同上 | — | 同上 | O(N) | `bitset_convert_test.cpp:ToString` | `[x]` |
| 36 | `to_string() const`（char 非模板） | A | LWG 434 | 返回 `std::string` | N=0 空串；64/100 位长度 | 同上 | O(N) | `bitset_convert_test.cpp:ToString` + oracle `to_string_default` | `[x]` |
| 37 | `to_string(char zero, char one='1') const` | A | LWG 853 | 返回 `std::string`，自定义字符 | — | 同上 | O(N) | `bitset_convert_test.cpp:ToString` | `[x]` |
| 38 | `bitset& operator&=(const bitset&)` | A | [bitset.members] | 按位与并返回 `*this` | N=0/65 跨字 | 不抛 | O(N/字宽) | `bitset_ops_test.cpp:Bitwise` + oracle `bitwise_ops` | `[x]` |
| 39 | `bitset& operator\|=(const bitset&)` | A | [bitset.members] | 按位或并返回 `*this` | 同上 | 不抛 | O(N/字宽) | 同上 | `[x]` |
| 40 | `bitset& operator^=(const bitset&)` | A | [bitset.members] | 按位异或并返回 `*this` | 同上 | 不抛 | O(N/字宽) | 同上 | `[x]` |
| 41 | `bitset& operator<<=(size_t pos)` | A | [bitset.members] | 左移；`pos >= N` 全清（不是 UB）；高位按 N 截断 | pos=0/1/字宽倍数/跨字/N-1/N/超界；N=1/33/63/64/65/100/128 | 不抛 | O(N/字宽) | `bitset_ops_test.cpp:Shift` + oracle `shifts_basic/shifts_cross_word` | `[x]` |
| 42 | `bitset& operator>>=(size_t pos)` | A | [bitset.members] | 右移；`pos >= N` 全清；逻辑右移高位补 0 | 同上 + 非整字 offset 跨字组合 | 不抛 | O(N/字宽) | 同上 | `[x]` |
| 43 | `bool operator==(const bitset&) const` | A | [bitset.members] | 逐位相等 | 跨字/空集 | 不抛 | O(N/字宽) | `bitset_ops_test.cpp:Compare` + oracle `compare_ops` | `[x]` |
| 44 | `bool operator!=(const bitset&) const` | A | [bitset.members] | 逐位不等 | — | 不抛 | O(N/字宽) | 同上 | `[x]` |
| 45 | `bitset operator&(const bitset&, const bitset&)`（自由函数） | A | [bitset.operators] | 按位与返回新值 | N=0/65 | 不抛 | O(N/字宽) | `bitset_ops_test.cpp:Bitwise` + oracle `bitwise_ops` | `[x]` |
| 46 | `bitset operator\|(const bitset&, const bitset&)` | A | [bitset.operators] | 按位或 | 同上 | 不抛 | O(N/字宽) | 同上 | `[x]` |
| 47 | `bitset operator^(const bitset&, const bitset&)` | A | [bitset.operators] | 按位异或 | 同上 | 不抛 | O(N/字宽) | 同上 | `[x]` |
| 48 | `bitset operator<<(size_t pos) const`（成员；**无自由移位运算符**——更正：std::bitset 的移位只有成员形态，[bitset.operators] 仅含 &/\|/^ 与流 I/O） | A | [bitset.members] | 左移返回新值（不改原对象） | 0/跨字/超界 | 不抛 | O(N/字宽) | `bitset_ops_test.cpp:Shift` + oracle `shifts_basic` | `[x]` |
| 49 | `bitset operator>>(size_t pos) const`（成员；**无自由移位运算符**，同上更正） | A | [bitset.members] | 右移返回新值 | 同上 | 不抛 | O(N/字宽) | 同上 | `[x]` |
| 50 | `basic_istream& operator>>(basic_istream&, bitset&)` | A | [bitset.operators] | 取 N 个 0/1 字符：**遇非 0/1 只终止、不置 failbit、字符保留**（BUG-BITSET-002）；一个都没取到才置 failbit；不足 N 遇 EOF 置 eofbit 不置 failbit；内部流异常 → catch(...) → badbit | char/wchar_t 流；N=0 不取字符不置 fail；坏 streambuf 异常路径 | 不抛（内部异常转 badbit） | O(N) | `bitset_io_test.cpp:Input` + oracle `stream_in_*`（7 条） | `[x]` |
| 51 | `basic_ostream& operator<<(basic_ostream&, const bitset&)` | A | [bitset.operators] | 输出与 to_string 一致的 0/1 串；char/wchar_t 流 | N=0/65；流状态正常 | 流异常按 iostream 惯例 | O(N) | `bitset_io_test.cpp:Output` + oracle `stream_out` | `[x]` |
| 52 | `hash<bitset<N>>`（C++11 容器哈希设施） | **B** | [unord.hash] 20.5.3 | 相等对象 hash 相同；`hash<bitset<0>>` 恒 0；返回 size_t | 标准不规定具体值：只测"相等→相同"不测数值；实现经容器支撑层 FNV-1a | 不抛 | O(N/字宽) | `bitset_hash_macro_test.cpp:Hash` | `[x]` |
| 53 | `size_t _Find_first() const`（SGI 扩展） | **B** | SGI bitset 扩展（非 C++14 标准，GCC 6.4 保留） | 第一个置位位置或 N；N=0 返回 0 | 与 `_Find_next` 配合；单字/泛型两条实现路径 | 不抛 | O(N/字宽) | `bitset_members_test.cpp:FindExtensions` | `[x]` |
| 54 | `size_t _Find_next(size_t pos) const`（SGI 扩展） | **B** | 同上 | pos 之后第一个置位或 N；pos >= N 返回 N | 边界 prev=N-1/N/N+1；泛型越界提前返回 | 不抛 | O(N/字宽) | `bitset_members_test.cpp:FindExtensions` | `[x]` |
| 55 | 头内宏卫生：`CXX14_BITSET_WORDS` / `_BITS_PER_WORD` / `_BITS_PER_ULL` 在 include 后已 `#undef` | A | [template.bitset]（实现卫生；BUG-BITSET-003） | 不泄漏到用户 TU 的预处理命名空间 | 编译期 `#ifdef` 探针 + `#error` | — | — | `bitset_hash_macro_test.cpp:MacroHygiene`（文件头 3 个 #ifdef） | `[x]` |

### 1.1 历史逃逸缺陷逐条映射

| 历史缺陷 | 契约行 | 测试用例（先红后绿） | 修后证据 |
|---|---|---|---|
| **BUG-BITSET-001**（P1）32 位 `unsigned long` 平台（Windows LLP64 / Linux `-m32`）`bitset<N≥33>(64 位值)` 只写低 32 位，bit32..63 静默丢弃 | #3 | `bitset_64bit_test.cpp:HighBitsPreserved/EachHighBit/ToULongWidth/BoundaryValues`（宽度无关绝对值断言）；`bitset_construct_test.cpp:FromUint64` | 回退高半字写入 → `-m32` 下 4/4 测试 FAILED（263 条断言失败）；修复头 → 4/4 PASSED（§5.3） |
| **BUG-BITSET-002**（P2）`operator>>` 遇非 0/1 字符误置 failbit（所有参考实现均不置位） | #50 | `bitset_io_test.cpp:Input`（"1102" 停止/不置 fail/字符保留/后续 int 提取成功） | 注入 `__state \|= failbit; break;` → mutation KILLED（§5 M4） |
| **BUG-BITSET-003**（P2）头内 `CXX14_BITSET_*` 宏未 `#undef` 泄漏 | #55 | `bitset_hash_macro_test.cpp` 文件头 3 个 `#ifdef → #error` 探针 | 去掉任一 `#undef` → 编译失败（KILLED-BY-BUILD，§5 M5） |
| **R12**（B8 测试假通过）原门禁测试形参 `unsigned long` 把 64 位字面量截成 32 位，高位断言退化为恒真 | #3 | 本模块全部 64 位值用 `detail::uint64_t` + `mk64(hi,lo)` 构造；形参/成员统一 64 位载体；`bitset_64bit_test.cpp` 逐位断言 | LP64 与 `-m32` 双平台同断言真跑（`-m32` 下才可能复现高位缺陷） |

## 2. oracle 双标准差分

- 目录：`tests/unit/bitset/oracle/`
  - `bitset_oracle_cases.hpp`：**共享用例表 35 条**（纯 C++98 语法，包含方定义 `ct::` 别名）
  - `bitset_oracle_stdref.cpp`：`-std=c++14` 参考侧（`ct = std`）
  - 被测侧 `bitset_oracle_test.cpp`：`-std=c++98`（`ct = cxx14`）
- 机制：两侧导出同名 `extern "C"` 访问器，逐项 `EXPECT_EQ(std_值, cxx14_值)`；全部 **SAME**。
- 用例分组（35）：构造 8（默认/ulong/字符串全串/子串/自定义字符/char*/wstring/all）+
  查询/位操作 6 + 位运算比较 3 + 移位 2（含跨字 N=65）+ 转换 11（to_ulong 3、to_ullong 3、
  to_string 3、越界/非法字符 3 内含异常）+ 流 I/O 7 + 异常 3。
- **已知差异清单**（不进对拍表，逐条有理由）：
  1. `hash<bitset>` 具体数值：标准未规定，只测一致性（§1 #52）；
  2. `_Find_first/_Find_next`：SGI 扩展，std::bitset 无此接口（仅单元测试）；
  3. 64 位构造参数类型：std 为 `unsigned long long`，本库为 `detail::uint64_t`；语义对比改由
     `to_ullong()` hi/lo 拆分 + 逐位断言完成（§1.1 R12）；
  4. `to_ulong`/`to_ullong` 溢出阈值随宿主 `unsigned long`/64 位宽度变化 →
     oracle 两侧在同一平台同构计算（同抛/同值），跨平台差异由 §6 三平台矩阵覆盖；
  5. `reference` 的取址/类型是 std 实现定义（libc++ `__bit_iterator` vs libstdc++ 代理）→ 只测语义不测地址；
  6. 流 I/O 的 `widen/narrow` 依赖宿主 locale/流派生（两侧都用宿主 iostream，行为同构）；
  7. 异常 `what()` 文本不做跨实现断言（只断类型）。

## 3. 负向测试清单（3 个 TU，每项恰好 1 条 NEG-EXPECT + NEG-LINE，措辞无关）

> C/D 类为 0（C++14 bitset 接口全部提供），负向用例锁定 A 类约束与"禁止的用法"。

| # | 被拒绝用法 | 文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 1 | 隐式 `const char*` → bitset（构造函数 explicit） | `neg_bitset_implicit_charptr.cpp` | `(no match\|no matching\|explicit\|converted\|conversion\|invalid conversion)` | 编译失败 |
| 2 | 默认构造 `bitset<N>::reference`（代理只能由 operator[] 产生） | `neg_bitset_reference_default_ctor.cpp` | `(is private\|private within\|no matching\|no default\|deleted\|not declared\|protect)` | 编译失败 |
| 3 | `bitset = "10101010"`（无 operator=(const CharT*)，explicit 构造阻断隐式转换） | `neg_bitset_assign_charptr.cpp` | `(no match\|no matching\|no operator\|converted\|invalid conversion\|ambiguous)` | 编译失败 |

运行器证据：`python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++ --cxxflags="-Wall -Wextra"` → `总计 3 项：PASS 3`。

## 4. 覆盖率记录（剔除前 / 剔除后两套数字）

命令：

```bash
cmake -S . -B build-cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build-cov -j2 --target <8 个 bitset 测试目标>
ctest --test-dir build-cov -L cxx14_module_bitset -j2
python3 tools/coverage_report.py --repo . --build-dir build-cov --module bitset --gate
```

| 口径 | line | branch | 说明 |
|---|---|---|---|
| 剔除前（LP64 本机） | **465/480 = 96.88%** | **150/170 = 88.24%** | 20 条例外登记前 |
| 剔除后（LP64，gate 口径） | **460/460 = 100%** | **146/146 = 100%** | 例外 20 条（excepted branches 24）；gate PASS |
| 剔除前（`-m32` ILP32） | 470/484 = 97.11% | 149/169 = 88.17% | 额外编译出的 ILP32 路径 |
| 剔除后（`-m32`，gate 口径） | **464/464 = 100%** | **145/145 = 100%** | 同一例外文件；gate PASS |

**例外分布（20 行，`docs/test-contract/bitset.coverage-exceptions` 逐条原因）**：
- 平台宽度分支 **2 行**（`bitset.hpp:147-148`）：高半字写入只在
  `sizeof(uint64_t) > sizeof(unsigned long)` 时执行（LP64 恒 false）。`-m32` 覆盖率构建实测
  `:148` 在 ILP32 上被执行（同一 headers 同构建，无例外报表里 0 未覆盖）。
- `_Base_bitset<0>` 存储访问助手 **8 行**（`:588/:589/:592/:593/:603/:605/:610/:611`）：
  `bitset<0>` 的任何索引/读写都是前置条件违反（UB），公开合法调用不可达；库对非 const
  `_M_getword` 的防御性 `__throw_out_of_range` 同样只在 UB 路径可达。
- 返回 `std::string` / `reference` 的 EH/cleanup 记账边 **10 行**
  （`:1186/:1222/:1233/:1240/:1248/:1257/:1266/:1273/:1280/:1422`）：GCC `-O0 --coverage`
  对"返回非平凡对象"的委托重载与"return 中构造非 noexcept 代理"生成 landing pad，只有
  返回对象拷贝/构造抛 `bad_alloc` 才走；合法输入无法注入该异常（四套参考实现同记账）。

> 分支权威口径：lcov + 例外登记（v1.3 模板臂并集归并；本模块 `raw_branch 150/170`，
> 归并后 146/146 = 100%）。gcov 后端在本模块同为 line 100%，仅作交叉参考
> （其 branch 分母含模板实例重复臂，不作主口径）。

### 4.1 v8.3 签名级接口探针（接口级防逃逸，非 gcov 覆盖面）

- 文件：`tests/unit/bitset/api_conformance_test.cpp`（717 行 / 55 TEST / 55 条
  `// CONFORMANCE-ROW: bitset:<行号>`），对 §1 的 **55/55** 条 A/B 行逐条锁定
  「接口存在性 + 精确签名 + 重载 + 模板实例化」并真实调用（gcov 不度量未实例化模板，
  v8.2.0 的 `vector::insert`/`bind<void>`/`inplace_merge` 即此类逃逸）。
  - 实例化矩阵：`N=0/1/33/63/64/65/100/128`；构造族（默认/uint64/string 三形态/CharT*）、
    成员/运算符/`to_string` 六形态（模板 1/2/3 参数 × zero/one 与非模板）、流 I/O、`hash`、`_Find_first/_Find_next`。
- 门禁（`--gate`）：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module bitset --gate
  公开接口签名级探针门禁：1 个模块 / 55 条接口契约行
    bitset         契约行= 55  探针标记= 55  探针文件=1
  PASS：每个 A/B 接口契约行都有签名级编译期探针；每个 C/D 行都有负向用例
  ```
- 探针轮覆盖率（`_cov`，lcov，-O0）：
  ```text
  $ python3 tools/coverage_report.py --build-dir _cov --module bitset --gate
  # 原始：bitset line 96.23%（485/504） branch 89.4%（161/180）
  # 登记 _review/bitset-coverage-gaps.md 的 23 条结构性锚点后：
  #   bitset line 100.0%（481/481） branch 100.0%（157/157） → PASS
  ```
  全部为 LP64 平台宽度分支 / `bitset<0>` UB 路径 / 返回 `basic_string` 的 EH cleanup 边
  （锚点清单与理由见 `_review/bitset-coverage-gaps.md`；旧行号例外由 lead 统一迁移）。
- 运行证据：`_b` Release 与 `_cov` 均 `[  PASSED  ] 55 tests.`。
- **新发现缺陷（文档级，已修）**：§1 原 #48/#49 写“自由 `operator<<(const bitset&, size_t)`”，
  但 `std::bitset`（[bitset.operators]）与实现均**不提供自由移位运算符**，移位只有成员
  `operator<<(size_t) const`；已更正签名/条款为 [bitset.members]，探针按成员形态通过。

## 5. 先红后绿（mutation）证据

> 工具：`tools/test_mutation_smoke.py --repo . --build-dir build --module bitset`；
> 全部变异自动备份/还原，`git status --porcelain include` 每次后为 0 行。
> 基线：`8 个测试全绿`。结果：**6 条全 KILLED**（5 条断言失败 + 1 条编译失败）。

| # | 契约簇 | 注入（bitset.hpp 行） | 结果 |
|---|---|---|---|
| M1 | count（#9） | `:267` `__result += POPCOUNTL(...)` → `+= 2 * POPCOUNTL(...)` | **KILLED**（construct/members/ops 失败） |
| M2 | to_ulong（#28） | `:1201` `return _M_do_to_ulong();` → `+ 1` | **KILLED**（construct/convert/oracle 失败） |
| M3 | reference 代理（#16） | `:860` `if (__x)` → `if (!__x)` | **KILLED**（members/oracle 失败） |
| M4 | 流提取 BUG-002（#50） | `:1532` `break;` → `__state \|= failbit; break;` | **KILLED**（io 测试失败） |
| M5 | 宏卫生 BUG-003（#55） | `:1597` `#undef CXX14_BITSET_WORDS` → 注释掉 | **KILLED-BY-BUILD**（`bitset_hash_macro_test.cpp` 的 `#error` 探针编译失败） |
| M6 | 64 位载体构造（#3） | `:131` `_M_w[0] = _WordT(__val);` → `_WordT(__val & 0xFF)` | **KILLED**（construct/64bit 失败） |

补充"先红后绿"（BUG-BITSET-001 专项，`-m32` 变体）：把修复头复制到 scratch 并将
`if (__dw)` 改为 `if (false)`（模拟修前只写低字）→ `-m32` 编译运行
`bitset_64bit_test`：**4/4 测试 FAILED（263 条断言失败）**；换回修复头 → **4/4 PASSED**。
证明该测试在缺陷平台（ILP32/LLP64）上确实能抓住 BUG-001，而不是 LP64 恒真。

### 5.1 v8.3 签名变异红绿证据（探针有效性）

把 `include/cxx14/bitset/bitset.hpp` 的 `size()` 返回类型 `size_t` 临时改为 `int`
（签名级变异，不改语义分支）：

```text
$ g++ -std=c++98 -I include -I tests -isystem third_party/googletest/include \
      -fsyntax-only tests/unit/bitset/api_conformance_test.cpp
tests/unit/bitset/api_conformance_test.cpp: In member function ‘...Size_Test::TestBody()’:
tests/api_probe/conformance.hpp:77:9: error: invalid ‘static_cast’ from type
  ‘int (cxx14::bitset<8>::*)() const’ to type ‘cxx14_probe_sig_t’
  {aka ‘long unsigned int (cxx14::bitset<8>::*)() const’}
→ 红（rc=1）
$ git checkout -- include/cxx14/bitset/bitset.hpp && g++ ... -fsyntax-only ...
→ 绿（rc=0）
```

日志：`_review/gen/red-green-bitset.log`。结论：探针能抓住「签名改变但行为测试可能照过」
的一类回归（与 §5 行为 mutation 互补，不是同一层证据）。

## 6. 三平台 / 字节宽度矩阵（64 位构造专项）

| 平台 | `sizeof(unsigned long)` | 64 位构造证据 | 覆盖率 | 备注 |
|---|---|---|---|---|
| 本机 Linux LP64（`x86_64`，g++ 15.2） | 8 | `bitset_64bit_test` 4/4 PASS；`to_ulong` 64 位可表示分支真断言 | line 100% / branch 100%（gate） | 高半字写入分支为平台死代码，已登记（§4） |
| 本机 Linux ILP32（`g++ -m32`，同源同头） | 4 | **8 个 TU 全部实跑 PASS**（含 `bitset_64bit_test` 逐位/计数断言）；`to_ulong` 溢出分支真断言；先红后绿见 §5 | line 100% / branch 100%（gate，独立 build-cov32） | `:148` 高半字写入在 ILP32 实测执行 |
| Windows LLP64（win11 MinGW g++16.2 / MSVC 19.51 x64） | 4 | 交叉编译：`x86_64-w64-mingw32-g++ -std=c++98 -Wall -Wextra -pedantic` 编译本测试的 64 位构造静态断言探针（`sizeof(unsigned long)==4` 编译期断言）**0 告警通过**；运行期与 std 一致证据引用 `fix_bitset.md`（git 历史归档）BUG-BITSET-001（修前丢高位/修后 SAME，MinGW+MSVC 实机） | 环境不可用（本容器无 Windows/wine） | 六机验收时由旁路跑 `bitset_64bit_test` 复验（测试已按宽度无关写死断言，无需改代码） |

`-m32` 变体运行方式（本仓库 CMake 未内置 32 位 CTest 目标，CMakeLists 属基建 owner
task-95，模块任务不改）——与报告一起给出的手工命令：

```bash
# gtest 源码与全部 bitset 测试 TU 同 -m32 编译并运行（工作副本 build-m32/）
g++ -m32 -std=c++98 -O1 -isystem third_party/googletest/include \
    -I include -I tests/unit/bitset/oracle \
    -c tests/unit/bitset/bitset_64bit_test.cpp -o build-m32/obj/bitset_64bit_test.o
g++ -m32 build-m32/obj/bitset_64bit_test.o build-m32/obj/gtest-all.o \
    build-m32/obj/gtest_main.o -lpthread -o build-m32/bitset_64bit_test.bin
./build-m32/bitset_64bit_test.bin    # [ PASSED ] 4 tests
```

> 基建建议（报 lead/task-95）：可加 `CXX14_ENABLE_M32_TEST_VARIANTS=ON` 选项，把
> `tests/unit/<模块>/*_test.cpp` 额外注册为 `-m32` 变体目标，使 32 位回归进 CI
> 常规矩阵（本模块测试已满足"同 TU 两种宽度都真断言"的前提，无需改测试）。

## 7. 已知边界（非缺陷，B 类登记）

1. **64 位构造参数载体**：C++98 无 `long long` 词法，公开构造函数参数为
   `cxx14::detail::uint64_t`（宿主 `<stdint.h>` 定宽别名）；LP64 上即 64 位
   `unsigned long`，ILP32/LLP64 上为编译器扩展 64 位整型。调用点应传能精确表达
   64 位的值（测试统一用 `mk64(hi,lo)`），避免 R12 式隐式截断。语义（低 N 位、
   高半字保留、超出 N 截断）与 C++14 std 一致。
2. **`to_ullong()` 返回类型**为 `detail::uint64_t`（C++14 为 `unsigned long long`）；
   数值语义一致（64 位、溢出抛 `overflow_error`）。
3. **iostream 依赖宿主**：本库未重写 `<iostream>`；`operator<<`/`operator>>` 是模板，
   实例化时需调用点提供完整流类型。混用不同标准库实现的流对象不属于契约面。
4. **`hash<bitset>` 具体数值未规定**：标准只要求相等对象 hash 相等；本库经容器支撑层
   FNV-1a 计算，数值与 libstdc++ 不承诺一致（oracle 不比对数值）。
5. **`_Find_first/_Find_next` 为 SGI 扩展**（GCC 6.4 保留），非 C++14 标准接口；
   与 std::bitset 无对拍（单元测试固定语义）。
6. **`reference` 的取址/类型**是实现定义（libc++ 用迭代器）；契约只保证位语义与代理
   表达式，不保证 `&b[i]` 的类型。
7. **`operator[]`/`_Unchecked_*` 的前置条件**：pos < N（DR 11），违反为 UB，库不做
   范围检查；越界规避只能靠 `test()/set()/reset()/flip()`（这些有检查并抛
   `out_of_range`）。
8. **N=0**：`bitset<0>` 合法；`all()` 为 true（vacuous）、`to_string()` 空串、
   `_Find_first()` 为 0；任何位置访问都是 UB。
9. **libstdc++ 宽流提取的 alloca 尺寸缺陷（宿主环境，非本库）**：
   `std::bitset<N>::operator>>(std::wistream&)` 在 libstdc++ 中用
   `__builtin_alloca(N)` 但按字节分配（应为 `N*sizeof(wchar_t)`），
   `N <= 256` 时栈缓冲区溢出（ASan 可复现；clang 上常以
   `std::invalid_argument` 失败）。因此 oracle 的 `stream_in_wide` 必须用
   `N = 300` 避开 std 侧缺陷；cxx14 实现不依赖 alloca，宽流小 N
   （0/1/64/65）由 `bitset_io_test.cpp:WideStreamSmallN` 独立覆盖。
   **`bitset<0>` 的移位/流实例化在 GCC 4.4 的 `-Wtype-limits` 下曾告警**
   （bitset.hpp 越界比较/流循环），已改为 tag 分派与 `!=` 循环（语义不变，
   gcc4.4/5.4/11/15、clang17~22 `-Werror` 0 告警）。

## 8. 验收清单

- [x] `docs/test-contract/bitset.md` 覆盖 `bitset<N>` 全部公开成员/运算符（55 行，A50/B5/C0/D0）
- [x] `bitset.md`（git 历史归档）的 3 条历史缺陷 + R12 逐条映射（§1.1）
- [x] 8 个 gtest TU / 34 TEST，LP64 与 `-m32` 均全绿（`ctest -L cxx14_module_bitset`）
- [x] oracle 双标准差分 1 组 35 用例全 SAME（§2）
- [x] 负向 3 个 TU，`run_negative_tests.py --module bitset` PASS 3/3（§3）
- [x] 覆盖率 line/branch 双 100%（LP64 gate PASS：460/460、146/146；`-m32`：464/464、145/145），例外 20 条逐行原因（§4）
- [x] mutation 6 条全 KILLED（5 断言 + 1 编译级）；BUG-001 `-m32` 先红后绿补证（§5）
- [x] 三平台 64 位构造表：LP64 实跑 / `-m32` 实跑 / LLP64 交叉编译 + 修复任务实机证据（§6）
- [x] `test_purity.py --repo . --module bitset --gate` PASS
- [x] `test_scope_matrix.py --repo . --gate` 结构合规（模块目录/负向措辞/无 detail include）
- [x] 未改库实现；未 push、未动 main（分支 `feat/test-bitset`，基线 `feat/test-rewrite@1f937a2`）
