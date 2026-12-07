# R2-HUNT-variadic —— variadic 模块 Round-2 盲猎报告

- 模块：`src/include/cxx14/variadic/**`（`variadic.hpp` / `typelist.hpp` / `detail/`）+ 元数宏族
  （`cxx14/detail/platform/support/variadic_pp.hpp` 的 `CXX14_PP_NARG` / `CXX14_TYPELIST(_n)` 部分）
- 猎手：hunter-variadic（task-21，Round-2 blind hunt）
- 时间：2026-12-07 11:33 起（90 分钟硬截止内）
- 判据：`docs/round2-hunting-spec.md` §0（只记 B1/B2/B3 运行期缺陷；语言限制、仅编译期差异、
  契约已声明的 B/C 边界不记）+ `docs/test-contract/variadic.md`（A/B/C 逐行口径）
- 纪律：未读 `第五轮bug审查.md` / `reports/` 历史结论；未改产品源码与既有测试；实验代码在
  `hunt-reports/variadic/` 与 `/tmp`。

---

## 0. 结论摘要

**缺陷清单：运行期口径下为空。B1 = 0，B2 = 0，B3 = 0。本模块在本轮覆盖面上未发现运行期缺陷。**
另登记 **1 条待裁决候选（非运行期，链接期）**：`typelist.hpp` 的 `tuple_size/contains/index_of::value`
只做了类内初始化、没有 out-of-class 定义，任何 **ODR-use**（取地址 / 绑 const 引用）都会链接失败，
而 std C++14 对照可正常链接（详见 §6-OBS-3）。按 spec §0“只追求运行效果等价 / 仅编译期差异不算”
本轮**不计入 B1/B2/B3**，是否按 B2（接口定义缺失）登记请 lead 裁决。

- 变量层面唯一运行期代码是 `variadic::construct<T,TL>::apply/in_place`（0~8 元固定分派）；
  类型表算法与宏族只在编译期产出类型/常量，故按“运行期可观测值”作差分（打印 trait 的
  `::value` / 元素类型指纹 / 展开出的类型表），与 C++14 的 `std::tuple` + 真变参模板包递归
  独立参考逐行比对：**construct 32 项、typelist 87 项、宏 22 项、集成 46 项、tag 4 项、
  make_shared/emplace 11 项、补充边界 6 项、元数据类型 10 项，全部 IDENTICAL（0 处 MISMATCH）**。
- 契约声明的边界（9 元以上不可用、0 元宏不提供、裸逗号/括号 workaround 必失败、类型表
  无元数上限只受编译器模板深度限制）逐条实测与声明一致，属已声明边界，**不记缺陷**。
- 任务板文字里的 `at` / `pop_front` / `transform` 在本模块**不存在**：`at` 的等价物是
  `tuple_element`（已覆盖）；`pop_front` / `transform` 既非 C++14 标准要求设施、也不在
  契约 §1 的公开面内（typelist 是本库 scoped 扩展），按 spec §0 的 B2 定义（“C++14 标准要求
  且 C++98 可表达”）**不构成 B2**，不记。`detail::reverse` 是内部名（契约 #34），黑盒不计入
  公开面，仅作实现 sanity 检查（正确）。
- 另登记 3 条**不计入 B1/B2/B3 的观察**（§6）：OBS-1/OBS-2 是 bind/function 场景的**跨模块、
  仅编译期**差异，按 spec §0“仅编译期差异不算 bug”不计，转 functional 模块判定；OBS-3 是本模块
  `::value` 常量的 ODR-use 缺口（链接期，非运行期），标记待裁决。

缺陷清单无最小复现可给：本报告结论是“未发现可复现的运行期缺陷”（§6-OBS-3 是待裁决候选的复现，
不是已登记缺陷）。

---

## 1. 环境与工具

