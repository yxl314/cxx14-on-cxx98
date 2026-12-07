# R2-HUNT · type_traits 模块盲猎报告

- 任务：task-19（Round-2 盲猎，type_traits）
- 猎手：hunter-traits
- 日期：2026-12-07
- 范围：`src/include/cxx14/type_traits/**`（公开头 `type_traits/type_traits.hpp` 4560 行 + 私有 `detail/variadic_pp_include.hpp`）、
  相关平台层 `detail/platform/compiler/{attributes,type_traits_probe}.hpp`（仅用于判定 i386/老编译器条件编译路径的行为，产品源码未改）。
- 实验代码：`hunt-reports/type_traits/`（本报告内所有 `.cpp` 均可独立编译；原始 scratch 亦在 `/tmp/tt-hunt/`）。
- 纪律：未读 `第五轮bug审查.md`、未读 `reports/` 历史结论；仅读契约 `docs/test-contract/type_traits.md`（下称「契约」）。
  产品源码与既有测试只读。

## 0. 结论摘要（先看这个）

| 编号 | 严重度 | 分类 | 一句话 | 平台 | 契约 |
|---|---|---|---|---|---|
| R2-type_traits-001 | P2 | **B3** | `alignment_of<抽象类>` / `alignment_of<const 抽象类>` 及 `aligned_union<Len, 抽象类>` 在 **i386（-m32）** 上**硬编译错误**（探针结构体不能有抽象类成员）；std 有明确运行期常量值（i386 下 =4），x86_64 上本库正常返回 8 | i386（GNU/Clang 全部版本） | B33/B32 未声明此限制（std 允许抽象类作为 alignment_of 实参） |
| R2-type_traits-002 | P2（口径待裁决） | **B3** | 无 `__is_convertible`/`__is_constructible` 内建的老编译器（GCC 4.4–12、老 Clang）上，`is_convertible<int, P>`（P 有私有/保护转换构造）、`is_convertible<S,int>`（私有转换运算符源）、歧义转换目标 → **硬编译错误**；`is_constructible<P,int>` 同形（GCC 4.4–9 档同样硬错误）。契约 §2.2/§7 #10 明文保证「风险形态宽判真、**绝不硬错误**」 | GCC 4.4.7 / 5.4 / 9.1、clang 3.4.2 / 3.8（有内建的新编译器正常：g++15/clang22 返回 0 = std） | §2.2 #1–#4、§7 #10「绝不硬错误」**声明了不应硬错误**，实现与之矛盾；头注释自述「残余边界」但契约未登记 |

**计数：B1 = 0，B2 = 0，B3 = 2**（其中 002 严格按 hunting-spec §0 属「编译期失败」；契约明文承诺不硬错误，故按 B3 候选登记，是否计入由 lead 裁决。若剔除 002，则 B3 = 1）。

**未计缺陷的边界核对（§5 契约对照后判定为已声明/标准 UB 域，详见 §4）**：
- `aligned_storage<Len>`（单参默认 Align）在 i386 下对齐=4、`sizeof`=4/8/16，而 std（libstdc++ 9/15）为 16 —— 契约 B31 已声明「跨编译器对齐属性口径不一致」，不计缺陷（但契约未写 i386 默认档差异，见 §4.1）。
- 线索 P4（i386 `alignment_of<double>=4`）：核查结论 **本库正确、无缺陷**；旧 libstdc++（g++5.4）在同一 i386 下给 8，属参考侧旧值（见 §4.2）。
- `is_convertible<int, RefHolder>`（ctor 形参 `int&`）老编译器假阳性、`is_convertible<私有基类*, 基类*>` 假阳性：C++98 declval 左值/访问检查限制，§2.2/头注释已声明，不计。
- 契约 §2.2 #2 声称「g++15.2 内建档 `is_copy_constructible<Der>`=0」与实测（=1）不符 —— 契约文字问题，非产品缺陷（§4.3）。
- 析构族/nothrow 族在 GCC 无内建档的假阴性 —— 契约 §7 #5/#6 已声明，不计。

---

## 1. 缺陷清单

### R2-type_traits-001（P2 / B3）i386 上 `alignment_of<抽象类>` 与 `aligned_union<Len, 抽象类>` 硬编译错误

