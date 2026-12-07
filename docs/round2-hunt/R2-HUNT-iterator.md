# R2-HUNT-iterator：iterator 模块盲猎报告

- 任务：task-13（Round-2 blind hunt，iterator 模块）
- 执行：hunter-iterator2（接手前一 agent 异常退出的产物）
- 时间：2026-12-07 10:56–11:20（约 24 分钟；原任务已消耗部分时间）
- 被测基线：`on_cxx98` HEAD `2727940`（狩猎期间有他人在别的 worktree 合并，但
  `src/include/cxx14/iterator/iterator.hpp` 自 10:04 起未变，md5
  `f4a7a1316eaf6b5a3609e4998dc801a6`，66,029 B）
- 判定口径：`docs/round2-hunting-spec.md` §0（只记 B1/B2/B3 运行期缺陷；语言限制、
  纯编译期差异不记）；契约 `docs/test-contract/iterator.md`。盲猎：未读
  `第五轮bug审查.md` 与 `reports/` 历史结论。

## 结论（先给结果）

**未发现 B1/B2/B3 运行期缺陷：B1=0、B2=0、B3=0（P1/P2/P3 均 0）。**

覆盖到的面全部与 C++14 `std::` 逐值一致：5 份双标准差分探针共 **397 条**输出行
（160+150+60+17+10），cxx14 侧与 std 侧 `diff` 全部为空；ASan/UBSan、`-m32`、
gcc 4.4.7（centos6）、gcc 5.4（ubuntu16）上结果与参考输出逐行相同。

不记的"边界/观察项"见 §5，均属契约已声明的 B/C/D 或标准 UB 面，不计缺陷。

## 1. 复用前一 agent 产物

`hunt-reports/iterator/` 中已有：`probe_diff.cpp`（579 行，覆盖 traits/距离/推进/
reverse/move/插入/流/range 共 160 条断言）、`out_cxx14.txt`、`out_std.txt`
（各 160 行，**先前 diff 已一致**）、两个可执行文件。本次直接复用并做补强：

1. 复核：`diff out_cxx14.txt out_std.txt` → 空（160 行逐值相同）。
2. 用 ASan+UBSan 重编译重跑：两侧输出仍逐行相同（`out_asan_*`），但 ASan 在
   **探针自身**发现一处越界读：`probe_diff.cpp:169 rev_sum=*(b+2)` 的 `b=reverse_iterator(a+1)`
   导致读 `a[-2]`（栈缓冲越界）。两侧同样越界、同样输出，属**探针代码 bug**，
   不是库缺陷；报告沿用该探针结论但不再用该行作证据。原始 ASan 报告留档为
   `probe1_asan_selfub_cxx14.txt` / `probe1_asan_selfub_std.txt`。
3. 另在探针 `probe3` 中修正两处同类探针自身 UB（reverse 边界读），最终探针
   ASan/UBSan 全绿（见 §3）。

## 2. 本次新增差分探针（同一源码两套编译，双标准逐值差分）

| 探针 | 行数 | 覆盖面 |
|---|---|---|
| `probe_diff.cpp`（前 agent） | 160 | distance/advance/next/prev 全类别、reverse†、move_iterator、插入迭代器、4 种流迭代器、range access、valarray 互操作 |
| `probe2_diff.cpp`（新） | 150 | **自定义迭代器分类操作计次**（input/forward/bidi/random 的 `++/--/+/+=/-/-/[]/==` 次数，验证 distance/advance 最优路径）、**宿主 std tag 迭代器**（`::std::input/forward/bidirectional/random_access_iterator_tag`）进 cxx14 distance/advance/next/prev、reverse_iterator 套自定义迭代器的操作计次、move_iterator 套自定义/裸指针、reverse↔move 嵌套、自定义容器插入迭代器（链式/空容器/返回值身份）、流迭代器状态机（纯空白流/拷贝独立/char/string/失败流/istreambuf 缓存与旧值/双 streambuf 相等/宽字符）、ostreambuf 失败、空容器/const/数组/字符串/valarray range |
| `probe3_diff.cpp`（新） | 60 | `reverse_iterator<vector<bool>::iterator>`（代理写入穿透、`r[n]`、比较、差、base）、reverse 混合 `int*`/`const int*`（`n+r`、差、比较）、宽字符 istream/ostream/istreambuf/ostreambuf、宿主 list/deque reverse 遍历 + distance/advance/next/prev、二维数组/`volatile` 数组/`const volatile` 数组 range access |
| `probe4_diff.cpp`（新） | 17 | 异常安全/异常传播：distance 中 `++` 抛、reverse 解引用中 `--` 抛、back_insert 的 `push_back` 抛后迭代器可重试、insert_iterator 的 `insert` 抛后位置/元素状态 |
| `probe5_diff.cpp`（新） | 10 | 用户**派生 tag** 的最优分派：`struct MyRandomTag : alg::random_access_iterator_tag`、`struct MyBidiTag : alg::bidirectional_iterator_tag`，以及宿主 `struct : ::std::random_access_iterator_tag`，distance 用 1 次 `-`（不是线性 ++） |

