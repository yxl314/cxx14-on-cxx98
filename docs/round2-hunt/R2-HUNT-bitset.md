# R2-HUNT-bitset — bitset 模块 blind hunt（Round-2）

- 任务：`task-6`（hunter-bitset），范围 `src/include/cxx14/bitset/**`、`src/tests/unit/bitset/**`
- 时间：2026-12-07 10:26 起，90 分钟硬截止内完成
- 口径：`docs/round2-hunting-spec.md`（只记 B1/B2/B3 运行期缺陷；语言限制 / 纯编译期差异不记；
  契约 `docs/test-contract/bitset.md` 已声明的边界不算，除非实现与声明不符）
- 纪律：盲猎——**未读** `第五轮bug审查.md`、`reports/` 下任何历史结论；未修改产品源码与既有测试；
  全部探针与实验代码在本目录 / 目标机 scratch

## 结论（一句话）

**未发现 B1/B2/B3 缺陷：B1 = 0，B2 = 0，B3 = 0。**
对 `cxx14::bitset<N>` 做了约 2.2 万行输出的逐字节 std 差分（4 个环境 × 2 个位宽 × 多优化档），
除 1 个「契约已声明、且 std 侧与标准文本不符」的边界观察外，**diff 全 0**；
ASan/UBSan/LSan、`-D_GLIBCXX_DEBUG`、`-O2/-O3`、`-m32`、gcc 4.4.7 / gcc 5.4 全部无告警、无运行期错误。

## 1. 缺陷清单

（空）

| 类别 | 数量 |
|---|---|
| B1 背离 std | **0** |
| B2 接口缺失 | **0** |
| B3 行为有误 | **0** |

`std::bitset` 的 C++14 公开接口（构造/成员/运算符/`to_string` 重载族/流 I/O/`hash`）
经编译探针覆盖，均可用于 `cxx14::bitset`，无缺失（B2 = 0 的独立验证见 §4）。

## 2. 观察项（**不计缺陷**，供 lead 裁决/归档）

### R2-BITSET-OBS-1（P3 边界，不计 B1）：非 putback 的 stream buffer 上 `operator>>` 与 std 实现不同

- 现象：抽取值相同，但**流状态/字符是否被消耗**与 std::bitset（libstdc++ 5.4/15 均如此）不同：
  本库遇非 `0`/`1` 字符只终止、不消耗、不置 failbit；std 实现用 `sbumpc()+sputbackc()`，
  putback 失败时置 failbit **并丢失该字符**。
- 最小复现（与头文件无关的自定义 streambuf，无 putback 支持）：

```cpp
#include <cxx14/bitset/bitset.hpp>
#include <istream>
#include <cstdio>
class NoPutbackBuf : public std::streambuf {
public:
  NoPutbackBuf(const char* s) : _s(s), _pos(0) {}
protected:
  int_type underflow()  { return _s[_pos] ? traits_type::to_int_type(_s[_pos])
                                          : traits_type::eof(); }
  int_type uflow()      { return _s[_pos] ? traits_type::to_int_type(_s[_pos++])
                                          : traits_type::eof(); }
private:
  const char* _s; int _pos;
};
int main() {
  NoPutbackBuf buf("1102");
  std::istream is(&buf);
  cxx14::bitset<8> b; is >> b;                 // std 对照改 std::bitset<8>, -std=c++14
  std::printf("str=[%s] st=%d peek=%d\n", b.to_string().c_str(),
              (int)is.rdstate(), (int)is.rdbuf()->sgetc());
}
```

- 复现命令（本机，gcc 15.2）：
  `g++ -std=c++98 -I <repo>/src/include x.cpp -o x && ./x`
  对照：`g++ -std=c++14 -DUSE_STD x.cpp -o xs`（std 侧同一 buf）
- 实际输出（本库）：`str=[00000110] st=0 peek=50`   （`peek=50` 即字符 `'2'` 未被消耗，未置 failbit）
- std 输出：        `str=[00000110] st=4 peek=-1`      （failbit，且 `'2'` 已被消耗丢失）
- 分类：不判 B1。理由：
  1) C++14 [bitset.operators] 原文「the input character is **not extracted**」「no characters are
     stored 才 setstate(failbit)」——本库行为符合标准文本；std 侧在 putback 失败路径上偏离标准文本；
  2) 契约 #50 明确声明「遇非 0/1 只终止、不置 failbit、字符保留（BUG-BITSET-002）」，实现与声明一致；
  3) 正常 `stringstream`/`filebuf`（putback 可用）场景下两侧完全一致（已差分，见 §3）；
  4) 本库源码注释（`bitset.hpp:1498-1502`）已声明该 C++98 改写，行为即声明行为。
