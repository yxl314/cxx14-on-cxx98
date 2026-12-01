# bitset + typeindex 模块 C++14 对齐报告（GCC 6.4 C++14 分支 → C++98）

## 0. 结论摘要

| 项 | 结果 |
| --- | --- |
| 公开模块 | `src/include/cxx14/bitset/bitset.hpp`（新，1579 行）<br>`src/include/cxx14/typeindex/typeindex.hpp`（新，约 110 行） |
| 内部小件 | `src/include/cxx14/detail/bitset/stdint.hpp`（定宽整型别名，内部 detail，不新增公开头） |
| 自测 | `src/tests/bitset_typeindex_test.cpp`（约 440 行；bitset 构造族/位运算/代理/边界 N=0/1/63/64/65/100/130/串/流/hash + type_index 全接口/容器键） |
| 负向 | 5 条（`neg_bitset_*` 4 条 + `neg_typeindex_*` 1 条） |
| C++14 差分 | `src/tests/diff/bitset_typeindex_cxx14_diff.cpp`（g++-9 `-std=c++14`，N=0/1/8/63/64/65/100/130 全操作 + 流/hash/type_index，0 差异） |
| 保真度（`port_audit_container.py`） | bitset：有效行 612，严格同源 **478（78.1%）**，松命中 585（95.6%）；typeindex：有效行 30，严格 **22（73.3%）**，松 25（83.3%） |
| el6 g++ 4.4.7 | 全量自测 56/56、警告 0、门禁全过、负向（当时快照）94/94、valgrind 干净 |
| el6 g++ 9.1.1 | 全量自测 56/56、警告 0、门禁全过、负向（当时快照）94/94、C++14 差分 PASS |

> 口径同 `docs/STL与并发_缺口盘点.md` §0：按 `__cplusplus == 201402L` 取 GCC 6.4
> 的 C++14 分支逐段拷贝，只做 C++98 词汇替换；不保留 `T&&`/`std::move` 等。

## 1. 源清单

路径前缀 `src/third_party/gcc-6.4/include/c++/6/`。

| GCC 源 | 行数 | 取用分支 | 本库落地 |
| --- | --- | --- | --- |
| `bitset` | 1594 | C++14（`#if __cplusplus >= 201103L` 分支；`_GLIBCXX_BITSET_*` 宏、`_Base_bitset` 三特化、`bitset<N>`、`reference` 代理、位运算/移位/串/流、`hash<bitset>`） | `bitset/bitset.hpp` |
| `typeindex` | 112 | C++11 起唯一分支 | `typeindex/typeindex.hpp` |

`bitset` 的 GCC 源为 `namespace std`（C++14 分支无独立细头），本库落在 `namespace cxx14`；
`_GLIBCXX_STD_C::bitset` 即 std 容器命名空间下的 bitset，映射为 `cxx14::bitset`。

## 2. 「GCC 源 → 保留 / 改写 / 跳过」矩阵

### 2.1 bitset