- **现象**：`-m32` 编译时，`cxx14::alignment_of<Abstract>::value`（Abstract 为含纯虚函数的完整抽象类）触发**硬编译错误**；
  同一份代码 `std::alignment_of<Abstract>::value` 正常编译且等于 4（i386 ABI 对齐）。`const Abstract` 形态、
  以及 `aligned_union<1, Abstract>::type` 同样硬错误。x86_64 下本库正常（返回 8，等于 std）。
- **最小复现**（`hunt-reports/type_traits/al_abs.cpp`，单 TU 自足）：

```cpp
#include <cxx14/type_traits/type_traits.hpp>
#include <cstdio>
struct Abstract { virtual void f() = 0; };
int main()
{
    std::printf("alignment_of<Abstract> = %lu\n",
        (unsigned long)cxx14::alignment_of<Abstract>::value);
    return 0;
}
```

- **复现命令**：

```
g++ -m32 -std=c++98 -I /home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include al_abs.cpp -o al_abs
```

（对照 std：`g++ -m32 -std=c++14 al_i386_std.cpp`，其中打印 `std::alignment_of<Abstract>::value`）

- **对照实测（同一份 `al_abs.cpp`）**：
  - `-m32`（g++15.2 / g++9.1 / g++5.4 / clang22）：**编译失败**（`attributes.hpp:93`，见下）。
  - x86_64（g++15.2 / g++4.4.7 / g++5.4）**均正常输出**：
    `alignment_of<Abstract> = 8`、`alignment_of<const Abstract> = 8`、`alignment_of<PureDtor> = 8`、`aligned_union<1,Abstract> size=8`
    （与 x86_64 std 的 8 一致）→ 证明是 **i386 条件编译路径专属**缺陷。

- **实际输出**（逐字，g++15.2 本机与 centos6/g++9.1、ubuntu16/g++5.4 同）：

```
.../src/include/cxx14/detail/platform/compiler/attributes.hpp:93:5: error: cannot declare field
 'cxx14::detail::platform::compiler::alignof_abi<Abstract>::probe::__cxx14_alignof_value'
 to be of abstract type 'Abstract'
```

clang 22（`clang++ -m32`）逐字：

```
.../attributes.hpp:93:5: error: field type 'Abstract' is an abstract class
```

进阶形态（`al_i386_cxx.cpp`，逐个 `-DC1..C7` 编译）实测结果：

| 形态 | i386 本库 | i386 std（g++15 / g++9） | x86_64 本库 |
|---|---|---|---|
| `alignment_of<Abstract>` | 硬错误（attributes.hpp:93） | 4 | 8 |
| `alignment_of<const Abstract>` | 硬错误 | 4 | 8 |
| `alignment_of<PureDtor>`（纯虚析构抽象类） | 硬错误 | 4 | 8 |
| `aligned_union<1, Abstract>::type` | 硬错误 | size=4、align=4 | size=8 |
| `alignment_of<int&>` / `<const int&>` | 4 | 4 | 8 |
| `alignment_of<RefHolder>`（引用成员类） | 4 | 4 | 8 |
| `alignment_of<double>` | 4 | 4 | 8 |

- **std 输出**（i386，g++15.2 `-m32 -std=c++14`；centos6 g++9.1 `-m32 -std=c++14` 同值）：

```
alignment_of<Abstract>=4
alignment_of<const Abstract>=4
alignment_of<int&>=4
alignment_of<const int&>=4
alignment_of<void()>=1        ←（函数类型属标准 UB 域/扩展，见 §4.4，不计）
aligned_union<1,Abstract> size=4 align=4
```

- **分类**：B3（接口存在、std 有定义的运行期常量值，但 i386 条件编译路径上无法实例化）。
- **契约是否已声明**：**未声明**。契约 B33（`docs/test-contract/type_traits.md:129`）只写
  「`__alignof__`；`void` 等非法类型负向拒绝」，抽象类是**合法完整对象类型**、std 接受；
  B32（`:128`）要求 Ts 为「完整对象类型」，抽象类满足，未声明排除。
  头文件注释（`type_traits.hpp:4305-4307`）声称「T 是完整对象类型（void/函数/不完整类型为硬错误，与 std 一致）」，
  抽象类不在其排除列表 → 与实现矛盾（i386 路径额外拒绝抽象类）。
