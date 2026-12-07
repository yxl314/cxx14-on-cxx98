# R2-HUNT-move — move 模块 Round-2 盲猎报告

- 任务：task-15（模块 blind hunt），范围 `src/include/cxx14/move/**` + `src/tests/unit/move/**`
- 报告人：hunter-move；日期：2026-12-07；用时：约 75 min（未超 90 min 硬截止）
- 基线仓库：`/home/wpx/桌面/tmp/cxx14-local/on_cxx98`
  - HEAD `2727940`（狩猎期该工作树含并行 hunter 的容器/智能指针修复合并；**move.hpp 未被其改动**）
  - `src/include/cxx14/move/move.hpp` sha1 `99235ecb2848f674c59a0f191b32a5b6a3547064`（1041 行）
  - move 模块最后一次改动：`70ff4c3 fix(move): has_tag_ctor 改用 __is_constructible 内建优先（A-R5-MOVE-001）`
- 已读判定口径：`TEAM-CONTEXT.md`、`docs/round2-hunting-spec.md`、`docs/test-contract/move.md`（35 行契约：A 18 / B 12 / C 5）
- 盲猎纪律：**未读** `第五轮bug审查.md`、`reports/**` 历史结论；未改产品源码与既有测试。

## 0. 结论摘要

| 计数 | 值 |
|---|---|
| **B1（背离 std 运行效果）** | **0** |
| **B2（C++98 可表达的接口缺失）** | **0** |
| **B3（提供的接口行为有误）** | **0** |
| P1（运行结果错误/数据丢失/UB/崩溃/泄漏） | **0** |
| 不计入缺陷的观察（编译期/跨编译器，见 §7） | 1 条（P3 级候选，按 spec §0「仅编译期差异不计」未计入） |
| 已声明边界的实测确认（非缺陷） | 6 条（见 §6） |

一句话：在 90 分钟盲猎面（move 六+三入口、tag/rvalue 载体、move_traits、move_if_noexcept、
swap/exchange/fwd、以及**容器扩容/erase/insert/sort 等真实搬移与 swap 场景**）上，
本模块的**可观察运行效果与 C++14 `std::` 逐值等价**（多组差分探针 `diff` 为空）；
唯一发现是一处**仅编译期**的跨编译器 trait 判定不一致（off-contract 类型形态，见 §7）。

## 1. 覆盖了什么（面 × 手段）

### 1.1 差分装置（同一份语义源码，两套后端）

每个探针共用一个 `*_common.inc` 语义体，用宏切后端：
被测侧 `g++ -std=c++98 -I <repo>/src/include` + `cxx14::`，参考侧 `g++ -std=c++14` + `std::`
（C++14 侧的同名类型使用真右值引用移动构造/赋值作为「等价类型」，移动后源置哨兵 `-1`）。
逐输出行 `diff` 比较**值、顺序、源对象状态、活对象数、拷贝/移动/析构计数**。

