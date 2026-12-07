# R2-HUNT-functional（functional 模块 Round-2 blind hunt 报告）

> 任务：task-12（hunter-functional）；范围 `src/include/cxx14/functional/**`、
> `src/tests/unit/functional/**`（只读）。
> 基线：本机 `~/桌面/tmp/cxx14-local/on_cxx98`（HEAD `4840e3b`，产品源码未改动，
> `git status` 干净）。
> 判定口径：`docs/round2-hunting-spec.md` §0（只记 B1/B2/B3；语言限制、纯编译期
> 差异不记）；契约对照 `docs/test-contract/functional.md`。
> 纪律：盲猎，未读 `第五轮bug审查.md` 与 `reports/` 历史结论；实验代码全部在
> `hunt-reports/functional/` 下。

## 0. 结论摘要

**B1 = 1，B2 = 1，B3 = 0**（另：**文档缺陷 1 条**，按任务要求单列、不计产品 bug）。

| 编号 | 分类 | 严重度 | 一句话 |
|---|---|---|---|
| R2-FUNCTIONAL-001 | **B1 背离 std** | P3 | `bind(f, arr)` 绑定「非 const 数组左值」时存储类型被多加了 const（`const T*`，std 为 `T*`），运行期重载选择不同（107 vs 207） |
| R2-FUNCTIONAL-002 | **B2 接口缺失**（契约声明但未实现；编译期可调用性） | P2 | `bind<R>` 的返回类型 `_Bind_result` 缺 const `operator()`（0~8 元全缺），契约 §1 #29/#30 声称「同基类」；std/TR1 可 const 调用，本库直接编译失败 |
| DOC-001 | 文档缺陷（不计） | — | 契约 §1 #51/#53 与 §2 差异 #6 / §8 #6 对 PMD 弱结果类型自相矛盾；实现与 std/C++14 一致（PMD → `_Res&`），§2/§8 是 A-009 修复前的旧文案 |

最严重发现：**R2-FUNCTIONAL-002**（P2，契约声明的接口缺失，const 绑定的
`bind<R>` 结果不可调用）；**唯一运行期 B1** 是 R2-FUNCTIONAL-001（P3，数组 decay
多 const 导致重载派发不同）。

---

## 1. 环境与工具

| 项 | 内容 |
|---|---|
| 本机 | Ubuntu 26.04，g++ 15.2.0、clang++ 22.1.2 |
| 老编译器 | `ssh centos6` g++ 4.4.7；`ssh ubuntu16` g++ 5.4.0（探针 scp 到 `~/r2hunt-func/`，include 树随探针同步） |
| 32 位 | 本机 `-m32`（i386 libstdc++ 可用） |
| 动态工具 | ASan + UBSan（`-fsanitize=address,undefined -fno-sanitize-recover=all`；本机需 `LD_PRELOAD=$(g++ -print-file-name=libasan.so)`）；LSan（ASan 内建） |
| 差分方法 | 同一份探针源码 `#ifdef USE_STD` 切换 `<cxx14/...>`（`-std=c++98`）与 `std::`（`-std=c++14`/`-std=c++17`），运行后 `diff` 逐行比对 |
| 探针/证据目录 | `~/桌面/tmp/cxx14-local/hunt-reports/functional/`（`p_*.cpp`、`out_*.txt`、`repro/`） |

编译命令模板：

```bash
INC=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
g++ -std=c++98 -Wall -Wextra -pedantic -I $INC  x.cpp            # cxx14 侧
g++ -std=c++14  -Wall -Wextra -pedantic -DUSE_STD x.cpp          # std 侧
# std::invoke 对照探针（C++14 无 std::invoke，按 C++17 的 INVOKE 语义对照）：
g++ -std=c++17 -Wall -Wextra -pedantic -DUSE_STD x.cpp
```

---

## 2. 覆盖范围与方法