- 契约是否已声明：**已声明**（`docs/test-contract/bitset.md` #50，第 76 行，「遇非 0/1 只终止、不置 failbit、字符保留」）。

### R2-BITSET-OBS-2（P3，不计 B3）：`_Find_next((size_t)-1)` 回绕，与契约文字「pos>=N 返回 N」不符

- 现象：契约 #54 写「`pos >= N` 返回 N」。实际对 `pos = (size_t)-1`：`++__prev` 回绕为 0，
  返回**第一个置位**（如 N=8 且 bit7 置位 → 返回 7），不是 8。
- 复现：`cxx14::bitset<8> b; b.set(7); printf("%zu\n", b._Find_next((size_t)-1));` → 实际 `7`
- std 输出：`std::bitset<8>` 的 `_Find_next`（libstdc++ 的 SGI 扩展，同样存在）在同一场景**同为 7**；
  gcc 5.4（ubuntu16）与 gcc 15 两代实现均同。
- 分类：不计 B3 —— 该接口是 SGI 扩展、非 C++14 标准接口，B3 要求「与 std 不同」，此处与 std 完全一致；
  实现忠实移植自 GCC 6.4 原文（`bitset.hpp:396-427` `++__prev`）。仅为**契约文字**与实现的字面不符，
  建议 lead 裁决是否把契约 #54（第 80 行）的边界文字改为「pos >= N 且 pos != SIZE_MAX 返回 N」。
- 契约是否已声明：文字已声明（#54），实现与文字在 `SIZE_MAX` 这一个点不符；与 std 无差异。

### R2-BITSET-OBS-3（不计缺陷）：`bitset((const char*)0)` → `logic_error`，std 侧为非空前置条件（UB）

- 本库按契约 #7（第 33 行）抛 `std::logic_error`；C++14 std 把 null 指针列为前置条件（libstdc++ 15 头里
  `nonnull` 属性），std 侧行为是 UB、不可作为对照。属「多提供的诊断」，不是 B2/B3。
- 证据：本机探针 `nullcharp=logic_error`（`bitset.hpp:980-981`）；std 侧编译告警
  `argument 1 null where non-null expected`。

### R2-BITSET-OBS-4（环境噪声，不计缺陷）：抛出型 streambuf 在 sentry 阶段的异常，随宿主 libstdc++ 版本不同

- 同一份探针：本机 gcc 15.2 下 `sentry` 阶段 streambuf 抛异常被静默（流置 eof|fail），
  ubuntu16 gcc 5.4 下异常向调用方传播。**每个宿主内 cxx14 侧与 std 侧输出完全一致**（diff=0），
  差异来源是宿主 iostream 实现版本，不是本库代码。

## 3. 覆盖矩阵与差分证据

方法：同一份探针源码用 `-DUSE_CXX14 -std=c++98`（被测）与 `-DUSE_STD -std=c++14`（std 对照）
各编译一次、运行、逐行 diff。探针全部在本目录（`hunt-reports/bitset/`），输出留档在 `evidence/`。