| 项 | 值 |
|---|---|
| 被测头 | `on_cxx98/src/include`（基线 HEAD `caa4e39` 的本地克隆；未改动） |
| 本机 | Ubuntu 26.04，g++ 15.2.0，clang++ 22.1.2，`-m32` 可用 |
| 老编译器 | `centos6`：gcc 4.4.7（C++98 侧）+ `/usr/local/bin/g++-9`（C++14 参考侧，已修复 32 位 std）；`ubuntu16`：gcc 5.4.0（两侧同款） |
| 编译旗标 | 被测侧 `g++ -std=c++98 -Wall -Wextra -pedantic -I <repo>/src/include`；参考侧 `-std=c++14`；动态工具 `-g -fsanitize=address,undefined -fno-sanitize-recover=all`；`-m32` |
| 远端 scratch | 各机 `/tmp/r2v`（tar 同步 `src/include` + 探针；未在禁区内落任何文件） |
| 记录方式 | 编译输出一律重定向到文件，只回填结论；本次实测 **0 warning / 0 error**（被测侧与参考侧、本机与两台老机器均如此） |

复现入口：`hunt-reports/variadic/run_all.sh <repo_root>`（本机 1~8 步 + ssh 老机器 9 步）。
原始输出：`hunt-reports/variadic/evidence/`。

---

## 2. 缺陷清单

（空。B1 = 0，B2 = 0，B3 = 0。）

---

## 3. 覆盖矩阵与逐项证据

### 3.1 `variadic::construct::apply`（0~8 元，运行期代码 1/2）

差分方式：同一调用形状 `MAKE_n(T, CXX14_TYPELIST_n(...), args...)`；被测侧走
`construct<T,TL>::apply`，参考侧宏展开成 `new T(args...)`（契约 #16~#20 承诺的等价物），
两侧逐行打印，`diff` 逐字相同。

| # | 场景 | 观察点 | 结论 |
|---|---|---|---|
| C1 | 0/1/2/3/4/5/6/7/8 元 | 元数 + 逐实参值（11,22,33…，**顺序敏感**，既有单测只校验和、不校验顺序） | SAME |
| C2 | 8 元全同类型（`int`×8 重复类型） | 值 1..8 逐位 | SAME |
| C3 | 混合类型隐式转换 `char/short/long/double` → `int` | 值 | SAME |
| C4 | `typelist<int&>` 引用写穿 | 目标 ctor 写 `r+=100`，调用点 `x` 变 105 | SAME |
| C5 | `typelist<const int>` | const 引用元素 | SAME |
| C6 | `typelist<int[3]>` 数组元素 | 和 = 12，且 `&a[0]==&g_arr[0]`（不衰变/不拷贝） | SAME |
| C7 | 函数类型元素 `int()` / `long(long,long)` / 8 形参函数类型 / `typelist<int,int()>` 混合元 | 经 `R(&)(...)` 绑定并调用，值 5 / 42 / 12345678 / 705 | SAME |
| C8 | 成员数据指针 `int S::*` | `p == &S::m` | SAME |
| C9 | `volatile int` 元素 | `const volatile int&` 只读访问 = 77 | SAME |
| C10 | 按值形参拷贝次数（1 元 / 2 元 `CVal`） | copies = 1 / 2 | SAME |
| C11 | `in_place` 0/1/3/5/8 元 | 返回地址 == storage、逐实参值、live_delta=1 | SAME |
| C12 | ctor 抛异常（3 元） | 异常值透传、`live=0`、类级 `operator new/delete` 计数配平（allocs==frees） | SAME |
| C13 | 8 个非 const 引用实参 | 全部写穿 1..8 | SAME |

合计 32 个 `C*` 观测行，`evidence/construct-cxx98.txt` vs `construct-cxx14.txt` **逐字相同**。

补充边界（`probe_extra.cpp`，6 行，两侧 SAME）：
- E01/E02 0 元 `apply`/`in_place` 对 POD 是**值初始化**（x=y=0，与 `new T()` 一致）；
- E03 `in_place` + `typelist<int&>` 引用写穿、地址一致；
- E04 `in_place` 抛异常：异常透传、无对象存活（live=0），storage 不变；
- E05 8 元「值 + 引用」交替混合：4 个引用全部写穿 1,2,3,4；
- E06 `apply` 抛异常：透传、live=0。

### 3.2 `typelist` 查询 / 变换（编译期结果，按运行期打印值差分，87 项）