| 设施（GCC C++14） | 保留（逐行同源） | 改写（C++98 词汇替换） | 跳过（原因） |
| --- | --- | --- | --- |
| `_GLIBCXX_BITSET_BITS_PER_WORD/WORDS/BITS_PER_ULL` 宏 | 宏名与展开语义 | `__CHAR_BIT__/__SIZEOF_LONG__/__SIZEOF_LONG_LONG__` → `CHAR_BIT * sizeof(unsigned long)` / `CHAR_BIT * sizeof(detail::uint64_t)`（C++98 常量表达式，可作数组界/模板实参） | — |
| `_Base_bitset<_Nw>` 主特化 | 全部 `_S_*` 静态函数、`_M_getword/_M_hiword/_M_do_*`、位运算/移位/串/ulong/ullong 转换 | 构造函数：C++14 的 `constexpr + _M_w{...}` 花括号初始化 → 普通构造函数 + 赋值；`unsigned long long` → `detail::uint64_t`；`__CHAR_BIT__` → `CHAR_BIT` | — |
| `_Base_bitset<1>` / `_Base_bitset<0>` 特化 | 全部成员 | 同主特化（<0> 的 `_M_getword(size_t)` const 形参去名消 `-Wunused-parameter`） | — |
| `_Sanitize<_Nb>` / `_Sanitize_val<_Nb>` / `_S_do_sanitize_val` | 全部 | `constexpr`/`unsigned long long` 去除/改别名 | — |
| `bitset<_Nb>` 构造族（默认、unsigned long、detail::uint64_t、`basic_string`（pos/n/zero/one）、C 字符数组） | 全部构造函数签名/文档注释/委托关系 | `constexpr/noexcept` 去除；`unsigned long long` → `detail::uint64_t`；C++14 `bitset(_CharT*)` 分支保留（`_CharT` 模板） | — |
| `bitset<>::reference` 代理 | 全部（构造/析构/`operator=`/`~`/`bool`/`flip`） | `noexcept` 去除 | — |
| 位运算/移位/复合赋值/比较（==/!=） | 全部 | `noexcept` 去除 | — |
| `set/reset/flip/test/count/size/any/none/all` | 全部 | `_M_check` 的越界检查改为 tag 分派 `detail::bitset::__check_position<_Nb>`（bitset<0> 下 `__position >= _Nb` 恒真会触发 `-Wtype-limits`，GCC 头是 system header 不告警；语义不变） | — |
| `to_ulong` / `to_ullong` | 全部（含溢出抛 `overflow_error`） | `unsigned long long` → `detail::uint64_t` | — |
| `to_string` | 全部模板/重载（默认 char、自定义 zero/one） | `noexcept`、`::std::basic_string`/`::std::char_traits`/`::std::allocator` 限定 | — |
| `operator>>` / `operator<<`（iostream） | 函数签名/语义 | GCC 原版用 `__catch`/`__cxxabiv1::__forced_unwind`/`__ios_base`/`_M_setstate` 等 libstdc++ 内部设施 → 用公共流接口重写函数体（sentry/rdbuf/sgetc/sbumpc/setstate；值语义与 fail/eof 语义按 C++14 [bitset.operators]）；`ctype/use_facet` 限定为 `::std::` | `__cxxabiv1::__forced_unwind` 异常转发路径（ABI 内部，C++98 不可移植） |
| `__throw_*`（`bits/functexcept.h`） | — | 在 `detail::bitset` 提供 `__throw_out_of_range/__throw_invalid_argument/__throw_overflow_error/__throw_logic_error/__throw_length_error`（掷宿主 std 异常）与 `__throw_out_of_range_fmt`（vsnprintf 组消息） | — |
| `hash<bitset>`（C++11 分支，DR 1182） | 特化结构/语义 | `__hash_base` → `detail::container::__hash_base`；`std::_Hash_impl::hash` → `detail::container::_Hash_impl::hash`（FNV-1a 等价；跨实现数值不承诺一致）；`_M_getdata()` 为 C++14 分支保留的访问器 | — |
| `bitset<0>` | 全部（构造/计数/串/异常路径） | 同全局 | — |

### 2.2 typeindex

| 设施 | 保留 | 改写 | 跳过 |
| --- | --- | --- | --- |
| `type_index` 构造 + `==/!=/</<=/>/>=` | 全部（结构/命名/顺序） | `type_info`→`::std::type_info`；`size_t`→`::std::size_t`；`noexcept` 去除 | — |
| `hash_code()` | 语义 | 宿主 C++98 `<typeinfo>` 没有 `hash_code()`（C++11 新增）→ C++98 分支用 `name()` 的字节哈希（`detail::container::_Hash_impl::hash`）：同 type 必同值、跨 type 允许碰撞（与 std::hash 语义一致）；`__cplusplus >= 201103L` 时直接用宿主 `hash_code()` | — |
| `name()` | 全部 | 限定 `::std::` | — |
| `hash<type_index>` | 全部 | `std::size_t` 限定；与本库 `functional_hash` 主模板协调（显式特化置于主模板定义之后；`template<typename _Tp> struct hash;` 前向声明保留） | — |

### 2.3 保真度数据

```
模块        有效行   严格命中   严格率   松命中   松命中率
bitset        612      478     78.1%    585     95.6%
typeindex      30       22     73.3%     25     83.3%
总览：26 个模块，有效代码行 12072；严格同源 8157（67.6%），松命中 10397（86.1%）
```

bitset 严格率 78.1%，落在容器模块 70~76% 口径之上（大量只读/位运算/移位/串/流函数
逐行保留）。typeindex 有效行仅 30（大量注释与短函数），严格率 73.3%。

## 3. 接口矩阵

| C++14 设施 | 本库形态（`cxx14::`） | 状态 |
| --- | --- | --- |
| `bitset<N>` 默认/`unsigned long`/64 位/字符串（pos/n/zero/one）/字符数组构造 | 同名同签名（64 位参数类型为 `detail::uint64_t` 别名） | 保留 |
| `reference` 代理（`operator bool`/`=`/`~`/`flip`） | 同名 | 保留 |
| `operator&/|/^/~/<</>>/&=/|=/^=/<<=/>>=` | 同名（移位量 `size_t`） | 保留 |
| `operator==/!=` | 同名（std::bitset 仅这两个比较，关系比较 C++14 亦无） | 保留 |
| `set/reset/flip/test/count/size/any/none/all` | 同名；越界抛 `std::out_of_range` | 保留 |
| `to_ulong/to_ullong/to_string` | 同名；`to_ullong` 返回 `detail::uint64_t`（见 §5） | 保留 |
| `operator>>/operator<<`（iostream） | 同名；宿主 C++98 iostream | 保留 |
| `hash<bitset<N>>` | `cxx14::hash` 偏特化 | 保留 |
| `type_index`（构造/比较/hash_code/name） | 同名；`hash_code` C++98 用 name 字节哈希 | 保留（seam 见 §6） |
| `hash<type_index>` | `cxx14::hash` 显式特化 | 保留 |

