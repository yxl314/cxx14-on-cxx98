# R2-HUNT-chrono · chrono 模块 Round-2 盲猎报告

- 任务：task-7（owner hunter-chrono），认领 2026-12-07 10:38，交付 11:xx
- 基线：`on_cxx98` HEAD `4840e3b`（文档）+ 产品代码基线 `caa4e39` / `8ed1021`
- 范围：`src/include/cxx14/chrono/**`（`chrono.hpp` 1379 行、`ratio.hpp` 761 行）
  + 其消费的 `detail/platform/os/{posix,win32,single}/clock.hpp` + `detail/platform/os/backend.hpp`
- 契约：`docs/test-contract/chrono.md`（56 条接口行，A40/B6/C9/D1）；判定口径
  `docs/round2-hunting-spec.md` §0
- 纪律：盲猎——未读 `第五轮bug审查.md`、`reports/` 历史结论、同轮其它 `R2-HUNT-*.md`；
  未改产品源码与既有测试；全部实验代码在 `hunt-reports/chrono/`

## 结论

**未发现 B1 / B2 / B3 运行期缺陷（B1=0，B2=0，B3=0）。**

覆盖到的运行期面上，本库与 C++14 `std::` 在 4 台机器 / 9 种编译配置 / 977 行差分输出（约 1,000 条用例）上
**逐值一致**（`diff` 为空），包括 `duration_cast` 向零截断、窄 rep 公共类型、ratio
大整数中间量、3~8 元 `common_type`、时钟纪元/单调性/往返误差、`-m32`、老编译器
（gcc 4.4.7 / 5.4 / clang 3.8）、MSVC 原生 Win32 后端（FILETIME/QPC）。

按契约 #56 属于**已声明的 B 类平台精度边界**的三处观测（不计缺陷）见 §4。

---

## 1. 覆盖面与方法

### 1.1 差分探针（同源双标准，逐行 `diff`）

| 探针 | 用例数 | 覆盖内容 |
|---|---|---|
| `chrono/diff_probe.cpp` | 164 | duration 算术（+ - 一元 ++/-- 复合赋值 ×、/、%）、窄 rep（short/schar/uchar/bool）、混合 rep（int/uint/double）、混合单位公共类型、`duration_cast` 6×6 换算与负值向零截断、浮点 rep 目标、`time_point` 构造/算术/比较/`time_point_cast`/min-max、`common_type` 2/3/4/8 元与 time_point、ratio 归一化/四则/极端大数、`duration_values`、900ns/1.5s 等边界、`to_time_t`/`from_time_t` 定值与负值 |
| `chrono/dur_fuzz.cpp` | 490 | 随机种子 424242 生成的 20 种 duration 类型（含 `ratio<7,3>`、`ratio<3,7>`、`ratio<1,3000>`、`ratio<1,1e9>`、`ratio<1000000007,3>`、`double`/`float` rep）× 随机值：混合 + -、cast、duration/duration 除法、六种比较、*= /= %= 标量、`time_point` 混合算术；输出含 `sizeof`/`period`/`rep` 形状 |
| `chrono/ratio_fuzz.cpp` | 220 | `ratio_add/subtract` 巨大中间量（`ratio<1.7e18, 8e8> + ratio<-1.7e18+1, 8e8>` 等，最终可表示、中间量需 128 位大整数路径）、`ratio_less` 随机 intmax 级大数与跨符号比较、`ratio_multiply/divide`、`ratio_equal/greater` |
| `chrono/edge_probe.cpp` | 54 | bool/unsigned/long double rep、有符号↔无符号比较与 cast、`unsigned long long` 回绕、极端 CF（`ratio<7,3000>`↔`ratio<1,3000>`、`ratio<1000000007,3>`、`ratio<1,3000000000>`）、`time_point` 极值/负截断、`common_type` 5~8 元值不截断、窄 rep 3 元、float/double 精度边界比较 |
| `chrono/iface_probe.cpp` | 11 | 1 元 `common_type<duration>`/`<time_point>`、16 个 SI 前缀、用户自定义 clock 的 time_point 与 3 元 common_type、用户自定义 class rep + 用户特化 `treat_as_floating_point`、细→粗隐式单位转换、`duration_cast` 同类型 |
| `chrono/class_rep_probe.cpp` | 7 | C++14 [time.duration]/2「模拟算术类型的类」作为 rep：混合单位算术、class rep 的 `duration_cast`、比较、min/max/zero |
| `chrono/clock_probe.cpp` | 约 45 行输出 | `system_clock` 纪元/与 `gettimeofday` 一致性、`to_time_t` 13 个定值（含负值/亚秒/1.23e18ns）、`from_time_t` 7 个定值、往返 ≤1s、`steady_clock` 单线程 20 万采样 + 4 线程×20 万采样单调回归计数、精度步进 |
| `chrono/msvc_probe.cpp` | 约 30 行输出 | **MSVC 14.51 原生 Win32 后端**：FILETIME 纪元（与 `std::chrono` 及 `time()` 差）、`is_steady`、QPC 换算比例（1.1s 睡眠内 steady 增量 vs 墙钟增量）、20 万次 QPC 单调、`to_time_t`/`from_time_t` 与 `std::chrono` 逐值对照、精度步进（vs std 的 `GetSystemTimePreciseAsFileTime`）、负值截断 |
| `chrono/hooks_runtime.cpp` | 9 行输出 | 三档配置运行期检查：默认 / `-DCXX14_CHRONO_HAS_STEADY_CLOCK=0` / `-DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY`（契约 #39/#40 的降级档下 system_clock、high_resolution_clock 仍语义正确） |

