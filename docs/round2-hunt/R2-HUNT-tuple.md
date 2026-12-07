# R2-HUNT-tuple — tuple 模块 Round-2 blind hunt 报告

> 任务板：`task-17`（hunter-tuple）；认领 2026-12-07 11:04，交付 2026-12-07 11:32（90 分钟限内）。
> 口径：`docs/round2-hunting-spec.md`（只认 B1/B2/B3；语言限制、纯编译期差异不记；契约已有 B/C/D 边界不记）。
> 范围：`src/include/cxx14/tuple/tuple.hpp`（2875 行）、`src/tests/unit/tuple/**`（只读，未改）。
> 纪律：盲猎——未读 `第五轮bug审查.md`、未读 `reports/` 历史结论；仅读 `TEAM-CONTEXT.md`、hunting spec、`docs/test-contract/tuple.md`、`docs/cxx14差分-02-STL.md`。
> 产品源码与既有测试零修改；实验代码/证据全部在 `hunt-reports/tuple-r2/`（清单见 §7）。

## 0. 结论摘要

| 分类 | 运行期可见（计入） | 编译期显现接口缺口（单独列示，见 §3） |
|---|---|---|
| **B1 背离 std** | **2**（P1×1、P3×1） | 0 |
| **B2 接口缺失** | 0 | 2（P3×2） |
| **B3 接口行为有误** | 0 | 2（P3×2） |

- **最严重发现**：`tuple<tuple<int&>>`（元素为“含引用成员的嵌套 tuple”）的 `swap` **丢值**，与 std 运行结果不一致（P1/B1，见 R2-TUPLE-001）。x86-64 / `-m32` / gcc 15.2 / gcc 5.4 / gcc 4.4.7 全部复现；ASan/UBSan 无报告（是逻辑错值，不是 UB）。
- 其余 4 条为“std 可编译、cxx14 编译失败”的接口缺口（P3），按任务口径属编译期显现，单列供 lead 裁决，未混入运行期计数。
- 覆盖面内运行期语义与 std C++14 **逐值一致**：构造/赋值/转换/pair/tag 移动、`get<I>`/`get<T>`、`tuple_size`/`tuple_element`（含 cv/引用）、`make_tuple` decay、`tie`/`ignore`/`forward_as_tuple`、`tuple_cat` 全 54 组合、比较六件套（含短路计数/嵌套/NaN/引用）、`swap` 0~8 元（ADL 定制/引用/自交换）、异常安全（构造/拷贝/赋值/转换/swap/cat/比较抛异常）、布局/EBO/空元素地址、`tuple<>` 特化。
  - 差分探针输出：主探针 330 行逐行 diff 仅 2 处 = R2-TUPLE-002；移动探针 16 场景仅 1 处差异 = “自移动赋值”（标准未指定，不计，见 §4）；第二探针 23 场景、嵌套引用探针 9 场景、扩展探针 9 场景除 R2-TUPLE-001 外全部一致。

## 1. 覆盖范围与方法

### 1.1 测试面（全部落地为双标准逐值差分：cxx14 `-std=c++98` vs `std::` `-std=c++14`）