- **影响/根因提示（不要求，仅辅助复核）**：i386 分支用「`char` 前缀 + T 成员」探针 `alignof_abi<T>::probe`
  （`detail/platform/compiler/attributes.hpp:85-95`）反推 ABI 对齐；探针不能含抽象类/函数类型成员。
  `aligned_buffer.hpp:44`、`container/list.hpp:264`、`container/forward_list.hpp:222` 均以
  `alignment_of<_Tp>`/`CXX14_ALIGNOF(_Tp)` 参与实例化，i386 上若 T 为抽象类同样被牵连（容器场景不可构造抽象对象，
  影响面小，但接口本身可用性被破坏）。
- **为何既有测试没抓到**：`src/tests/unit/type_traits/core_test.cpp:111-179` 的 alignment 矩阵只测标量/具体类
  （`core_poly` 是具体多态类），未覆盖抽象类；且 i386 组（`ubuntu26-gcc32-O2`）只做编译运行不覆盖该形态。
- **备注**：同族但**不计**的形态：`alignment_of<void()>`（函数类型）i386 本库硬错误、std(GCC) 返回 1 ——
  标准要求 alignment_of 实参为完整对象类型，函数类型属 UB 域，且契约/头注释已声明「函数类型硬错误」，
  仅「与 std 一致」表述不准确（见 §4.4）。`alignment_of<int[][3]>`（未知边界数组）两侧均硬错误。

---

### R2-type_traits-002（P2，口径待裁决 / B3 候选）无内建老编译器上 is_convertible / is_constructible 对私有/保护转换构造、私有转换运算符、歧义转换硬编译错误

- **现象**：当目标类有**私有/保护转换构造函数**（非基类关系）、或源类有**私有转换运算符**、或转换**歧义**时，
  `is_convertible` 在无 `__is_convertible` 内建的老编译器上**硬编译错误**（不是返回 true/false）；
  `is_constructible<T, Arg>` 在无 `__is_constructible` 内建档（GCC 4.4–9）同形硬错误。
  契约 §2.2 #1–#4 与 §7 #10 明文承诺老编译器路径「宽判真、**绝不硬错误**」。
- **最小复现**（`hunt-reports/type_traits/bug_conv.cpp`）：

```cpp
#include <cxx14/type_traits/type_traits.hpp>
#include <cstdio>
struct P { private: P(int); public: P(); };
int main()
{
    std::printf("%d\n", (int)cxx14::is_convertible<int, P>::value);
    return 0;
}
```

- **复现命令与实测（逐字）**：

| 机器 / 工具链 | 命令 | 实际输出 |
|---|---|---|
| centos6 g++4.4.7 | `g++ -std=c++98 -I include bug_conv.cpp` | `bug_conv.cpp:3: 错误：‘P::P(int)’是私有的` → 编译失败 |
| centos6 g++9.1.1 | `/usr/local/bin/g++-9 -std=c++98 -I include bug_conv.cpp` | `.../type_traits.hpp:2027:30: error: ‘P::P(int)’ is private within this context` → 编译失败 |
| ubuntu16 g++5.4 | `g++ -std=c++98 -I include bug_conv.cpp` | `.../type_traits.hpp:2027:30: error: ‘P::P(int)’ is private` → 编译失败 |
| centos6 clang3.4.2 | `clang++ -std=c++98 -I include bug_conv.cpp` | `.../type_traits.hpp:2027:31: error: calling a private constructor of class 'P'` → 编译失败 |
| ubuntu16 clang3.8 | 同上 | `.../type_traits.hpp:2027:31: error: calling a private constructor of class 'P'` → 编译失败 |
| 本机 g++15.2 | `g++ -std=c++98 -I include bug_conv.cpp` | `is_convertible<int,P> = 0`（通过，=std） |
| 本机 clang22 | 同上 | `is_convertible<int,P> = 0`（通过，=std） |

- **std 输出**（`g++ -std=c++14 bug_conv_std.cpp`，各机一致）：

```
is_convertible<int,P> = 0
is_constructible<P,int> = 0
```

- **同族形态实测**（`hunt-reports/type_traits/risky.cpp`，逐个 `-DR1..R12`；ubuntu16 g++5.4，`-std=c++98`）：