### 1.2 机器 / 配置矩阵

| # | 机器 | 编译器 | 语言/优化 | 探针 | 结果 |
|---|---|---|---|---|---|
| 1 | 本机 Ubuntu 26.04 | g++ 15.2.0 | C++98 vs C++14，-O0 | diff/dur_fuzz/ratio_fuzz/edge/iface/class_rep/clock | **diff=0** |
| 2 | 本机 | g++ 15.2.0 | -O2 / -O3 | diff_probe / clock_probe | -O2 与 -O0 输出相同、与 std -O2 **diff=0**；-O3 单调/纪元/往返全 0 回归 |
| 3 | 本机 | g++ 15.2.0 | **-m32** | diff_probe vs std -m32 | **diff=0** |
| 4 | 本机 | g++ 15.2.0 | ASan+UBSan `-static-libasan` | diff_probe / clock_probe | 无 ASan/UBSan 报告，输出与无插桩版逐字相同 |
| 5 | ubuntu16 | g++ 5.4.0 | C++98 vs C++14 | diff_probe / clock_probe | **diff=0**（clock 仅测量抖动行不同） |
| 6 | ubuntu16 | clang++ 3.8.0 | C++98 vs C++14 | diff_probe | **diff=0** |
| 7 | centos6 | g++ 4.4.7（参考侧 `/usr/local/bin/g++-9` C++14，与契约 §9 同口径） | C++98 vs C++14 | diff_probe / clock_probe | **diff=0** |
| 8 | win11 | MSYS2 g++ 16.2（MinGW，走 posix 后端/gettimeofday+winpthreads） | C++98 vs C++14 | clock_probe | 纪元/单调/to_time_t/from_time_t 全等，**diff 仅测量抖动行** |
| 9 | win11 | **MSVC 14.51.36231**（原生 Win32 后端 FILETIME/QPC），`/utf-8 /std:c++17` | C++14 | msvc_probe | 见 §3，语义全一致 |

> 说明：centos6 的 g++ 4.4.7 无 C++14，参考侧按契约 §9 已登记口径借 g++-9。

### 1.3 复现命令（全部可照抄）

```bash
# 本机（在 hunt-reports/chrono/ 下；INC=.../on_cxx98/src/include）
INC=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
g++ -std=c++98 -I $INC -DCXX14_SIDE diff_probe.cpp -o p98 && g++ -std=c++14 diff_probe.cpp -o p14
./p98 > out98.txt; ./p14 > out14.txt; diff out98.txt out14.txt          # 空
g++ -m32 -std=c++98 -I $INC -DCXX14_SIDE diff_probe.cpp -o p98_32; g++ -m32 -std=c++14 diff_probe.cpp -o p14_32
./p98_32 > o32a.txt; ./p14_32 > o32b.txt; diff o32a.txt o32b.txt        # 空
g++ -fsanitize=address,undefined -static-libasan -std=c++98 -I $INC -DCXX14_SIDE diff_probe.cpp -o p98_san
./p98_san > o98_san.txt     # 无 sanitizer 报告，且与 out98.txt 逐字相同
g++ -std=c++98 -I $INC -DCXX14_SIDE dur_fuzz.cpp -o df98; g++ -std=c++14 dur_fuzz.cpp -o df14
./df98 > dfa.txt; ./df14 > dfb.txt; diff dfa.txt dfb.txt               # 空
g++ -std=c++98 -I $INC -DCXX14_SIDE ratio_fuzz.cpp -o rf98; g++ -std=c++14 ratio_fuzz.cpp -o rf14
./rf98 > rfa.txt; ./rf14 > rfb.txt; diff rfa.txt rfb.txt               # 空
g++ -std=c++98 -I $INC -DCXX14_SIDE clock_probe.cpp -o ck98 -pthread; g++ -std=c++14 clock_probe.cpp -o ck14 -pthread
./ck98 > cka.txt; ./ck14 > ckb.txt; diff cka.txt ckb.txt               # 仅 WALL_MINSTEP…ZEROS 抖动行

# 远端老编译器（探针 scp 到 ~/r2hunt-chrono/，include 树 tar 过去）
ssh ubuntu16 'cd ~/r2hunt-chrono && g++ -std=c++98 -I include -DCXX14_SIDE diff_probe.cpp -o p98 && g++ -std=c++14 diff_probe.cpp -o p14 && ./p98 > a && ./p14 > b && diff a b'
ssh centos6  'cd ~/r2hunt-chrono && g++ -std=c++98 -I include -DCXX14_SIDE diff_probe.cpp -o p98 && /usr/local/bin/g++-9 -std=c++14 diff_probe.cpp -o p14 && ./p98 > a && ./p14 > b && diff a b'
# win11 MinGW / MSVC 见 §3 命令
```

