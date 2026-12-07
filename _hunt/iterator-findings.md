# M-iterator 狩猎报告（task-30）

- 仓库：`/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98`；worktree `_wt/hunt-iterator`，分支 `hunt/iterator`（基于 main `d86bb70`）
- 模块：**iterator**（`include/cxx14/iterator/iterator.hpp` 1872 行；`detail/iterator/addressof.hpp`；`tests/unit/iterator/` 11 个测试 + oracle 20 例；`tests/negative/iterator/` 3 条）
- 方法：oracle 双标准差分（cxx14 vs 宿主 std）、ASan/UBSan、`-m32`、`-O0/O2/O3`、gcc 4.4.7/5.4/11/15 + clang 3.4/3.8/22 + MSVC 19.51、6 平台矩阵
- **只读代码**：本任务未修改 `include/**`、`tests/**`、CMake；修复建议交后续修复任务
- 资产：harness/脚本/证据在 `_hunt/iterator/`（见 §8）

## 0. 结论摘要（按严重度）

| 级别 | 数量 | 内容 |
|---|---|---|
| P0 | 0 | 无崩溃/UB/正确性缺陷（迭代器语义与 std C++14 差分 0 失败） |
| P1 | 0 | 无 |
| P2 | 0 | 无功能性缺陷 |
| P3 | 2 | ① **已知线索 #1 确认**：`reverse_iterator_test.cpp` 的 5 处**测试侧越界指针算术（UB）**触发 gcc `-Warray-bounds`（告警落在 `iterator.hpp:586/608/689` 的内联算子）；修法是改测试数组布局，**不得全局关告警**（§1）。② `reverse_iterator::operator->` 对“代理引用 + 自定义 operator->”迭代器是**硬错误**（C++14 `&(operator*())` 语义），现代 libstdc++（C++20 `_S_to_pointer`）可编译——属平台/参考实现边界，建议契约登记（§6.1） |
| 记录项 | 4 | 旧 libstdc++（<GCC 7）`istream_iterator::operator->` 用裸 `&`（host 版本差，非缺陷）；`move_iterator`/插入迭代器的 `tag<T>` 移动载体与宿主 std 容器不互操作（已登记 B 边界，harness 复核）；`iterator_util.hpp` BitRef 在 clang `-Wextra` 下有弃用拷贝告警（测试工具 P3）；gcc5.4 不产生 `-Warray-bounds`（触发需 gcc≥9 类优化器） |

**结论：iterator 模块在 33 个配置的差分/单元/平台矩阵下无 P0/P1/P2 缺陷；已知线索 #1 的根因是测试代码 UB，不是库缺陷；唯一需要跟进的是测试修复 + 一条 operator-> 边界登记。**

## 1. 重点：`-Warray-bounds`（iterator.hpp:586/608/689 + reverse_iterator_test 5 条）根因与修法

### 1.1 现象（精确复现）

`g++-11 -std=c++98 -O2 -Wall -Wextra` 编译 `tests/unit/iterator/reverse_iterator_test.cpp`
（即本库测试的编译口径，C++98 + `-Wall -Wextra`）得到 **10 行 5 组告警**：

```text
reverse_iterator_test.cpp:59:37: warning: array subscript 7 is outside array bounds of 'int [5]' [-Warray-bounds]
iterator.hpp:608:46:               warning: array subscript 7 is outside array bounds of 'int [5]' [-Warray-bounds]
reverse_iterator_test.cpp:92:38:  warning: array subscript -2 is outside array bounds of 'int [5]'
iterator.hpp:586:46:                warning: array subscript -2 is outside array bounds of 'int [5]'
reverse_iterator_test.cpp:93:41:  warning: array subscript -2 ...   ⇒ iterator.hpp:689
reverse_iterator_test.cpp:94:37:  warning: array subscript 8 ...    ⇒ iterator.hpp:608
reverse_iterator_test.cpp:95:41:  warning: array subscript -4 ...   ⇒ iterator.hpp:586
```

（`-O3` 相同；gcc15 仅在 `-std=c++11` 下复现 10 行，`-std=c++98` 不报；gcc5.4 在 O2/O3 下**不报**。只有 `reverse_iterator_test.cpp` 触发，其余 10 个 iterator 测试 TU 均 0 条。）

### 1.2 根因

告警源在**测试**：

- `reverse_iterator_test.cpp:59`：`int a[5]`，`(r - 2).base() == a + 7`
  —— `r` 的 base 是 `a + 5`，`r - 2` 的 base 是 **`a + 7`**：越过 `a[4]` 的一次越过末尾（second past-the-end），
  `[expr.add]` 规定指针算术超出 `[a, a + 5]` 为 **UB**；