| 形态 | 本库 g++5.4 | std C++14 | 说明 |
|---|---|---|---|
| `is_convertible<int, PrivCtorFromInt>` | **硬错误**（`‘…(int)’ is private`） | 0 | R1 |
| `is_convertible<int, ProtCtorFromInt>` | **硬错误**（protected） | 0 | R2 |
| `is_convertible<PrivConvOp, int>`（私有 `operator int()`） | **硬错误** | 0 | R3 |
| `is_convertible<int, AmbConv>`（两个可行转换构造→歧义） | **硬错误**（`conversion … is ambiguous`） | 0 | R4 |
| `is_convertible<int, const PrivCtorFromInt>` | **硬错误** | 0 | R11 |
| `is_constructible<PrivCtorFromInt, int>` | **硬错误** | 0 | R8 |
| `is_copy_constructible<PrivCopy>`（私有拷贝构造，契约 §2.2 #1 同族） | 0（正常返回） | 0 | R5，**正常** |
| `is_copy_assignable<PrivAssign>` | 0 | 0 | R6，正常 |
| `is_convertible<DerFromAbstract, Abstract>`（按值抽象目标，契约 §8 #4） | 0 | 0 | R7，正常 |
| `is_assignable<PrivAssign&, const PrivAssign&>` | 0 | 0 | R10，正常 |

  → 说明：N1/N2/第四轮修复已覆盖「私有拷贝构造」「私有/歧义基类 → 基类引用/指针」等形态；
  **遗漏的是「目标类私有/保护转换构造 / 源类私有转换运算符 / 歧义转换」这一族**（非基类关系）。
- **分类**：B3（接口存在，能把合法 C++98 类型拼进模板实参，却在契约承诺应返回布尔常量的场景硬错误）。
  口径注：严格按 `docs/round2-hunting-spec.md §0`「仅编译期差异（报错文本、SFINAE 形状）不算」，
  这是编译期失败而非运行期错值；但契约 §2.2 #3/§7 #10 明文「**绝不硬错误**」是产品对外承诺，
  且团队第四轮把同族「硬编译错误」按 P1 修复（契约 `:198` 自述「修复前为硬编译错误，更糟」）。
  因此按 B3 候选登记，**是否计入由 lead 裁决**。
- **契约是否已声明**：**契约未声明**（契约 §2.2 #1–#4 只登记私有拷贝构造/私有基类转换等形态，
  并声明「无内建（GCC 4.4–12）风险形态宽判真、绝不硬错误」，`:198/:295`）。
  产品头注释（`type_traits.hpp` is_convertible 段声明注释）自述「访问检查不参与 SFINAE：
  私有**转换构造/转换运算符**（非基类关系）仍可能硬错误，C++98 无法探测（残余边界，文档登记）」——
  该「残余边界」未落到契约，且与契约「绝不硬错误」直接矛盾；本次实测把它固化成可复现证据。
- **补充实测（能力宏边界）**：GCC 9.1 无 `__has_builtin`（GCC 10 才引入），平台层对 GCC 5–9 统一按
  「无 `__is_constructible`」处理（`detail/platform/compiler/type_traits_probe.hpp:159-170`），
  因此 GCC 6–9 虽然编译器有内建可用，也走近似路径并命中硬错误；GCC 13+ 有 `__is_convertible` 内建后正常。
  clang 3.4/3.8 无 `__is_convertible` 内建，同命中。

---

## 2. 覆盖了哪些面 / 用了哪些方法

方法：**同源双标准差分**（同一 `.cpp` 以 `-std=c++98 + <cxx14/...>` 与 `-std=c++14 + <type_traits>`（`-DUSE_STD`）各编译一次，
逐行 diff 运行期打印值）+ 静态断言实验转运行期打印 + `-m32` + 老编译器/老 Clang + 多 TU 链接。
所有编译输出都重定向到文件（日志在 `/tmp/tt-hunt/*.log`），未贴大日志。