scope：`function.hpp`(5242 行)、`bind.hpp`(3899)、`invoke.hpp`(1287)、
`mem_fn.hpp`(949)、`result_of.hpp`(926)、`reference_wrapper.hpp`(344)、
`function_objects.hpp`(181)、`detail/arity_macros.hpp`；`src/tests/unit/functional/**`
只读（未以其为证据源，仅确认其覆盖面口径）。

1. **逐值差分**（17 个探针，见 §5）：`function` 构造/调用/空态/target/
   target_type/拷贝/赋值/swap/tag-move/异常/成员指针/refwrap/bind 组合；
   `bind`/placeholders 参数个数与顺序/重复占位符/嵌套/成员函数对象形态/
   成员数据引用语义/decay/bind&lt;R&gt;/const binder/0~8 元；`mem_fn` 0~8 元、
   4 种 cv 成员函数、变参成员函数、临时/const/指针/refwrap/智能指针对象、
   成员数据 cv；`invoke` 0~8 元、INVOKE 4 类对象形态、PMD cv；`reference_wrapper`
   ref/cref/get/转换/去重/addressof 绕过重载 `operator&`/PMD/数组/函数；
   `hash` 特化语义（相等键相等哈希、±0、指针、string、float/double/long double）；
   运算符函数对象（算术/比较/逻辑/位运算 + 6 个透明比较 + 3 个透明逻辑，含短路）。
2. **边界/异常**：空 function 各 arity 调用抛 `bad_function_call`（0~8 全档，
   验证无 SEGV、`g_called=0`）；目标抛异常后的可复用性；拷贝构造抛异常时原对象
   不变且无泄漏（资源计数 + LSan）；自赋值/自 swap/自 tag-move。
3. **对象/类型矩阵**：const、volatile、const volatile；左值/指针/refwrap/智能指针/
   临时量；派生类与**多重继承**（指针调整，第二基类 PMF/PMD，含多级派生）。
4. **动态工具**：17 个探针全部 ASan+UBSan+LSan 通过（0 报告）。
5. **老编译器 + 32 位**：17 个探针对照 gcc 4.4.7（centos6）、gcc 5.4
   （ubuntu16）、clang 22、`-m32`——输出与 x86-64 g++ 15 逐行相同（缺陷 1 的
   `207 vs 107` 差异在所有机器上稳定复现，见 §3.1）。

> 说明：本模块实现质量很高，上面的正向差分面**未发现**运行期差异；两条缺陷
> 均来自「非主流但可运行/可编译」的边角（数组绑定 decay 细节、`bind<R>` 的
> const 调用面）。

---

## 3. 缺陷清单

### R2-FUNCTIONAL-001（B1 背离 std，P3）

- **现象**：`cxx14::bind(f, arr)` 绑定「元素为非 const 的数组左值」时，绑定实参
  的 decay 结果被多加了 `const`（存储 `const T*`；std/`[func.bind]` 的
  `decay<BoundArgs>::type` 是 `T*`）。当被调可调用体对 `T*`/`const T*` 都有
  重载时，**运行期调用到的重载不同、返回值不同**（本复现 207 vs 107）。
- **根因位置**（不要求修法，仅定位）：`bind.hpp:3603..3662`（`bind` 0~8 元，
  共 48 处）用 `typename decay<const _B0&>::type` 推导存储类型；形参 `const _B0&`
  使 `_B0` 的数组元素获得 const，数组 decay 后即为 `const T*`。同理影响
  tag 形参族与 `bind<R>` 族。
- **最小复现**（`repro/r1_bind_array_decay.cpp`，完整可编译）：

```cpp
#include <cstdio>
#ifdef USE_STD
# include <functional>
# define NS std
# define STD_MODE 1
#else
# include <cxx14/functional/functional.hpp>
# define NS cxx14
# define STD_MODE 0
#endif

struct PtrOverload {
  typedef int result_type;
  int operator()(int* p) const       { return 100 + p[0]; }
  int operator()(const int* p) const { return 200 + p[0]; }
};

int main() {
  int arr[2] = {7, 8};
  std::printf("value=%d\n", NS::bind(PtrOverload(), arr)());
  std::printf("mode=%s\n", STD_MODE ? "std-c++14" : "cxx14-c++98");
  return 0;
}
```