| 簇 | 覆盖内容 |
|---|---|
| 构造 | 0~8 元默认/逐元素/隐式 1 元/拷贝/转换拷贝/嵌套/pair 构造/pair tag 载体/tag 移动构造/const 元素 |
| 赋值 | 拷贝/自赋值/转换赋值/嵌套/引用元素写穿/引用别名赋值/pair 赋值/tag 移动赋值/转换移动赋值/8 元转换赋值 |
| get | `get<I>` 0~7 取值/写入/地址身份/const tuple/`get<I>(tag<tuple>)`；`get<T>` 唯一类型（含 cv 元素、引用元素、const tuple）、嵌套 tuple 按类型取 |
| traits | `tuple_size` 0~8/const/volatile/const volatile；`tuple_element`（含 const/volatile tuple、引用元素保留引用） |
| 创建 | `make_tuple` 0~8（衰减：数组/字符串字面量/const 保留/函数指针/enum/左值拷贝）、`tie` 0~8 + `ignore` + 写穿、`forward_as_tuple` 0~1/8 引用身份、`tuple_cat` 单源 9 + 双源 45（含空源）+ 引用写穿/const 保留/嵌套/同源两次 |
| 比较 | 0~8 元 × `== != < > <= >=`；首/中/末元素差异；异类型同元数（int vs long、short vs long）；嵌套；char/bool/double(NaN)；引用 tuple vs 值 tuple；短路计数（`==`/`<` 调用次数）；比较抛异常传播 |
| swap | 成员/自由 0~8 元；引用元素交换写穿；自交换；ADL 定制 swap 计数；move-only（unique_ptr）swap；嵌套 tuple；引用+值混合；swap 抛异常 |
| 异常安全 | 元素构造抛（2nd copy）/拷贝构造抛/拷贝赋值抛/转换赋值抛/转换构造抛（conversion 抛）/`tuple_cat` 元素拷贝抛/比较抛/swap（ADL swap 抛）；构造计数/析构计数逐值对比 |
| move/tag | 用 `cxx14::vector<int>`/`cxx14::unique_ptr` 对 `std::vector`/`std::unique_ptr` 做差分：移动构造/移动赋值/嵌套/引用元素身份/const 源/8 元/tag 参与 pair 互操作/移动后复用；`make_tuple` 与 tag |
| 布局 | `sizeof`：0 元、单元素、多元素、空元素 EBO、同名空元素地址互异（2/3 个）、嵌套空 tuple EBO、cv 空元素（发现 R2-TUPLE-002）、`tuple<const int>` |
| 其它 | `tuple<>` 特化：默认/拷贝/赋值/比较/swap；pair 互操作（构造/赋值/tag）；`ignore` 全占位；`tie() = tuple<>()`；引用的默认构造（两侧均拒绝） |

### 1.2 工具与平台

| 用途 | 命令/环境 |
|---|---|
| 主力差分 | 本机 g++ 15.2.0 x86-64；`g++ -std=c++98 -O0 -I <repo>/src/include x.cpp` vs `g++ -std=c++14 -O0 -DUSE_STD x.cpp`，运行后 `diff -a -u` 逐行比对 |
| 动态检查 | `-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer`，两侧均跑（主探针 330 场景）；`ASAN_OPTIONS=verify_asan_link_order=0`（本机 asan 链接顺序环境问题，非代码问题） |
| 32 位 | 本机 `g++ -m32`（-std=c++98 / -std=c++14 两侧），逐值 diff |
| 老编译器 | `ssh ubuntu16`（gcc 5.4.0，两侧 c++98/c++14）；`ssh centos6`（gcc 4.4.7 跑 cxx98；devtoolset-9 gcc 9.1.1 跑 std C++14 对照）；源目录 `~/tmp` 外 `/tmp/th`（拷贝当前 `src/include` 快照，非本机 `/tmp` 交付物） |
| 判读 | `docs/test-contract/tuple.md` 42 行契约（A/B/C/D）+ §2 已知差异 K1~K5 |

### 1.3 差分结果总览（可作为“未发现其它缺陷”的证据）

| 探针 | 场景/输出规模 | 差异 |
|---|---|---|
| `diff.cpp`（主） | 330 行输出（构造/赋值/get/traits/创建/比较/swap/异常/布局/cat 矩阵/比较矩阵/swap 矩阵） | 仅 2 处 = `sizeof(tuple<const/volatile E,int>)`（R2-TUPLE-002）；其余 328 行逐字节一致 |
| `diff_move.cpp` | 16 场景（vector/unique_ptr 移动/swap/转换移动/tag） | 仅“tuple 自移动赋值”1 处；属标准未指定，不计（§4） |
| `diff2.cpp` | 23 场景（tag/pair/嵌套/get<T>/混合 cat/混合 swap/8 元转换/异常/别名） | 0（`F_cat` 处双方均 0，为探针自身断言写法问题，非实现差异） |
| `refswap2.cpp` | 9 场景（嵌套引用 tuple swap/赋值/移动） | 5 处 = R2-TUPLE-001；其余（赋值/移动/直接引用 swap）一致 |
| `more.cpp` | 9 场景（8 元含嵌套引用元素 swap/自交换/移动/cat 嵌套引用） | 1 处 = R2-TUPLE-001；其余一致 |
| `final_checks.cpp` | 比较抛异常/同源 cat 别名/数组元素 swap | 0 |

