# 1.1.1 utility：const-volatile-mutable 属性审计与验证

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（const-volatile-mutable） |
| 模块 | utility（公开头 2 个：`include/cxx14/utility/utility.hpp` 212 行、`include/cxx14/utility/index_sequence.hpp` 200 行） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/utility` / `ver111/utility`（基于 1.1.0 `11c465f3`，新建独立 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/utility`、`bits/stl_pair.h`、`bits/stl_iterator_base_types.h`；以及 `third_party/gcc-6.4` 的 `tuple_size/tuple_element` cv 转发原文 |
| 审计维度 | const pair/tuple 访问、const 重载对、const 传播、volatile、mutable、cv 静态成员、const 对象可用性、explicit/默认特殊成员、noexcept/constexpr、访问控制 |
| 结论 | **P0 = 0**（const pair/tuple 访问与 GCC 6.4 逐项一致，无 const 重载缺失、无常量性丢失）；P1 = 2 项（noexcept/constexpr 属性族，登记不改）；P2 = 2 项（const/volatile/mutable 专项测试缺口→本轮补；契约 B 行复核） |
| 测试 | 新增 `tests/unit/utility/const_volatile_mutable_test.cpp`（7 TEST，全部黑盒、纯 C++98、GLOB 自动注册） |
| 源码改动 | **无**（const 族未发现 P0；不做与 C++14 语义无对应关系的伪修复） |
| 结果 | utility 单元 8/8 PASS；全量 ctest **248/248 PASS**；负向 utility 12/12 PASS；测试纯净度 8/8 PASS；契约对账 5/5 PASS；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮，与其他模块一致）**
  - **P0**：C++14 合法用法在 cxx14 不可用（**const 对象 / const API 不可用一律 P0**）、可编译但 const 传播/语义错误、const 重载缺失、非 const 误暴露。
  - **P1**：属性差异影响可观察行为（异常规格、常量求值、重载参与），但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：文档化边界、诊断差异、测试/契约缺口、仅影响元数据。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记的 C++98 近似边界；N/A = C++14 utility 公开面本来不存在该属性。
- **对照方式（双轨）**
  1. **C++14 语言模式对拍**：同一探针以 `-std=c++14 -I include`（cxx14，宿主使用 vendored GCC 6.4 标准库头）编译，逐项 `is_same`/`decltype` 断言 C++14 语义；
  2. **C++98 目标档压测**：`g++ -std=c++98 -I include`（库实际目标档）以具名引用绑定 + 地址 const 归属探针验证同一批 const 语义；
  3. **否定形态**：`volatile pair` 的 `get` 在 cxx14 与 GCC 6.4 std **同样被拒绝**（不得多提供）。
- **探针位置**（只读审计资产，按约定放桌面 tmp、不入库）：
  - `/tmp/util111/probe.cpp`：C++14 对拍矩阵（20 项）；
  - `/tmp/util111/matrix98.cpp`：C++98 const 压测矩阵（18 项）；
  - `/tmp/util111/vol2.cpp`、`/tmp/util111/vol_neg.cpp`：volatile 元素/tuple traits 与 `get(volatile pair&)` 否定形态；
  - `/tmp/util111/attr2.cpp`、`/tmp/util111/noex_swap.cpp`、`/tmp/util111/ce_cxx.cpp`、`/tmp/util111/ce_std.cpp`：noexcept/constexpr/piecewise/integer_sequence 属性对拍。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 要求 const 可用而 cxx14 不可用」「const 重载缺失」「const 传播错误」类问题；`get` / `tuple_size` / `tuple_element` / `piecewise_construct_t` / `integer_sequence` 的 const 面逐项与 GCC 6.4 一致 |
