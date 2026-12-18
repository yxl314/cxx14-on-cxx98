# move —— 1.1.3 第一轮属性验证（特殊成员 / delete / default / 访问控制 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（属性族：**特殊成员 / `= delete` / `= default` / 访问控制 / trivial 性 / move-only**） |
| 模块 | `move`（公开头 1 个：`include/cxx14/move/move.hpp` 1293 行；私有 detail 适配头 3 个） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/move` / `ver113/move` |
| 基线 | `53e99d18`（1.1.2 集成合并，tag `1.1.2`） |
| C++14 参考 | vendored GCC 6.4：`bits/move.h`（`std::move`/`forward`/`move_if_noexcept`/`swap`）、`utility`（`std::exchange`）；**参考面 0 处 `= delete` / 0 处 `= default`**（move 模块在 C++14 为自由函数；`tag`/`rvalue`/`move_traits` 为本库扩展载体）。特殊成员/访问控制以契约 #1/#4/#8/#12/#28/#32/#33–#35 为基准，trivial/可构造性用 g++ 15.2 `-std=c++14` 同类规则与 `__has_trivial_*`/`__is_constructible` 记录 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径） |
| 审计维度 | ① `tag<T>`/`tag<void>` 特殊成员（默认/拷贝/赋值/析构）、explicit 构造、访问控制；② `rvalue<T>` 特殊成员（默认/拷贝/赋值/析构、copy-init、堆壳/空载体）、数据成员访问、move-only 载体语义；③ `move_traits<T>`/定制点特殊成员；④ `delete`/`default`/trivial/aggregate 面 |
| 结论 | **P0 = 0**：参考面（`bits/move.h`/`utility`）0 处 `= delete`/`= default`，无「删除接口公开可调用」缺陷面；`tag`/`rvalue` 载体特殊成员、访问控制、默认构造、explicit 与契约 #1/#4/#28 逐项一致（`_M_ptr` protected、`_M_value_type`/`_M_buf`/`_M_live`/`_M_storage`/`_M_reset` private，外部访问全部拒绝、派生可访问 protected；`tag<T>`/`rvalue<T>` 均不可默认构造；`tag` 隐式平凡拷贝/赋值；`rvalue` 复制即转移、自赋值无操作、手工拷贝/析构 ⇒ 非平凡）；move-only 资源经载体转移不复制资源（live 恰 1、构造/析构闭合）。**源码无改动**；P0=0；B 边界 7 项登记；P2 = 3（special-member 测试缺口本轮补 9 TEST 等） |
| 测试 | 新增 `tests/unit/move/special_members_test.cpp`（9 TEST）；既有 move 10 TU 全绿 |
| 结果 | move 模块 ctest **11/11 PASS**（含新增 TU）；全量 ctest **288/288 PASS**；负向 move **12/12 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；探针矩阵 **22/22 PASS** |
| 探针 | `/home/wpx/桌面/tmp/cxx14-113-probes-move/run_move_special_probes.py` + `move_special_probe_matrix.log`（22 项）；`trait_probe.cpp` + `trait_probe.log`（特殊成员/trivial/布局/可构造性记录） |

## 1. 审计口径

- **P 级定义（1.1.3 计划书 §2/§4）**
  - **P0**：必须修复——删除接口公开可调用；move-only 可拷贝；`= default` 改变 trivial/aggregate；访问控制失效（含可修复项）。
  - **P1/B**：C++98 不可精确表达，登记 B 类边界并写清限制。
  - **P2**：测试/契约/文档缺口、诊断差异、扩展类型语义文档化。
  - **A / B / C / N/A**：A = 与契约/C++14 同类规则等价；B = 已登记近似边界；C = 显式不提供；N/A = 参考面本来没有该维度。
- **参考面扫描（声明级）**：`grep -n "= delete\|= default" bits/move.h utility` → **0 命中**；move 模块公开面只有自由函数（`move`/`fwd`/`forward`/`move_if_noexcept`/`swap`/`exchange`）+ 本库扩展类型（`tag`/`rvalue`/`move_traits`/`is_tag`/`is_rvalue`）与 `move_detail` 实现细节。故本族审计落点 = **扩展载体的特殊成员/访问控制/默认构造/可拷贝性与契约一致性**。
- **对照方式（三轨）**
  1. **声明级**：逐类核对特殊成员声明位置、访问段（`tag` `:412-439`、`tag<void>` `:448-452`、`rvalue` `:458-638`、`move_traits` `:381-406`），对照契约 #1/#4/#8/#12/#28/#32/#33–#35；
  2. **编译级**：22 项探针（可编译正向 15 + 必须编译期拒绝/访问错误 7）；`trait_probe.cpp` 记录 `__has_trivial_*`/`__is_constructible`/`__is_assignable`/`sizeof`；
  3. **测试级**：新增 9 TEST 固化正向/边界行为；既有 move 单测（含 `tag_test`/`rvalue_test`/`ref_boundary_test`/`exception_safety_test` 等 10 TU）全量回归；负向 12 条保留。

## 2. 审计矩阵

### 2.1 参考面 `= delete` / `= default` 扫描（N/A 依据）

| # | 参考面 | `= delete` | `= default` | cxx14 对应 | 判定 |
|---|---|---|---|---|---|
| 1 | `bits/move.h`（`std::move`/`forward`/`move_if_noexcept`/`swap`） | 0 | 0 | 自由函数（`move.hpp` 入口 ①–⑧、`fwd/forward`、`swap`、`move_if_noexcept`） | N/A（无删除/默认成员面） |
| 2 | `utility`（`std::exchange`） | 0 | 0 | `exchange` 两入口（拷贝 / tag） | N/A |

> 参考面没有 `= delete`/`= default` 类型成员 ⇒ 不存在「删除接口公开可调用」「`= default` 改变 trivial/aggregate」的 std 对照项；本模块的特殊成员审计针对扩展载体（契约已定义其语义）。

### 2.2 `tag<T>` / `tag<void>` 特殊成员与访问控制

| # | 成员 / 属性 | cxx14 声明（`move.hpp`） | 期望（契约/同类规则） | 现状 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 1 | 默认构造 | 无默认构造（用户声明 `tag(T&)` 抑制隐式默认构造，`:425`） | 不可默认构造（无对象可标记） | `tag<int> t;` 编译拒绝 | **A** | 探针 3（REJECT）；`trait_probe` `default_ctor=0` |
| 2 | 拷贝构造 | 隐式 public 平凡拷贝（`_M_ptr` 逐字节复制） | 可拷贝（借用凭证复制；契约 #1/#12 幂等） | `tag<int> b(a)` 可编译、同引用；`trivial_copy=1` | **A** | 探针 1；单测 `TagCopyAndAssignmentRebindBorrow`；`trait_probe` |
| 3 | 拷贝赋值 | 隐式 public 平凡赋值（重绑定借用对象） | 可赋值（扩展语义：重绑定；C++14 引用不可重绑，记 B-2） | `a = b` 后 `a.get()` 指向 b 的对象；`assign=1` | **A（契约扩展）/ B-2** | 探针 2；单测 `TagCopyAndAssignmentRebindBorrow` |
| 4 | 析构 | 隐式 public 平凡析构 | 借用凭证无资源（不销毁被标记对象） | `trivial_dtor=1` | **A** | `trait_probe` |
| 5 | 值构造 `explicit tag(T&)` | `:425` explicit | 禁止普通左值隐式变 tag（契约 #28） | `tag<int> t = x;` 编译拒绝 | **A** | 探针 4；既有负向 `neg_tag_implicit_conversion` |
| 6 | 载体存储构造 `tag(tag_storage_tag, T*)` | `:435` protected | 仅供派生载体（`rvalue`）使用 | 外部构造拒绝；派生可访问 | **A（访问控制）** | 探针 8（REJECT protected） |
| 7 | `_M_ptr` | `:439` **protected** `mutable _M_value_type*` | 派生可访问、外部不可访问 | 外部 `t._M_ptr` 拒绝；派生 `tag_probe` 可访问 | **A** | 探针 5/7；单测 `TagProtectedStorageAccessibleToDerived` |
| 8 | `_M_value_type`/`_M_reference` | `:417-418` private | 实现细节不公开 | 外部访问拒绝 | **A** | 探针 6 |
| 9 | `tag<void>` 占位 | `:448-452` `class tag<void> { private: tag(); }` | 类型良构、不可构造（`bind<void>` 重载淘汰占位，契约 #9 形态判定） | 默认构造拒绝；`sizeof==1`；`is_tag<tag<void>>==true`；隐式拷贝 public 平凡但无源可构造（B-4） | **A（占位）/ B-4** | 探针 9；单测 `TagVoidPlaceholderWellFormed`；`trait_probe` |

### 2.3 `rvalue<T>` 特殊成员 / 访问控制 / move-only 载体

| # | 成员 / 属性 | cxx14 声明 | 期望（契约 #4 / C++14 同类规则） | 现状 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 1 | 默认构造 | 无（用户声明各构造，`:464/493/503/514`） | 不可默认构造（载体必须绑定对象或为空指针形态） | `rvalue<int> r;` 拒绝 | **A** | 探针 12；`trait_probe` `default_ctor=0` |
| 2 | `explicit rvalue(T*)` | `:464` | 接管堆对象、窃取后释放堆壳；`0` = 空载体 | 正常；空壳载体 `empty()` 真 | **A** | 探针 16；单测 `RvalueHeapPointerCtorAndEmptyCarrier` |
| 3 | `explicit rvalue(T&)` | `:493` | 构造即窃取；禁止隐式转换 | `rvalue<int> r = x;` 拒绝 | **A** | 探针 17 |
| 4 | `rvalue(const tag<T>&)` 非 explicit | `:503` | copy-init 存包装合法（`rvalue<T> d = move(x)`） | 非平凡类型 `rvalue<S> r = cxx14::move(s);` 可编译 | **A（契约 #4）** | 探针 18；单测 `RvalueTagConstructorNonExplicitCopyInit` |
| 5 | 拷贝构造 `rvalue(const rvalue&)` | `:514` 手写（复制即转移，异常安全吞 destroy 违约） | C++11 移动载体应为 move-only 不可拷贝；C++98 工厂按值返回要求可访问拷贝构造 ⇒ 只能 transfer-on-copy（B-1） | 可编译；源载体被搬空；`trivial_copy=0`（非平凡，与手工语义一致） | **A（契约 #4）/ B-1** | 探针 13；单测 `RvalueCopyTransfersOwnershipAndSelfAssignNoop`；`trait_probe` |
| 6 | 拷贝赋值 `operator=(const rvalue&)` | `:538` 手写（复制即转移；自赋值 no-op） | 同 #5；契约 #4「`operator=` 同语义（自赋值无操作）」 | 可编译；源空、目标接管；自赋值无操作 | **A（契约）/ B-1** | 探针 14；单测同上 |
| 7 | 析构 `~rvalue()` | `:570` public 非平凡（未消费回收；destroy 违约吞下） | 载体生命周期结束时回收内部对象；异常不逸出（C++98 15.5.1） | 正常；`trivial_dtor=0` | **A** | 单测（counts 闭合）；既有 `exception_safety_test` |
| 8 | `release()` / `empty() const` | `:588` / `:614` public | 公开修改器/观察器 | 正常；`release` 置空、`empty` const | **A** | 探针 16；单测 |
| 9 | 数据成员 `_M_buf`/`_M_live`/`_M_storage`/`_M_reset` | `:637-638` 及 `:617-636` private | 实现细节不公开 | 外部访问 `_M_live`/`_M_buf` 拒绝 | **A** | 探针 15/16 |
| 10 | 基类访问（`tag<T>::_M_ptr`/protected 构造） | `:458` public 继承 `tag<T>` | 派生载体可用基类 protected 存储；外部不可访问 | 正常 | **A** | `trait_probe`；探针 7/8 |
| 11 | move-only 资源经载体 | 资源仅 tag 移动（拷贝私有） | 载体复制即转移**不复制资源**；资源 live 恰 1、构造/析构闭合；载体内对象消费后为 moved-from 空壳 | 单测 + counts 验证 | **A（载体）/ B-1** | 单测 `MoveOnlyResourceThroughRvalueCarrier` |
| 12 | 切片借用（`tag<T> = carrier`） | 基类切片拷贝 | 仅借用载体内部对象；载体存活期间有效；跨完整表达式借用临时载体悬垂属契约外 | 安全形态（载体存活）验证；悬垂形态记 B-3 | **B-3** | 单测 `TagSliceBorrowsCarrierStorageWhileAlive` |

### 2.4 `move_traits<T>` / 定制点与实现细节

| # | 类型/成员 | 特殊成员/访问 | 判定 | 证据 |
|---|---|---|---|---|
| 1 | `move_traits_base<T>`（`:381`）/`move_traits<T>`（`:404`） | 无用户声明特殊成员 → 隐式平凡默认/拷贝/赋值；空类 `sizeof=1`；`nothrow_move`/`steal_from`/`destroy`/`move_to_heap` 公开静态 | **A（契约 #8/#32/#35 定制点）** | 探针 19/20/21；`trait_probe` |
| 2 | 用户特化 `move_traits<My>` | `class _Bind` 式访问无；特化可覆盖 `nothrow_move` | **A** | 探针 21；单测 `MoveTraitsSpecialMembersAndCustomization` |
| 3 | `is_tag`/`is_rvalue`/`tag_value`/`tag_address_of`/`tag_storage_tag`/`is_*`/`has_*`/分派 functor | 均在 `move_detail` 或 detail 子命名空间；无用户特殊成员/数据成员；`tag_address_of` 按 `is_function` 分派（1.1.2） | **A（内部实现，非公开面）** | 声明级对照 |
| 4 | `aligned_buffer<T>`（`cxx14::detail::platform::support`，模块外） | `struct` 公开 `_M_storage`、隐式平凡特殊成员，与 GCC `__aligned_buffer` 同形 | **A（模块外 detail，登记）** | 声明级对照（非 move 写范围） |
| 5 | `move_detail` 中 `yes_type`/`no_type` 等探针 POD | 公开数据用于 SFINAE 尺寸匹配；内部命名空间 | **A（内部）** | 声明级对照 |

### 2.5 B 边界登记（C++98 限制 / 扩展语义）

| # | 边界 | 来源/限制 | 处理 |
|---|---|---|---|
| B-1 | `rvalue<T>` 可拷贝（复制即转移）而非 move-only 不可拷贝 | C++98 工厂按值返回要求可访问拷贝构造；不能私有化（会破坏 `rvalue<T> d = move(x)` copy-init 与 `make_*` 交付）；转移语义保证无双所有权（live 计数） | 契约 #4 已登记 A(B)；本轮单测锁定 live/构造闭合 |
| B-2 | `tag<T>` 可拷贝赋值（重绑定借用对象） | 扩展类型；C++14 引用不可重绑；`tag` 为值对象借用凭证，库内未依赖赋值（唯测试/探针验证） | 登记；单测锁定重绑定语义 |
| B-3 | `tag<T>` 从 `rvalue<T>` 临时量切片 | 借用生命周期契约：`tag` 只在一条完整表达式内借用；跨表达式悬垂属契约外（契约 §"使用契约"） | 登记；单测只测载体存活时的安全借用 |
| B-4 | `tag<void>` 隐式拷贝公开 | 占位类型不可构造（无源可拷）；仅用于 `bind<void>` 重载淘汰的类型良构 | 登记（无实际影响） |
| B-5 | `tag`/`rvalue`/`move_traits` 无 C++14 直接对应类型 | 本库扩展（替代 `T&&`/移动交付）；特殊成员按契约 #1/#4/#8 口径计 A(B) | 已登记 |
| B-6 | `move_traits<T>::nothrow_move` 对平凡类型默认 0（人工申报） | `move_if_noexcept(int)` 返回 `const int&`（C++14 返回 `int&&`，可观察同为拷贝）；1.1.1 已登记 | 重述登记 |
| B-7 | `rvalue<T>` 的拷贝构造/析构非平凡（`trivial_copy/dtor=0`） | 复制即转移/未消费回收必须用户定义；C++14 move-only 类型同样非平凡 | A（记录） |

## 3. 编译级探针与 trait 记录

### 3.1 探针矩阵（22/22 PASS）

`/home/wpx/桌面/tmp/cxx14-113-probes-move/run_move_special_probes.py`：

| 组 | 项 | 结果 |
|---|---|---|
| tag 特殊成员 | 拷贝构造可用、拷贝赋值（重绑定）可用、默认构造拒绝、值构造 explicit 拒绝隐式转换 | 4/4 |
| tag 访问控制 | `_M_ptr` 外部拒绝（protected）、`_M_value_type` 外部拒绝（private）、派生可访问 `_M_ptr`、存储构造外部拒绝（protected）、`tag<void>` 默认构造拒绝（private） | 5/5 |
| tag 平凡性 | `__has_trivial_copy/dtor(tag<int>) == 1` | 1/1 |
| rvalue 特殊成员 | 默认构造拒绝、拷贝构造 transfer、拷贝赋值 transfer、`_M_live` 外部拒绝、`_M_buf` 外部拒绝、`release/empty` 公开、`rvalue(T&)` explicit、tag ctor 非 explicit copy-init、切片语法可用 | 9/9 |
| move_traits | 默认/拷贝/赋值/静态定制点公开、平凡空类（trivial_copy=1/sizeof=1）、用户特化可用 | 3/3 |

### 3.2 trait / 布局记录（`trait_probe.log`，扩展类型无 std 对照，按契约期望）

```text
tag<int>:       default_ctor=0 copy_ctor=1 assign=1 trivial_copy=1 trivial_dtor=1 sizeof=8
tag<void>:      default_ctor=0 copy_ctor=1 trivial_copy=1 sizeof=1 is_tag=1
rvalue<S>:      default_ctor=0 copy_ctor=1 tag_ctor=1 trivial_copy=0 trivial_dtor=0 sizeof=16
move_traits<int>: default=1 copy=1 assign=1 trivial_copy=1 sizeof=1 nothrow_move=0
```

> 与 1.1.2 基线（`53e99d18`）逐项一致：本轮未改 move 源码，特殊成员/访问/trivial 属性无漂移。

## 4. 测试补充（`tests/unit/move/special_members_test.cpp`，9 TEST）

| TEST | 覆盖 |
|---|---|
| `TagCopyAndAssignmentRebindBorrow` | tag 拷贝构造同引用、拷贝赋值重绑定、const 视图拷贝、数组引用标签复制/赋值 |
| `TagProtectedStorageAccessibleToDerived` | protected `_M_ptr` 派生可访问（含 const 派生）、`get()` 穿透写 |
| `TagVoidPlaceholderWellFormed` | `tag<void>`：`is_tag` 真、`is_rvalue` 假、`sizeof==1`（不可构造由探针锁定） |
| `RvalueCopyTransfersOwnershipAndSelfAssignNoop` | 载体拷贝构造/赋值复制即转移、源空、自赋值 no-op、live/tag_ctor 计数、构造==析构 |
| `RvalueTagConstructorNonExplicitCopyInit` | `rvalue<T> d = move(x)` copy-init 存包装（非 explicit tag 构造）与显式 tag 构造同形 |
| `RvalueHeapPointerCtorAndEmptyCarrier` | `rvalue(T*)` 窃取并回收堆壳、空指针=空载体、`release()` 置空与堆所有权交回 |
| `MoveOnlyResourceThroughRvalueCarrier` | move-only 资源（拷贝私有）经载体转移不复制：live 计数、tag_ctor 计数、载体空壳语义 |
| `MoveTraitsSpecialMembersAndCustomization` | `move_traits` 默认/拷贝/赋值、`nothrow_move`、`move_to_heap`/`destroy`、用户特化 |
| `TagSliceBorrowsCarrierStorageWhileAlive` | 基类切片借用载体内部对象（载体存活期间）、透写、计数闭合 |

## 5. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0** | **0** | 参考面 `bits/move.h`/`utility` 0 处 `=delete`/`=default`（无删除接口暴露/默认改变 trivial 面）；扩展载体 `tag`/`rvalue`/`move_traits` 的特殊成员、访问控制、默认构造、explicit、move-only 语义逐项符合契约（22 项探针 + 9 TEST 锁定）；无「move-only 变可拷贝」（载体复制即转移、资源 live 恰 1；`unique_ptr` 等 move-only 类型经载体不复制） |
| **B（原 P1）** | 7 | B-1 `rvalue` 可拷贝-transfer；B-2 `tag` 可拷贝赋值重绑定；B-3 切片借用生命周期；B-4 `tag<void>` 隐式拷贝；B-5 扩展类型无 C++14 对应；B-6 `nothrow_move` 人工申报；B-7 载体非平凡性记录 |
| **P2** | 3 | ① special-member/访问控制/triviality 专项测试缺口 → **本轮补 9 TEST**；② 契约 `move.md` 未单列特殊成员/访问维度 → 本报告承载（未改契约，写范围限定）；③ `tag` 拷贝赋值重绑定/切片借用语义仅在报告登记（契约未明示） |

**不把 B 写成 A**：`rvalue<T>` 可拷贝-transfer 明确登记 B-1（不写成 move-only 不可拷贝）；`tag` 拷贝赋值/切片借用等扩展语义单列 B-2/B-3。

## 6. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/move \
      -B /home/wpx/桌面/tmp/cxx14-113-build-move -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-113-build-move -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-move -L cxx14_module_move -j3   # 11/11 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-move -j3                       # 288/288 PASS
python3 tools/run_negative_tests.py --repo . --module move --jobs 3                # 12/12 PASS
python3 tools/test_purity.py --repo . --module move                                # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module move                        # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                      # PASS
python3 /home/wpx/桌面/tmp/cxx14-113-probes-move/run_move_special_probes.py        # 22/22 PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j3`） | PASS |
| `ctest -L cxx14_module_move` | **11/11 PASS**（含新增 `cxx14_test_unit_move_special_members_test`） |
| 全量 `ctest -j3` | **288/288 PASS** |
| 负向用例（module move） | **12/12 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵；新增标记指向 `move:1/4/8/9` A 行） |
| 测试包含粒度守卫 | **PASS**（934 条 include / 0 细粒度） |
| 特殊成员/访问探针矩阵 | **22/22 PASS** |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/move/special_members_test.cpp` | **新增**：9 个 TEST（tag/rvalue 载体特殊成员、访问控制、move-only 载体、move_traits 定制点、切片借用边界） |
| `docs/验证/1.1.3/move.md` | **新增**：本验证报告 |
| `include/cxx14/move/**` | **无改动**（P0 = 0；载体特殊成员/访问/默认构造与契约一致，无可诚实修复项；B/P2 已登记） |

基线 `53e99d18`（1.1.2）；分支 `ver113/move`；不 push。