差分方式：被测侧 `cxx14::typelist` + `tuple_size/tuple_element/contains/index_of/push_front/
push_back/concat`；参考侧用 `std::tuple<...>` 表达同一抽象表，`tuple_size/tuple_element` 用
std，`contains/index_of/npos` 用**真变参模板包递归**独立实现（未用被测库自证）；元素类型用
“与固定类型表逐项 `is_same` 的 16 位指纹”打印。结果全部 SAME：

| 组 | 项 | 覆盖 |
|---|---|---|
| size | T01~T05 | 空表 0、1/3/5/8 元、8 元重复 |
| tuple_element | T06~T13 | 逐位、重复类型第 4 元、`int& / const int& / const int / volatile char` 元素 |
| cv 表转发 | T14~T25 | `const/volatile/const volatile` 表 size 不变；元素加同顶层 cv；已带 cv 幂等；引用元素在 const 表下仍是引用（`add_const<int&> = int&`） |
| contains | T26~T35 | 头/中/尾命中、未命中、空表、cv 恒等不匹配、重复类型、cv 表转发 |
| index_of | T36~T45 | 首次出现、未命中=表长、空表 0、重复取首、cv 表转发 |
| npos | T46~T50 | 命中/未命中/空表/重复/cv 表，均 == 表长（哨兵不是 -1） |
| push_front/back、concat | T51~T68 | 空表、空+表、表+空、3 元、2+3 拼接、8+8；元素逐位 |
| 嵌套类型表 | T69~T73 | 外层 2 元、内层为 1 元表，内层 size/元素 |
| 深表 | T74~T87 | 64/96 元 size·首元命中·未命中·npos·第 63/95 元；64 元尾插=65；64+64 拼接=128 且第 127 元 |

`evidence/typelist-cxx98.txt` vs `typelist-cxx14.txt`（88 行）**逐字相同**。

### 3.3 元数宏族（22 项，`probe_macro.cpp`）

| # | 检查 | 结果 |
|---|---|---|
| M01~M06 | `CXX14_PP_NARG` 1/2/3/8/9/16 | 1/2/3/8/9/16 |
| M07~M09 | 括号保护下逗号：`(a,b)`、函数类型 `long(long,long)`、函数指针 `void(*)(int,int)` | 均计 **1**（未把受保护的逗号拆成多实参 → 不会静默产出错误元数类型表） |
| M10~M13 | `CXX14_TYPELIST_1/2/3/8` 展开 == 手写 typelist | 全 1（SAME） |
| M14~M17 | `CXX14_TYPELIST(...)` 统一入口 1/2/3/8 元 == 固定元数宏 | 全 1（SAME） |
| M18~M20 | 函数类型/函数指针作为唯一实参 | 结果为 **1 元**表、元素就是该函数(指针)类型 |
| M21~M22 | 统一入口 8 元全重复 == `CXX14_TYPELIST_8`；size=8 | SAME |

负向（契约 #29/#30/#32/#5，期望“编译失败”）实测：`CXX14_TYPELIST(...)` 9 元、16 元均失败且
诊断含 `CXX14_TYPELIST_ARITY`（契约声明的稳定诊断）；0 元失败；裸逗号 `std::pair<int,int>` 失败；
括号 workaround `CXX14_TYPELIST((int))` 失败；17 元失败（契约“>16 不承诺诊断文本”，实测失败即符合）。
9 元 `construct`（手写 9 元 typelist）失败、GCC 诊断为 `incomplete type`（契约 #16 声明“9 元以上
无特化 → 编译失败”）。**以上均为已声明边界，不记缺陷。**

### 3.4 变参模拟在 tuple / bind / function / vector-emplace 的运行效果（46 项）

同一场景两侧实现（被测侧 `cxx14::*`；参考侧 `std::*`），逐行打印运行结果：

- **tuple**：空 tuple size=0；1/3 元取值；8 元逐位顺序；**重复类型** `tuple<int,int,int>` 按位置
  取 11,22,33；`tuple<int&,int&>` 写穿（x=105）；**嵌套** `tuple<tuple<int,char>,double>`
  内层取值 7,'z',1.5；拷贝构造后取值。全 SAME。