## 2. 运行期缺陷清单（计入 B1/B2/B3）

### R2-TUPLE-001（P1 / B1）嵌套“含引用成员 tuple”元素 swap 丢值（与 std 运行结果不一致）

- **现象**：外层 tuple 的元素本身是含引用成员的 tuple（如 `tuple<tuple<int&>>`）时，`swap`（成员/自由均中）后被引用对象的值与 std 不一致——std 会穿透到最内层对引用 referent 做交换（`a=2,b=1`），本库搬空了 tag 三移动路径导致 `a=2,b=2`（b 原值 1 丢失）。
- **最小复现**（`hunt-reports/tuple-r2/r1_nested_ref_swap.cpp`）：

```cpp
#include <cxx14/tuple/tuple.hpp>
#include <cstdio>
int main() {
    int a = 1, b = 2;
    cxx14::tuple<int&> ra(a), rb(b);
    cxx14::tuple<cxx14::tuple<int&> > t(ra), u(rb);
    t.swap(u);
    std::printf("a=%d b=%d\n", a, b);
    return 0;
}
```

- **复现命令**：
  - cxx14 侧：`g++ -std=c++98 -I /home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include r1_nested_ref_swap.cpp -o r1c && ./r1c`
  - std 对照（同语义，`r1_std.cpp`）：`g++ -std=c++14 r1_std.cpp -o r1s && ./r1s`
- **实际输出（cxx14）**：`a=2 b=2`
- **std 输出**：`a=2 b=1`
- **同类变体（全部复现，cxx14 均 `a=2 b=2`，std 均 `a=2 b=1`）**：
  - 自由 `swap(t,u)`（unqualified + ADL）；
  - 元素为 `tuple<int&,int>`、`tuple<tuple<int&>,int>`、8 元 tuple 中第 7 位是 `tuple<int&>`；
  - 三层嵌套 `tuple<tuple<tuple<int&>>>`；
  - `t.swap(u)` 后从 `get<0>(get<0>(t))`/`get<0>(get<0>(u))` 读到的值也不同（std `2/1`，cxx14 `2/2`）。
  - 对照：直接 `tuple<int&>` 之间 swap 一致（`a=2,b=1`）；不含引用的嵌套 `tuple<tuple<int>>` swap 一致；`tuple<tuple<int&>>` 的拷贝赋值/移动/cat/比较均一致——**仅 swap 家族中**。
- **平台证据**（全部复现，值为 `a=2 b=2`）：本机 g++ 15.2.0 x86-64；本机 `-m32`；`ubuntu16` gcc 5.4.0；`centos6` gcc 4.4.7。ASan+UBSan 运行同一复现：`ASAN_OPTIONS=verify_asan_link_order=0 ./rs_asan` → 仅输出 `R1 a=2 b=2`，无 ASan/UBSan 报告（说明不是越界/UB，是逻辑错值）。
- **分类**：**B1 背离 std**（同场景运行效果与 C++14 `std::` 不一致）。
- **契约是否已声明**：**未声明**。`docs/test-contract/tuple.md:60`（行 19 成员 swap）声明 A 类“逐元素交换；引用元素交换被引用对象值”；`:63`（行 22 布局/嵌套）声明嵌套 tuple A；`:64`（行 23 引用元素）A 类。契约没有把“嵌套 tuple 含引用元素时的 swap”列为 B 类边界（K1~K5 均不涉及 swap），故应视为实现不符。
- **严重度理由**：swap 后一个 referent 的值被另一个覆盖（`b: 2→2`，原值 1 丢失），属“运行结果错误/数据丢失”，按本任务 P1 口径登记；影响面为“嵌套 + 引用元素”的较窄形态，无内存安全问题、无崩溃。
- **备注（非交付要求）**：根因方向在 `tuple.hpp:385-395` 的 `tuple_swap_impl` 分派——凡元素类型“有 tag 移动构造”就整体走 `move_detail::swap_one` 的 tag 三移动 swap；对 `tuple<int&>` 这类 **tag 移动赋值是“写穿引用”而非搬运值** 的聚合体，三移动 swap 不满足交换语义。std 对 tuple 元素的 swap 是 ADL → tuple 自由 `swap` → 成员 swap → 逐元素（引用元素用 `std::swap` 交换 referent 值）。