- **复现命令**：

```bash
INC=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
g++ -std=c++98 -Wall -Wextra -pedantic -I $INC repro/r1_bind_array_decay.cpp -o r1.cxx14
g++ -std=c++14 -Wall -Wextra -pedantic -DUSE_STD repro/r1_bind_array_decay.cpp -o r1.std
./r1.cxx14 ; ./r1.std
```

- **实际输出（cxx14, g++15.2/x86-64）**：

```
value=207
mode=cxx14-c++98
```

- **std 输出（std, g++15.2/-std=c++14）**：

```
value=107
mode=std-c++14
```

- **机器一致性**：clang 22（207/107）、centos6 g++4.4.7（207；std 侧
  `-std=c++0x` 107）、ubuntu16 g++5.4（207/107）、`-m32`（207）全部稳定复现。
- **分类**：**B1 背离 std**（运行期可观察：重载派发不同）。
- **契约是否已声明**：**已声明一般语义、未声明该细节**——
  `docs/test-contract/functional.md:54` §1 #28（A 类）边界列写明「绑定实参
  decay（BUG-FUNCTIONAL-008）」，即应等价 std decay；数组/const 细节未单列。
- **说明 / 影响面**：除重载派发（上述运行期差异）外，还会让「可调用体形参为
  `T*`（非 const）」的 std 合法代码在 cxx14 侧编译失败（编译期面，按规范不单列）。
  受影响的绑定实参：元素非 const 的数组左值（含 `volatile` 数组元素，会变成
  `const volatile T*`）；const 数组不受影响（两边同为 `const T*`）。

### R2-FUNCTIONAL-002（B2 接口缺失 / 契约不符，P2）

- **现象**：`cxx14::bind<R>(...)` 返回的 `_Bind_result<...>` **没有任何
  `const operator()` 重载**（9 个元数档位、0~8 元全缺），通过 `const` 引用调用
  bind&lt;R&gt; 结果时编译失败；std（libstdc++ TR1 扩展）同一写法正常编译且运行
  返回 2。契约 §1 #29/#30 明确声明「`bind<R>` 的 const `operator()` 同基类 /
  `_Bind`/`_Bind_result` 的 const `operator()`（0~8 元）」，属实现与契约不符。
- **根因位置**（仅定位）：`bind.hpp:2447..3899` 的 9 个 `_Bind_result` 偏特化里
  只有非 const `operator()`（每档 9 个、共 81 个），无一个 `) const` 版本；
  对照同文件 `_Bind` 每个档位 81 个非 const + 81 个 const 重载（BUG-FUNCTIONAL-010
  的修复只落到 `_Bind`，漏了 `_Bind_result`）。
- **最小复现**（`repro/r2_bind_result_const_call.cpp`，完整可编译）：

```cpp
#include <cstdio>
#ifdef USE_STD
# include <functional>
# define NS std
#else
# include <cxx14/functional/functional.hpp>
# define NS cxx14
#endif

struct F {
  typedef int result_type;
  int operator()(int a) const { return a + 1; }
};

template <class B>
int call_const(const B& b, int a) { return b(a); }   // 通过 const 引用调用 binder

int main() {
  int a = 1;
  std::printf("value=%d\n",
              call_const(NS::bind<int>(F(), NS::placeholders::_1), a));
  return 0;
}
```

- **复现命令**：

```bash
INC=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
g++ -std=c++14 -Wall -Wextra -pedantic -DUSE_STD repro/r2_bind_result_const_call.cpp -o r2.std
./r2.std
g++ -std=c++98 -Wall -Wextra -pedantic -I $INC repro/r2_bind_result_const_call.cpp -o r2.cxx14
```

