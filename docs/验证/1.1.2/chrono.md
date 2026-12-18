# 1.1.2 chrono：ref 限定 / 左右值调用属性审计与验证

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（ref 限定 `&`/`&&`、左右值调用边界） |
| 模块 | chrono（公开头 2 个：`include/cxx14/chrono/chrono.hpp`、`include/cxx14/chrono/ratio.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/chrono-atomic-tuple` / `ver112/chrono-atomic-tuple` |
| 基线 | `b232d8dd`（1.1.1 集成合并；tag `1.1.1`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/chrono`、`.../6/ratio`；宿主 C++14 标准库（g++-15）作语义 oracle |
| 审计维度 | ref-qualified 成员（`&`/`&&`）、左值/右值对象上的成员调用、右值实参进入 `const&` 形参、const 引用绑定临时量、静态 const 成员的左值性、否定形态、C++11/14 语言级右值引用与 `std::move` 形态、move/assign/convert traits |
| 结论 | **P0 = 0 类**（GCC 6.4 `<chrono>`/`<ratio>` 公开面**没有任何 ref-qualified 成员、没有任何 `T&&` 形参**，故无「C++14 要求而 cxx14 缺失」的 ref 限定；左右值调用 43 case × 5 配置零偏离、25 项 traits/签名对拍全同、左值路径回归全绿）；P1 = 0；P2 = 4（ref 专项测试缺口→本轮补；契约无 ref 维度；C++14 模式隐式 move 成员形态差异；C++98 语法不可拼写右值引用——登记说明） |
| 测试 | 新增 `tests/unit/chrono/ref_test.cpp`（10 TEST / 369 行，纯 C++98 黑盒） |
| 源码改动 | **无**（ref 族无 P0；GCC 6.4 基线本身不使用 ref 限定，无可诚实补的 ref 限定或右值重载） |
| 结果 | chrono 单元 **10/10 PASS**；全量 ctest **268/268 PASS**；负向 chrono **19/19 PASS**；测试纯净度 **8/8 PASS**；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 自身告警** |

## 1. 审计口径

- **P 级定义（本轮，与其他模块一致）**
  - **P0**：C++14 合法的左值/右值调用在 cxx14 不可用（临时量上的成员调用、临时量作实参、`const&` 绑定临时量被拒等）；C++14 有 ref-qualified 成员而 cxx14 缺失（或反之误暴露）；引用返回/传播错误。
  - **P1**：属性差异影响异常规格、重载参与等可观察行为，但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：文档化边界、诊断差异、测试/契约缺口、仅影响元数据。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记的 C++98 近似边界；N/A = C++14 chrono 公开面本来不存在该属性（**本轮 ref 限定的主要判定依据**）。
- **对照方式（三轨）**
  1. **基线静态扫描**：GCC 6.4 `<chrono>`/`<ratio>` 全量 `grep '&&'`、`grep` ref-qualified 成员形态、cxx14 公开面非 const 引用形参扫描；
  2. **C++14 语义对拍**：同一探针以 `g++-15 -std=c++14`（std oracle）与 `g++-15 -std=c++14 -I include`（cxx14）编译，比较左右值调用接受度与 traits/成员指针类型；
  3. **C++98 目标档**：同一 case 以 `g++-4.8 / g++-15 / clang++-22 -std=c++98 -I include` 编译（库实际目标语言档），与 std14 oracle 比较 ACCEPT/REJECT。
- **探针位置**（只读审计资产，按约定放桌面 tmp、不入库）：
  - `/home/wpx/桌面/tmp/chrono-112-probe/rv_matrix.py` + `out/rv_matrix.txt`（43 case 接受度矩阵）
  - `/home/wpx/桌面/tmp/chrono-112-probe/rv_traits.cpp` + `out/rv_traits_{std,cxx14}.txt`（25 行 traits / 成员指针类型对拍）

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | GCC 6.4 `<chrono>`/`<ratio>` 公开面 ref 限定与右值引用形参数为 **0**（`&&` 命中全部为逻辑与；无 `() &`/`() &&` 成员）→ 没有需要模拟的 ref 限定；cxx14 公开函数形参全部为 `const&`/按值，临时量可直接进入；成员函数指针精确类型证明所有成员**无 ref 限定**（因此临时量上调用合法）。左右值调用 43 case × 5 配置 **deviations = 0**；25 项 move/assign/convert traits 与签名 **25/25 相同** |
| P1 | 0 | 本族无「C++98 可近似但缺失」的项：ref-qualified 成员基线不存在、右值引用形参基线不存在、左/右值调用全部等价 |
| P2 | 4 | ① ref/左右值专项测试缺口（本轮补 10 TEST）；② 契约无 ref/左右值维度（写范围外，本报告承载）；③ C++14 语言模式下 cxx14 `duration`/`time_point` 生成隐式 move ctor/assign（GCC 6.4 显式 `= default` 拷贝特殊成员抑制 move）——值语义等价、traits 对拍一致，仅重载形态差异；④ C++98 语法不可拼写 `T&&`/`const&&`（右值引用绑定与 `std::move` 形态只能在 C++14 语言模式验证）——因基线无 rvalue-ref 公开 API，不构成需模拟的 B 边界 |
| B 边界 | 0 类 | 本族无新增 B；chrono 不消费 move 模块的 `tag<T>` 右值载体（GCC 6.4 chrono 无 `T&&` API），因此不存在其它模块那种「右值形态 → tag 载体」的 B 映射 |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P2** = 登记项；**N/A** = C++14 公开面无此属性。

| # | 维度 | C++14（GCC 6.4 参考）事实 | cxx14 1.1.1 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | ref-qualified 成员 | `<chrono>`/`<ratio>` 公开面 **0 处** `&`/`&&` 成员（扫描 `() &`、`() &&` 形态与 `&&` token：命中全部为 `&&` 逻辑与） | 无（C++98 不可表达；也不需要表达） | **N/A** | 静态扫描命令见 §4.1 |
| 2 | 右值引用形参（`T&&`/`const T&&`） | `<chrono>`/`<ratio>` 公开面 **0 处**（该版本 chrono 无 forwarding/`T&&` API） | 无；公开形参全部 `const&`/按值 | **N/A** | 同上 |
| 3 | 非 const 引用形参泄漏 | 无 | cxx14 chrono/ratio 公开面 `grep` 非 const 引用形参 **0 处**（仅内部 `__declval_rep` 返回 `_Tp&`，不进公开 API） | A | §4.1 |
| 4 | 成员函数「无 ref 限定」精确签名 | 成员均无 ref 限定（GCC 6.4 同） | 成员指针精确类型：`rep (D::*)() const`、`D (D::*)() const`、`D& (D::*)()`、`D (D::*)(int)`、`D& (D::*)(const D&)`、`D& (D::*)(const rep&)`、`duration (TP::*)() const` 等全部匹配 | A | `ChronoRef.MemberPointerSignatures`；`rv_traits.cpp`（`*_mf_no_ref_qual` 5/5） |
| 5 | 右值对象 → observer | `seconds(1).count()`、`TP().time_since_epoch()` 合法 | 一致 | A | `ChronoRef.RvalueObserverAndArithmeticCalls`；`ChronoRef.RvalueTimePointCalls`；矩阵 `pos_rv_member_count`/`pos_rv_tp_tse` |
| 6 | 右值对象 → 一元/二元算术/比较 | 合法 | 一致（含链式：`(a + b).count()`） | A | 同上；矩阵 33 个正向 case |
| 7 | 右值对象 → mutator（复合赋值/自增自减/拷贝赋值） | 非 ref 限定非 const 成员可在临时量上调用（C++14 合法） | 一致（`seconds(1) += seconds(2)`、`++seconds(1)`、`seconds(1)++`、`seconds(1) = seconds(2)`、`TP() += milliseconds(1)` 等全部 ACCEPT） | A | `ChronoRef.RvalueMutatorCalls`；矩阵 `pos_rv_compound_assign`/`pos_rv_preincrement`/`pos_rv_postincrement`/`pos_rv_assign` |
| 8 | 右值实参 → `duration_cast` | 取 `const duration&`，临时量合法 | 一致（含嵌套 cast 链） | A | `ChronoRef.RvalueCastsAndConversions`；矩阵 `pos_rv_duration_cast`/`pos_rv_duration_cast_chain` |
| 9 | 右值实参 → `time_point_cast` | 取 `const time_point&`，临时量合法 | 一致 | A | `ChronoRef.RvalueTimePointCalls`；矩阵 `pos_rv_tp_cast` |
| 10 | 右值 → 转换构造/拷贝/隐式安全转换 | `duration` 转换构造与 `time_point` 转换构造取 const 引用，临时量合法 | 一致（`milliseconds m = seconds(3);`、`duration<long> d(seconds(4));`、`seconds(seconds(6));`、`TP t = time_point<test_clock, seconds>(seconds(2));` 等） | A | `ChronoRef.RvalueCastsAndConversions`；`ChronoRef.RvalueTimePointCalls`；矩阵 `pos_rv_implicit_convert`/`pos_rv_converting_ctor`/`pos_rv_copy_ctor`/`pos_rv_convert_double`/`pos_rv_tp_convert` |
| 11 | 右值 → 自由运算符 | 全部取 const 引用 | 一致（`seconds(1) + seconds(2)`、比较等；函数指针精确签名 + 右值调用） | A | `ChronoRef.FreeFunctionConstReferenceParameters`；矩阵 `pos_rv_binary_result`/`pos_rv_mul`/`pos_rv_div`/`pos_rv_mod`/`pos_rv_compare` |
| 12 | 右值 → 时钟函数 | `to_time_t(const time_point&)`、`from_time_t(time_t)`、`now()` | 一致（`to_time_t(now())`、`from_time_t(0).time_since_epoch()`、`now().time_since_epoch()`；hires/steady 同） | A | `ChronoRef.RvalueClockFunctions`；矩阵 `pos_rv_to_time_t`/`pos_rv_from_time_t`/`pos_rv_clock_now_member`/`pos_rv_hires`/`pos_rv_steady` |
| 13 | const 引用绑定临时量 | `const duration& r = seconds(1);` 合法 | 一致（duration/time_point 临时量均可绑定 const 引用） | A | `ChronoRef.RvalueCastsAndConversions`；`ChronoRef.RvalueTimePointCalls`；矩阵 `pos_constref_rv_*` |
| 14 | 静态 const 成员的左值性 | `is_steady` / `ratio::num` 是 const 左值（可取址、可绑定 const 引用） | 一致：`const bool& = system_clock::is_steady`、`&...` 为 `const bool*`；`ratio<1,2>::num` 取址 `const intmax_t*` | A | `ChronoRef.StaticConstMemberLvalueBoundaries`；`rv_traits.cpp`（`is_steady_is_lvalue_const_bool`/`ratio_num_is_const_lvalue`） |
| 15 | 左值路径回归 | 左值对象全部成员调用/写回合法 | 一致（全部 observer、复合赋值、自增减、time_point 加减） | A | `ChronoRef.LvalueCallsUnchanged` |
| 16 | 否定形态 | 非 const 引用不能绑临时量；`std::swap` 拒绝右值；const 对象/const 右值不可赋值 | 同样拒绝（5/5） | A | 矩阵 `neg_lvref_bind_rv`/`neg_lvref_param_rv`/`neg_const_assign`/`neg_swap_rvalues`/`neg_const_rv_assign` |
| 17 | C++11/14 语言级右值引用与 `std::move` | `seconds&& r = seconds(1);`、`std::move(seconds(1))` 等合法 | cxx14 C++14 语言模式下全部 ACCEPT（5/5）；C++98 语法不可拼写（N/A） | A（语言层）/ N/A（C++98 档） | 矩阵 `cxx11_*`（cxx14m 档） |
| 18 | move/copy/assign/convert traits | — | 25 行对拍全同：`is_move_constructible`/`is_nothrow_move_*`/`is_move_assignable`/`is_assignable<D&, const D&>`/`is_assignable<const D&, ...>=false`/`is_constructible`/`is_convertible<const seconds&, milliseconds>` 等 | A | `ChronoRef.RvalueTraitMatrix`；`rv_traits.cpp` 25/25 |
| 19 | C++14 模式隐式 move 特殊成员形态 | GCC 6.4 `duration` 显式 `= default` 拷贝 ctor/assign/dtor → 隐式 move 成员**不声明**（rvalue 走拷贝绑定） | cxx14 `duration`/`time_point` 仅用户提供默认 ctor → C++14 语言模式下隐式 move ctor/assign 被生成（rvalue 经 move 形参）；值语义等价、traits 对拍一致 | P2-③ | `rv_traits.cpp`；源码对照 REF `chrono:252-274` 与 cxx14 `chrono.hpp:396-415` |
| 20 | 测试/契约缺口 | — | 1.1.1 无 ref/左右值专项测试；契约无 ref 维度 | P2-①② | 本文件 §5 |

## 4. 证据

### 4.1 基线静态扫描

```sh
# GCC 6.4 chrono/ratio：ref-qualified 成员与右值引用形参均为 0
grep -nE '\b(operator|count|now|to_time_t|from_time_t|zero|max|min|time_since_epoch)\b.*\)[[:space:]]*(const[[:space:]]*)?(&&|&)[[:space:]]*(\{|;|noexcept)' \
     third_party/gcc-6.4/include/c++/6/chrono          # 0 行