### R2-TUPLE-002（P3 / B1）const / volatile 空元素未做 EBO，`sizeof` 与 std 不一致

- **现象**：空类元素加 cv 限定时，本库 `__empty_not_final` 显式排除 const/volatile（`tuple.hpp:325-331`），std（libstdc++）对 `const/volatile` 空类仍做 EBO，导致 `sizeof(tuple<const Empty,int>)` 由 std 的 4 变 8。
- **最小复现**（`hunt-reports/tuple-r2/r2_ebo.cpp`）：

```cpp
#include <cxx14/tuple/tuple.hpp>
#include <cstdio>
struct E {};
int main() {
    std::printf("tuple<E,int>=%d tuple<const E,int>=%d tuple<volatile E,int>=%d tuple<const volatile E,int>=%d\n",
        (int)sizeof(cxx14::tuple<E, int>),
        (int)sizeof(cxx14::tuple<const E, int>),
        (int)sizeof(cxx14::tuple<volatile E, int>),
        (int)sizeof(cxx14::tuple<const volatile E, int>));
    return 0;
}
```

- **复现命令**：`g++ -std=c++98 -I <repo>/src/include r2_ebo.cpp -o r2c && ./r2c`；std 对照 `g++ -std=c++14 r2_std.cpp -o r2s && ./r2s`
- **实际输出（cxx14）**：`tuple<E,int>=4 tuple<const E,int>=8 tuple<volatile E,int>=8 tuple<const volatile E,int>=8`
- **std 输出**：`tuple<E,int>=4 tuple<const E,int>=4 tuple<volatile E,int>=4 tuple<const volatile E,int>=4`
- **平台证据**：本机 g++ 15.2.0 x86-64、`-m32`、`ubuntu16` gcc 5.4.0 / `centos6` devtoolset-9（std14 对照）结果一致；另 `sizeof(tuple<const tuple<>, int>)` 同为 8 vs std 4。
- **分类**：**B1 背离 std**（可观察布局值不同）。
- **契约是否已声明**：**未声明**。`docs/test-contract/tuple.md:63`（行 22）把“布局 / EBO（可观察布局）”定为 **A 类**，但边界只列了 `tuple<Empty,int> == sizeof(int)` 与 MSVC 传统布局（K4，`:101`）；const/volatile 空元素未列入任何 B/C/D 边界。按契约 §5“未提及 → 以 std C++14 行为为准”应等价。
- **严重度理由**：P3——仅影响 `sizeof`/布局（性能/ABI 形态），不影响取值、不造成内存错误或 UB；同时 std 标准本身不强制 EBO，本库契约把它列为 A 类可观察布局，故按契约口径记 P3。

## 3. B 类接口缺口（编译期显现——按任务“纯编译期差异不记”的从严口径单独列示，未计入 §0 运行期计数；供 lead 裁决）

> 以下 4 条均为“std C++14 可编译运行、cxx14 侧编译失败”，属标准要求且 C++98 可表达；不是报错文本差异，而是 API 不可用。若 lead 按 B2/B3 全口径计，则整体计数为 B1=2 / B2=2 / B3=2。

