# R2-HUNT-utility —— utility 模块 Round-2 blind hunt 报告

- 任务：team task-20（utility 模块 blind hunt）；认领 2026-12-07 11:28（+08:00），交报告 2026-12-07 11:59
- 代码树：`/home/wpx/桌面/tmp/cxx14-local/on_cxx98`，`git rev-parse HEAD` = **5e0eab7**（开始时基线为 caa4e39，期间团队合入 R2 修复；本轮测试在 5e0eab7 工作树实测）
- 纪律：**未修改任何产品源码与既有测试**（`git status --porcelain src/include/cxx14/{utility,detail/container/pair.hpp,move/move.hpp}` 为空）；未读 `第五轮bug审查.md` 与 `reports/` 历史结论；只读 `TEAM-CONTEXT.md`、`docs/round2-hunting-spec.md`、`docs/test-contract/utility.md`
- 判定口径：`docs/round2-hunting-spec.md` §0 —— 只记 B1/B2/B3 运行期缺陷；C++98 语言限制、纯编译期差异不记；契约已声明的 B/C/D 边界不记
- 复现资产：本目录 `hunt-reports/R2-HUNT-utility/`（全部探针源码 + 双方输出，README.md 有逐条命令）

## 0. 结论摘要

| 类别 | 条数 | 编号 |
|---|---|---|
| B1 背离 std | 1 | R2-HUNT-utility-002（P2） |
| B2 应提供的接口缺失 | 0 | —（同源编译期面见 002 备注，未单独计数） |
| B3 提供的接口行为有误 | 1 | R2-HUNT-utility-001（**P1**） |
| **合计** | **2** | P1×1、P2×1 |

**最严重发现**：`pair::swap`（及 `cxx14::swap(pair&,pair&)`）对“元素类型自身含引用成员”的嵌套 pair **静默丢值**——内层引用对象的值没有交换（std C++14 会交换）；与团队已确认并修复的 R2-TUPLE-001（嵌套 `tuple<int&>` swap 丢值，P1）同类。其余 utility 面（make_pair decay/refwrapper、exchange、泛型 swap、get、比较、integer_sequence 值域、tag 载体构造）在 std 差分中逐值一致，未发现新缺陷。

## 1. 缺陷清单

### R2-HUNT-utility-001（**P1**）`pair::swap` 对嵌套引用元素 pair 静默丢值（引用对象的值未交换）

- **现象**：元素类型本身是含引用成员的类（最小形态 `pair<pair<int&,int&>, int>`）时，`pair::swap` / `cxx14::swap(pair&,pair&)` 只交换了外层值，内层两个引用所指对象的值**没有交换**；第二组 referent 被静默写成第一组的新值（数据被覆盖）。std C++14 对同一类型逐元素交换，引用对象的值正确互换。
- **最小复现（本库侧，-std=c++98）**：
```cpp
// repro1_local.cpp
#include <cstdio>
#include <cxx14/utility/utility.hpp>
using cxx14::pair;

int main()
{
    int a = 1, b = 2, c = 3, d = 4;
    typedef pair<int &, int &> Inner;
    typedef pair<Inner, int> Outer;
    Inner ia(a, b), ib(c, d);
    Outer x(ia, 10), y(ib, 20);
    x.swap(y);
    std::printf("a=%d b=%d c=%d d=%d\n", a, b, c, d);
    std::printf("x.first=(%d,%d) y.first=(%d,%d) x.second=%d y.second=%d\n",
                x.first.first, x.first.second, y.first.first, y.first.second,
                x.second, y.second);
    return 0;
}
```
- **复现命令**（cwd = `hunt-reports/R2-HUNT-utility/`；本机 Ubuntu 26.04 / g++ 15.2.0；clang 22.1、g++ 4.4.7、g++ 5.4、-m32 结果相同，见 §4）：
```
g++ -std=c++98 -Wall -Wextra -pedantic \
  -I /home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include \
  repro1_local.cpp -o repro1_local && ./repro1_local
```
- **实际输出**（逐字）：
```
a=3 b=4 c=3 d=4
x.first=(3,4) y.first=(3,4) x.second=20 y.second=10
```
- **std 输出**（同一语义代码用 `<utility>` + `-std=c++14`，g++ 15.2 逐字）：
```
a=3 b=4 c=1 d=2
x.first=(3,4) y.first=(1,2) x.second=20 y.second=10
```
- **分类**：**B3 提供的接口行为有误**（`pair::swap` 接口存在但运行结果与 std 不同；同时满足 B1“背离 std”面，按主类记 B3）
- **契约是否已声明**：**未声明**。`docs/test-contract/utility.md:36` 行 13（`void pair::swap(pair&)`）与 `:37` 行 14（非成员 `cxx14::swap(pair&,pair&)`）均声明为 **A**（“交换两元素；引用元素时交换**所指对象的值**”；#14 转发成员 swap）；§7 已知差异清单（`:153`，K1–K5 在 `:157`–`:161`）无此形态。
- **根因线索（报告不要求修法，供修阶段定位）**：实现位于 `src/include/cxx14/detail/container/pair.hpp:475`–`483`：
  `typedef typename remove_reference<_T1>::type _V1; _V1 __tmp1 = first;` —— `remove_reference` 只去掉了“元素本身是引用”这一层；当 `_T1 = pair<int&,int&>`（copy 后仍绑定同一组引用）时，`__tmp1` 是**别名**而不是取值快照，随后 `first = __p.first; __p.first = __tmp1;` 读到的是刚被改写的对象。std 的 `pair::swap` 是 `using std::swap; swap(first, __p.first); swap(second, __p.second);`（对引用元素交换 referent 的值），不会出现该别名。