| # | 探针 | 覆盖契约行 | 场景 |
|---|---|---|---|
| 1 | `diff_common.inc`（lib_probe/std_probe） | #10/#14/#15/#16/#18/#20/#22 | swap 类、自 swap、类数组、多维数组、exchange 拷贝入口/自 exchange、move(const)、move 平凡类型、move_if_noexcept 默认与定制 0 |
| 2 | `exc_common.inc`（lib_exc/std_exc） | #18/#19/#20/#22/#32 | **两段式移动**：vector 扩容 nothrow 移动分支（武装拷贝构造抛异常仍不触发拷贝）；移动可抛类型（nothrow_move=0 / 非 noexcept 移动）**拷贝回退 + 强异常保证**（抛后原 vector 4 元素值不变、可继续使用）；swap 移动抛异常的基本保证 |
| 3 | `vec_common.inc`（lib_vec/std_vec） | #10~#23 集成 | 容器搬移：push_back 扩容（10 元素）、erase 首/中/尾、insert 中、shrink_to_fit、resize、成员 swap、`vector<move-only>`；**逐值 + 计数逐项一致** |
| 4 | `algo_common.inc`（lib_algo/std_algo） | #20/#22 集成 | `sort/reverse/rotate`（iter_swap 三次搬移路径）于 20 元素（含重复）、move-only 元素、空/单/两元素；**排序结果与移动计数（227）逐项相同** |
| 5 | `edge_common.inc`（lib_edge/std_edge） | #20/#21/#22 | union swap、int 数组/多维数组 swap、多态类 swap、枚举/成员指针/函数指针 move、exchange 平凡类型/指针、数组与 union 自 swap |
| 6 | `probe2.cpp`（lib only） | #2/#3/#4/#5/#6/#7/#23/#34 | exchange tag 入口（值/自/丢弃返回值/move-only）、载体 steal/transfer/release/空指针/链式/赋值/自赋值/工厂、steal 抛异常回收堆壳、destroy 违约、`operator&` 劫持（swap/tag/exchange 三路径） |
| 7 | `probe8.cpp`（lib only） | #4/#19/#30/#33 | 工厂返回载体（`bind()` 形态）+ 同表达式消费、跨语句载体存包装搬运、fwd/forward 不窃取/保类别、move(tag) 幂等二次消费、**64/256 字节 over-aligned 载体对齐断言**、`make_rvalue`/`make_rvalue_copy` |
| 8 | `probe_entries.cpp`（lib only） | #10~#18/#19 | move 全入口：① 平凡（算术/double/指针/枚举/成员指针/函数指针）② 类→tag 不窃取 ③ tag 幂等 ④ rvalue→tag 延迟转移 ⑤ 数组四 cv 形态 no-op ⑥ const 降级 ⑦ volatile no-op ⑧ 函数左值；move_if_noexcept 默认移动分支 + 定制 nothrow_move=0 拷贝分支 |
| 9 | `probe4.cpp` / `trait_probe.cpp` / `swap_nonconst_ref.cpp` | #1/#4/#20 detail | has_tag_ctor 形态矩阵（契约形态 / 私有 tag 构造 + 公有拷贝 / off-contract `T(tag<T>&)` / 泛型 `template<class U> T(U&)`） |

### 1.2 工具与环境

| 手段 | 结果 |
|---|---|
| g++ 15.2.0（`-Wall -Wextra -pedantic`，`-std=c++98`/`c++14` 差分） | 所有探针 0 warning（探针自身无关 warning 已清）；差分见 §2/§3 |
| clang++ 22.1.2 `-std=c++98`（probe4） | 与 g++ 同结果 |
| **ASan + UBSan**（`-fsanitize=address,undefined -fno-sanitize-recover=all`；`ASAN_OPTIONS=verify_asan_link_order=0`） | `lib_exc`/`lib_vec`/`lib_algo`/`lib_edge`/`probe2`/`probe4`/`probe8`：**0 error、0 leak**（LSan 无报告） |
| **`-m32`**（g++ 15.2 多库 32 位） | `lib_exc`/`lib_vec`/`lib_algo`/`lib_edge`/`probe2`/`probe8` 全部构建通过，输出与 64 位**逐行一致** |
| **老编译器**：`ssh ubuntu16`（gcc 5.4.0）、`ssh centos6`（gcc 4.4.7），只做单 TU/短时 | `probe2`、`lib_exc`、`lib_vec` 结果与本机**逐行一致**；`probe4` 暴露 §7 的编译期差异 |
| TSan / valgrind | 本模块无线程/无动态分配热点（载体零额外堆分配），未跑 TSan；LSan 已覆盖泄漏 |

## 2. 缺陷清单

**无。** 本模块盲猎未产生任何 B1/B2/B3、无 P1/P2/P3 计数缺陷。

依据（§3 给出逐字输出与 `diff` 结果）：在 9 组差分/边界探针中，除 §6 所列
**契约/头文件已明确声明的边界**（自交换保护、`move_if_noexcept` 申报制默认值、
载体「借消费后保留 moved-from 空壳」、exchange tag 入口交付形态）外，
被测侧与 C++14 `std::` 侧**逐输出行相同**（含拷贝/移动/析构计数与源对象状态）。

## 3. 关键证据（逐字）

复现：`cd /home/wpx/桌面/tmp/cxx14-local/hunt-reports/move && bash run_all.sh`
（全部探针源码/输出/脚本见该目录 §9；下述输出来自本机 g++ 15.2.0 64 位，另 32 位与老编译器结果相同）。

### 3.1 容器搬移差分 — **IDENTICAL**（含计数）