- **bind**：0~8 元绑定实参逐档调用（返回值 0/7/12/123/1234/15/21/28/12345678）；占位符
  部分绑定（`bind(f2,_1,5)(3)=35`、`bind(f3,1,_1,3)(2)=123`）；重复类型绑定 + 同一 bind
  对象二次调用；绑定带状态 functor。全 SAME。
- **function**：0~8 形参 `function<int(int,...)>` 逐档调用；持有 bind 结果、functor；拷贝后仍
  可调用；bool 转换。全 SAME。
- **vector::emplace_back**（真实走 `allocator_traits::construct -> variadic::construct::in_place`）：
  0/1/2/3/4/5/6/7/8 元逐档构造，元素元数/和全部正确；20 次 emplace 触发扩容重分配后逐元素
  校验值不丢。SAME。
- **`make_shared` 0~8 元（in_place 的真实调用者）+ `vector::emplace(pos, 0/1/3 元)`**：
  `make_shared<Rec>()`…`make_shared<Rec>(1..8)` 的 arity/sum/use_count 与 std 逐行相同；
  `make_shared<Thr>(1,2,3)` 在 ctor 抛异常时异常透传、`live=0` 且 **ASan/LSan 无泄漏**
  （与 std::make_shared 异常路径一致）；`vector::emplace` 在 begin 处插入 0/1/3 元元素顺序与值
  正确。全 SAME。

`evidence/integration-cxx98.txt` vs `integration-cxx14.txt`（48 行）**逐字相同**。

### 3.5 tag 移动载体透传（契约 #27，4 项）

`construct<Taker, typelist<tag<Box>>>::apply(cxx14::move(src))`：目标拿到 payload=42，源被置空
（src_after=-1）；2 元混合 `(int, tag<Box>)`：a=7/payload=43/源置空；8 元混合（tag 在第 8 位）：
sum=28/payload=44/源置空；不经 construct 的直接 `new T(tag)` 对照同结果。全 SAME；ASan/UBSan 干净。

### 3.6 元数据类型自查（契约 #20，10 项）

`construct<T,TL>` 的 `value_type==T`、`typelist_type==TL`、`arity==n`（n=0~8）逐档 SAME；
`param1/param2` 对 `int&` 元素 == `int&`、对值元素 == `const A&`。全 SAME。

### 3.7 其他边界

- `null_type` 作为**元素**：`typelist<null_type>` 是 1 元表（size=1、contains=1、index_of=0、
  未命中=1、npos=1），与空表 `null_type`（size=0、contains=0）不混淆；`construct` 以
  `const null_type&` 实参构造正常。
- 引用到数组 / 引用到函数元素：`typelist<int(&)[3]>`、`typelist<const int(&)[3]>`、
  `typelist<int(&)()>` 与 `new T(...)` 对照，和/地址/值 SAME。
- 成员函数指针元素（`int (S::*)() const`、`int (S::*)(int)`）与 std 直写 `new` 对照，值 SAME。
- `detail::reverse`（内部名，契约 #34 明示不是公开面）：3 元表反转顺序正确、空表 0；
  仅 sanity，不进缺陷。

---

## 4. 动态工具 / 老编译器 / 32 位矩阵

| 探针集 | gcc15.2 x64 | gcc15.2 `-m32` | clang 22 | centos6 gcc 4.4.7 (C++98) vs g++-9 (C++14 ref) | ubuntu16 gcc 5.4 | ASan+UBSan |
|---|---|---|---|---|---|---|
| construct 32 项 | IDENTICAL | IDENTICAL | IDENTICAL | IDENTICAL | IDENTICAL | rc=0，无报告/无泄漏 |
| typelist 87 项 | IDENTICAL | IDENTICAL | IDENTICAL | IDENTICAL | IDENTICAL | — |
| macro 22 项 | 全部符合 | 同左 | 同左 | 同左 | 同左 | — |
| integration 46 项 | IDENTICAL | — | — | IDENTICAL | IDENTICAL | — |
| tag / extra / 引用数组函数 | IDENTICAL/正确 | — | — | — | — | rc=0，无报告/无泄漏 |