| 探针 | 覆盖内容 | 行数(单侧) | 本机 LP64 diff | md5（cxx14 侧） |
|---|---|---|---|---|
| `bitset_diff1.cpp` | N=0/1/2/7/8/31/32/33/63/64/65/100/127/128/129/191/192/193 全接口矩阵：64 位值构造 + `to_ulong/to_ullong`（含溢出）、`to_string` 全重载、string/char*/wstring 构造（pos/n/自定义 0/1/非法字符）、单比特 set/reset/flip/test/set(pos,val) 越界异常、`reference` 代理读写/flip/链式、`operator[]`、移位（0/1/2/31/32/33/63/64/N-1/N/N+1/huge）、`&|^`/`&=|^=`、比较、ostream/istream（6 种输入 + 状态 + 剩余字符）、roundtrip、随机操作序列 | 3372 | **0** | `05687db06dc1a7abb8ad8c4f2becb1b1` |
| `bitset_fuzz.cpp` | 52 个 N（0…511，含 32/64 边界与随机值）×140 条确定随机操作（set/reset/flip/代理/移位/位运算/字符串构造/64 位值构造/越界异常/转换/stream 抽取/自由运算/比较/自赋值），逐步打印状态；生成器 `gen_fuzz.py` | 12731 | **0** | `5213d49a48a388278e87a8f18e266f09` |
| `bitset_ext.cpp` | `to_string` 12 种重载形态 + wchar_t + ostream width/fill/left/链式；`_Find_first/_Find_next`（含 0/N/N+1/SIZE_MAX 探针、逐位扫描一致性）；`bitset<0>` 全边界矩阵（含移位/构造/异常/流） | 1838 | **0** | `d6fdf24409ad7ddbf9300b63fb96aac2` |
| `bitset_str.cpp` | 字符串构造穷举：13 种串 × pos{0,1,2,len,len+1,len+5,SIZE_MAX} × n{0,1,2,3,len,len+1,npos} × zero/one 自定义，覆盖 1/3/4 参数重载；char* 构造同类矩阵 | 3626 | **0** | `c907c41a8792fc91ac86ad5f986fb566` |
| `bitset_exc.cpp` | 流异常注入（sgetc 抛异常→badbit；sentry 异常路径；输出流 sputn 抛异常）+ 4 个带范围检查成员（set/reset/flip/test）抛 `out_of_range` 后对象不变检查 | 56 | **0** | `f691ac25fb8ff380df689e70e14856dc` |
| `bitset_big.cpp` | N=1024/2048/4095/4096/4097：跨多字移位（0/1/63/64/65/127/128/129/N/2/N-1）、`~`/set/reset/flip、高位置位时 `to_ulong/to_ullong` 溢出、`_Find_*`、字符串 roundtrip | 305 | **0** | `32a49b1e465d83f54f9a91820f619ffd` |
| `bitset_iostate.cpp` | 流前置状态（fail/eof/bad 已置位）与 `skipws` 关闭时的抽取、纯空白输入、N=0 组合 | 8 | **0** | `551fb6a62cfcc0ddcf51170d38fae577` |
| `bitset_wide.cpp` | 宽字符流抽取/输出（N=0/65/300；N≤256 会踩 libstdc++ 已知 alloca 缺陷，故用 300） | 6 | **0** | `46663fae4a08c35209e62deb4c2fef2a` |
| `bitset_ext2.cpp`（仅本库） | `hash<bitset<N>>` 一致性（相等对象 hash 相同）、`hash<bitset<0>>==0`、null char*/wchar_t* → logic_error、代理类型可用性、`_Find_next` 边界记录 | 25 | TOTAL_FAIL=**0** | `35b0557830d06991b2b82f3ed9f824fa` |

### 3.1 跨环境一致性（同一探针、同一侧，md5 与参考环境逐字节相同）

| 环境 | 编译器/位宽 | `diff1` | `fuzz` | `ext` | `ext2` | `-m32 diff1` | `-m32 fuzz` |
|---|---|---|---|---|---|---|---|
| 本机 | gcc 15.2 / LP64 | `05687db…`（diff 0） | `5213d49…`（diff 0） | `d6fdf24…`（diff 0） | `35b0557…` | `1f521ce…`（diff 0） | `6d5bd46…`（diff 0） |
| 本机 | clang 22.1 / LP64 | — | `5213d49…`（diff 0） | — | — | — | — |
| ubuntu16 | gcc 5.4.0 / LP64 | `05687db…`（diff 0，本机 std 同） | `5213d49…` | `d6fdf24…` | `35b0557…` | `1f521ce…`（同机 std diff 0） | — |
| centos6 | gcc 4.4.7 / LP64 | `05687db…` | `5213d49…` | `d6fdf24…` | `35b0557…` | `1f521ce…` | `6d5bd46…` |

> `-m32` 各侧 md5 与本地 `-m32` std 对照输出一致（1f521ce…/6d5bd46…），即 32 位下
> 64 位构造高半字、`to_ulong` 32 位溢出阈值、跨字移位等全部与 std 一致（历史 BUG-BITSET-001
> 面未见回归）。centos6 的 libstdc++ 4.4.7 没有 `all()/to_ullong()/bitset(const char*)`，
> 故 centos6 只做「本库侧 × 本机/各机 std 参考输出」比对，仍逐字节相同。

### 3.2 动态工具与编译选项

| 项 | 命令要点 | 结果 |
|---|---|---|
| ASan+UBSan+LSan | `g++ -std=c++98 -fsanitize=address,undefined -static-libasan -g`（fuzz/ext/exc 三个探针） | 0 error/0 warning，输出 md5 与无 sanitizer 版相同 |
| UBSan `-O2` | `-O2 -fsanitize=undefined` fuzz | 0 报告 |
| `-O2` / `-O3` | fuzz、diff1 两侧同档编译 | diff 0，md5 不变 |
| `-D_GLIBCXX_DEBUG` | diff1（本库侧 + 宿主 debug 模式 string/iostream） | 输出与普通构建 md5 相同，无 abort |
| valgrind memcheck 3.26 | diff1 / ext / ext2（`--track-origins=yes --leak-check=full -q`） | 0 error、0 leak（exit 0） |
| `-Wall -Wextra -pedantic` | 全部探针本库侧 | 头文件本体检出 0 告警（探针自身 2 处 unused-function 警告不属于库） |

### 3.3 契约逐面核对（实现 vs `docs/test-contract/bitset.md` 55 行）