`lib_vec` vs `std_vec`（`diff` 为空；括号内为 `live=/copy=/move=`）：

```
growth n=10 : 0 1 2 3 4 5 6 7 8 9 live=10 copy=0 move=25
growth_scope_ok live=0
reloc n=5 : 0 10 20 30 40 live=5 copy=0 move=37
erase_mid n=5 : 0 1 3 4 5 live=5 copy=0 move=53
erase_seq n=3 : 1 3 4 live=3 copy=0 move=57
insert_mid n=6 : 0 1 99 2 3 4 live=7 copy=0 move=73
shrink n=3 : 1 2 3 live=3 copy=0 move=83
swap_a n=1 : 2 live=4 copy=0 move=85
swap_b n=1 : 1 live=4 copy=0 move=85
resize n=2 : 0 1 live=2 copy=3 move=104
move_only ok live=6
checks=75 fails=0 final_live=0
```

### 3.2 两段式移动 / 强异常保证差分 — **IDENTICAL**

`lib_exc` vs `std_exc`（`diff` 为空）：

```
growth_nothrow size=5 moves=12 copies=0 live=5      # 扩容走移动分支：武装"拷贝即抛"未触发
growth_nothrow scope live=0
growth_throwing threw=1 size=4 vals=0,1,2,3 live=4 (before=4)   # 拷贝回退+强保证：原 3→4 元素值全保住
growth_throwing_usable size=5 live=5
swap_throwing threw=1 a=1 b=2 live=2                # 移动抛：基本保证，两对象有效、无泄漏
swap_throwing_usable ok live=2
checks=17 fails=0 final_live=0
```

说明：被测侧 `move_traits<ThrowingMove>::nothrow_move=0` ↔ 参考侧移动构造非 `noexcept`，
两侧均由 `move_if_noexcept` 走**拷贝回退**，扩容中途拷贝抛异常时**原 vector 内容与元素数不变**（强异常保证），
已证运行效果等价。

### 3.3 sort/reverse/rotate（iter_swap 三搬移）差分 — **IDENTICAL**（含移动计数 227）

```
sorted: 0 0 1 1 2 2 3 3 3 4 5 5 6 6 7 7 8 8 9 9
reversed: 9 9 8 8 7 7 6 6 5 5 4 3 3 3 2 2 1 1 0 0
rotated: 6 5 5 4 3 3 3 2 2 1 1 0 0 9 9 8 8 7 7 6
tk_algo live=0 copy=0 move=227
mo_sorted: 0 0 1 1 2 2 3 3 3 4 5 5 6 6 7 7 8 8 9 9
mo_algo live=0
checks=64 fails=0 final_live=0
```

### 3.4 swap/exchange/union/数组/多态/平凡 move 差分 — **IDENTICAL**

```
union_swap ok x.d=1.25 y.i=5
array_swap ok
poly_swap ok id=2,2 d=8,6
trivial_move ok enum=2 mfp=1 fnp=6      # 枚举/成员指针/函数指针 move 即拷贝、源不变
exchange_trivial ok
self_swap_array_union ok
checks=14 fails=0
```

### 3.5 载体 / tag / 异常兜底（lib only，全部 PASS）

```
ex_tag old=1 obj=9 src=-1 copy=0 move=3 live=3          # exchange tag 入口：旧值搬进载体、新值移动赋值
ex_tag_self old=5 obj=-1 copy=0 move=2 live=2           # 自 exchange：只取旧值、不自赋值
ex_mo old=1 obj=9 src=-1 live=3                         # move-only 类型 exchange
carrier_transfer ok live=3
carrier_release ok live=1
carrier_chain ok live=5
carrier_self_assign ok live=2
carrier_factory ok live=3
steal_throw_ptr ok live=0                               # steal 抛：堆壳回收、0 泄漏（ASan 证实）
steal_throw_lvalue ok src=5 live=1                      # steal 抛：源对象未被破坏
proxy_swap a=2 b=1                                      # operator& 恒 0 时 swap 仍真交换
proxy_tag ok
proxy_exchange ok
checks=49 fails=0 final_live=0
```

```
# probe8：64/256 对齐载体 + 工厂返回载体 + fwd 不窃取 + move(tag) 幂等
checks=24 fails=0 live=0 steal=12 copy=1 move=12
```