### R2-TUPLE-003（P3 / B3）元组元素为 `pair` 时 swap 编译失败（ADL swap 二义）

- **现象**：`tuple<pair<int,int>>` 的成员/自由 swap 无法编译：`tuple_swap_impl` 走 ADL 兜底 `::cxx14_tuple_swap_detail::adl_swap`，其中 `using ::std::swap` 与 ADL 找到的 cxx14 泛型 `cxx14::swap(T&,T&)`（`move/move.hpp:982`）二义。
- **最小复现**（`r3_pair_elem_swap.cpp`）：`cxx14::tuple<cxx14::pair<int,int> > a(p), b(q); a.swap(b);`
- **命令**：`g++ -std=c++98 -I <repo>/src/include r3_pair_elem_swap.cpp`；std 对照 `-std=c++14 r3_std.cpp`
- **实际**：`error: call of overloaded 'swap(cxx14::pair<int, int>&, cxx14::pair<int, int>&)' is ambiguous`（candidate: `std::swap(_Tp&,_Tp&)` vs `cxx14::swap(T&,T&)`）
- **std 输出**：编译运行 OK，`a=(3,4) b=(1,2)`
- **分类**：B3（接口存在但不可用）；**契约**：`:60` 行 19 成员 swap A、`:61` 行 20 自由 swap A 未声明 pair 元素边界；`tuple<tuple<>>`、`tuple<array>` 元素 swap 反而可用，说明派发口径不一致。

### R2-TUPLE-004（P3 / B2）`tuple_cat` 不支持 tuple-like 源（`pair` / `array`）

- **现象**：C++14 [tuple.creation]/8 `tuple_cat` 对任意 tuple-like（有 `tuple_size`/`tuple_element`/`get`，如 `pair`、`array`）成立；本库只提供 `tuple<>` 源重载，`tuple_cat(pair)`、`tuple_cat(array)` 编译失败。
- **最小复现**（`r4_tuple_cat_pair_array.cpp`）：`cxx14::tuple<int,int> t = cxx14::tuple_cat(p);` / `... = cxx14::tuple_cat(arr);`
- **命令**：`g++ -std=c++98 -I <repo>/src/include r4_tuple_cat_pair_array.cpp`；std 对照 `-std=c++14 r4_std.cpp`
- **实际**：`error: no matching function for call to 'tuple_cat(cxx14::pair<int, int>&)'`（array 同）
- **std 输出**：`1 2 3 4`（编译运行 OK）
- **分类**：B2（应提供接口缺失、C++98 可表达；`pair`/`array` 的 tuple 接口本库已有，见契约行 27 `:68`）；**契约**：`:59` 行 18 只描述 tuple 源 54 组合，未声明 pair/array 源为 C/D 类边界；`docs/cxx14差分-02-STL.md` 亦无该边界。

### R2-TUPLE-005（P3 / B2）`tuple<>`（0 元特化）缺 tag 移动构造/移动赋值

- **现象**：库约定以 `cxx14::move(t)`（`tag<tuple>` 载体）表达移动；`class tuple<>` 显式特化（`tuple.hpp:1836-1842`）只声明了成员 swap，无 `tuple(const tag<tuple<>>&)` / `operator=(const tag<tuple<>>&)`，因此 0 元 tuple 的移动构造/移动赋值不可用（std 可）。
- **最小复现**（`r5_empty_tuple_move.cpp`）：`cxx14::tuple<> b(cxx14::move(a));` 与 `c = cxx14::move(b);`
- **命令**：`g++ -std=c++98 -I <repo>/src/include r5_empty_tuple_move.cpp`；std 对照 `-std=c++14 r5_std.cpp`
- **实际**：`error: no matching function for call to 'cxx14::tuple<>::tuple(... tag<cxx14::tuple<> > ...)'`
- **std 输出**：`ok`
- **分类**：B2；**契约**：`docs/test-contract/tuple.md:42` 行 1 对 `tuple<>` 列了“默认/拷贝构造、拷贝赋值、成员 swap、比较”，**未列移动**（也未列 C/D 边界）；`:48` 行 7 把 tag 移动构造/赋值定义为 B 类载体约定，但 0 元特化未实现该约定。