- `:92`：`(cr + 2).base() == a - 2` —— **数组头之前**（`a - 2`），UB；
- `:93`：`(2 + begin).base() == a - 2` —— 同上；
- `:94`：`(r - 3).base() == a + 8` —— 数组尾之后（越过 one-past），UB；
- `:95`：`(begin + 4).base() == a - 4` —— 数组头之前，UB。

`iterator.hpp:586/608/689` 分别是 `reverse_iterator::operator+` / `operator-` / `operator[]`（以及 `operator+(n, r)`）
的**内联实现**；gcc 把测试里的 UB 指针运算内联进这些算子后报“数组越界”，告警位置落在头文件而非测试行。

**结论：这是测试用例的 UB（越界指针算术），不是 iterator 库缺陷**；不应通过全局 `-Wno-array-bounds` 掩盖
（会丢真实越界告警），也不需要改库语义（`reverse_iterator` 的 `operator±` 语义就是 `base ± n`，越界是调用方 UB）。

### 1.3 建议修法（最小、不依赖告警开关）

1. `:59`：把 `int a[5]` 扩为 `int a[8]`（值 10..80）。这样 `a + 7` 是**合法的 one-past**，
   `(r - 2).base()` 不再 UB；其余 `.base()/r[4]` 断言不变。
2. `:92~:95`：负向/越界偏移断言改用**另一块足够大的缓冲区**并按偏移布置迭代器，保证所有中间指针
   都在 `[big, big + 16]` 内，例如：

   ```cpp
   int big[16] = {0};
   cxx14::reverse_iterator<const int *> cr2(big + 4);
   cxx14::reverse_iterator<int *> b2(big + 4);
   cxx14::reverse_iterator<int *> r2(big + 6);
   EXPECT_EQ((cr2 + 2).base(), big + 2);
   EXPECT_EQ((2 + b2).base(), big + 2);
   EXPECT_EQ((r2 - 3).base(), big + 9);
   EXPECT_EQ((b2 + 4).base(), big + 0);
   ```

3. 不要关 `-Warray-bounds`；修复后在同一口径下 0 告警。

**验证证据**（本 worktree 内可复跑）：

- 修改后的完整测试副本：`_hunt/iterator/reverse_iterator_nowarn.cpp`（内容=原测试 + 上述两处修改）；
  ```bash
  g++-11 -std=c++98 -O2 -Wall -Wextra -pedantic -Werror=array-bounds \
        -I include -I tests/unit/iterator/oracle -I third_party/googletest/include \
        -c _hunt/iterator/reverse_iterator_nowarn.cpp -o /tmp/x.o   # rc=0，0 条 array-bounds
  g++    -std=c++98 -O3 -Wall -Wextra -pedantic -Werror=array-bounds ... # 同样 rc=0
  ```
- 原始测试同口径：10 行 `-Warray-bounds`（`logs/gcc11-cxx98-arraybounds.log`）。

## 2. 差分 harness（`_hunt/iterator/hunt_iterator.cpp`）

与宿主 std 逐项差分（C++11 232 断言 / C++14+ 237 断言 / C++98 核心 192 断言），**0 失败**：

1. **reverse_iterator**：构造/base/拷贝/隐式跨类型转换、`*`、`[]`（含负下标 `[-1]`）、`->`（普通结构/代理
   重载 `operator&` DR2188）、++/--/+=/-=、`+`/`-`/`n + r`、同型与 `int*↔const int*` 六种比较、
   `r - cr`/`cr - r`、空区间/单元素、vector/list/string 容器、make_reverse_iterator（C++14）。
2. **插入迭代器**：back/front/insert_iterator 的写入顺序、返回引用、重复赋值、宿主 vector/list、
   五件套 typedef；copy 赋值与 std 差分；`tag<T>` 移动赋值用自定义 tag-aware 容器验证（B 边界的可消费面）。
3. **move_iterator**：非类类型（`int`）base/算术/比较/`[]` 与 `std::move_iterator` 全等；
   代理引用（`vector<bool>`）写穿透与 std 一致；类类型 `reference=tag<T>` 的搬空源语义（C++98 载体）；
   C++98 模式 `reference=value_type`（B 边界）。
4. **流迭代器**：istream_iterator（序列/EOF/失败流/空流/后缀自增旧值/`operator->` DR2188 自定义类型/
   两个 end 相等/宽字符）、ostream_iterator（int/string/自定义类型 + 分隔符文本 vs std、返回引用）、
   istreambuf_iterator（空白/换行/`'\0'`/后缀自增/streambuf 构造/operator* 返回 char_type LWG445）、
   ostreambuf_iterator（正常写入、返回引用；**受限 streambuf 上 failed() 触发点与 std 逐次一致**）。