### 3.6 move 全入口 + move_if_noexcept 分支（lib only，PASS）

```
entry1_trivial ok / entry2_tag ok / entry3_idempotent ok / entry4_rvalue_to_tag ok
entry5_arrays_cv ok / entry6_const ok / entry7_volatile ok / entry8_function ok
min_default_move_branch ok / min_custom_copy_branch ok
checks=26 fails=0
```

## 4. 与 std 的全部差异行（均为已声明边界，非缺陷）

整包差分中唯一出现差异的是 `lib_probe` 的 2 行，且均**被契约/头文件显式声明**：

```
$ diff std_probe.out lib_probe.out
2c2
< self_swap val=7 copy=0 move=3 live=1          # std::swap(a,a) 做 3 次移动
---
> self_swap val=7 copy=0 move=0 live=1          # 契约 #20「自交换不做任何移动/拷贝」
9,10c9
< min_default dst=3 src=3 live=2                # std::move_if_noexcept：移动非 noexcept -> 拷贝
---
> min_default dst=3 src=-1 live=2               # 契约 #18/#32：默认 nothrow_move=1（申报制）-> 移动
```

- 前者值语义完全相同（val=7），只差副作用计数；契约 `docs/test-contract/move.md:51`（#20）明确「自交换保护…自交换不做任何移动/拷贝」。
- 后者是契约 `move.md:49`（#18）公开声明的近似：C++98 无 `noexcept` 运算符，默认值按「存在 tag 移动入口」乐观判定；`move.md:130`（§6.1）再次登记为类型层 B 边界。**实现与声明一致**，spec §5 规定不算 bug。

## 5. 复现命令

```bash
# 本机一键（差分断言 + ASan/UBSan + -m32）
cd /home/wpx/桌面/tmp/cxx14-local/hunt-reports/move && bash run_all.sh
# 老编译器（脚本内含 rsync 头树 + 单 TU 编译运行；只读仓库，不改源码）
bash remote_multi.sh ubuntu16     # gcc 5.4.0
bash remote_multi.sh centos6      # gcc 4.4.7
# 结果留档：remote-old-compilers-probe2.log / remote-old-compilers-multi.log
```

## 6. 已声明边界的实测确认（不计缺陷，供裁决参考）

均为「契约/头文件已声明 + 实测与声明一致」，逐条留证便于后续复核：

1. **自 swap 不做任何移动/拷贝**（契约 #20，`move.md:51`）：`self_swap move=0`（std 为 3）。
2. **`move_if_noexcept` 申报制默认值**（契约 #18/#32，`move.md:49/63`；头文件 `move.hpp:798-817`）：
   有 tag 移动入口的类型默认 `nothrow_move=1` → 容器扩容走移动；C++14 对「移动非 noexcept」类型走拷贝。
   实测 `min_default`/`growth_*` 与声明一致；定制 `nothrow_move=0` 后回退拷贝、强异常保证成立。
3. **载体单次消费契约**：被 `T(const tag<T>&)` 借用消费后，载体仍持 moved-from 空壳
   （`empty()==false`，直到转移/release/析构；契约 #4 `move.md:35`、`move.hpp:60-64`）。
   实测 probe2/probe8 的 3 处「非空壳」断言与头文件描述一致。
4. **exchange 旧值交付形态**（契约 #22/#23，`move.md:53-54`）：`exchange(T&, const T&)` 返回 `T`（要求可拷贝），
   `exchange(T&, const tag<T>&)` 返回 `rvalue<T>` 载体（支持 move-only）；not `nothrow_move` 时旧值以拷贝取出。
   实测值与自交换保护均与等级 A 语义一致。
5. **swap 不读 `move_traits`**（契约 #8 注，`move.md:39`）：三交换按 `has_tag_ctor` 分派；
   实测 move-only/tag 类型走移动、纯拷贝类型走拷贝，与声明一致。
6. **`tag<Derived>` 无跨类型转换**（头文件 `move.hpp:129-133` 已知局限）：派生类移动构造须
   `base(cxx14::move(static_cast<base&>(o.get())))`；std 侧 `Base b(std::move(d))` 的切片移动在本库需该显式写法——头文件已声明，属使用契约而非缺陷。