- **实际输出（cxx14 侧）**：**编译失败**（g++15.2，`repro/r2.cxx14.build.log`）：

```
repro/r2_bind_result_const_call.cpp:21:45: error: no match for call to
  ‘(const cxx14::_Bind_result<int, F(cxx14::_Placeholder<1>)>) (int&)’
```

- **std 输出（std 侧编译并运行）**：

```
value=2
```

- **对照（同 TU 内 `_Bind` 版本可 const 调用，证明缺口只在 `_Bind_result`）**：
  `repro/r2_control_bind_const.cpp`（把 `bind<int>` 换成 `bind`）cxx14 编译通过、
  输出 `value=2`。
- **机器一致性**：clang 22 cxx14 编译失败（1 条 error）/std 通过并输出 2；
  centos6 g++4.4.7 cxx14 编译失败/std（`-std=c++0x`）通过并输出 2；
  ubuntu16 g++5.4 同。
- **分类**：**B2 应提供的接口缺失**（接口/可调用性缺失；契约 §1 #29/#30 声明）。
  *判定备注*：该缺陷只在编译期暴露（运行期无可观察差异），严格按
  `round2-hunting-spec.md` §0「纯编译期差异不记」存在分类争议；但它是**契约
  明确声明的 A/B 行为**（规范 §5：契约声明为 A/B → 实现不符即 bug），且 std
  同写法可运行，故按 B2 上报，建议 lead 在裁决阶段确认口径。
- **契约是否已声明**：**已声明**——
  `docs/test-contract/functional.md:55` §1 #29（B 类）边界列「`bind<R>` 的 const
  `operator()` 同基类」；`:56` §1 #30（A 类）「`_Bind` / `_Bind_result` 的 const
  `operator()`（0~8 元）…（BUG-FUNCTIONAL-010，81 个转发重载 × 9 档）」。
- **为什么既有测试没抓到**（测试覆盖缺口，只读核对）：
  `src/tests/unit/functional/functional_bind_test.cpp:256` 的
  `TEST(FunctionalBind, ConstCallOperator)` 注释即写明「覆盖 `_Bind` 的 const
  operator() 族」，全用例只调 `cxx14::bind(...)`，**没有一例 `bind<R>`；
  `functional_coverage_instantiations_test.cpp:737-740` 覆盖了 `bind<R>` 的
  0~2 元调用但也都是非 const 调用** → `_Bind_result` 的 const 族成了测试盲区，
  契约 #29/#30 的声明因此未被验证。
- **附带的同族未声明差异（不单独计缺陷）**：std/TR1 的 `_Bind_result` 有
  `typedef _Result result_type;`，本库没有（`repro/r2b_bind_result_no_result_type.cpp`
  编译失败，std 侧通过）。契约未声明该 typedef，且属编译期差异 → 仅记录，
  建议随 002 一并评估。

---

## 4. 文档缺陷（按要求单列，不计产品 bug）

### DOC-001：契约对 PMD 弱结果类型自相矛盾

- **矛盾点**：
  - `docs/test-contract/functional.md:77` §1 #51（B 类）与 `:79` §1 #53（B 类）：
    **成员数据指针（PMD）弱结果类型为 `_Res&`**（A-009/A-010 修复，
    `result_of<PMD(Obj*)>::type == _Res&`），`reference_wrapper<PMD>` 由此支持；
  - `docs/test-contract/functional.md:123` §2 已知差异 #6：「成员数据指针**无**
    `R&` 弱结果类型；`R&` 由 `mem_fn` 包装供给（BUG-009）」；
  - `docs/test-contract/functional.md:257-258` §8 #6：「成员数据指针无弱结果类型…
    `result_of` 直接对成员数据指针无 `::type`」。
- **实现实测**（`repro/doc_result_of_pmd.cpp`）：