## 4. C++11/14 → C++98 词汇替换清单

1. `constexpr` / `noexcept` / `= default` / `_GLIBCXX_NOEXCEPT` / `_GLIBCXX_CONSTEXPR` 全部去除。
2. C++14 分支的 `unsigned long long`（bitset 64 位构造、`to_ullong`、`_S_do_sanitize_val`）
   → `detail::uint64_t`（宿主 `<stdint.h>` 定宽别名）。原因：C++98 `-pedantic` 下
   `long long` 触发 `-Wlong-long`，而 0 警告是门禁；别名语义为“64 位无符号整型”，
   与 `unsigned long long` 在本库目标平台上同宽（文档化差异：类型别名不同）。
3. `_M_w{...}` 花括号初始化（C++11 统一初始化）→ 构造函数体赋值。
4. `std::` 名字 → 宿主 `::std::`（basic_string/char_traits/allocator/streams/异常）或
   本库 `cxx14::`（hash 基础设施、swap 等按源语义）。
5. GCC 内部设施：`__N` 字符串包装、`__throw_*`（functexcept）、`std::_Hash_impl::hash`、
   `__cxxabiv1::__forced_unwind`/`__catch`/`__ios_base`/`_M_setstate` —— 用等价公共
   设施或本库 `detail::` 助手替换（见 §2）。
6. `_GLIBCXX_BITSET_*` 宏改为 `CHAR_BIT`/`sizeof` 常量表达式，宏名与展开语义保留。
7. `_GLIBCXX_RESOLVE_LIB_DEFECTS`/`@file` 等注释保留；`_GLIBCXX_STD_C::`、`std::` 命名
   空间前缀按上表映射。

## 5. 定宽整型别名的位置与理由

`src/include/cxx14/detail/bitset/stdint.hpp`（内部 detail，不是公开模块头）：
`int8_t/int16_t/int32_t/int64_t/uint8_t/uint16_t/uint32_t/uint64_t/intptr_t/uintptr_t`
（均由宿主 `<stdint.h>` 的 `::*` 类型 typedef 而来）。只被 bitset 的 64 位语义使用；
不新增公开 `<cstdint>` 模块，也不把别名暴露到 `cxx14::` 顶层。typeindex 不需要定宽整型。

## 6. typeindex 的 C++98 seam

`std::type_index::hash_code()` 在 C++11 起才存在；C++98 宿主 `<typeinfo>` 没有
`hash_code()`。本库：

* 编译为 C++98 时：`hash_code()` 返回 `name()` 字符串的 FNV-1a 字节哈希——
  同一 `type_info` 必得同值（type name 进程内稳定），不同类型允许碰撞（std 也允许）；
* 编译为 C++11/14（差分测试用 `-std=c++14`）时：直接返回宿主 `type_info::hash_code()`，
  与 `std::type_index::hash_code()` 数值/语义一致（差分测试断言同类型一致、跨类型不同
  关系一致）。
* `hash<type_index>` 特化即 `return __ti.hash_code();`（GCC 源同）。

## 7. iostream 依赖处置

`bitset` 的 `to_string` 只依赖宿主 `<string>`（C++98 标准头）；`operator<<`/`operator>>`
依赖宿主 `<istream>/<ostream>`（C++98 标准头）。本库未移植 iostream，**直接使用宿主
C++98 iostream**，与 iterator 模块的流迭代器决策一致（见 `docs/iterator_对齐.md` §7）：
GCC 6.4 C++14 的 bitset 流运算符语义按标准实现；GCC 内部 `__cxxabiv1` 异常转发路径
不移植（文档化）。

## 8. 负向测试

| 用例 | 期望拒绝原因 |
| --- | --- |
| `neg_bitset_const_reference_write.cpp` | `const bitset` 的 `operator[]` 返回 bool，赋值 lvalue required |
| `neg_bitset_set_wrong_arg.cpp` | `set(1,true,false)` 无三参形态 |
| `neg_bitset_shift_nonintegral.cpp` | `<<=` 移位量不能是 `const char*` |
| `neg_bitset_test_no_arg.cpp` | `test()` 缺位置参数 |
| `neg_typeindex_ctor_int.cpp` | `type_index(42)` 无匹配构造 |

两编译器各 **94/94 PASS**（89 条既有/iterator 后 + 5 条本任务新增）。
注意：`bitset <<= 1.5` 这类浮点参数在 C++98 会隐式转换为 `size_t` 而编译通过（与
std::bitset 一致），不作为负向用例。