---

## 2. 缺陷清单

**空。** B1 = 0，B2 = 0，B3 = 0。

逐面核对结论：

1. **duration 算术/比较/转换**：混合单位 `+ - * / %`、`+= -= *= /= %=`、一元/自增自减、
   6 种比较全部与 std 同值同类型（含窄 rep 的 `duration<short>`=2 字节、
   `uchar(200)+uchar(100)`=44、`bool(true)+bool(true)`=1，即契约 §1.1 #15 的
   「不做整型提升」语义成立）；随机 490 例无差异。
2. **`duration_cast` 截断/取整语义**：向零截断（`-1500ms→-1s`、`-1999ns→-1us`、
   `-3599s→0h`）、浮点 rep 目标与来源、`CF::num/den` 任一路径（num==1/den==1/
   一般除法）全部与 std 一致；CF 取 `ratio<7,3000>`、`ratio<1000000007,3>` 等极端值
   也一致。
3. **`common_type`**：2 元、3~8 元（duration 与 time_point）、1 元、窄 rep、
   值不截断（1e6s 与 1/3000s 的 3e9 计数保持 3e9）、5~8 元 period 与 rep 形状全部一致。
4. **ratio**：归一化/符号/16 个 SI 前缀/四则/比较/巨大中间量（需 128 位路径）
   与 std 逐值一致；220 例随机大数无差异（`__clz` 自实现路径未暴露偏差）。
5. **时钟**：`system_clock` 纪元=Unix 纪元（与 `gettimeofday`/`std::system_clock`
   差 <1ms）；`steady_clock` 单线程 20 万 + 4 线程×20 万次采样单调回归 0；
   `to_time_t` 对 13 个定值（含 -2000000001ns、-1ns、999999999ns、1.234e18ns）
   与 std 逐值相同；`from_time_t` 7 个定值与 std 同值；往返 ≤1s；
   契约 #39/#40 两个降级档（steady 关闭 / 强制 gettimeofday）运行期仍正确。
6. **跨平台后端**：POSIX（syscall/libc clock_gettime + gettimeofday）、
   MinGW（winpthreads gettimeofday）、MSVC 原生（FILETIME + QPC）三条路径的
   运行期语义均与 std/系统时间一致（MSVC 见 §3）。
7. **-m32 / 老编译器 / clang / ASan+UBSan / -O2 / -O3**：无差异、无 sanitizer 报告。

---

## 3. MSVC 原生 Win32 后端（FILETIME/QPC）实测（此前矩阵未覆盖的路径）