| P1 | 2 | ① `get` / `swap` 缺 `noexcept`（GCC 6.4 为 `constexpr ... noexcept` / 条件 noexcept）；② `get` / `piecewise_construct` / `integer_sequence` 缺 `constexpr` —— C++98 不可精确表达，按全库约定登记不改（§5） |
| P2 | 2 | ① const/volatile/mutable 专项测试缺口（本轮补 7 TEST）；② 契约 #41 已登记的「按类型 `get<T>(pair&&)` 右值载体缺失」B 边界复核仍成立，未改契约文档（写范围外） |
| B 边界（保持） | 3 类 | `get<T>(pair&&)` / `get<I>(pair&&)` 的 C++14 右值形态 → tag 载体（契约 #19/#41）；`integer_sequence::size()` 函数 → `size` 静态数据成员（K5）；`declval`/`move`/`forward` 属 move 模块载体语义，本模块只验证可达性 |

## 3. const pair / const tuple 访问矩阵（P0 专项）

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P1** = 属性族登记；**B** = 既有登记边界。

### 3.1 const 对象 / const 引用 / const 传播

| # | 场景 | C++14（GCC 6.4 参考） | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `const pair<int,int>` 直接成员读取 | `p.first`/`p.second` 只读可用 | 一致（public 成员，无 mutable） | A | `UtilityConst.ConstPairObjectApi` |
| 2 | `get<0/1>(const pair<int,int>&)` | 返回 `const int&` | 返回 `const int&`（地址 = 成员地址，const 归属正确） | A | 同上（`element_ptr_kind` 地址归属探针）；探针 `probe.cpp` 20/20 |
| 3 | `get<0>(const pair<E,int>&)`（类元素） | 返回 `const E&`，不复制 | 一致；`copy_ctor_count()==0` | A | `UtilityConst.ConstClassElementNoCopy` |
| 4 | `get<0>(const pair<const int,int>&)` | 返回 `const int&` | 一致 | A | `matrix98.cpp`；`probe.cpp` |
| 5 | `get<0>(const pair<volatile int,int>&)` | 返回 `const volatile int&`（const 叠加在 volatile 元素上） | 一致 | A | `vol2.cpp`（std 对照同为 1） |
| 6 | `get<0>(const pair<int&,int>&)` | **返回 `int&`**：cv 不能限定引用，const pair 仍写穿 referent（[pair.astuple]） | 一致（写穿可观察） | A | `UtilityConst.ConstPairReferenceElementWriteThrough`；`probe.cpp`/`matrix98.cpp` |
| 7 | `get<0>(const pair<const E&,int>&)` | 返回 `const E&` | 一致 | A | 同上 |
| 8 | `get<T>(const pair<T,Up>&)` 按类型 const 形态 | `const T&`（引用元素折叠为自身） | 一致 | A | `UtilityConst.ConstOverloadSelection`；契约 #41 |
| 9 | `get<T&>(const pair<T&,Up>&)` | `T&`（可写穿） | 一致 | A | `matrix98.cpp`；`probe.cpp` |
| 10 | `get<0/1>(pair&)` 非 const 形态 | 返回元素 `T&`，可写 | 一致 | A | `UtilityConst.ConstOverloadSelection` |
| 11 | 非 const pair 经 const 引用视角 | 选中 const 重载，只读 | 一致（`element_ptr_kind==0`） | A | `ConstOverloadSelection` |
| 12 | `get<Int>(tag<pair>&)` 的 const 元素传播 | C++14 `get(pair&&)` 返回 `T&&`；常量性随元素 | `tag<const int>` / `tag<const int&>`，`get()` 返回 const 引用、只读 | A（B 载体） | `UtilityConst.TagGetConstPropagation` |
| 13 | `get<Int>(tag<pair>&)` 的非 const/引用元素 | `T&&` 写穿原元素 | `tag<int>`/`tag<int&>` 写穿 | A（B 载体） | 同上 |
| 14 | `volatile pair` 的 `get` | C++14 无 volatile 重载 → 拒绝 | **同样拒绝**（5 处 error；std 对照 7 处 error），未多提供 | A（否定形态） | `/tmp/util111/vol_neg.cpp`、`vol_std_neg.cpp` |

### 3.2 tuple_size / tuple_element 的 cv 转发