grep -n '&&' third_party/gcc-6.4/include/c++/6/chrono  # 3 行，全部为逻辑与（enable_if 条件）
grep -n '&&' third_party/gcc-6.4/include/c++/6/ratio   # 全部为逻辑与
# cxx14 chrono/ratio 公开面：非 const 引用形参 0 处
grep -nE '[A-Za-z0-9_>:]\s+&[A-Za-z_]' include/cxx14/chrono/chrono.hpp | grep -v const   # 0 行
grep -nE '[A-Za-z_]\s*&[A-Za-z_]' include/cxx14/chrono/ratio.hpp | grep -v const        # 0 行
```

结论：**基线无 ref-qualified 成员、无 `T&&` 形参**；cxx14 公开面也没有非 const 引用形参 → 临时量可以进入全部公开函数，成员函数在临时量上可调用。C++98 不可表达 ref 限定，但本模块**没有需要表达的对象**（N/A），也就不存在「C++98 不可表达 → B 边界」的条目。

### 4.2 左右值调用编译矩阵（43 case × 5 配置）

`rv_matrix.py`：std14 oracle（`g++-15 -std=c++14`）vs cxx14（`g++-4.8/g++-15/clang++-22 -std=c++98 -I include` + `g++-15 -std=c++14`）。

```text
cases=43 deviations=0
```

| 组 | case 数 | 结果 |
|---|---:|---|
| core 正向（右值 observer/算术/比较/mutator、右值实参进 cast/转换/自由运算/时钟、const& 绑临时量、静态 const 成员左值性） | 32 | std 与全部 cxx14 配置 ACCEPT，0 偏离 |
| core 否定（`T&` 绑右值、`T&` 形参接右值、const 对象赋值、`std::swap` 右值、const 右值赋值） | 5 | 一律 REJECT，0 偏离 |
| C++14 语言模式独有（`T&&`/`const T&&` 绑定、`std::move` 构造/赋值、const&& 成员调用） | 6 | cxx14 C++14 模式 ACCEPT；C++98 语法不可拼写（n/a） |

完整逐行结果：`/home/wpx/桌面/tmp/chrono-112-probe/out/rv_matrix.txt`。

### 4.3 traits / 成员函数指针精确类型对拍（25 行）

`rv_traits.cpp` 以 `is_same<decltype(&成员/函数), 期望类型>` 与 traits 逐行比较 std 与 cxx14：**25/25 相同**，含：

- 成员无 ref 限定：`count`/`time_since_epoch`/前缀后缀 `++`/`+=` 的精确成员指针类型两侧一致；
- move 相关：`is_move_constructible`/`is_nothrow_move_constructible`/`is_move_assignable`/`is_nothrow_move_assignable`/`is_assignable<D&, D&&>`/`is_assignable<D, D&&>`/`is_constructible<D, D&&>`/`is_convertible<D&&, milliseconds>` 两侧一致（右值目标可赋值 = C++14「无 ref 限定赋值可作用于临时量」语义）；
- 静态 const 成员：`&system_clock::is_steady` 为 `const bool*`、`&ratio<1,2>::num` 为 `const intmax_t*`。

完整结果：`/home/wpx/桌面/tmp/chrono-112-probe/out/rv_traits_{std,cxx14}.txt`。

### 4.4 新增测试 `tests/unit/chrono/ref_test.cpp`（10 TEST / 369 行）

| TEST | 覆盖 |
|---|---|
| `ChronoRef.MemberPointerSignatures` | 16 个成员指针精确类型：无 `&`/`&&` ref 限定、const 性、observer 按值返回、mutator 返回左值引用（含 `%=` 两重载、前缀/后缀 `++/--`、time_point `+=/-=`） |
| `ChronoRef.RvalueObserverAndArithmeticCalls` | 临时量上的 `count()`、一元 `+/-`、二元 `+ - * / %`、六类比较、链式临时量 |
| `ChronoRef.RvalueCastsAndConversions` | 临时量进 `duration_cast`/嵌套 cast/隐式安全转换/转换构造/拷贝/赋值/`const&` 绑定 |
| `ChronoRef.RvalueMutatorCalls` | 临时量上的 `+=`/`++`/`--`/`=`/`*=`/`/=`/`%=`、time_point `+=/-=`（编译并执行，值丢弃） |
| `ChronoRef.RvalueTimePointCalls` | 临时 time_point 的 `time_since_epoch`/加减/比较/cast/安全转换/const& 绑定 |
| `ChronoRef.RvalueClockFunctions` | `to_time_t(now())`、`from_time_t(0).time_since_epoch()`、`now().time_since_epoch()`、hires/steady（能力宏守卫） |
| `ChronoRef.StaticConstMemberLvalueBoundaries` | `is_steady` / `ratio::num` 取址类型与 const 引用绑定 |
| `ChronoRef.LvalueCallsUnchanged` | 左值对象的全部 observer/复合赋值/自增减/time_point 加减回归 |
| `ChronoRef.RvalueTraitMatrix` | move/copy/assign/convert traits（duration + time_point） |
| `ChronoRef.FreeFunctionConstReferenceParameters` | 自由运算符/cast/时钟函数指针的 const 引用形参签名 + 右值实参调用 |

### 4.5 命令与结果（桌面 tmp 构建目录，串行执行）

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/chrono-atomic-tuple \
      -B /home/wpx/桌面/tmp/chrono-112-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/chrono-112-build -j4
ctest -L cxx14_module_chrono        # 10/10 PASS（含新增 ref_test）
ctest                               # 268/268 PASS
python3 tools/run_negative_tests.py --repo . --module chrono   # 19/19 PASS
python3 tools/test_purity.py --repo . --module chrono --gate   # 8/8 PASS
```