- 老编译器全部 **0 error / 0 warning**（`-Wall -Wextra -pedantic`，C++98 侧；`-m32` 在 host 与
  centos6 均实测可跑并与 64 位参考逐字相同）。
- ASan/UBSan 两轮（construct、tag）均无任何 sanitizer 报告；construct 的异常路径用类级
  `operator new/delete` 计数证明 allocs==frees（无泄漏，与 std `new T(...)` 抛异常时的语言级
  回收一致）。
- 另外把仓库既有 3 个 variadic 单测 TU（construct 6 TEST / typelist 6 TEST / forward 7 TEST）
  用 `-fsanitize=address,undefined` 重编译运行：**19/19 PASSED，0 sanitizer 报告**。
- 跨 TU ODR/链接检查（两个 TU 各取常量地址再比较）：`index_of::npos` 链接与地址一致 OK
  （有 out-of-class 定义）；`tuple_size::value` 取地址 → **undefined reference**（见 §6-OBS-3）。
- `-O2` / `-O3` 复跑 construct 32 项与 typelist 87 项：仍全部 IDENTICAL（优化级别不影响结论）。
- OBS-3 在三台编译器上复现一致：centos6 gcc 4.4.7 / ubuntu16 gcc 5.4 / 本机 gcc 15.2 均
  `t1~t4 LINK-FAIL`（value），`t5/t6 LINK-OK`（npos / ICE）；std C++14 对照（g++-9 / g++5.4 /
  g++15.2）均链接成功并输出 3。

### 4.1 模板递归深度（对齐契约“类型表无元数上限，只受编译器模板实例化深度限制”）

| 编译器（默认深度） | 200 | 300 | 400 | 440 | 500 | 512 | 900 |
|---|---|---|---|---|---|---|---|
| gcc 4.4.7（500） | ok | ok | ok | ok | FAIL（深度超限） | FAIL | FAIL |
| gcc 5.4（900） | ok | ok | ok | ok | ok | ok | FAIL |
| gcc 15.2（900） | ok | ok | ok | ok | ok | ok | FAIL |

每一档“ok”都运行校验 size/index_of/npos/push_back/第 N-1 元全对。断点严格落在各编译器
**默认模板深度**上（gcc4.4.7=500、gcc5/15=900），与契约声明一致 → **编译器限制，不记缺陷**。
（64/96/128 元深表查询在所有机器均正常。）

---

## 5. 契约对照（判定依据）

- 契约 #16~#27（construct 0~8 元 / in_place / 值·引用·函数·数组·volatile·成员指针元素 / tag）：
  声明 A/B 的语义逐条实测一致 → 实现符合，无 B3。
- 契约 #1~#15（null_type/typelist/tuple_size/cv 转发/tuple_element/contains/index_of/npos/
  push_front/push_back/concat）：实测一致，无 B3。
- 契约 #28~#31（固定元数宏/统一入口/NARG/9~16 诊断）：实测形状与诊断一致，无 B3。
- 契约 #32/#33（裸逗号必须 typedef、可变参模板语法不提供）：实测与声明一致（负向），不记。
- 契约 #34（`reverse` 只在 detail、非公开面）：按声明不把 detail 当公开面。
- 契约未声明项：按 `docs/round2-hunting-spec.md` §5 以 std C++14 行为为准；本轮所测项未出现偏差。

---

## 6. 非本模块缺陷的观察（编译期，按 spec §0 不计入缺陷；交 lead 转 functional 模块判定）

以下 2 条是在“变参模拟在 bind/function 场景”差分时撞到的**编译失败**（std 侧可编译）。
按本轮口径“仅编译期差异不算 bug”，且根因在 `functional/bind.hpp` / `functional/function.hpp`
而不在本模块，故**不计入本报告 B1/B2/B3 计数**，仅登记供 lead 转派：