```bash
INC=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
g++ -std=c++98 -Wall -Wextra -pedantic -I $INC repro/doc_result_of_pmd.cpp -o d && ./d
# 输出（g++15.2 / clang22 / centos6 g++4.4.7 / ubuntu16 g++5.4 一致）：
# pmd_is_int_ref=1      <- cxx14::result_of<PMD(C*)>::type == int&
# pmd2_is_int_ref=1     <- functional_contract::result_of 同一实体
# fp_is_int=1           <- 函数指针弱结果类型正常
```

- **判定**：实现与 **§1 #51/#53 及 std C++14 一致**（PMD → `_Res&`）；
  §2 差异 #6 与 §8 #6 是 A-009/A-010 修复前的过期文案 → **文档缺陷，不是产品
  bug**（若按 §2/#6 口径测试会误判为 B1）。建议文档侧删改 §2 #6、§8 #6。

---

## 5. 未发现面（正向覆盖清单，结论=未发现差异）

以下 17 个探针全部 `diff` 逐行相同（cxx14 C++98 vs std C++14/17），且在
g++15/clang22/g++5.4/g++4.4.7 + `-m32` + ASan/UBSan/LSan 下一致：

| 探针 | 覆盖内容 |
|---|---|
| `p_function.cpp` | function 构造（函数指针/函数对象/成员函数/成员数据/refwrap/bind）、空态、target/target_type、拷贝/赋值/swap、void 丢弃、mutable 状态、大对象堆存储、空指针判空、const 调用 |
| `p_function2.cpp` | 资源计数（构造/拷贝/析构配平，LSan 0 泄漏）、拷贝抛异常时赋值强保证、自赋值/自 swap/自 tag-move、target 指针、PMF/PMD/refwrap 目标、tag 移动源空、异常传播后可复用 |
| `p_bind.cpp` | 绑定值/占位符重排/重复占位符/嵌套 bind（2~3 层）/成员函数 5 种对象形态/成员数据引用语义/decay（值、string、字面量）/const binder/bind&lt;R&gt;/traits/8 元 |
| `p_bind2.cpp` | bind&lt;R&gt; 结果转换（double/int/long/unsigned/unsigned char/char/bool/string）、引用结果、数组成员指针（PMD→数组引用）与 `invoke`/`mem_fn`/refwrap 互操作 |
| `p_bind3.cpp` | 嵌套 0 元/占位符乱序 7 元/自由函数作目标/bind PMD 的 const、volatile 身份/成员函数 + 对象指针；**发现缺陷 1（数组 decay）** |
| `p_bindR.cpp` | bind&lt;R&gt; 非 const 路径运行期值（转换、溢出截断、string、function 包装、PMD/PMF、拷贝） |
| `p_bindobj.cpp` | 占位符作为 INVOKE 对象（成员函数/成员数据 × 对象/指针/const/volatile/refwrap）、占位符 2 作对象、返回引用身份 |
| `p_memfn.cpp` | mem_fn 0/1/2 元、cv 成员函数、对象/指针/refwrap/临时/派生、成员数据读写、变参成员函数、与 function/bind 组合 |
| `p_invoke.cpp` | invoke 0/2 元、PMF 对象/指针/const/refwrap/智能指针/派生、PMD 对象/指针/const/refwrap/shared_ptr、vararg、void+引用形参 |
| `p_extra.cpp` | function 从 `ref(函数)`/函数引用/函数指针构造与 target_type、invoke 以 refwrap 为可调用体、mem_fn 7 参成员函数 8 元、volatile/const volatile 成员函数、bind 8 绑定实参×8 占位符、function bool 上下文（`if/!/==0`）、target 指针稳定性、function 套 function |
| `p_arity.cpp` | is_placeholder/is_bind_expression（含嵌套 bind/refwrap 形态）、bind 5~8 元、invoke 8 元、mem_fn 5 参、refwrap 5 参调用、function 包装 bind/嵌套 function/void 丢弃 |
| `p_refwrap.cpp` | ref/cref 基本语义、get/转换/拷贝/重新绑定、callable wrapper（函数/函数对象/函数指针）、PMD 目标（对象/指针/refwrap/const/volatile）、数组、重载 `operator&` 绕过、const wrapper |
| `p_wrap2.cpp` | ref/cref 的 const/volatile/const volatile 形态、函数类型 wrapper、function 从 `ref/cref(function)`/`cref(functor)` 构造与 target_type、wrapper 拷贝共享对象、ref/cref 去重 |
| `p_cv.cpp` | PMD cv 传播 76 项：mem_fn/invoke/refwrap/bind × 对象/指针/refwrap × const/volatile/const volatile × 成员 cv，含地址身份 |
| `p_mi.cpp` | 多重继承：第二基类 PMF/PMD 经 mem_fn/invoke/bind/function/refwrap 的指针调整与地址身份 |
| `p_fobj_hash.cpp` | plus/minus/…/logical/bit 全部运算对象、6 透明比较 + 3 透明逻辑（混合类型、短路、is_transparent）、hash 语义（相等键、±0、指针、string、float/double/long double、enum） |
| `p_empty_arity.cpp` | 空 function 0~8 元调用全部抛 `bad_function_call`（无 SEGV/无目标误调用，`g_called=0`） |