契约 55 行中凡运行期可观测语义的条目均被上述探针覆盖并 diff 通过：构造 #1-#7、
查询 #8-#13、代理 #14-#20、mutator #21-#27、转换 #28-#37、位运算 #38-#49、流 I/O #50-#51、
`hash` #52、`_Find_*` #53-#54。宏卫生 #55 为编译期，未在本轮（契约已有 `#ifdef` 探针）。
**未发现「实现与契约声明不符」的运行期项**（唯二字面出入见 OBS-1/2，均不构成 B1/B2/B3）。

## 4. B2 独立核查（接口存在性）

1. **编译期接口清单**：所有探针在 `-std=c++98` 下用 `cxx14::bitset` 直接调用
   `all()/any()/none()/to_ullong()/to_string` 12 种重载/`hash`/`_Find_first/_Find_next`/
   `reference` 代理全部成员/自由 `&|^<<>>`/流运算符，**全部编译通过并被运行覆盖**（无被跳过项）。
2. **`hash` 可用性**：`cxx14::hash<cxx14::bitset<N>>` 对 N=0/1/8/33/63/64/65/100/129 实例化并运行，
   `hash<bitset<0>>() == 0`（契约 #52），相等对象 hash 相同。
3. **无 C 类缺口**：C++14 标准 bitset 接口在 C++98 可表达者全部存在；
   `constexpr`/`noexcept` 等属于语言限制（口径 §0 不记）。

## 5. 复现命令

```bash
R=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
cd /home/wpx/桌面/tmp/cxx14-local/hunt-reports/bitset
# 本库侧（C++98）
g++ -std=c++98 -Wall -Wextra -pedantic -I $R -DUSE_CXX14 bitset_diff1.cpp -o /tmp/d14 && /tmp/d14 > /tmp/o14.txt
# std 对照（C++14）
g++ -std=c++14 -DUSE_STD bitset_diff1.cpp -o /tmp/dstd && /tmp/dstd > /tmp/ostd.txt
diff /tmp/o14.txt /tmp/ostd.txt        # 期望：无输出
# 32 位
g++ -m32 -std=c++98 -I $R -DUSE_CXX14 bitset_fuzz.cpp -o /tmp/f32 && /tmp/f32 > /tmp/f32.out
g++ -m32 -std=c++14 -DUSE_STD bitset_fuzz.cpp -o /tmp/fs32 && /tmp/fs32 > /tmp/fs32.out
diff /tmp/f32.out /tmp/fs32.out        # 期望：无输出
# 老编译器（探针与 include 树已 scp 到 ~/r2hunt-bitset/）
ssh ubuntu16 'cd ~/r2hunt-bitset && g++ -std=c++98 -I src/include -DUSE_CXX14 bitset_diff1.cpp -o x && ./x'
ssh centos6  'cd ~/r2hunt-bitset && g++ -std=c++98 -I src/include -DUSE_CXX14 bitset_fuzz.cpp -o x && ./x'
```

观察项复现：`bitset_sbuf.cpp`（OBS-1）、`bitset_ext2.cpp` 的 `findboundary` 段（OBS-2）、
`bitset_ext2.cpp` 的 `nullcharp` 段（OBS-3）。

## 6. 未覆盖 / 说明

- **未覆盖平台**：win11（MSVC 14.51 / MinGW gcc 16.2）、macOS、ubuntu22（不可达）。
  本任务口径要求「老编译器 + `-m32`」，已用 gcc 4.4.7 / gcc 5.4 / clang 22 / LP64+ILP32 覆盖；
  LLP64（Windows `unsigned long`=32）面在 `-m32` ILP32 上等价考察了 `unsigned long`=4 字节路径。
- **未覆盖面**：宽字符流抽取在 N≤256 时 std 侧有 libstdc++ 已知 alloca 缺陷（UB，见
  `bitset_oracle_cases.hpp` 头注释），只能用 N=300 做有效差分；本库侧实现不经过该缺陷。
- **未覆盖面**：自定义 locale/ctype facet（widen 非恒等）、自定义 traits/allocator 的
  `to_string` 运行期数值——两侧代码路径同构且均委托宿主 string/facet，未做注入测试。
- `-m32` 下 ASan 不可用（无 32 位 ASan 运行库），32 位只做值差分 + 退出码检查。

## 7. 产物清单

- 探针源码：`hunt-reports/bitset/bitset_{diff1,fuzz,ext,exc,str,big,wide,iostate,sbuf,ext2}.cpp`、
  生成器 `gen_fuzz.py`
- 输出留档：`hunt-reports/bitset/evidence/`（各探针 cxx14/std 输出、`-m32` 输出、`checksums.txt`、`commands.sh`）
- 本报告：`hunt-reports/R2-HUNT-bitset.md`