- **同根变体（均已实测复现，见 probe3.cpp / probe5.cpp / probe8_tuple.cpp）**：
  * `pair<pair<int&,int&>, int>`（双向：内外层两种位置）；
  * `pair<pair<int&,int>, int>`（内层只有 1 个引用元素，本库 p 未交换：`x=3 p=3`，std `x=3 p=1`）；
  * **库类型元素**：`pair<tuple<int&>, int>` —— 本库 `a=2 b=2`（丢值），std C++14 `a=2 b=1`（正确）；`pair<tuple<tuple<int&>>, int>` 同样（本库 b=2 / std b=1）。说明 `pair::swap` 既不尊重元素的成员 swap，也不做逐元素 swap；而 std 的 `pair::swap` 是 `using std::swap; swap(first,...)`，元素 `tuple<int&>` 命中 tuple 的 swap 而正确。
  * `cxx14::swap(x, y)` 非成员路径（转发成员 swap，同错）。
  * 触发条件 = 元素类型的“交换”语义 ≠ 三拷贝：含引用成员（嵌套 `pair<int&,...>`/`tuple<int&>`）或依赖成员/ADL swap 的类型。
  * 注：用户自定义“含引用成员且 copy 赋值写穿引用”的类放进 pair，std 的 generic `std::swap` 三交换同样会丢值（实测两侧都错），故**只把 std 能正确处理的形态（嵌套 pair / tuple 元素）记为差异**。
- **修复思路提示（非报告要求，与 R2-TUPLE-001 的修法同族）**：`pair::swap` 应像 std 一样先对元素做 `using std::swap; swap(first, __p.first); swap(second, __p.second)` 的**逐元素分派**（元素有成员/ADL swap 优先；不可拷贝但可 tag 移动的元素走 tag 三交换），而不是对整个元素类型做三拷贝 + 只去一层引用。这同时覆盖缺陷 002（move-only/拷贝可抛元素）。
- **复现资产**：`hunt-reports/R2-HUNT-utility/repro1_local.cpp`、`repro1_std.cpp`、`probe3.cpp`、`probe5.cpp`、`probe8_tuple.cpp`、`out3_local.txt`/`out3_std.txt`、`out5_local.txt`/`out5_std.txt`、`out8_local.txt`/`out8_std.txt`

### R2-HUNT-utility-002（P2）`pair::swap` 不感知 tag 移动：拷贝可抛类型在 std 不抛的场景抛异常