### R2-TUPLE-006（P3 / B3）转换拷贝构造无条件 `explicit`，std 合法的 copy-initialization 编译失败

- **现象**：C++14 `tuple` 的转换拷贝构造按 `is_convertible<const Ui&, Ti>` 条件 explicit；本库 1~8 元转换构造全部硬编码 `explicit`（`tuple.hpp:1444/1466/1488/1510/1532/1554/1576/1598`），导致 `tuple<int> v = tie(a);`、`tuple<long,double> w = make_tuple(1,2.5);` 这类 std 合法写法编译失败（直接初始化 `tuple<int> v(tie(a));` 可用）。
- **最小复现**（`r6_convert_copyinit.cpp`）：
```cpp
int a = 3;
cxx14::tuple<int> v = cxx14::tie(a);
cxx14::tuple<long, double> w = cxx14::make_tuple(1, 2.5);
```
- **命令**：`g++ -std=c++98 -I <repo>/src/include r6_convert_copyinit.cpp`；std 对照 `-std=c++14 r6_std.cpp`
- **实际**：`error: no matching function for call to '_Head_base<0, int, false>::_Head_base(const tuple<int&, ...>&)'`（转换构造被 explicit 挡在 copy-init 外）
- **std 输出**：`3 1 2.5`
- **分类**：B3（接口存在但 std 合法形态不可用；仅编译期）；**契约**：`:47` 行 6 声明“转换拷贝构造/转换拷贝赋值（同元数 1~8 元）”为 **A 类**、要求“逐元素隐式转换”，未声明 explicit 边界。

## 4. 非缺陷 / 已声明边界（不计入计数，避免误报）

| 项 | 说明 |
|---|---|
| 自移动赋值 `a = move(a)` | `tuple<vector<int>,int>`：std（libstdc++ C++14）把 vector 置空（`[]`），本库保留 `[1,2]`。标准对 moved-from 自赋值未规定，且本库结果更保守；**不记**。 |
| `make_tuple` 返回含 move-only 元素的 tuple | `tuple<unique_ptr<int>> t = make_tuple(move(p));` 在 C++98 无法表达（函数按值返回 + 无移动构造/无保证消除），属**语言限制**（§0），不是 make_tuple 缺陷。 |
| `forward_as_tuple(右值)`、`tuple_cat(右值源)`、`get<T>(右值 tuple)` | 契约 K1/K2/K3（`:98-100`）已声明 C++98 无右值引用的 B 类边界，未记。 |
| `sizeof(tuple<Empty,Empty>)` 平台差异 | 契约 K4（`:101`）已声明 MSVC 传统布局差异；本机 GCC 两侧一致（2）。 |
| allocator-extended 构造 / `apply` / initializer_list / piecewise tuple | 契约 C/D 类（`:71-73`），两侧一致不提供，未记。 |
| 引用 tuple 默认构造、`tuple<void>`、`get<I>` 越界、`get<T>` 歧义/缺失、元数 >8、`tuple_cat` 3 源/总元数 9、`forward_as_tuple` 右值、`tuple<int&>` 右值绑定 | 契约 A 约束/B 边界/负向清单（`:79-82`、`:74-78`）；两侧同为编译期拒绝，未记。 |
| 构造/析构顺序、异常安全计数 | 元素构造按“逆序（尾→头）”与 std 一致；构造抛/拷贝抛/赋值抛/转换抛/cat 抛/swap 抛/比较抛两侧计数与状态逐值一致；ASan/UBSan 无报告。 |
| 比较短路 | `==`/`<` 调用次数与 std 完全一致（第 k 元素定序后不再比较）。 |
| 引用写穿 / const 保留 | `get<I>` 地址身份、拷贝/赋值写穿、`tie` 写穿、`tuple_cat` 保留引用与 const、`tuple<const T>` 只读、`tuple<int&>` 拷贝不重绑定——全部与 std 一致。 |
| `tuple<>` 的默认/拷贝/赋值/比较/成员+自由 swap、空 tuple 地址 | 与 std 一致（仅 tag 移动缺口见 R2-TUPLE-005）。 |
| pair 互操作 | pair → tuple 构造/赋值/tag 移动载体两侧一致（仅“pair 作为 tuple 元素参与 swap”见 R2-TUPLE-003）。 |