**OBS-1：`cxx14::bind` 调用时不接受右值实参（std::bind 接受）**
```cpp
#include <cxx14/functional/bind.hpp>
static int f(int a, int b) { return a * 10 + b; }
int main() {
  cxx14::bind(f, cxx14::placeholders::_1, 5)(3);  // 编译失败
}
// g++ -std=c++98 -I <repo>/src/include x.cpp
// 诊断：cannot bind non-const lvalue reference of type 'int&' to an rvalue of type 'int'
//       no match for call to '(_Bind<...>) (int)'
// std 对照（C++14）：std::bind(f, std::placeholders::_1, 5)(3) == 35，可编译。
// 用左值 int a=3; ...(a); 则 cxx14 侧可编译且结果与 std 相同（本报告集成差分即用左值）。
// 根因位置（仅定位，不要求修）：bind.hpp 的 _Bind::operator() 形参为 _A1&（非 const 左值引用）。
```

**OBS-2：`cxx14::bind` / `cxx14::function` 要求 functor 提供 `result_type`（C++98 载体边界）**
```cpp
struct Acc { int operator()(int a, int b) const { return a * b; } }; // 无 result_type
cxx14::bind(Acc(), 2, 3)();          // 编译失败
cxx14::function<int(int,int)> g = Acc(); // 编译失败
// std 侧（C++14）用 decltype 推导，无需 result_type。
// 加 typedef int result_type; 后 cxx14 侧可编译且运行结果与 std 相同。
```
该边界大概率已在 functional 契约中以 B 类声明（本报告不引用其历史结论，交 functional 狩猎裁决）。

**OBS-3（候选 B2，待 lead 裁决；链接期，非运行期）：`tuple_size/contains/index_of::value`
缺少 out-of-class 定义，ODR-use 即链接失败；std C++14 对照正常**

- 现象：`cxx14::tuple_size<TL>::value` / `contains<TL,T>::value` / `index_of<TL,T>::value` 在
  `typelist.hpp` 中都是“类内初始化的 `static const`”（`static const size_t value = ...;`），
  头里**没有**对应的 out-of-class 定义（对比：同文件的 `index_of::npos` 在 273/284/296 行
  专门给了 out-of-class 定义）。于是任何 **ODR-use**（取地址、绑 const 引用、传给 `const&`
  形参如 `std::max`）都会在链接期报 `undefined reference`；仅作“按值比较/数组界/模板实参”
  等不 ODR-use 的用法正常。
- 最小复现（完整可编译）：
  ```cpp
  // x.cpp
  #include <cstddef>
  #include <cxx14/variadic/variadic.hpp>
  typedef CXX14_TYPELIST_3(int, char, double) L3;
  int main() {
    const std::size_t* p = &cxx14::tuple_size<L3>::value; // ODR-use
    return *p == 3 ? 0 : 1;
  }
  ```
- 复现命令：`g++ -std=c++98 -I <repo>/src/include x.cpp`
- 实际输出（逐字）：
  ```
  /usr/bin/x86_64-linux-gnu-ld.bfd: x.o: in function `main':
  x.cpp:(.text+0x1c): undefined reference to
    `cxx14::tuple_size<cxx14::typelist<int, cxx14::typelist<char,
     cxx14::typelist<double, cxx14::null_type> > > >::value'
  collect2: error: ld returned 1 exit status
  ```
- std 对照（C++14，可正常链接运行）：
  ```cpp
  #include <cstdio>
  #include <tuple>
  int main() {
    const std::size_t& v = std::tuple_size<std::tuple<int,char,double>>::value;
    printf("%lu\n", (unsigned long)v);   // 输出 3，链接成功
  }
  ```
- 分类：若按“接口定义缺失”口径可登记 **B2（P2，链接期）**；但 spec §0 明确“仅编译期差异不算、
  本库只追求运行效果等价”，且本现象不产生错误运行结果（程序根本链接不出来），故本轮不计数，
  **标记待裁决**。契约 #3/#7/#9 只声明了 `::value` 的语义值，未声明“不可 ODR-use”这一边界
  （契约 #10 反而专门声明了 `npos` 的“延迟定义”，说明 value 缺定义更像遗漏）。