- **现象**：对“拷贝构造会抛、tag 移动构造/赋值不抛”的类型 `T`（本库 C++98 的等价可移动类型），`std::pair<T,T>::swap` 走移动、不抛异常并完成交换；`cxx14::pair<T,T>::swap` 硬编码三拷贝交换，在同样的调用点**抛异常**且交换只完成一部分。C++14 `std::pair::swap` 的要求是 `is_swappable<T1> && is_swappable<T2>`（本库已为 `T` 提供 tag 移动入口）。
- **最小复现（本库侧，-std=c++98）**：
```cpp
// repro2_local.cpp
#include <cstdio>
#include <cxx14/utility/utility.hpp>

struct T
{
    int v;
    T() : v(0) {}
    explicit T(int q) : v(q) {}
    T(const T &o) : v(o.v) { throw 7; }             // 拷贝构造抛
    T &operator=(const T &o) { v = o.v; return *this; }
    explicit T(cxx14::tag<T> const &t) : v(t.get().v) { t.get().v = -1; }  // tag 移动构造不抛
    T &operator=(cxx14::tag<T> const &t) { v = t.get().v; t.get().v = -1; return *this; }
};

int main()
{
    T a(1), b(2), c(3), d(4);
    typedef cxx14::pair<T, T> P;
    P x(cxx14::move(a), cxx14::move(b));
    P y(cxx14::move(c), cxx14::move(d));
    try
    {
        x.swap(y);
        std::printf("swap ok: x=(%d,%d) y=(%d,%d)\n", x.first.v, x.second.v, y.first.v, y.second.v);
    }
    catch (int e)
    {
        std::printf("swap threw %d: x=(%d,%d) y=(%d,%d)\n", e, x.first.v, x.second.v, y.first.v, y.second.v);
    }
    return 0;
}
```
- **复现命令**（cwd = `hunt-reports/R2-HUNT-utility/`）：
```
g++ -std=c++98 -Wall -Wextra -pedantic \
  -I /home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include \
  repro2_local.cpp -o repro2_local && ./repro2_local
```
- **实际输出**（逐字）：
```
swap threw 7: x=(1,2) y=(3,4)
```
- **std 输出**（`std::pair` + `std::move` + `-std=c++14`，g++ 15.2 逐字；`std::pair<T,T>::swap` 为 noexcept 路径）：
```
swap ok: x=(3,4) y=(1,2)
```
- **分类**：**B1 背离 std**（同一场景运行效果不一致：异常传播面）
- **契约是否已声明**：**判定为未声明（有裁定空间，见下）**。`docs/test-contract/utility.md:36` 行 13 为 A；同表“边界/近似说明”列含“**三拷贝实现**必须用去引用临时量（BUG-UTILITY-003 回归：引用别名自赋值）”字样。该说明声明了实现方式与“引用元素”修复，但**未声明**与 std 的以下差异：swap 不走 tag 移动、拷贝/赋值异常会从 swap 传播（std 对可移动类型不抛）、move-only 元素 pair 不可 swap。若 lead 认为“三拷贝实现”四字已构成 B 边界声明，则按 spec §0 最后一条本条降为不记。
- **同源编译期面（未单独计数）**：move-only 元素（本库可经 tag 构造 `pair<MoveOnly,V>`，契约行 9–11 的 B 类载体）的 `pair::swap`/`cxx14::swap` 不可编译（`_V1 __tmp1 = first;` 拷贝即硬错），而 `std::pair<MoveOnly,V>::swap` 可用。这是 B2“应提供的接口（C++14 要求、C++98 经 tag 可表达）在元素能力上缺失”，但纯编译期不可观察，按 spec §0“纯编译期差异不记”未单独计数，列此供 lead 裁定。
- **复现资产**：`hunt-reports/R2-HUNT-utility/repro2_local.cpp`、`repro2_std.cpp`、`probe7_exc.cpp`

## 2. 覆盖矩阵（做了什么、结论）

方法：同一份语义探针分别用 **`-std=c++98` + `<cxx14/utility/...>`** 与 **`-std=c++14` + `<utility>/<functional>`** 编译运行，逐行 diff（`-Wall -Wextra -pedantic`，双方 0 warning）；元素类型覆盖 8 种形态（标量/指针/const/引用/类/嵌套 pair/std::pair/tag 载体）。