| # | 场景 | C++14（GCC 6.4 `tuple_size<const/volatile T>`、`tuple_element<I, const/volatile T>`） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 15 | `tuple_size<const pair>` / `<volatile>` / `<const volatile>` | 2，且派生 `integral_constant<size_t,2>`（LWG2313） | 一致（经 variadic cv 转发到 `utility.hpp` 的 pair 特化） | A | `UtilityConst.CvTupleTraits` |
| 16 | `tuple_element<0/1, const pair>` | const 元素 | 一致 | A | 同上 |
| 17 | `tuple_element<0, volatile pair>` / `<const volatile>` | volatile / const volatile 元素 | 一致 | A | 同上；`probe.cpp` |
| 18 | 引用元素的 cv 忽略规则 | `tuple_element<0, const pair<int&,int>>` = `int&` | 一致 | A | `matrix98.cpp`；`probe.cpp` |
| 19 | 类元素的 const 转发 | `const T`（不复制元素） | 一致 | A | `CvTupleTraits` |

### 3.3 静态 const / mutable / 特殊成员

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 20 | `piecewise_construct_t` 默认构造 | `explicit`（无 int 隐式转换） | `explicit`，`is_convertible<int,...>` 与 std 同假 | A | `UtilityConst.ConstStaticAndConstants`；`attr2.cpp` |
| 21 | `piecewise_construct` 常量对象 | `constexpr` 对象（内部链接），可拷贝使用 | `static const` 对象（内部链接），可拷贝使用 | A（const 面） | 同上 |
| 22 | `integer_sequence::size` | C++14 为 `static constexpr size_t size()` | `static const size_t size` 数据成员（K5 已登记），可作常量表达式/const 对象读取 | A（B 载体） | `ConstStaticAndConstants`；`attr2.cpp` |
| 23 | `seq_at<TL,I>::value` | 本库扩展（C++14 无具名接口，契约 #37） | `static const` 常量表达式 | A（B） | 同上 |
| 24 | `mutable` 数据成员 | utility 公开类型（pair / piecewise_construct_t / integer_sequence）**均无 mutable 成员** | 一致：`grep mutable include/cxx14/utility include/...pair.hpp` = 0 命中 | N/A | `grep` 证据；`ConstPairObjectApi`（const 只读行为） |
| 25 | `pair` 特殊成员 const 形态 | 拷贝构造/赋值取 `const pair&`；const pair 不可赋值 | 一致（既有 `pair_test.cpp` + 本测试 const 拷贝构造） | A | `ConstPairObjectApi`；既有 `UtilityPair.Constructors/Assignment` |
| 26 | 访问控制 | pair 成员 public；utility 无 private/protected 公开面 | 一致 | A | 源码对照 |

## 4. P0 判定依据

- const 对象：`const pair` / `const pair&` / `const pair<const E&,int>` / `const pair<volatile int,int>` / `const piecewise_construct_t` / `const integer_sequence<...>` 全部可构造并调用 C++14 要求的 const API（§3）。
- const 重载对：`get<I>(pair&)` ↔ `get<I>(const pair&)`、按类型 `get<T>(pair&)` ↔ `get<T>(const pair&)` 成对存在且选择正确（§3.1 #10/#11）。
- const 传播：const pair 的普通元素为 const 引用（类元素读取零副本）；引用元素按标准保持可写；tag 载体对 `const K` / `const E&` 返回对应 const tag。
- cv traits：`tuple_size`/`tuple_element` 的 const/volatile/const volatile 转发与 GCC 6.4 一致。
- volatile 反向：未多提供 `get(volatile pair&)` 重载（与 std 同为拒绝）。
- **结论：P0 = 0，无需修改 `include/cxx14/utility/**`。**

## 5. P1 登记（本轮未改）