## 9. el6 验证数据

环境同前：CentOS 6.10，g++ 4.4.7 / g++ 9.1.1，python3.11 `src/tools/el6_ci.py`，
C++98 口径 `-std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include`。

| 项 | g++ 4.4.7 | g++ 9.1.1 |
| --- | --- | --- |
| 全量自测 | **56/56 PASS**（54 既有 + iterator + bitset_typeindex） | **56/56 PASS** |
| 警告 | **0 行** | **0 行** |
| 门禁（负向/布局/审计） | 全部通过 | 全部通过 |
| `bitset_typeindex_test` | PASS | PASS（另 `-Werror` 复编 0 警告） |
| 负向 | 94/94 PASS | 94/94 PASS |
| valgrind（新测试，`--leak-check=full -q`） | 0 error / 0 leak | — |
| C++14 差分（g++-9 `-std=c++14 -Werror`） | — | **PASS（fails=0）** |

命令（el6）：

```sh
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
python3.11 src/tools/run_negative_tests.py --repo src --cxx g++            # 94/94
python3.11 src/tools/run_negative_tests.py --repo src --cxx /usr/local/bin/g++-9
g++ -std=c++98 -O1 -g -pthread -I src/include \
    src/tests/bitset_typeindex_test.cpp src/src/libs.cpp -o /tmp/bst_vg && \
    valgrind --error-exitcode=9 --leak-check=full -q /tmp/bst_vg
/usr/local/bin/g++-9 -std=c++14 -O2 -Wall -Wextra -pedantic -Werror \
    -I src/include src/tests/diff/bitset_typeindex_cxx14_diff.cpp -o /tmp/bs_diff && /tmp/bs_diff
```

## 10. 已知差异与未实现清单（全部文档化）

1. `unsigned long long` → `detail::uint64_t` 类型别名（宽度一致，类型不同源）。
2. `to_ullong()` 返回 `detail::uint64_t`（C++14 为 `unsigned long long`）；数值语义一致。
3. `hash<bitset>`/`typeindex::hash_code` 的 C++98 数值与 `std::_Hash_impl`（Murmur2）
   或宿主 `type_info::hash_code` 不同（本库 FNV-1a）；只承诺同值稳定、跨类型大概率不同。
4. `operator>>` 的 `__cxxabiv1::__forced_unwind` 异常转发未移植（ABI 内部）。
5. 宿主 g++ 4.4 的 `std::bitset` 输入运算符对非法字符不置 failbit（非 C++14 标准行为），
   本库按 GCC 6.4 源码置 failbit；差分测试不比较该位（测试注释说明）。
6. `bitset<0>` 的 `to_string()` 为空、任何位置访问抛 `out_of_range`（同 GCC 源）。
7. `to_string` 的模板参数未做“必须为字符类型”的 SFINAE 约束（与 GCC 6.4 相同，实例化
   才报错；不作为负向用例依据）。

## 11. 集成指引（交给 lead / W1 汇总）

本任务不改伞头与目录守卫，提交后需 lead 集成：

1. `src/include/cxx14/cxx14.hpp` 增加：
   ```cpp
   #include <cxx14/bitset/bitset.hpp>
   #include <cxx14/typeindex/typeindex.hpp>
   ```
   建议放在 iterator 之后、atomic/container 之前；自测时按此临时验证。
2. `src/tools/check_layout.py` 的 `MODULES` 增加 `"bitset"`、`"typeindex"`（自测时临时加，
   L1~L7 全过）。
3. `src/tools/port_audit_container.py` 的 bitset/typeindex 条目**已在本任务提交内更新**。
4. `detail/bitset/stdint.hpp` 为内部 detail 头（L5 detail 实现头计数 +1，不新增公开模块）。

## 12. 交付物清单

| 文件 | 说明 |
| --- | --- |
| `src/include/cxx14/bitset/bitset.hpp` | bitset 公开模块（1579 行） |
| `src/include/cxx14/typeindex/typeindex.hpp` | typeindex 公开模块 |
| `src/include/cxx14/detail/bitset/stdint.hpp` | 定宽整型别名（内部 detail） |
| `src/tests/bitset_typeindex_test.cpp` | 自测（bitset + typeindex） |
| `src/tests/diff/bitset_typeindex_cxx14_diff.cpp` | C++14 std 差分（手动，不进 C++98 门禁） |
| `src/tests/negative/neg_bitset_*.cpp`、`neg_typeindex_*.cpp` | 5 条负向 |
| `src/tools/port_audit_container.py` | MODULES 增加 bitset/typeindex 条目 |
| `docs/bitset_typeindex_对齐.md` | 本文件 |

提交规范：仅 `feat/stl-iterator`（W1 分支）提交，task-46 单独一个提交；不 push、
不碰 main、不合并。