5. **distance/advance/next/prev**：指针/vector/list/forward_list/deque（宿主 tag 归一）、自定义 input
   （单遍计次与 std 相同）、cxx14 tag 自定义 random access（O(1) 路径）、空区间、n=0/负 n（合法区间内）、
   宿主 istream_iterator 互操作、difference_type 宽度 = `ptrdiff_t`（含 `-m32`）。
6. **range access**：数组/const 数组/vector/list/string/valarray（BUG-ITERATOR-005 互操作）/
   `std::array`；begin/end/cbegin/cend/rbegin/rend/crbegin/crend；与 std beginning/deref/base 对照。
7. **iterator_traits**：`T*`/`const T*`/const_iterator/自定义迭代器/宿主 std tag 自定义迭代器/
   reverse_iterator/move_iterator 的五件套；宿主 std 迭代器 category **原样转发 std tag**（契约 #7），
   互操作由 distance/advance 的 host-tag 归一重载完成（契约 #35）——与实现一致。

## 3. 平台矩阵（33 配置全部 PASS；ubuntu22 INFRA）

| 主机 | 配置 | 结果 |
|---|---|---|
| 本机 gcc15/gcc11/clang22 | C++11/14/17/20 × O0/O2/O3 × 64/32 + C++98 + ASan/UBSan（21 配置） | **21/21 PASS**（232/192 断言 0 失败；sanitizer 0 报告） |
| ubuntu16 | gcc5.4 C++11 O2/O3、gcc5.4 `-m32`、clang3.8 C++11 O2 | **4/4 PASS**（231 断言，host_dev=1：旧 std operator-> 版本差） |
| centos6 | gcc4.4.7 C++98 O2、gcc4.4.7 `-std=c++0x` O2、clang3.4 C++98 O2 | **3/3 PASS**（191 断言，host_dev=1 同上） |
| macos | AppleClang 17（libc++）C++11/C++14/C++98 O2 | **3/3 PASS**（232/237/192 断言） |
| win11 | MSVC 19.51 x64 C++14 / C++17，/O2 /W4 /utf-8 | **2/2 PASS**（237 断言，0 失败；修复 harness 的 MSVC SAL 宏 `__in` 冲突后） |
| ubuntu22 | gcc11/clang14 | **INFRA-SKIP**：ssh banner 超时（团队并发矩阵占用），非库失败 |

> MSVC 上 0 编译告警（/W4）；linux/clang 上 harness 在 `-Wall -Wextra -pedantic -Werror` 下 0 告警。

## 4. 32 位 / O3 / ASan/UBSan

- `-m32`（gcc15、clang22、ubuntu16 gcc5.4）：全部 PASS；`difference_type` 宽度断言通过。
- `-O0/-O2/-O3`：全部 PASS（-O3 下无告警问题）。
- ASan+UBSan（g++/clang++，O1 -g）：0 报告，232 断言 0 失败。

## 5. 负向契约与 B 边界复核

- `tests/negative/iterator/` 3 条仍按契约编译失败（手工复核）：
  `cxx14::iterator` 基类不提供、`iterator_traits` 缺 typedef 硬错误、C++17 `size` 不提供。
- move_iterator/插入迭代器的 `tag<T>` 载体：类类型不与宿主 std 容器互操作（`push_back(tag)` 不编译，
  只能被理解 cxx14 移动协议的容器消费）——已登记 B 边界，harness 以“自定义 tag-aware 容器”正测 +
  宿主容器负向探针确认。
- 旧 libstdc++（<GCC 7）`istream_iterator::operator->` 返回裸 `&_M_value`（会被用户重载 `operator&` 劫持），
  cxx14 按 DR2188 用 `addressof` → 旧宿主上 std 侧为 0、cxx14 非 0；属宿主版本差（记录 host_dev，非缺陷）。
- `reverse_iterator` 与宿主 std 反向迭代器**不可互比**（不同类别类型）；比较 base()/解引用值即可（harness 如此）。

## 6. 其它发现

### 6.1 `reverse_iterator::operator->` 的代理引用边界（P3，建议契约登记）

`include/cxx14/iterator/iterator.hpp:523-527`：`operator->` 实现为 `__addressof(operator*())`。
对**代理引用**迭代器（`operator*` 返回值类型）且自定义了 `operator->` 的迭代器：

- cxx14：`__addressof(Proxy 临时)` 不能绑定 `Proxy&` → **实例化即编译错误**；
- 现代 libstdc++（GCC 7.5+ / C++20 `_S_to_pointer`）：`_Iterator __tmp = current; --__tmp; return __tmp.operator->();`
  → 编译并返回**真实元素指针**。

