# smart_ptr —— 1.1.2 第一轮属性验证（ref 限定 / 左右值对象调用 / move-only 载体）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（属性族：**ref 限定（`&`/`&&`）/ 左右值对象调用 / move-only 载体**） |
| 模块 | `smart_ptr`（公开头 5 个共 4928 行：`unique_ptr.hpp`/`shared_ptr.hpp`/`shared_ptr_base.hpp`/`shared_ptr_atomic.hpp`/`smart_ptr.hpp`；含 `detail/smart_ptr` 私有适配头） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/smart-move` / `ver112/smart-move` |
| 基线 | `b232d8dd`（1.1.1 合并态，tag `1.1.1`） |
| C++14 参考 | vendored GCC 6.4：`third_party/gcc-6.4/include/c++/6/bits/{unique_ptr,shared_ptr,shared_ptr_base}.h`；本机 g++ 15.2 `-std=c++14` 标准库 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径） |
| 审计维度 | ① `&`/`&&` ref-qualified 成员；② 左值/右值对象调用边界；③ move-only 载体（`unique_ptr` 拷贝封印、`cxx14::tag`/`cxx14::rvalue` 载体、工厂返回载体、异型转换与 interop） |
| 结论 | **P0 = 0**。**ref-qualified 维度 = N/A**：C++14 智能指针公开面（GCC 6.4 与本机 C++14 标准库）**0 处 ref-qualified 成员**，cxx14 侧同样 0 处 ⇒ 不存在「ref 限定被完全忽略」的缺陷面；可观察等价要求「成员在左值/右值对象上同样可调用」由新增测试固化。左右值调用与 move-only 载体：**26 项编译对拍全绿**（19 项与 std 完全一致、1 项 tag 专有语义、6 项 C++98 边界登记 B）；**库源码无改动**；P1 = 0；B 边界 = 9 项；P2 = 3 项（测试缺口本轮已补） |
| 测试 | 新增 `tests/unit/smart_ptr/ref_move_only_test.cpp`（9 TEST；仅 include 模块聚合头 + 既有测试支持头） |
| 结果 | smart_ptr 模块 ctest **16/16 PASS**（含新增 TU）；全量 ctest **268/268 PASS**；负向 smart_ptr **24/24 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；探针矩阵 **26/26 PASS** |
| 探针 | `/home/wpx/桌面/tmp/cxx14-112-probes-smart/run_ref_probes.py` + `ref_probe_matrix.log`（cxx14 C++98 vs std C++14 编译对拍，26 项） |

## 1. 审计口径

- **P 级定义（1.1.2 计划书 §4）**
  - **P0**：必须修复——C++14 合法用法在 cxx14 不可用且**可在 C++98 近似实现**；或 ref 限定/左右值边界造成可观察语义错误。
  - **P1**：C++98 不可精确表达、登记为 B 类边界，写清限制（本模块 P1 = 0，全部并入 B 表）。
  - **P2**：测试/契约/文档缺口、契约外误用的文档化。
  - **A / B / C / N/A**：A = 与 C++14 一致；B = 已登记 C++98 近似边界；C = 显式不提供；N/A = C++14 公开面本来没有该维度。
- **ref-qualified 判定方法（声明级）**：在两侧参考头与本库头上匹配 `)\s*(const\s*)?(&|&&)\s*(noexcept|;|{)`：
  - GCC 6.4 `unique_ptr.h` / `shared_ptr.h` / `shared_ptr_base.h` = **0 / 0 / 0**；
  - 本机 g++ 15 `<bits/unique_ptr.h>` / `<bits/shared_ptr.h>` / `<bits/shared_ptr_base.h>` = **0 / 0 / 0**；
  - cxx14 `include/cxx14/smart_ptr/*.hpp` = **0 / 0 / 0 / 0 / 0**；
  - 结论：C++14 `<memory>` 智能指针（`unique_ptr`/`unique_ptr<T[]>`/`shared_ptr`/`weak_ptr`/`__shared_ptr`/`__weak_ptr`/`default_delete`/`owner_less`/`less`/`hash`/`bad_weak_ptr`/`enable_shared_from_this`）**没有任何 ref-qualified 成员**；ref 限定维度为 **N/A**，无「被忽略」风险。
- **可观察等价的替代验证（编译级）**：无 ref 限定意味着「成员在左值对象与右值临时量上同样可调用（调用后对象生命周期由表达式规则决定）」；用右值临时量逐类调用观察器/修改器（若误加 `&` 限定会编译失败）。
- **左右值调用边界（编译级）**：C++14 用 `T&&` 形参表达 move（move ctor/assign、`shared_ptr(unique_ptr&&)`、工厂 `Args&&`）；cxx14 以 `cxx14::tag<T>` 载体 + `cxx14::move` 近似。26 项探针分别以 std C++14 与 cxx14 C++98 编译，分类 SAME（两侧一致）/ BOUNDARY（std 接受、cxx14 拒绝且属已登记 B）/ CXX14_ONLY（tag 专有语义）。
- **move-only 载体（测试级 + 编译级）**：`unique_ptr` 拷贝封印（private 未定义）→ 负向用例；`cxx14::rvalue<T>` 载体复制即转移 → live 计数恰 1 的双所有权检验；工厂返回载体的直接初始化/赋值/移交形态。

## 2. 审计矩阵

### 2.1 ref-qualified 成员维度（N/A）

| # | 公开面 | C++14 ref 限定（GCC 6.4 / 本机 15） | cxx14 1.1.1 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `unique_ptr<T>` 全部成员 | 0 处 | 0 处 | N/A | 两侧 grep 0；`unique_ptr.hpp` 成员声明无 `&`/`&&` |
| 2 | `unique_ptr<T[]>` 全部成员 | 0 处 | 0 处 | N/A | 同上（数组特化 `unique_ptr.hpp:746-975`） |
| 3 | `shared_ptr` / `weak_ptr` 全部成员 | 0 处 | 0 处 | N/A | `shared_ptr.hpp`/`shared_ptr_base.hpp` |
| 4 | `__shared_ptr` / `__weak_ptr`（公开头内实现面） | 0 处 | 0 处 | N/A | 同上 |
| 5 | `default_delete` / `hash` / `less` / `owner_less` 函数对象 | 0 处 | 0 处 | N/A | `operator()` 均无 ref 限定 |
| 6 | `bad_weak_ptr` / `enable_shared_from_this` | 0 处 | 0 处 | N/A | 同上 |
| 7 | `shared_ptr` 原子自由函数 | 自由函数（无成员 ref 限定面） | 同 | N/A | `shared_ptr_atomic.hpp` |
| 8 | 可观察等价：右值对象调用 | C++14 无 ref 限定 ⇒ 右值临时量可调用 | 同（无 ref 限定） | **A（一致）** | 单测 `RvalueUniquePtrMemberInvocation` / `RvalueSharedAndWeakPtrMemberInvocation`；探针 1–4 |

> 判定：无 ref-qualified 成员 ⇒ 本族**无 P0**；C++14 未对智能指针提供 `&`/`&&` 限定，C++98 也无需近似。

### 2.2 左值/右值对象调用矩阵（cxx14 vs std C++14，26 项）

| # | 用例 | cxx14(C++98) | std(C++14) | 分类 | 判定 |
|---|---|---|---|---|---|
| 1 | 临时 `unique_ptr` 调用 `get()/operator*/->/release()` | ACCEPT | ACCEPT | SAME | A |
| 2 | 临时 `unique_ptr` 调用 `swap/reset/get_deleter` | ACCEPT | ACCEPT | SAME | A |
| 3 | 临时 `shared_ptr` 调用观察器/修改器（use_count/owner_before/swap/reset/get/`*`） | ACCEPT | ACCEPT | SAME | A |
| 4 | 临时 `weak_ptr` 调用 `lock/expired/use_count/owner_before/reset` | ACCEPT | ACCEPT | SAME | A |
| 5 | `unique_ptr` move ctor/assign（`cxx14::move` / `std::move`，源置空/删除器转移） | ACCEPT | ACCEPT | SAME | A |
| 6 | `unique_ptr` 派生→基转换移动 | ACCEPT | ACCEPT | SAME | A |
| 7 | `shared_ptr` move ctor/assign + 异型转换移动 | ACCEPT | ACCEPT | SAME | A |
| 8 | `weak_ptr` tag 移动 + shared→weak 构造 | ACCEPT | ACCEPT | SAME | A |
| 9 | `shared_ptr` ← `unique_ptr` 右值接管（move 载体） | ACCEPT | ACCEPT | SAME | A |
| 10 | `make_unique` 载体 → `unique_ptr` 直接初始化/赋值 | ACCEPT | ACCEPT | SAME | A（载体近似，契约 #17/#U16） |
| 11 | `make_unique` 载体 → `shared_ptr`（载体纯右值 / `move` 两形态） | ACCEPT | ACCEPT | SAME | A（载体近似） |
| 12 | `rvalue` 载体 copy-init / 复制即转移 / lvalue 消费 | ACCEPT | ACCEPT | SAME（语义转移） | A(B：契约 #4) |
| 13 | `cxx14::move(x).get()` 是 x 的借用标记（tag 专有语义） | ACCEPT | n/a（std 拼写调用 `x.get()`） | CXX14_ONLY | B-7 |
| 14 | 右值操作数比较（`==`/`!=`/`nullptr`，形参 const&） | ACCEPT | ACCEPT | SAME | A |
| 15 | **[B]** `move(x).release()/get()` 成员转发（tag 无成员） | REJECT | ACCEPT | BOUNDARY | B-1 |
| 16 | **[B]** `shared_ptr` 从 `unique_ptr` 纯右值临时量直接构造 | REJECT | ACCEPT | BOUNDARY | B-2 |
| 17 | **[B]** `unique_ptr` 从 `unique_ptr` 纯右值临时量构造 | REJECT | ACCEPT | BOUNDARY | B-3 |
| 18 | **[B]** 派生→基移动的纯右值临时量形态 | REJECT | ACCEPT | BOUNDARY | B-4 |
| 19 | **[B]** `unique_ptr` copy-init（`= cxx14::move(...)`） | REJECT | ACCEPT | BOUNDARY | B-5 |
| 20 | **[B]** 函数返回 `unique_ptr`（return 语句 move） | REJECT | ACCEPT | BOUNDARY | B-6 |
| 21 | 负向：`unique_ptr` 从左值拷贝构造 | REJECT | REJECT | SAME | A |
| 22 | 负向：`unique_ptr` 从左值拷贝赋值 | REJECT | REJECT | SAME | A |
| 23 | 负向：`shared_ptr` 从 `unique_ptr` 左值构造 | REJECT | REJECT | SAME | A |
| 24 | 负向：`weak_ptr` 从 `unique_ptr` 左值构造 | REJECT | REJECT | SAME | A |
| 25 | 负向：从 **const** `unique_ptr` move | REJECT | REJECT | SAME | A |
| 26 | 负向：`shared_ptr` 从 **const** `unique_ptr` move | REJECT | REJECT | SAME | A |

> 合计 **26/26 PASS**：19 项两侧一致、1 项 tag 专有语义、6 项登记为 B（见 §2.4）；负向 6 项两侧同样拒绝 ⇒ 左右值边界无「C++14 禁止而 cxx14 允许」的错误放宽。

### 2.3 move-only 载体矩阵

| # | 载体/路径 | C++14 语义 | cxx14 1.1.1 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `unique_ptr` 拷贝构造/拷贝赋值 | `= delete`（move-only） | private 未定义声明（`unique_ptr.hpp:652-653`；数组 `:973-974`） | A（负向 24/24；探针 21/22） | `neg_unique_ptr_copy_ctor/assign` |
| 2 | `unique_ptr` move ctor/assign | `unique_ptr&&`（仅右值） | `const cxx14::tag<unique_ptr>&`（`unique_ptr.hpp:505/548`；数组 `:817/853`；转换 `:518/:567`） | A(B：tag 载体) | 探针 5/6；单测 `MoveConstructorAndAssignmentFromTag` |
| 3 | `shared_ptr`/`weak_ptr` move 与异型转换移动 | `&&` + 转换 ctor | tag 构造/赋值（`shared_ptr.hpp:340/345/365/389/643/672`） | A(B：tag 载体) | 探针 7/8；单测同上 |
| 4 | `shared_ptr(unique_ptr&&)` 接管 | 仅右值 unique_ptr | `const tag<unique_ptr<...>>&`（`shared_ptr.hpp:365`）；左值 unique_ptr 拒绝 | A(B：tag 载体) | 探针 9/23；单测同上 |
| 5 | `make_unique` 返回交付载体 | `unique_ptr<T>` | `cxx14::rvalue<unique_ptr<T>>`（`unique_ptr.hpp:1122+`；契约 U16/B1） | A(B：交付形态) | 探针 10/11；单测 `MoveOnlyFactoryCarrierResults` |
| 6 | 载体复制/赋值 | move-only（不可拷贝） | **复制即转移**（公开拷贝 ctor/assign，源被搬空；契约 #4） | A(B：C++98 返回值需可访问拷贝构造) | 单测 `CarrierCopyIsTransferNotDuplicate`（live 恰 1、构造==析构） |
| 7 | 载体多次/延迟转移 | 无对应类型 | `cxx14::move(carrier)` → tag 借用，转移推迟到消费点；被搬空后源载体为 moved-from 空壳（`empty()` 仍 false） | A(B：契约 #4 单次消费) | 单测 `TagDeferredTransferLeavesCarrierShell` |
| 8 | 状态型删除器随 move 转移 | `unique_ptr(unique_ptr&&)` 转移删除器 | tag 移动同样转移删除器引用/值；旧值 delete 一次 | A(B：tag 载体) | 单测 `MoveOnlyCarrierWithStatefulDeleter` |
| 9 | 右值容器/工厂消费 | `&&` 实参完美转发 | 0~8 元 `const&` 转发（C++98 无转发引用）；移动意图用 tag/载体 | A(B：契约 B1 工厂 arity/const& 转发) | 探针 10/11；契约 S14/S15/U16 |

## 3. B 边界登记（C++98 限制，P1/B 口径）

| # | 边界 | C++14 合法形态 | cxx14 现状与限制 | 替代写法 |
|---|---|---|---|---|
| B-1 | `move(x).member()` 成员转发 | `std::move(p).release()` / `.get()`（`std::move` 返回 `unique_ptr&&`，成员照常解析） | `cxx14::move(p)` 返回 `tag<unique_ptr>` 借用标记（无 `release/get` 成员）⇒ 无法同形调用 | 命名变量后 `cxx14::move` 或直接 `tag<unique_ptr>(p)`；`.get()` 语义见 B-7 |
| B-2 | `shared_ptr` 从 `unique_ptr` 纯右值临时量构造 | `shared_ptr<int> s(unique_ptr<int>(new int));` | 形参为 `const tag<unique_ptr>&`，纯右值 `unique_ptr` 不能转 tag（tag 构造 explicit 且需左值） | 命名临时量后 `cxx14::move`；或 `make_unique` 载体（`shared_ptr<int> s(cxx14::make_unique<int>(1))` 可用） |
| B-3 | `unique_ptr` 从 `unique_ptr` 纯右值临时量构造 | `unique_ptr<int> p(unique_ptr<int>(new int));` | 同上（C++98 无法用 `unique_ptr&&` 绑定纯右值） | 命名变量后 `cxx14::move`；或 `make_unique` 载体 |
| B-4 | 派生→基移动的纯右值临时量 | `unique_ptr<Base> b(unique_ptr<Derived>(new Derived));` | 同上 | 命名派生变量后 `cxx14::move` |
| B-5 | `unique_ptr` copy-init（`= cxx14::move(x)`） | `unique_ptr<int> q = std::move(p);`（move ctor 非 explicit） | C++98 copy-init 在用户定义转换后仍要求目标拷贝构造可访问（unique_ptr 拷贝私有）⇒ 失败 | 直接初始化 `unique_ptr<int> q(cxx14::move(p));` |
| B-6 | 函数返回 `unique_ptr`（return 语句 move） | `unique_ptr<T> f() { unique_ptr<T> p; return p; }` | return 语句按 copy-init 处理，需可访问拷贝构造 ⇒ 失败 | 工厂返回 `cxx14::rvalue<unique_ptr<T>>` 载体（`make_unique` 同形） |
| B-7 | `move(x)` 结果语义 | `std::move(x)` 是 `x` 的右值引用（成员/重载按 `x` 解析） | `cxx14::move(x)` 是 `tag<T>` 借用标记；`tag::get()` 返回 `x` 本身 | 借用/延迟转移都经 `tag::get()`；消费点显式构造 |
| B-8 | 载体可拷贝性 | move-only 载体不可拷贝（`&&` 单次转移） | `rvalue<T>` 公开拷贝 ctor/assign = 复制即转移（源被搬空、无双所有权）；C++98 工厂按值返回要求可访问拷贝构造，无法私有化 | 以 live/构造==析构计数验证转移唯一性（单测 6/7） |
| B-9 | 空载体 `get()`/再次 move | moved-from 对象仍有效可再 move | 载体复制转移后 `empty()==true` 时其内部存储对象已析构；`get()/move` 属**契约外**（move 契约 #4 已登记），未加运行期守卫（热路径零开销） | 只对 `empty()==false` 的载体借用；消费后空壳（`empty()==false`）可继续借用 |

> 以上均为 **B 类**：C++98 无右值引用/无引用折叠，无法诚实复刻 `T&&` 形参与 copy-init/return 语义；cxx14 的 tag/rvalue 载体是契约 #4/#28 的既定近似，不伪装为 A。

## 4. 探针与测试证据

### 4.1 探针矩阵（26/26 PASS）

`/home/wpx/桌面/tmp/cxx14-112-probes-smart/run_ref_probes.py`（日志 `ref_probe_matrix.log`）：26 个 case 分别以 `g++ -std=c++98 -I include`（cxx14）与 `g++ -std=c++14`（std oracle）编译对拍，输出上表 §2.2 的 SAME/BOUNDARY/CXX14_ONLY 分类；**26/26 符合预期**。

### 4.2 新增测试（`tests/unit/smart_ptr/ref_move_only_test.cpp`，9 TEST）

| TEST | 覆盖 |
|---|---|
| `RvalueUniquePtrMemberInvocation` | 右值临时量上 get/`*`/`->`/bool/release/swap/reset/get_deleter 全部可调用（无 ref 限定）；临时量析构回收（live 计数） |
| `RvalueSharedAndWeakPtrMemberInvocation` | 右值临时量上 shared_ptr/weak_ptr 观察器与修改器可调用 |
| `MoveConstructorAndAssignmentFromTag` | move ctor/assign、源置空、旧值删除、派生→基转换移动、shared/weak move、shared←unique_ptr 接管 |
| `MoveOnlyFactoryCarrierResults` | make_unique 载体的直接初始化/赋值/移交到 unique_ptr/shared_ptr；载体 copy-init 转移 |
| `CarrierCopyIsTransferNotDuplicate` | 载体复制/赋值 = 转移：任何时刻 live 恰 1、构造==析构、无双所有权 |
| `TagDeferredTransferLeavesCarrierShell` | `move(carrier)` 延迟转移；搬空后源载体为 moved-from 空壳（契约 #4） |
| `TagBorrowSemanticsForRvalueInvocation` | `cxx14::move(x).get()` 返回 x 引用（tag 借用标记；B-7）；消费点才转移 |
| `RvalueOperandComparisons` | 右值操作数比较（const& 形参绑定）与 C++14 一致 |
| `MoveOnlyCarrierWithStatefulDeleter` | 状态型删除器随 tag move 转移、旧值恰删 1 次 |

## 5. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0** | **0** | ref-qualified 维度 N/A（两侧均 0 处）；左右值调用/载体 26 项探针与 9 TEST 全绿，无「C++14 合法且 C++98 可近似」而缺失的接口 |
| **P1** | 0 | 本族无 P1（可近似项均已在既有契约以 A(B) 形式提供；不可近似项统一并入 B 表） |
| **B 边界** | 9 | B-1..B-9（tag 载体/纯右值临时量/copy-init/return/载体可拷贝性/空载体契约外） |
| **P2** | 3 | ① ref 专项测试缺口 → **本轮已补 9 TEST**；② 契约 `smart_ptr.md` 未登记 ref 维度 → 本报告承载（未改契约，写范围限定）；③ 空载体契约外误用的文档化（B-9；不加运行期守卫） |

**明确不列 P0 的理由**：C++14 `<memory>` 智能指针**没有 ref-qualified 成员**，ref 限定维度两侧一致（N/A）；左右值调用中 19 项与 std 完全一致、6 项为 C++98 无 `T&&` 的已登记 B 边界（纯右值临时量/copy-init/return/成员转发），cxx14 均提供契约既有替代写法（直接初始化、命名变量、tag/rvalue 载体）且无双所有权/拷贝放宽；move-only 载体路径（拷贝封印、tag move、工厂载体、interop）全部通过探针与计数测试。不存在「C++14 合法、C++98 可近似而未近似」的项目，故 P0 = 0，无源码可修。

## 6. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/smart-move \
      -B /home/wpx/桌面/tmp/cxx14-112-build-smart -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-112-build-smart -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-smart -L cxx14_module_smart_ptr -j4  # 16/16 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-smart -j4                           # 268/268 PASS
python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4                # 24/24 PASS
python3 tools/test_purity.py --repo . --module smart_ptr                                # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module smart_ptr                        # 5/5 PASS
python3 /home/wpx/桌面/tmp/cxx14-112-probes-smart/run_ref_probes.py                     # 26/26 PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j4`） | PASS |
| `ctest -L cxx14_module_smart_ptr` | **16/16 PASS**（含新增 `cxx14_test_unit_smart_ptr_ref_move_only_test`） |
| 全量 `ctest -j4` | **268/268 PASS** |
| 负向用例（module smart_ptr） | **24/24 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵） |
| 编译对拍矩阵 | **26/26 PASS**（19 SAME + 1 CXX14_ONLY + 6 BOUNDARY） |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/smart_ptr/ref_move_only_test.cpp` | **新增**：9 个 TEST（右值对象调用、tag 左右值 move、工厂载体、复制即转移双所有权、延迟转移空壳、状态型删除器） |
| `docs/验证/1.1.2/smart_ptr.md` | **新增**：本验证报告 |
| `include/cxx14/smart_ptr/**` | **无改动**（P0 = 0；ref 限定维度 N/A，左右值/move-only 载体为已登记 B 边界，无诚实近似可加） |

基线 `b232d8dd`（1.1.1）；分支 `ver112/smart-move`；不 push。