## 5. 平台 / 工具证据（摘要）

| 平台 | 结果 |
|---|---|
| 本机 g++ 15.2.0 x86-64（`-O0` 主探针 + `-O1 -fsanitize=address,undefined`） | 差分仅 R2-TUPLE-001/002；ASan/UBSan 两侧均无 `ERROR`/`runtime error` |
| 本机 `g++ -m32`（两侧） | 差分同 x86-64（R2-TUPLE-001/002 复现） |
| `ubuntu16` gcc 5.4.0（cxx98 vs std c++14） | 差分同 x86-64（仅 R2-TUPLE-001/002；移动探针仅自移动 1 处） |
| `centos6` gcc 4.4.7（cxx98，输出与本机 gcc15 的 cxx98 输出逐字节一致）+ devtoolset-9 gcc 9.1.1（std14 对照） | 差分同 x86-64（仅 R2-TUPLE-001/002） |

## 6. 未覆盖 / 未解决项

1. **MSVC / macOS / ARM** 未跑（本任务环境只到 Linux/老 gcc；布局类 K4 与 R2-TUPLE-002 在 MSVC 上表现可能再不同，建议最终矩阵复核 `sizeof(cv 空元素)`）。
2. **负数/溢出/volatile 元素、allocator、异常规范** 未做系统覆盖（tuple 无分配器；`volatile` 元素 std 本身多数不可构造）。
3. 未做随机化 fuzz（以“54 组合 cat 矩阵 + 0~8 全比较/swap 矩阵 + 双标准逐值差分”代替）；已覆盖的语义面无内存类缺陷（ASan/UBSan 空报告）。
4. R2-TUPLE-001 影响面已探明到“嵌套聚合 + 引用元素 + swap”形态；未穷举 pair/array 作为中间层（受 R2-TUPLE-003 编译失败遮蔽）。

## 7. 复现材料清单（`/home/wpx/桌面/tmp/cxx14-local/hunt-reports/tuple-r2/`）

| 文件 | 用途 |
|---|---|
| `r1_nested_ref_swap.cpp` / `r1_std.cpp` | R2-TUPLE-001 最小复现（cxx14 / std 对照） |
| `r2_ebo.cpp` / `r2_std.cpp` | R2-TUPLE-002 最小复现 |
| `r3_pair_elem_swap.cpp` / `r3_std.cpp` | R2-TUPLE-003 |
| `r4_tuple_cat_pair_array.cpp` / `r4_std.cpp` | R2-TUPLE-004 |
| `r5_empty_tuple_move.cpp` / `r5_std.cpp` | R2-TUPLE-005 |
| `r6_convert_copyinit.cpp` / `r6_std.cpp` | R2-TUPLE-006 |
| `diff.cpp` / `diff_move.cpp` / `diff2.cpp` / `refswap.cpp` / `refswap2.cpp` / `more.cpp` / `final_checks.cpp` | 双标准差分探针（`-DUSE_STD` 切 std；否则 cxx14） |
| `out_*.txt` / `d*.txt` / `mo*.txt` / `ro*.txt` / `o2*.txt` / `moreo_*.txt` | 差分输出与 diff 证据（对应 §1.3） |

> 全部命令均可直接重放；repo 基线为本地 `~/桌面/tmp/cxx14-local/on_cxx98`（含其他 hunter 已合入的修复，tuple 相关文件哈希以实际为准）。