7. C 类显式不提供项（裸临时量/字面量 move、`rvalue<T&>`、标量/指针 swap、const/volatile swap、
   `forward<T>` 任意形态）：与契约 #24~#29 一致，本轮未发现「实际提供却行为不对」的 B3 情形。

## 7. 不计入缺陷的观察（编译期 / 跨编译器；按 spec §0「仅编译期差异不计」未计入 B）

### R2-MOVE-OBS-001（编译期，P3 候选）：`has_tag_ctor` 在无 `__is_constructible` 内建的老编译器上对 off-contract `T(tag<T>&)` 假阳性 → `cxx14::swap` 硬编译失败

- **现象**：同一个可拷贝类，若其 tag 形参写成**非 const 引用** `S(cxx14::tag<S>&)`（不属于契约要求的
  `T(const cxx14::tag<T>&)` 形态），则：
  - g++ 15.2 / clang 22（走 `__is_constructible(T, const tag<T>&)` 内建路径）：`has_tag_ctor=0`，
    `cxx14::swap` 走拷贝三交换，**编译通过、运行正确**；
  - g++ 5.4（ubuntu16）/ g++ 4.4.7（centos6）（走表达式探针 `sizeof(U(*(tag<U>*)0))`，实参是**非 const 左值**
    `*(tag<U>*)0`，而真实窃取调用传的是**纯右值** `tag<T>(__src)`）：`has_tag_ctor=1`、
    `nothrow_move=1` → `swap_dispatch<true>` 实例化对纯右值 tag 绑 `tag<T>&` 失败 → **硬编译错误**。
- **最小复现**（`hunt-reports/move/swap_nonconst_ref.cpp`，可用 `trait_probe.cpp` 只看 trait 值）：

```cpp
// swap_nonconst_ref.cpp
#include <cxx14/move/move.hpp>
struct S {
    int v; explicit S(int x=0):v(x){}
    S(const S& o):v(o.v){}
    S(cxx14::tag<S>& o):v(o.get().v){o.get().v=-1;}          // 非 const tag 形参（off-contract）
    S& operator=(const S& o){v=o.v;return *this;}
    S& operator=(cxx14::tag<S>& o){v=o.get().v;o.get().v=-1;return *this;}
};
int main(){ S a(1), b(2); cxx14::swap(a,b); return a.v==2 && b.v==1 ? 0 : 1; }
```

- **命令与逐字输出**：

```
$ g++ -std=c++98 -I <repo>/src/include swap_nonconst_ref.cpp -o snr && ./snr ; echo rc=$?
rc=0                                   # g++ 15.2.0：编译通过、运行正确

$ ssh ubuntu16 'g++ -std=c++98 -I /tmp/mv/inc swap_nonconst_ref.cpp -o snr'   # gcc 5.4.0
x.cpp: In instantiation of 'static void cxx14::move_detail::swap_dispatch<true>::apply(T&, T&) [with T = S]':
.../cxx14/move/move.hpp:922:34: error: cannot bind non-const lvalue reference of type 'cxx14::tag<S>&'
    to an rvalue of type 'cxx14::tag<S>'
rc=1                                   # 硬编译失败

$ ssh centos6 'g++ -std=c++98 -I /tmp/mv/inc swap_nonconst_ref.cpp -o snr'    # gcc 4.4.7
.../cxx14/move/move.hpp: In static member function 'static void cxx14::move_detail::swap_dispatch<true>::apply(T&, T&) [with T = S]':
rc=1                                   # 硬编译失败
```

  trait 值对照（`trait_probe.cpp`）：

```
g++ 15.2 / clang 22 : contract_tag_ctor=1  offcontract_nonconst_tag_ref=0  nothrow_offcontract=0
g++ 5.4 (ubuntu16)  : contract_tag_ctor=1  offcontract_nonconst_tag_ref=1  nothrow_offcontract=1
g++ 4.4 (centos6)   : contract_tag_ctor=1  offcontract_nonconst_tag_ref=1  nothrow_offcontract=1
```

- **std 输出**：C++14 侧对应类型（拷贝构造 + 非 const tag 形参无 std 对应物）用 `std::swap` 编译运行正常：
  `a=2 b=1`（`cxx14::swap` 声明支持的「类类型 swap」场景在旧编译器上不可用）。