| 差分矩阵 | 用例规模 | 内容 | x86_64 新编译器 | -m32 | GCC 4.4.7 | GCC 5.4 | GCC 9.1 | clang 3.4/3.8 | clang 22 |
|---|---|---|---|---|---|---|---|---|---|
| `matrix.cpp`（trait 值矩阵） | 约 210 项 | A 类全部 unary/comp/rel 判定 + 26 个变换的 `is_same` 等值 + rank/extent + common_type 2/3 元 + integral_constant 运行期语义 + make_signed/unsigned 宽度/值 | 0 diff（仅 A 类已知 `add_rvalue_reference` 语言边界 §2.1 #1） | 0 diff | 未跑 | 0 diff | 未跑 | 未跑 | 未跑 |
| `matrix4.cpp` + `tt_types.hpp`（广类型矩阵） | 135 类型 × 24 判定 | is_void/integral/floating/array/pointer/reference/enum/union/class/function/member_pointer 族/fundamental/arithmetic/scalar/object/compound/const/volatile/signed/unsigned/rank；含 0~20 参函数、cv 成员函数指针、17 参函数、未知边界多维数组、抽象/多态/空类等 | **0 diff** | 0 diff（g++9） | **0 diff** | 0 diff | 0 diff | 未跑 | 0 diff |
| `matrix2.cpp`（构造/赋值/析构族） | 约 120 项 | is_constructible/is_default_constructible/is_destructible/is_trivial/is_trivially_copyable/is_standard_layout/is_copy/move_constructible/is_copy/move_assignable/is_assignable/trivially_*/nothrow_* | 仅 5 处 diff，全部为契约已声明边界：`is_destructible`/`is_nothrow_destructible` GCC 假阴性 §7#5；`is_copy_assignable` const/ref 成员 §2.1#2-4；`is_constructible<Derived,const Derived&>`/`is_copy_constructible<Derived>` 假阳性 §2.2#2 | 未跑 | 同左（更宽的已声明近似） | 同左 | 未跑 | 未跑 | 未跑 |
| `matrix5.cpp`（0~8 元构造 + 赋值 + trivial/nothrow） | 63 项 | C0..C8 各元数构造、`is_assignable` 10 形态、`is_trivially_constructible`/`is_nothrow_constructible` | **0 diff** | 未跑 | 未跑 | 未跑（**编译期即命中 002**：`is_constructible<PrivCtor,int>` 硬错误，见缺陷 002） | 未跑 | 未跑 | 未跑 |
| `matrix7.cpp`（is_convertible 广矩阵） | 500 对类型 | 20 种标量/指针互转 + 类族（公有/私有/保护/歧义/虚基、用户转换、抽象、数组/函数/引用目标） | **0 diff** | 未跑 | 未跑 | 5 处 diff，全部为已声明近似（私有基假阳性 §2.2#4、`int→RefHolder` declval 左值假阳性） | 同 g++5.4（5 处） | 未跑 | 0 diff |
| `matrix_align.cpp` + `tt_types3.hpp`（alignment 矩阵） | 94 类型 | 标量/cv/指针/多维数组/成员指针/枚举/空类/POD/多态/抽象/私有成员/over-aligned(16/32/64/128)/packed/虚基类/引用成员类 | 0 diff | **i386：矩阵在 Abstract 处即硬错误（缺陷 001）→ 无法整体运行；其余类型另用 `align_cxx.cpp/align_std.cpp`（24 类型：标量/数组/成员指针/over-aligned/空类/union 等）在 -m32 逐值对照 = 0 diff，`al_i386_cxx.cpp` C3/C4/C6（引用/引用成员类）通过且 =std；`matrix_align_noabs.cpp`（从矩阵中去掉抽象类）在 g++15/clang22/**centos6 g++9** 的 -m32 下 93 类型逐值 =std（0 diff）** | 未跑 | 未跑（32 位同 001） | 未跑（32 位同 001） | 未跑 | 同 g++15（32 位同 001） |
| `ct_multi.cpp`（common_type 3~8 元） | 15 组 | 整型提升/混合符号/浮点/指针/cv 引用 | **0 diff** | 未跑 | 未跑 | 未跑 | 未跑 | 未跑 | 未跑 |
| `matrix9.cpp`（变换边界矩阵） | 约 60 项 | decay/remove_cv/add_const/volatile/add_lvalue_reference/add_pointer/remove_pointer/remove_extent/remove_all_extents/make_signed/make_unsigned/conditional/enable_if 的数组/cv/函数/引用/成员指针边界形态 + rank/extent/underlying_type cv | **0 diff** | 未跑（同源逻辑无 arch 分支） | 未跑 | 未跑 | 未跑 | 未跑 | 未跑 |
| `matrix8.cpp`（类属性族） | 27 个类形态 + 不完整类型 | is_empty/polymorphic/abstract/has_virtual_destructor/trivial/standard_layout/trivially_copyable/trivially_destructible/destructible/nothrow_destructible；含虚继承、多空基、匿名 union、私有/保护析构、纯虚析构、私有析构基派生、不完整类型 | 3 处 diff，均为 `is_destructible`/`is_nothrow_destructible` GCC 假阴性（§7 #5/#6 已声明） | — | 8 处 `is_standard_layout`/`is_trivial` 假阴性（B25/B27「无内建时模板近似」已声明）+ 上述析构假阴性 | 3 处（§7 #5/#6） | 未跑 | 3 处（nothrow 族 §7 #6 + 私有析构基派生 `is_destructible` 假阳性=B22「私有/删除析构形态近似」已声明） | 同上 |
| ODR 多 TU（`/tmp/tt-hunt/odr/`） | 2 TU | 两 TU 同时取 `&integral_constant<int,42>::value`，链接唯一性 + 值 | 链接成功、两 TU 地址相同、值 42（与 std 同） | — | — | — | — | — | — |

其他核查面：
- `integral_constant`/`true_type`/`false_type`：`value_type`/`type`/`operator value_type()`/`operator()()`、
  多 TU ODR、`char(-1)`/`uchar(200)`/`uint(4e9)`/`long long` 值（运行期打印，与 std 全等）。
- `decay`：数组/函数/cv/引用/数组引用形态 `is_same` + `sizeof`（`matrix.cpp`、`ct_multi.cpp`）。
- `enable_if`/`conditional`：`::type` 等值、失败形态负向（`enable_if<false>` 无 `type` 为契约 B 边界，既有负向用例已固化）。
- `make_signed/make_unsigned`：全整型 + `wchar_t` + 枚举（宽度/符号性运行期打印与 std 等值；i386 同）。
- `underlying_type`：小/负/0x7fffffff/0x80000000/0x100000000 枚举，`sizeof` 与 std 等值。
- `aligned_storage/aligned_union`：显式 Align 桶 1/2/4/8/16/32/64/128/256 × Len{1,2,3,4,5,8,9,16,32,100}，size/实际对齐
  （运行期取 `{char;T}` 探针成员偏移）与 std 全等（x86_64、i386）；仅 i386 默认 Align 档差异见 §4.1。
- 老编译器能力宏条件编译路径：GCC4.4（经典集近似）/GCC5.4（无 `__is_constructible` 近似 + `CONSTRUCT_EXPR_SFINAE`）/
  GCC9（无 `__has_builtin`、按 GCC5–9 现代集假定）/clang3.4/3.8（经典集 + 表达式 SFINAE）。

## 3. 未跑到的面（如实登记）

- GCC 10/11/12/13/14 中间版本、MSVC 19.5x 本轮未实机（结论 002 的 GCC 4.4–12 范围由宏逻辑
  `type_traits_probe.hpp:104-105`（`__has_builtin(__is_convertible)` 才有 `CXX14_TT_CONVERTIBLE`，GCC 13+）
  推出，已实测 4.4.7/5.4/9.1 三个点；MSVC 走 `__is_convertible_to` 内建，不属该路径）。
- win11（MSVC/MinGW）本轮未跑：时间花在 i386 + 老编译器（任务重点）。MSVC 的 B 类边界已有契约 §7 #11–#13 登记。
- `-m32` 下库自身全量测试未跑（只跑单 TU 探针；狩猎纪律允许，矩阵任务优先）。
- abominable function（cv/ref 限定函数类型）公开面不可拼写，仅经成员函数指针间接覆盖（契约 §8 #3 已登记）。
- `aligned_storage` Align 超 256 桶、`common_type` 9 元、`aligned_union` 9 元等负向形态未重复（契约 §3 #36/#37/#43 负向用例已固化）。

## 4. 边界核对（不计缺陷，但记录证据与判定）

### 4.1 i386 `aligned_storage<Len>` 默认对齐 = 4 vs std = 16（契约 B31 已声明，不计）

- 复现：`hunt-reports/type_traits/as32.cpp`（本库）与 `as32_std.cpp`（std），`-m32 -std=c++98/-std=c++14`。
- 实测（centos6 g++9.1 -m32 / ubuntu16 g++5.4 -m32 同值）：

| 形态 | 本库 i386 | std i386（g++9/15） |
|---|---|---|
| `aligned_storage<1>::type` | size=4, align=4 | size=16, align=16 |
| `aligned_storage<8>::type` | size=8, align=4 | size=16, align=16 |
| `aligned_storage<16>::type` | size=16, align=4 | size=16, align=16 |
| `aligned_storage<1,16>::type` | size=16, align=16 | size=16, align=16 |
| `aligned_union<1,double>::type` | size=8, align=4 | size=8, align=4 |

- 判定：默认 Align 的实现口径是 `CXX14_ALIGNOF(long double)`（i386 下 ABI 对齐=4），libstdc++ 默认档用更大对齐（16）。
  契约 B31（`:127`）明确声明「`__alignof__` + `aligned` 属性；**跨编译器对齐属性口径不一致**」，
  且头注释（`type_traits.hpp:4295-4297`）自述「默认对齐取 `__alignof__(long double)`…文档记为可配置差异」，
  故按已声明边界**不计缺陷**。风险备注：i386 上若用户用 `aligned_storage<16>`（默认档）存放 16 字节/16 对齐的
  扩展类型（如 SSE 向量），可能不满足其对齐要求；显式写 `aligned_storage<16,16>` 可绕开。
  建议 lead 让类型萃取契约把「默认 Align=i386 4 vs libstdc++ 16」补进 B31 的边界文字（属文档完善，非代码缺陷）。

### 4.2 线索 P4 核查：i386 `alignment_of<double>` 偏差 —— 本库正确，无缺陷

- 实测（`matrix_align.cpp` / `al_i386_std.cpp`，同一台 i386 环境）：

| 参考 | `alignment_of<double>` i386 | 说明 |
|---|---|---|
| 本库 `cxx14::alignment_of<double>`（g++15/g++9/g++5.4，-m32） | **4** | ABI 布局对齐（C++11 `alignof` 语义） |
| std（g++15 `-m32 -std=c++14`） | **4** | 现代 libstdc++ 正确值 |
| std（g++9.1 `-m32 -std=c++14`） | **4** | 同上 |
| std（**g++5.4 -m32**，旧 libstdc++） | **8** | 旧 libstdc++ 用 `__alignof__`（首选对齐）的旧值；`__alignof__(double)=8`、`alignof(double)=4` |
| x86_64（任意） | 8 / 8 | 二者一致 |

- 判定：本库 i386 = 4 **等于 ABI/C++14 语义、等于现代 std**；「与旧 libstdc++ 参考值 8 不同」是**参考侧旧实现差异**，
  不是本库缺陷。AUD-002 已在 `attributes.hpp:68-95` 用探针结构体修正过该点，本轮 20+ 类型 i386 矩阵（94 类型）
  除「抽象类」外与 std 逐值一致，**无残余偏差**。唯一残余问题是抽象类硬错误（缺陷 001）。

### 4.3 契约 §2.2 #2 文字与实测不符（契约问题，非产品缺陷）

- 契约 `:197` 声称 `is_copy_constructible<Der>`（Der 继承私有拷贝基类）「有 `__is_constructible` 内建
  （GCC 13+/Clang/MSVC）0；g++15.2 内建档 =0」。
- 实测（本机 g++15.2 `-std=c++98` + 本库）：
  `is_copy_constructible<Derived>` = **1**、`is_constructible<Derived, const Derived&>` = **1**（std = 0）。
  根因是**语言模式**而非内建选择：GCC 的 `__is_constructible` 在 `-std=c++98` 模式不做「隐式定义体合法性
  （基类拷贝构造不可访问 → 隐式拷贝构造 ill-formed）」判定，返回 1；`-std=c++14` 模式才返回 0。
  头注释（`type_traits.hpp` is_convertible 段声明注释）已正确登记该 C++98 语言边界（「`is_convertible<Der&,Der>` / `is_copy_constructible<Der>`
  在 C++98 模式返回真」），但契约 §2.2 #2 的「g++15.2 内建档 =0」写法与实测冲突。
- 判定：属 **B 类已声明近似的文字/表格错误**，不计产品缺陷；建议契约更新（把「内建精确档」限定为
  `-std=c++11 及以后` 语言模式，或改成两列「内建+C++98 语言模式 = 1（语言限制）/内建+C++11 模式 = 0」）。

### 4.4 其他已声明边界的实测确认（均不计缺陷）

- `add_rvalue_reference<int>::type` 与 `add_lvalue_reference` 同值（std 为 `int&&`）——契约 §2.1 #1；各平台仅此一处 diff。
- GCC 无 `__is_destructible`/`__is_nothrow_destructible` 内建：`is_destructible<WithVirt>`=0、`is_nothrow_destructible<WithVirt>`=0
  （std=1）——契约 §7 #5 假阴性，已声明。
- `-std=c++98` 模式 nothrow 族假阴性——契约 §7 #6 已声明。
- `is_convertible<int, RefHolder>`（`RefHolder(int&)`，右值不能绑非 const 左值引用）老编译器 = 1（std=0），
  以及 `is_convertible<私有/保护/歧义基类, 基类引用/指针>` = 1（std=0）——C++98 declval 左值语义 + 访问检查不参与
  SFINAE 的已声明近似（契约 §2.2 #3/#4、§7 #4/#10、头注释）。
- `alignment_of<void()>`（函数类型）：i386 本库硬错误、std(GCC) 扩展返回 1；x86_64 本库返回 1。
  标准要求实参为完整对象类型 → 属标准 UB/扩展域（头注释 `type_traits.hpp:4305` 声称「与 std 一致」不准确，但按契约
  「void/函数/不完整类型为硬错误」的声明口径不计缺陷）。

### 4.5 类属性族（is_empty/trivial/standard_layout/destructible）老编译器近似实测（均不计）

`matrix8.cpp`（27 个类形态，含虚继承/多空基/匿名 union/私有保护析构/纯虚析构/私有析构基派生/不完整类型）：

| 平台 | diff 数 | 全部落入的已声明边界 |
|---|---|---|
| 本机 g++15.2 | 3 | `is_destructible`/`is_nothrow_destructible` 对非平凡公共析构类假阴性 —— 契约 §7 #5/#6 |
| 本机 clang22 | 4 | 同上 + `is_nothrow_destructible` C++98 模式假阴性（§7 #6）+ `is_destructible<PrivDtorDer>`（私有析构基的派生类，std=0 本库=1）—— 契约 B22「私有/删除析构形态按编译器内建能力近似」已声明 |
| ubuntu16 g++5.4 | 3 | §7 #5/#6 |
| centos6 g++4.4.7 | 8 | `is_standard_layout`/`is_trivial` 模板近似假阴性（B25/B27「依赖编译器内建；无内建时模板近似」+ 头注释「无内建近似方向以假阴性为主」）+ §7 #5/#6 |

不完整类型（`struct Incomplete;`）上的 `is_class/is_union/is_enum/is_object/is_compound/is_pointer/
is_reference/is_function/rank` 全部与 std 一致（含 clang/g++ 各版本）。

## 5. 附：可复现资产清单（`hunt-reports/type_traits/`）

| 文件 | 用途 |
|---|---|
| `bug_conv.cpp` / `bug_conv_std.cpp` / `bug_ctor.cpp` | 缺陷 002 最小复现（本库 / std 对照 / is_constructible 形态） |
| `al_abs.cpp` / `al_i386_cxx.cpp` / `al_i386_std.cpp` | 缺陷 001 最小复现（抽象类 alignment_of / aligned_union）与 std 对照 |
| `matrix.cpp` | A 类判定/变换/rank/extent/common_type/integral_constant 差分矩阵 |
| `matrix4.cpp` + `tt_types.hpp` | 135 类型 × 24 判定广矩阵 (含 `dump<T>`) |
| `matrix2.cpp` / `matrix5.cpp` | 构造/赋值/析构/trivial/nothrow 族差分矩阵（0~8 元构造） |
| `matrix7.cpp` + `tt_types2.hpp` | is_convertible 500 对差分矩阵 |
| `matrix_align.cpp` + `tt_types3.hpp` | alignment_of 94 类型差分矩阵 |
| `matrix8.cpp` | 类属性族（is_empty/polymorphic/abstract/has_virtual_destructor/trivial/layout/destruct 族）27 形态 + 不完整类型差分 |
| `puredtor_std.cpp` | 抽象类（纯虚析构）std 参考值复现 |
| `ct_multi.cpp` | common_type 3~8 元差分 |
| `as32.cpp` / `as32_std.cpp` | i386 aligned_storage 默认对齐对照 |
| `privctor.cpp` / `risky.cpp` / `harderr2.cpp` | 老编译器硬错误形态枚举与最小复现 |
| `tt_types.hpp` / `tt_types2.hpp` / `tt_types3.hpp` | 类型夹具头 |

编译/运行方式（示例，`$INC` = `/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include`）：

```
g++ -std=c++98 -Wall -Wextra -pedantic -I $INC matrix4.cpp -o m4_cxx && ./m4_cxx > cxx.txt
g++ -std=c++14 -Wall -Wextra -pedantic -DUSE_STD matrix4.cpp -o m4_std && ./m4_std > std.txt
diff cxx.txt std.txt
# -m32 / 老编译器：把 include 树 tar 到目标机 /tmp/tt-hunt/include，相同命令加 -m32 或换 g++-4.4.7/g++-5.4/clang++-3.4/3.8
```