合计 **397 条断言输出行**，两标准 `diff` 全部为空；探针代码保留在
`hunt-reports/iterator/probe*_diff.cpp`，输出 `p*_out_{cxx14,std}.txt`。
（另：反向边界探针 `/tmp/boundary_check.cpp` 见 §5.1。）

## 3. 复现命令与机器矩阵

统一命令形式（工作目录 `hunt-reports/iterator/`，头文件根 `INC=~/桌面/tmp/cxx14-local/on_cxx98/src/include`）：

```bash
# cxx14 侧（C++98）
g++ -std=c++98 -Wall -Wextra -pedantic -I $INC -DCXX14 probeN_diff.cpp -o probeN_cxx14
# std 参考侧（C++14）
g++ -std=c++14 -Wall -Wextra -pedantic probeN_diff.cpp -o probeN_std
./probeN_cxx14 > pN_out_cxx14.txt 2>&1; ./probeN_std > pN_out_std.txt 2>&1
diff pN_out_std.txt pN_out_cxx14.txt
```

| 环境 | 探针 | 结果 |
|---|---|---|
| 本机 g++ 15.2.0（-std=c++98 / -std=c++14） | probe1..5 | 5/5 diff 空；编译 0 warning（-Wall -Wextra -pedantic） |
| 本机 ASan+UBSan（`-fsanitize=address,undefined`；需 `ASAN_OPTIONS=verify_asan_link_order=0`，环境有预载库） | probe2、probe3 | 运行返回 0，sanitizer 报告文件 0 字节，两侧输出相同 |
| 本机 UBSan 严格（`-fsanitize=undefined -fno-sanitize-recover=all`） | probe2 | 返回 0，stderr 0 字节，输出与普通构建相同 |
| 本机 `-m32`（32 位） | probe2 | 两侧输出相同，且与 64 位输出逐行相同 |
| centos6 gcc 4.4.7（-std=c++98，`-I include`） | probe2、probe3 | 编译 0 error，运行输出与参考逐行相同 |
| ubuntu16 gcc 5.4.0（-std=c++98） | probe2、probe3 | 同上 |

证据文件：`p2_out_*`/`p3_out_*`/`p4_out_*`/`p5_out_*`、`m32_out_*`、
`o2_centos6.txt`/`o3_centos6_v2.txt`/`o2_ubuntu16.txt`/`o3_ubuntu16_v2.txt`、
`as_out_*`、`as_err_*`（0 字节）、`u_out_*`/`u_err_*`、各 `*.build` 日志（均 0 字节）。

**产物未改动产品源码与既有测试**：`on_cxx98` 工作树 `git status --porcelain` 为空
（狩猎期间其他 agent 在独立 worktree/合并提交中工作，iterator 头自 10:04 未变）。

## 4. 关键一致性点（抽查证据，非穷举）

- 最优路径计次与 std 完全一致：input distance `++`5 次/`==`6 次；random distance
  1 次 `-`；random advance 用 `+=`；bidi 负向 advance 用 `--`；next/prev 同上。
- 宿主 std tag 迭代器经 tag 归一后同样走最优路径（`hs_*`/`hsb_*`/`hsf_*`/`hsi_*`
  行与 std 侧完全相同），`reverse_iterator<std::vector<int>::iterator>` 的
  `iterator_category` 是宿主 std tag、distance 仍走 O(1)。