- **契约是否已声明**：**未声明**。契约 `move.md:32`（#1）只规定 tag 载体形态、`move.md:51`（#20）规定
  swap 分派；`move.hpp:296-341`（has_tag_ctor 注释）声称两档判据「语义相同」，实测在 off-contract 形参下不同。
- **分类**：现象本质是 `has_tag_ctor` 的**表达式探针过近似**（用非 const 左值探测、实际调用传纯右值），
  属 **B3 型（接口提供的分派判据有误）但仅表现为编译期失败**；且触发类型**不符合模块契约要求的 tag 构造形态**。
  按 round2-hunting-spec §0「仅编译期差异不计」**不计数**，仅登记供 lead 裁决是否要开 P3 工单
  （若开：修法是表达式探针改用 `*(const tag<U>*)0` 或统一为「探测纯右值 tag 形参」）。
- **影响面**：仅 off-contract 类型 + 仅 gcc 4.4/5.4（无 `__is_constructible` 内建的编译器，即矩阵里的
  centos6/ubuntu16）上暴露为硬错误；契约形态 `T(const tag<T>&)` 在五机行为一致（实测 `contract_tag_ctor=1` 全绿）。

## 8. 未覆盖 / 未解决

1. **Windows/MSVC 未验证**（本轮时限内未接 win11）：`has_tag_ctor` 的 MSVC 分支（trailing return + `decltype`）
   未在 MSVC 14.51 上复跑；契约 `move.md:137`（§6.8）也把该项留给六机验收。
2. **over-aligned 类型的堆侧对齐**（`make_rvalue`/`release` 走全局 `new`）未做跨机实测：
   C++98 全局 `new` 只保证 `max_align_t`，契约 `move.md:134`（§6.5）已登记为 C++17 前环境级限制；
   栈内载体已实测 64/256 对齐正确，本轮不据此记缺陷。
3. **既有测试未执行/未改**：未跑 `ctest -L cxx14_module_move`、未跑 11 条负向用例（规范 §3 只读；
   契约称 10/10、11/11 PASS）。本轮为独立探针盲猎，不复用其断言。
4. **TSan/多线程**：move 模块本身无并发面，未跑 TSan；载体零额外堆分配，LSan 0 leak 已覆盖泄漏面。
5. §7 的跨编译器 trait 差异只做了两个老编译器 + 本地两编译器抽样，未穷举矩阵。

## 9. 复现物清单（`hunt-reports/move/`）

| 文件 | 说明 |
|---|---|
| `run_all.sh` | 一键跑 §3 全部差分/ASan/-m32 断言（`bash run_all.sh [repo]`） |
| `remote_multi.sh` | 老编译器远程复跑脚本（ubuntu16 / centos6；只读仓库，不改源码） |
| `diff_common.inc` `lib_probe.cpp` `std_probe.cpp` | swap/exchange/move/move_if_noexcept 差分语义体 |
| `exc_common.inc` `lib_exc.cpp` `std_exc.cpp` | 两段式移动 + vector 扩容强异常保证差分 |
| `vec_common.inc` `lib_vec.cpp` `std_vec.cpp` | 容器搬移/erase/insert/shrink/resize/成员 swap 差分 |
| `algo_common.inc` `lib_algo.cpp` `std_algo.cpp` | sort/reverse/rotate（iter_swap）差分 |
| `edge_common.inc` `lib_edge.cpp` `std_edge.cpp` | union/数组/多态/枚举/成员指针/exchange 差分 |
| `probe2.cpp` `probe8.cpp` `probe_entries.cpp` `probe4.cpp` | 载体/tag/exchange tag 入口/工厂/转发/对齐/入口全集/异常兜底 |
| `trait_probe.cpp` `swap_nonconst_ref.cpp` | §7 观察项最小证据 |
| `*.out` | 上述探针逐字输出（lib/std 成对，供复核） |
| `remote-old-compilers-probe2.log` `remote-old-compilers-multi.log` | ubuntu16(gcc5.4)/centos6(gcc4.4) 逐字日志 |

---
生成：2026-12-07；本机 g++ 15.2.0（差分参考侧 `-std=c++14`）；老编译器 gcc 5.4.0 / 4.4.7；`-m32` g++ 15.2.0。