| 面 | 覆盖内容 | 探针 | 结果 |
|---|---|---|---|
| pair 默认构造 | 值初始化：int、double、指针、unsigned、std::string 元素 | probe1 | 与 std 逐值一致 |
| pair 二参构造 | 值/引用元素/`const` 元素/数组元素；引用元素写穿；嵌套 pair；tag 载体三形态（tag/tag、tag/值、值/tag、`pair<const Movable,int>`） | probe1/3/4/5 | 一致 |
| pair 拷贝/转换构造 | 隐式转换（long←int、float←double、引用→值、const 元素→值）、显式转换、`pair<int,int>←pair<int&,int&>`、`std::pair` 互操作（含 move-only 键载体） | probe1/3/5 | 一致 |
| pair 赋值 | 拷贝赋值、转换赋值、引用元素写穿、源/目标别名赋值、`(a=b)` 返回引用 | probe1/3/5 | 一致 |
| pair swap | 成员/非成员/自交换/引用元素/别名引用/嵌套 pair/class/union/数组（一维、二维、class 元素）/`operator&` 重载/异常注入 | probe1/3/5/6/7 | **2 处差异 → 缺陷 001/002**；其余一致 |
| pair 比较 | `==/!=/</>/<=/>=`、字符串、double NaN、指针、嵌套 pair、短路副作用 | probe1/2/3/6 | 一致 |
| pair get / tuple 接口 | `get<0>/get<1>` 可变/const、`const pair<int&,...>` 写穿、`get(tag)`（平凡/非平凡元素、move 后源对象）、`tuple_size`（含 cv 转发）、嵌套 | probe1/3 | 一致（`get(pair&&)`/`tuple_size<seq>` 属契约 B 载体，标准另有形态） |
| make_pair | 数组 decay、函数 decay、顶层 const decay、`reference_wrapper`（ref/cref）解包为 `T&/const T&`、ref(数组)、ref(函数)、双引用、char 族 | probe1/4/6 | 类型与运行期别名/值全一致 |
| exchange | int、std::string、指针、自交换（`x==new`）、`operator&` 重载、tag 载体/move-only、异常注入 | probe1/3/7 | 一致；tag 载体形态为契约 B 扩展（std 无对应签名，按等价语义比对 move 版） |
| 泛型 swap | 类类型（copy 路径）、tag 可移动类型（tag 三交换）、自交换、`operator&` 重载、指针数组、Movable 数组/二维数组 | probe3/4/6 | 一致 |
| integer_sequence 族 | N=0/1/5/64/255/16384/65536 的 `size`、`seq_at`（首/中/末）、`value_type`；`int/short/unsigned char/long` 值域；`make_integer_sequence`/`make_index_sequence`/`index_sequence_for`（0/1/3 元）；显式 typelist 编码 | probe2/4 | 值域与 std 逐值一致（N=16384/65536 为契约 B 的惰性编码，std 侧只比 size） |
| exchange/swap 异常安全 | `pair::swap`、`cxx14::swap`、pair tag 构造的异常注入；活对象计数 + ASan/LSan | probe7 | **无泄漏/无 double-destroy**（异常后状态有效，计数平衡；ASan/LSan clean） |
| `declval`/`forward`/`move`/`move_if_noexcept`/`piecewise_construct` | 可达性、载体形态、`piecewise_construct_t` 常量对象、`move` 对平凡/类/数组/const 的分派 | probe1/3 | 契约 B 载体语义下可用；无 std 对应运行期形态，未做运行期差分（语言限制） |
| rel_ops | 确认 `cxx14::rel_ops` 不存在（契约 D 类） | grep | 一致（未提供） |
| 目标边界（负向/契约 C/D） | get 越界、负长度/越界序列、`make_pair` move-only 拒绝、标量 swap 不参与（K3）、piecewise pair 构造 C 类、`pair<const,...>` 赋值 | 源码核对 + 既有负向用例清单 | 与契约一致；纯编译期，按口径不记 |

## 3. 与 std C++14 逐值差分结果（探针文件 → 输出 diff）

| 探针 | 内容 | 与 std 输出 diff | 说明 |
|---|---|---|---|
| probe1.cpp | pair 构造/赋值/swap/get/比较 + make_pair + exchange + piecewise | **0 行** | 完全一致 |
| probe2.cpp | integer_sequence 族值域 | 3 行 | 全是契约 B 扩展块（std 无 typelist 编码/`seq_at`），可比项 0 差异 |
| probe3.cpp | 嵌套引用 pair、tag 构造、get(tag)、union/Evil swap、exchange tag | 6 行 | **全部命中缺陷 001**（3 行 local/3 行 std）；其余一致 |
| probe4.cpp | make_pair ref(数组/函数)、大 N 序列、空 typelist | 8 行 | 全是 B 扩展块（std 侧打印占位），可比项 0 差异 |
| probe5.cpp | swap/赋值矩阵（引用/嵌套/类/std::pair 元素） | 2 行 | **1 行命中缺陷 001**（`pair<pair<int&,int>,int>` 变体）；其余一致 |
| probe6.cpp | volatile 元素、make_pair 双引用 swap、嵌套值 pair compare | **0 行** | 完全一致 |
| probe8_tuple.cpp | pair<tuple<int&>,int> / pair<tuple<tuple<int&>>,int> swap（库类型元素） | 2 行 | **命中缺陷 001**（tuple 自身 .swap 两侧一致，pair 包装后本库丢值） |
| probe7_exc.cpp | 异常注入 + 活对象计数 + ASan/LSan | 不适用 | 无泄漏/无崩溃；复现缺陷 002 的异常面 |