| 项 | 结果 |
|---|---|
| chrono 单元（`ctest -L cxx14_module_chrono`） | **10/10 PASS**（新增 `cxx14_test_unit_chrono_ref_test`） |
| 全量 `ctest` | **268/268 PASS** |
| 负向用例（module chrono） | **19/19 PASS** |
| 测试纯净度门禁（module chrono） | **8/8 PASS** |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警** |

## 5. P2 登记（本轮不修）

| # | 项 | 等级 | 说明 |
|---|---|---|---|
| ① | ref/左右值专项测试缺口 | P2 | 1.1.1 无 ref/左右值专项 TU；本轮补 `ref_test.cpp`（10 TEST，覆盖上述矩阵） |
| ② | 契约无 ref / 左右值维度 | P2 | `docs/test-contract/chrono.md` 未登记 ref 限定/左右值审计行；写范围限定 `docs/验证/1.1.2/chrono.md`，契约未改 |
| ③ | C++14 模式隐式 move 特殊成员形态 | P2 | GCC 6.4 `duration` 显式 `= default` 拷贝 ctor/assign/dtor（抑制隐式 move ctor/assign，rvalue 走拷贝绑定）；cxx14 `duration`/`time_point` 仅有用户提供默认 ctor → **C++14 语言模式**生成隐式 move ctor/assign。值语义完全等价（rep 为算术类型，move 即拷贝），25 项 traits 对拍一致；仅标准档重载形态不同，不影响 C++98 目标档（无隐式 move） |
| ④ | C++98 语法不可拼写右值引用 | P2（说明性） | `T&&`/`const T&&` 绑定、`std::move` 构造/赋值/成员调用只能在 C++14 语言模式验证；**因 GCC 6.4 chrono 公开面本身无 rvalue-ref API，本库不需要 tag 载体近似**（chrono 不消费 `move` 模块的 `tag<T>`），故不构成需模拟的 B 边界，仅登记语言语法不可表达 |