- 证据：`evidence/odr-t1.err`~`odr-t6.err`、`evidence/odr-summary.txt`、`evidence/odr-crosstu.err`；
  老编译器复现：centos6 gcc4.4.7 / ubuntu16 gcc5.4 上 t1~t4 均 LINK-FAIL、t5/t6 LINK-OK，
  std C++14 对照两侧均链接成功（详见 `evidence/odr-remote-summary.txt`）。

---

## 7. 未覆盖 / 残留（诚实登记）

1. 本模块**无运行期缺陷**的结论仅覆盖上述探针集合；9 元及以上按契约不可用，未做运行期验证。
2. 未在 win11(MSVC)/macos 上跑（本任务口径要求的矩阵为本机 + centos6 + ubuntu16 + `-m32`）。
   `variadic_pp.hpp` 有专门的 MSVC 传统预处理器适配（`CXX14_DETAIL_PP_EXPAND`），本报告未验证
   MSVC 分支的运行期结果（宏只影响编译期形状）。
3. 过度对齐（>16 字节）的 `in_place` 存储、`storage==0` 等属调用方契约内的 UB 场景，未构造
   （两侧同 UB，不构成差分）。
4. `CXX14_TYPELIST` 的“实参先在展开时爆出裸逗号导致计数错”是契约 §6.9 明确声明的限制；
   实测此类用法均**编译失败**而非静默产出错误表，未做穷举组合。
5. tag 元素只测了 1/2/8 元且 tag 在第 1、第 2、第 8 位；tag 在 3~7 元中间位未逐档覆盖
   （`construct_param<tag<X>>` 与位置无关，同一 `const tag<X>&` 形参，风险极低）。
6. 任务板提到的 `pop_front` / `transform` 不存在（判定见 §0），未测。

---

## 8. 证据文件索引（均在 `hunt-reports/variadic/`）

| 文件 | 内容 |
|---|---|
| `construct_cases.inc` + `probe_construct_emu.cpp` / `probe_construct_std.cpp` | construct 32 项差分（C++98 库 vs C++14 `new T(...)`） |
| `typelist_cases.inc` + `probe_typelist_emu.cpp` / `probe_typelist_std.cpp` | typelist 87 项差分（vs `std::tuple` + 包递归） |
| `probe_macro.cpp` | 宏族 22 项 + 负向用法 |
| `integration_cases.inc` + `probe_integration_emu.cpp` / `probe_integration_std.cpp` | tuple/bind/function/vector-emplace 46 项差分 |
| `probe_tag.cpp` / `probe_extra.cpp` | tag 透传 / in_place 与异常补充边界 |
| `run_all.sh` | 一键复现（本机 + centos6/ubuntu16） |
| `evidence/construct-cxx98.txt` / `construct-cxx14.txt` | construct 差分原始输出（diff 为空） |
| `evidence/typelist-cxx98.txt` / `typelist-cxx14.txt` | typelist 差分原始输出（diff 为空） |
| `evidence/integration-cxx98.txt` / `integration-cxx14.txt` | 集成差分原始输出（diff 为空） |
| `evidence/macro-cxx98.txt`、`extra-*.txt`、`tag-cxx98.txt`、`meta-cxx98.txt`、`nullelem-cxx98.txt`、`refarr-fn-*.txt`、`reverse-detail-cxx98.txt` | 各组观测 |
| `evidence/construct-asan-ubsan-cxx{98,14}.txt`、`tag-asan-cxx98.txt` | ASan/UBSan 运行输出（无报告） |
| `evidence/construct-m32.txt`、`typelist-m32.txt` | 32 位输出（与 64 位参考一致） |
| `evidence/odr-t1.err`~`odr-t6.err`、`odr-summary.txt`、`odr-crosstu.err`、`odr-remote-summary.txt` | §6-OBS-3 的 ODR-use 链接证据（value 失败 / npos 成功 / ICE 成功 / std 对照成功，三编译器一致） |
| `evidence/makeshared-cxx98.txt` / `makeshared-cxx14.txt` / `makeshared-asan-cxx98.txt` | make_shared 0~8 元与抛异常路径差分 + ASan/LSan |