原始输出在 `hunt-reports/R2-HUNT-utility/out*.txt`，可直接 `diff outN_std.txt outN_local.txt` 复核。

## 4. 工具、环境与验证证据

| 项 | 内容 |
|---|---|
| 主编译器 | 本机 Ubuntu 26.04：g++ 15.2.0、clang++ 22.1.2 |
| std 差分 | 本库 `-std=c++98 -I .../src/include` vs std `-std=c++14`，逐行 diff（见 §3） |
| ASan/UBSan/LSan | `-O1 -g -fsanitize=address,undefined`：probe1/3/4/5/7 **全部 clean**（无泄漏、无 UBSan 报告）。注：本机存在注入库 `/opt/.trld/lib/libtr_inject64.so`，直接运行 ASan 程序会报 "ASan runtime does not come first"，需 `LD_PRELOAD=$(gcc -print-file-name=libasan.so)` 后运行（环境限制，非库问题） |
| clang 22.1.2 | probe1/3/4/5 编译运行输出与本机 g++ **完全一致** |
| g++ 4.4.7（centos6） | repro1/repro2 复现一致；probe1/3/5 编译运行输出与本机 **完全一致**（老编译器 `is_constructible` 近似档不影响这些运行期语义） |
| g++ 5.4.0（ubuntu16） | 同上，repro1/repro2 复现一致；probe1/3/5 输出与本机 **完全一致** |
| std 参考侧跨编译器 | centos6 `/usr/local/bin/g++-9 -std=c++14`、ubuntu16 `g++ 5.4 -std=c++14`、本机 `g++ 15.2 -std=c++14`：repro1/repro2 的 std 输出三者一致 |
| -m32 | 本机 `g++ -m32 -std=c++98`：probe1/3/5 输出与本机 64 位一致；repro1/repro2 缺陷在 -m32 下稳定复现 |
| 产品源码 | 零修改；探针/复现全部在 `/tmp/hunt-utility/` 与 `hunt-reports/R2-HUNT-utility/` |

## 5. 未记项（语言限制 / 纯编译期 / 契约已声明，按 spec §0 不记）

1. `pair` 移动构造/移动赋值（C++14 `=default` move）在 C++98 无右值引用不可表达 → 语言限制；本库以 tag 构造载体覆盖构造面（契约行 9–12 B 类）。
2. `get<I>(pair&&)` 仅提供 tag 载体形态（契约行 19 B），`tuple_size/tuple_element` 对序列编码为 B 类扩展。
3. `make_pair` 按值形参 → move-only 实参不可用（契约 K2，负向用例固定）。
4. `cxx14::swap` 对标量/指针/枚举不参与重载（契约 K3，负向用例固定）。
5. `pair` piecewise 构造 C 类不提供（契约 #23）；`rel_ops` D 类不提供（契约 #40）。
6. `declval<T>()` 返回 `T&`（K4）、`integer_sequence` 族形态（K5）等 B 类书面边界。
7. `pair<NoDef,int>` 默认构造约束差异（K1）。
8. `pair`/`tuple`/`array` 的 `tuple_size` cv 转发、`Seq_at` 越界诊断等纯编译期形状差异。
9. 缺陷 002 的同源 B2 面（move-only 元素 pair 不可 swap）为纯编译期不可观察，未单独计数。

## 6. 未解决 / 待 lead 裁定项

1. **缺陷 001 的修复归属**：pair 实现位于 `detail/container/pair.hpp`（容器支撑层，容器/智能指针共享），公开面在 utility 契约行 13/14；与 container 模块报告可能重合，请 lead 去重后统一修（修法与 R2-TUPLE-001 的“逐元素/成员 swap 优先”同思路，但 pair::swap 需按元素能力分派，不能只去引用一层）。
2. **缺陷 002 的契约定性**：`docs/test-contract/utility.md:36` 行 13 边界说明中的“三拷贝实现”是否构成“已声明的 B 边界” → 若构成，按 spec §0 该条降为不记；本报告判未声明。
3. MSVC / macOS 未复核（时间取舍）：两条缺陷均与标准语义相关、在 4 个 GCC 版本 + clang + -m32 上稳定复现，与编译器后端无关，判为平台无关；如需 MSVC 证据可后续补。
4. 90 分钟硬截止内未做的面：`_GLIBCXX_DEBUG`（utility 无容器语义，价值低）、多 TU ODR（`piecewise_construct` 内链接，std C++14 同样内链接，判非差异）、`declval`/`forward` 的编译期形状（按口径不记）。