**已知且按规范不记的边界**（实测存在、属语言限制/契约已声明，未计缺陷）：

1. 右值/临时量作调用实参：`bind`/`invoke`/`reference_wrapper::operator()` 实参
   须左值（契约 §7-4/§8 #4，C++98 无转发引用）；
2. 无 `result_type` 的可调用体经 bind/refwrap 调用返回 void（契约 §1 #17/#28、
   §8 #5，TR1 弱结果口径；`function` 直接存储不受影响）；
3. 临时对象 + **非 const** 成员函数（`mem_fn(&C::f)(C(), ...)`）在 C++98 无法
   区分 const 左值/右值 → 编译失败（`mem_fn.hpp:545` 注释、§8 #8 已声明）；
4. `mem_fn`/`invoke`/`function` 8 元上限、`bind` 9 个绑定实参拒绝（§7-6，
   负向用例已声明）；
5. `bind` 绑定实参无 tag/移动入口、`bind` 可调用体 tag 形参返回 `rvalue<_Bind>`
   载体（§2 #11/#12 已声明）；
6. `function` 无 SBO、无 `operator==(nullptr_t)`、`function(0)` 拒绝（§7/§8 已声明）。

---

## 6. 复现材料索引（均在本目录）

```
hunt-reports/functional/
├── p_*.cpp / out_*.{cxx14,std}.txt      17 个差分探针与逐行输出
├── *.asan.* / *.m32.*                   ASan/UBSan、-m32 构建与输出
├── repro/
│   ├── r1_bind_array_decay.cpp          ！缺陷 1 最小复现（cxx14/std 同源）
│   ├── r1.{cxx14,std}.out               实际/std 输出（207 / 107）
│   ├── r2_bind_result_const_call.cpp    ！缺陷 2 最小复现
│   ├── r2.cxx14.build.log               cxx14 侧编译失败证据
│   ├── r2.std.out                       std 侧运行输出（value=2）
│   ├── r2_control_bind_const.cpp        _Bind 可 const 调用对照（value=2）
│   ├── r2b_bind_result_no_result_type.cpp  _Bind_result 无 result_type 证据
│   └── doc_result_of_pmd.cpp/.out       DOC-001 契约矛盾核对证据
└── smoke.cpp / min_*.cpp                早期最小试探（可忽略）
```

## 7. 时限与状态

- 认领时间 10:46，报告落盘 11:2x，**未超 90 分钟硬截止**；
- 产品源码与既有测试**未修改**（`on_cxx98` 工作树干净）；
- P1 缺陷：**无**（未触发立即上报条件）；
- 未解决/待裁决：R2-FUNCTIONAL-002 的分类口径（B2 vs「纯编译期不记」）、
  DOC-001 的文档修订归属。