- 代理迭代器（`vector<bool>`）：reverse_iterator 写入穿透、`r[n]`、`n+r`、差、比较
  全一致；move_iterator 代理 reference 原样保留（契约 BUG-ITERATOR-004 回归面）。
- 插入迭代器：`*it++ = v` 链式、空容器插入、`*it`/`++it`/`it++` 返回自身身份、
  自定义容器 `insert` 返回值路径与 std 相同。
- 流迭代器：istreambuf 缓存/旧值/双 streambuf 相等（都非 eof → 相等）/宽字符、
  istream 纯空白流=end、失败流进入 end、istream_iterator 拷贝独立、ostream/ostreambuf
  分隔符与失败位——逐值一致。
- 异常：`distance`/`reverse` 解引用/`push_back`/`insert` 抛异常后的传播点、
  已消耗步数、容器元素与迭代器状态与 std 完全一致（probe4 17 行全同）。
- range access：空容器 `rbegin()==rend()`、`rend().base()-begin()==0`、数组/二维/
  const/`volatile`/`const volatile` 数组、`std::string`、`valarray` 写穿透与
  `addressof` 绕过重载 `operator&`——逐值一致。

## 5. 不记的边界/观察项（均属契约已声明或标准 UB，不计缺陷）

1. **反向互操作（契约 §6 第 1 条 / 表格 row 38，B 类已声明）**：宿主 `std::` 算法
   （`std::distance/std::advance/std::copy`）作用于 cxx14 迭代器编译失败。
   实测 `/tmp/boundary_check.cpp`（`std::distance(cxx14::reverse_iterator<int*>,…)`）
   在 `-std=c++98` 下 exit=1、报 `no matching __distance`，与契约声明一致，
   **不是新缺陷**。
2. **`iterator_traits` SFINAE 形状（契约 row 6 B/P4）**：缺成员迭代器为硬错误，
   属编译期诊断差异，不记。
3. **`move_iterator<const 类*>::reference`（契约 row 22 B 类已声明）**：
   C++98 用 `tag<T>` 承载，C++14 为 `const T&&`，无法逐值差分，未记。
4. **`istreambuf_iterator` 默认（end）迭代器执行 `++`**：标准 UB。cxx14 实现有
   null-sbuf 守卫（对齐 GCC 6.4 参考实现，不崩溃）；本机 GCC 15 的 std 实现无守卫
   会崩。属 UB 面，不记缺陷（列此以免后续复核误判）。
5. **range 反向互操作**：`std::rbegin(valarray)` 等宿主设施对 cxx14 头不可见，同
   第 1 条 B 类边界，不记。

## 6. 未解决 / 覆盖不足（如实列出）

- `move_iterator<const 类*>` 解引用后的"消费"行为无法做 C++14 逐值差分
  （reference 载体不同），只按契约 B 类登记，未新增运行时证据。
- `cxx14 容器/算法`（其他模块职责）与本模块迭代器的组合只做了迭代器侧验证；
  跨模块组合缺陷不在本任务范围。
- probe4/probe5 未在 centos6/ubuntu16 复跑（异常传播与派生 tag 分派不依赖老
  libstdc++ 实现；probe2/probe3 已覆盖老编译器矩阵）。
- 老编译器未跑 ASan/UBSan（centos6 无 sanitizer 运行时；按纪律只在目标机做短时
  单 TU 验证）。

## 7. 产物清单

```
hunt-reports/iterator/
  probe_diff.cpp              前 agent 探针（160 断言，已复核）
  probe2_diff.cpp             自定义分类计次 / 宿主 tag 互操作 / 流状态机 / range（150）
  probe3_diff.cpp             代理 reverse / 混合算术 / 宽流 / 老容器 / 多维数组（60）
  probe4_diff.cpp             异常安全（17）
  probe5_diff.cpp             派生 tag 最优分派（10）
  p*_out_cxx14.txt / p*_out_std.txt   两侧逐值输出（diff 全空）
  as_*（ASan/UBSan，err 均 0 字节）、u_*（UBSan 严格）、m32_*、o*_centos6/o*_ubuntu16
  probe1_asan_selfub_*.txt    前 agent 探针自身越界的 ASan 留档（非库缺陷）
```

报告结束。