这是 C++14 `&(operator*())` 语义（代理引用本来 ill-formed）与现代实现的差异，不是 C++14 违约；
建议契约 #14 补一句边界说明（或跟随 C++20 改成 `_S_to_pointer` 分派，属增强）。证据：
`_hunt/iterator/probe_proxy_arrow_cxx14.cpp`（预期编译失败，gcc 报 “cannot bind non-const lvalue reference…”）与
           `_hunt/iterator/probe_proxy_arrow_std.cpp`（编译运行，打印 `std arrow=33`）——两探针共享 `ProbeIt.inc`。

### 6.2 测试工具告警（P3，clang -Wextra）

`tests/unit/iterator/oracle/iterator_util.hpp:262` 的 `BitRef` 有用户自定义拷贝赋值但未声明拷贝构造，
clang 在 `-Wextra` 下报 `-Wdeprecated-copy-with-user-provided-copy`（gcc 不报，仓库构建未 -Werror 故不阻断）。
建议补 `BitRef(const BitRef&) = default;`（C++11 环境下测试）或显式定义拷贝构造；与本次修复无关。

### 6.3 gcc 版本触发面（记录）

`-Warray-bounds` 只在 gcc≥9 系优化器（本机 gcc11/gcc15）c++98/-O2+ 下对上述测试报出；gcc5.4 实测
O2/O3（C++98/C++0x）均 0 条 —— 线索里“ubuntu16 gcc5.4 告警”在本机复现口径下未重现（可能矩阵用了不同
flag 组合），但根因与修复结论不受影响（gcc11 上 10 条 → 修复后 0 条已闭环）。

## 7. 建议修复项（交给修复任务；本任务只读代码）

| # | 级别 | 位置 | 建议 |
|---|---|---|---|
| 1 | P3 | `tests/unit/iterator/reverse_iterator_test.cpp:52-95` | 按 §1.3 修数组布局（`int a[8]` + `big[16]` 偏移段）；不需要改库、不得关告警；可用 `_hunt/iterator/reverse_iterator_nowarn.cpp` 作参考补丁 |
| 2 | P3 | `docs/test-contract/iterator.md` #14 | 登记 `operator->` 的代理引用边界（C++14 `&(operator*())` vs 现代 `_S_to_pointer`） |
| 3 | P3 | `tests/unit/iterator/oracle/iterator_util.hpp:262` | `BitRef` 补默认拷贝构造（消除 clang `-Wextra` 弃用告警） |
| 4 | P3 | `docs/test-contract/iterator.md` §6 | 补记“旧 libstdc++ operator-> 版本差/代理引用边界”两条已知差异（可选，测试已 host_dev 记录） |

## 8. 复现命令与资产

```bash
cd .../_wt/hunt-iterator
# 差分 harness 单点
g++ -std=c++11 -O2 -Wall -Wextra -pedantic -Werror -I include _hunt/iterator/hunt_iterator.cpp -o /tmp/it && /tmp/it
g++ -std=c++98 -O2 -Wall -Wextra -pedantic -Werror -I include _hunt/iterator/hunt_iterator.cpp -o /tmp/it98 && /tmp/it98

# 本机矩阵（21 配置，串行低负载）
nice -n 19 bash _hunt/iterator/run_local.sh

# 6 平台矩阵（远端编译）
bash _hunt/iterator/run_hosts.sh

# 线索 #1 证据
g++-11 -std=c++98 -O2 -Wall -Wextra -I include -I tests/unit/iterator/oracle \
       -I third_party/googletest/include -c tests/unit/iterator/reverse_iterator_test.cpp -o /tmp/x.o
# => 10 行 -Warray-bounds；修复副本：_hunt/iterator/reverse_iterator_nowarn.cpp => 0 条

# 仓库 iterator 单测基线（本 worktree Release，11/11 PASS）
cmake -S . -B _hunt/iterator/build-repo -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build _hunt/iterator/build-repo -j2 --target <iterator 目标...>
ctest --test-dir _hunt/iterator/build-repo -R cxx14_test_unit_iterator   # 11/11 PASS
```

- harness：`_hunt/iterator/hunt_iterator.cpp`；脚本：`run_local.sh`、`run_hosts.sh`；分析/复现：
  `reverse_iterator_nowarn.cpp`（修复参考副本）、`probe_proxy_arrow_cxx14.cpp`/`probe_proxy_arrow_std.cpp`
  （代理 operator-> 边界探针 A/B，共享 `ProbeIt.inc`）
- 证据日志：`_hunt/iterator/logs/`（`local-run.log`、`hosts-run.log`、`platform-*.log`、
  `gcc11-cxx98-arraybounds.log`、`repo-ctest.log`、`repo-build.log`）