| # | 差异 | C++14（GCC 6.4） | cxx14 | 原因/边界 | 证据 |
|---|---|---|---|---|---|
| P1-1 | `get` 异常规格 | `constexpr ... noexcept`（全部 get 重载） | 无 `noexcept`/无 `constexpr` | C++98 无 constexpr；全库公开面不声明异常规格（`throw()` 近似被全库约定放弃） | `noexcept(std::get<0>(p))==1` vs `noexcept(cxx14::get<0>(p))==0`（`attr2.cpp`） |
| P1-2 | `swap(pair&,pair&)` 异常规格 | `noexcept(noexcept(__x.swap(__y)))` | 无 noexcept | 同上 | `noexcept(std::swap(a,b))==1` vs `noexcept(cxx14::swap(c,d))==0`（`noex_swap.cpp`） |
| P1-3 | `swap` / `get` 常量求值 | `get` 为 `constexpr`；`constexpr std::pair` + `constexpr get` 可用 | 非 constexpr（pair 构造在 container 模块亦非 constexpr） | C++98 不可表达；契约 K5 已登记 size 形态 | `ce_std.cpp` 编译通过；`ce_cxx.cpp` 失败（`pair` 非 literal + `get` 非 constexpr） |

> 以上 P1 均为**属性元数据**差异，不改变运行期语义与重载参与；按 1.1.1 约定只登记、不改源码（与 chrono / type_traits 轮次口径一致）。

## 6. P2（本轮处置 / 复核）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | const/volatile/mutable 专项测试缺口（1.1.0 的 utility 测试覆盖了 const 指针偏特化与部分 const get，但未覆盖 const pair 对象/const 重载对/类元素零副本/tag const 传播/cv tuple traits/volatile 元素） | **本轮修复**：新增 `tests/unit/utility/const_volatile_mutable_test.cpp`（7 TEST） |
| P2-2 | 契约 #41 已登记「按类型 `get<T>(pair&&)` 的 C++98 载体未提供」（C++14 右值形态，B 类） | 本轮复核仍成立（B，非 const 缺陷）；契约文档 `docs/test-contract/utility.md` 不在本轮写范围，未改 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/utility/const_volatile_mutable_test.cpp` | 新增 | const/volatile/mutable 属性族专项测试（7 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/utility.md` | 新增 | 本报告 |

`include/cxx14/utility/**` **无源码改动**：P0 = 0。

## 8. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| utility 单元 | `ctest -R unit_utility`（构建 `-j4`，测试串行） | **8/8 PASS**（新增 TU 7/7） |
| 全量单元+集成+回归+std14 | `ctest` | **248/248 PASS** |
| utility 负向 | `python3 tools/run_negative_tests.py --repo . --module utility` | 12/12 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module utility --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=759 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/utility-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j4`，串行 ctest）。

## 9. 复现（关键探针）

```sh
# 1) C++14 对拍（vendored GCC 6.4 std + cxx14）
G64="-nostdinc++ -I third_party/gcc-6.4/include/c++/6 \
     -I third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6"
g++ -std=c++14 $G64 -I include /tmp/util111/probe.cpp -o /tmp/util111/p14 && /tmp/util111/p14   # 20/20

# 2) C++98 目标档 const 压测
g++ -std=c++98 -I include /tmp/util111/matrix98.cpp -o /tmp/util111/m98 && /tmp/util111/m98     # 18/18

# 3) volatile 否定形态（cxx14 与 std 同为拒绝）
g++ -std=c++98 -I include /tmp/util111/vol_neg.cpp 2>&1 | grep -c error:                       # 5
g++ -std=c++14 $G64 /tmp/util111/vol_std_neg.cpp 2>&1 | grep -c error:                         # 7

# 4) P1 属性差异
g++ -std=c++14 $G64 -I include /tmp/util111/noex_swap.cpp -o /tmp/util111/nx && /tmp/util111/nx # std=1 cxx14=0
g++ -std=c++14 $G64 /tmp/util111/ce_std.cpp -o /tmp/util111/ce_std                             # PASS
g++ -std=c++14 $G64 -I include /tmp/util111/ce_cxx.cpp 2>&1 | grep -c error:                   # 失败（constexpr 缺口）
```