命令（win11，探针 + include 树在 `%USERPROFILE%\r2hunt-chrono\`）：

```bat
call "D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvars64.bat"
cl /nologo /utf-8 /std:c++17 /EHsc /O2 /W3 /I include msvc_probe.cpp /Fe:msvc_probe.exe
msvc_probe.exe
```

实际输出（节选，逐字）：

```
EPOCH_DIFF_MS=0                 # cxx14::system_clock 与 std::system_clock 纪元差 0ms
NOW_VS_TIME=0                   # 与 ::time(0) 同秒
SYS_IS_STEADY=0,0
STEADY_IS_STEADY=1,1
STEADY_DELTA_MS=1107,1107       # QPC 换算 1.1s 内与 std::steady_clock 同增量
WALL_DELTA_MS=1107
QPC_SCALE_OK=1
MONO_REGRESS=0                  # 20 万次 QPC 采样 0 次倒退
SYS_MINSTEP_NS=998700 ZEROS=299999        # GetSystemTimeAsFileTime 粒度 ~1ms
STD_SYS_MINSTEP_NS=100 ZEROS=252978       # MSVC STL 用 GetSystemTimePreciseAsFileTime=100ns
TOTIME_0=-2,-2  TOTIME_1=-1,-1  ... TOTIME_9=1234567890,1234567890   # 与 std 10/10 相同
FROMTIME_0=-1000000000000000000,-10000000000000000                  # 实时值相同（单位不同，见下）
ROUNDTRIP_LE_1S=1
CAST_1999MS_S=1  CAST_NEG1999MS_S=-1
```

结论：Win32 后端的 FILETIME→Unix 纪元偏移、100ns→ns 换算、QPC→ns 换算
（先拆整数秒再算余数，避免 `count*1e9` 溢出）均正确；`to_time_t` 与 std 逐值相同；
`from_time_t` 的计数值单位差异（cxx14 纳秒 vs MSVC STL 的 100ns）是**契约 #35
（`duration=nanoseconds`）与 MSVC ABI 的类型差异**，同一时刻的实时值相等；
system_clock 精度 ~1ms 属契约 #56 已声明的 B 类平台精度边界（见 §4）。

---

## 4. 已声明的 B 类边界观测（按判定口径**不计缺陷**，记录以免后续重复排查）

| # | 观测 | 契约依据 | 为何不记 |
|---|---|---|---|
| 1 | POSIX `system_clock::now()` 走 `gettimeofday`，实际步进 ~1µs；std（libstdc++ 15）走 `clock_gettime(CLOCK_REALTIME)`，步进 ~ns 级 | 契约 §1.4 #56「时钟源与精度…精度 ns 字段（低位数可能恒 0）」B 类；头文件注释也文档化 gettimeofday 口径 | 精度为实现定义边界，且纪元/往返/截断语义一致 |
| 2 | MSVC 下 system_clock 用 `GetSystemTimeAsFileTime`（实测粒度 ~1ms），MSVC STL 用 `GetSystemTimePreciseAsFileTime`（100ns） | 契约 #56 + `chrono.hpp` 平台注释（Windows=GetSystemTimeAsFileTime）显式声明 | 同上；纪元差 0ms、to_time_t 逐值相同 |
| 3 | MSVC 的 `std::system_clock::duration` 是 100ns 单位、`system_clock::time_point` 与之绑定，cxx14 固定 nanoseconds | 契约 §1.4 #35（A 类要求 `duration=nanoseconds`） | 类型面差异，实时值/往返语义一致；属实现定义 ABI 差异 |

另：`duration` 有损隐式转换（`seconds s = milliseconds(1500)`）在两侧**均编译失败**
（已实测），与契约 §1.6 #46（C：拒绝）一致。

---

## 5. 未覆盖 / 局限（供 lead 裁决是否补测）

1. **QPC 极值**：`__rem*1e9` 在 QPC 频率 > 9.22GHz 时会溢出 64 位（Windows 实测
   QPC 频率通常 10MHz 级，当前 win11 机器正常）。未构造该环境；属理论边界。
2. **FILETIME 1970 前路径 / steady_clock 跨 suspend**：运行环境不可构造；契约 #36
   已声明 steady epoch 未指定、不保证跨 suspend 连续。
3. **macOS 后端**：未单独跑（macOS 使用与已充分验证的 Linux 相同的
   `posix/clock.hpp`，仅标准库参考侧为 libc++；如需可补 8 号机 10 分钟差分）。
4. **长时运行**（>292 年 ns 溢出、QPC 计数回绕）不可测，与 std 同属实现定义。
5. centos6 参考侧无 C++14 编译器，按契约 §9 已登记口径用 g++-9；centos6 的 clang
   3.4.2 未跑（gcc 4.4.7 已覆盖该机语言/库面）。

---

## 6. 实验资产（全部可复现，均在 `hunt-reports/chrono/`）

```
diff_probe.cpp  dur_fuzz.cpp  ratio_fuzz.cpp  edge_probe.cpp  iface_probe.cpp
class_rep_probe.cpp  clock_probe.cpp  hooks_runtime.cpp  msvc_probe.cpp  msvc_run.bat
narrow_accept.cpp
（编译产物/日志/输出 p98*, df*, rf*, ep*, ip*, cr*, ck*, out*.txt 均在同目录，可重新生成）
```