**明确不列 P0 的理由**：C++14 合法的左右值调用在 cxx14 全部可用（临时量上的 observer/算术/比较/mutator、临时量进 cast/转换/自由运算符/时钟函数、const& 绑临时量、静态 const 成员左值性）；C++14 的 ref 限定面在 GCC 6.4 chrono 本身为 0，cxx14 既没有缺失也没有误加；C++14 拒绝的形态（非 const 引用绑临时量、`std::swap` 右值、const 赋值）在 cxx14 同样被拒。不存在「非 const 可用而右值不可用」「ref-qualified 缺失」的接口，故无 P0 可修。

## 6. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/chrono/ref_test.cpp` | **新增**：10 TEST / 369 行，ref 限定/左右值调用边界回归（成员指针签名、临时量调用、临时量实参、const& 绑定、静态 const 左值性、左值回归、traits、函数指针签名） |
| `docs/验证/1.1.2/chrono.md` | **新增**：本验证报告 |
| `include/cxx14/chrono/*` | **无改动**（ref 族 P0 = 0；基线无 ref 限定可补） |

基线 `b232d8dd`（1.1.1）；分支 `ver112/chrono-atomic-tuple`；不 push。

### 复现命令（探针，桌面 tmp）

```sh
# 43 case 左右值接受度矩阵（std14 oracle + cxx14 C++98×3 + C++14 模式）
python3 /home/wpx/桌面/tmp/chrono-112-probe/rv_matrix.py
# 25 行 traits / 成员函数指针类型对拍
g++-15 -std=c++14 -DSTD_SIDE  /home/wpx/桌面/tmp/chrono-112-probe/rv_traits.cpp -o a && ./a
g++-15 -std=c++14 -DCXX14_SIDE -I include /home/wpx/桌面/tmp/chrono-112-probe/rv_traits.cpp -o b && ./b
```
