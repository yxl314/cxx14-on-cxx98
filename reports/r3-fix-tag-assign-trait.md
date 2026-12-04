# 第三轮 A 类修复：tag 赋值检测 trait 恒真死分支（A-CONTAINER-W2-002）

| 项 | 内容 |
|---|---|
| 任务 | task-187（第三轮 A 组；A 类 P3） |
| 工作树 / 分支 | `/home/wpx/桌面/tmp/cxx14/wt-r3-fix-container` / `r3/fix-container`（接 A-001 `009450d` 之后） |
| 基线 | v6 `79e493f` + A-001 `009450d` |
| 改动 | `src/include/cxx14/container/vector.hpp`（+24/−3）、`src/include/cxx14/container/deque.hpp`（+22/−2）；新增 `src/tests/unit/container/vector_deque_tag_assign_trait_test.cpp`（166 行 / 7 用例） |
| 判定 | **A 类缺陷已修**：修前 explicit tag 构造类型中段 insert 硬编译失败；修后 vector/deque 均编译+运行 PASS；trait 矩阵正确；39 TU + ASan 全 PASS |

## 1. 缺陷与复现（红）

```cpp
struct W {
  int v; W():v(0){} explicit W(int x):v(x){}
  W(const W& o):v(o.v){}
  explicit W(const cxx14::tag<W>& o):v(o.get().v){}      // explicit tag 构造
  W& operator=(const W& o){v=o.v;return *this;}          // 无 tag 赋值
};
cxx14::vector<W> v; v.push_back(...); 
W x(9); v.insert(v.begin()+1, cxx14::move(x));   // 修前硬编译失败
```

修前 `g++ -std=c++98 -Wall -Wextra -pedantic`（`/tmp/r3probe/red_trait.log`）：
```
vector.hpp:288: error: no match for 'operator=' (operand types are 'W' and 'const cxx14::tag<W>')
deque.hpp:255: error: no match for 'operator=' (operand types are 'W' and 'const cxx14::tag<W>')
  required from __vector_assign_arg / __vector_assign_tag_impl(... true_type)
  required from vector::insert(iterator, const tag<T>&)
```

**根因**（lead 已定位，本任务复核确认）：`vector.hpp:222` / `deque.hpp:191`

```cpp
enum { value = sizeof(test<_Tp>(0)) == sizeof(cxx14::true_type) };
```

`cxx14::true_type` 与 `false_type` 都是空基类 `integral_constant<...>`，**sizeof 均 = 1** → 比较恒真，
trait `__vector_has_tag_assign` / `__has_tag_assign` **恒为 1**；`false` 分支（"无 tag 赋值 → tag 构造临时 +
普通拷贝赋值"）是死代码。于是"explicit tag 构造 + 无 tag 赋值"的类型中段 insert 走
`__dst = tag<W>`（隐式转换失败）→ 硬编译失败；std C++14 等价程序合法 → **A 类 P3**。

修前 trait 矩阵（两容器均恒真，`x_trait_equiv` 实测）：
```
vector Plain=1 NoTagCtor=1 WithTag=1 unique_ptr=1
deque  Plain=1 NoTagCtor=1 WithTag=1 unique_ptr=1
```

## 2. 修复（两处同构 trait）

C++98 无 `decltype`，不能直接写 `is_same<decltype(test<T>(0)), true_type>`；改用**返回类型 sizeof 区分**的
C++98 惯用法（与全库 `move_detail::has_tag_ctor` 的 `yes_type/no_type` 同模式）：

```cpp
template <typename _Tp>
struct __vector_has_tag_assign            // deque 侧 __has_tag_assign 同构
{
    struct __tag_assign_yes { char _M_pad[2]; };   // 1 vs 2 字节 -> 可靠区分
    struct __tag_assign_no  { char _M_pad; };

#if CXX14_COMPILER_MSVC
    // MSVC 对形参类型里的依赖表达式 SFINAE 会误判（同 move.hpp has_tag_ctor 注释）
    template <typename _Up>
    static auto test(int)
      -> decltype(*(_Up *)0 = *(const cxx14::tag<_Up> *)0, __tag_assign_yes());
    template <typename _Up>
    static __tag_assign_no test(...);
#else
    template <typename _Up>
    static __tag_assign_yes
    test(char (*)[sizeof(*(_Up *)0 = *(const cxx14::tag<_Up> *)0)]);
    template <typename _Up>
    static __tag_assign_no test(...);
#endif

    enum { value = sizeof(test<_Tp>(0)) == sizeof(__tag_assign_yes) };
};
```

- 判定式改为 `enum` 表达式，**不新增 `is_same` 依赖/头文件**（避免循环包含风险）；MSVC 分支与
  `move_detail::has_tag_ctor` 的既有规避写法完全一致（MSVC 以 `/std:c++14` 编译库头）。
- 两处调用点分支行为（复核）：
  - **有 tag 赋值**（`unique_ptr`、WithTagAssign）→ trait=true → 直接 `__dst = tag` 移动赋值；
  - **只有 tag 构造（含 explicit）、无 tag 赋值**（W）→ trait=false → `__assign_tag_impl2(true_type)`
    → `__dst = _Tp(__src)`：**直接初始化合法接受 explicit tag 构造**，再普通拷贝赋值 → 编译+运行正确；
  - **无 tag 构造**（copy-only）→ trait=false 且 `has_tag_ctor=false` → `__dst = __src.get()` 拷贝赋值。
- 未改契约/文档语义（文档只要求存在 `A(const tag<A>&)`，未要求非 explicit；std 允许 explicit move ctor），
  其它模块未动。

## 3. 绿（修后证据）

| 检查 | 结果 |
|---|---|
| W 中段 insert（vector + deque，g++15 `-std=c++98 -Wall -Wextra -pedantic`） | **编译 rc=0 / 运行 rc=0**，0 告警 |
| W 中段 insert（clang++ 22 同口径） | **rc=0 / rc=0** |
| 修后 trait 矩阵（g++/clang 一致） | `vector: Plain=0 NoTagCtor=0 W(tag ctor only)=0 unique_ptr=1`；deque 同（`WithTagAssign` 用例为 1，见测试） |
| 新增回归 `vector_deque_tag_assign_trait_test` | **7/7 PASS**（g++）；clang **7/7**；ASan **7/7**（无 leak/越界） |
| 容器 TU `ctest -R unit_container`（39 个，含新回归） | **39/39 PASS**，0 失败 |
| 0 告警（容器全量构建 + 新 TU，g++/clang） | **0 warning** |

## 4. 新增回归测试（7 用例）

1. `TraitMatrix`：`__vector_has_tag_assign<Plain>/<NoTagCtor>/<W(tag ctor only)>` = 0、`<WithTagAssign>/<unique_ptr<int>>` = 1；deque `__has_tag_assign` 同矩阵。
2. `VectorMiddleInsertExplicitTagCtor` / `DequeMiddleInsertExplicitTagCtor`：W push×2 → `insert(begin()+1, move(9))` 值序 1,9,2。
3. `VectorMiddleInsertUniquePtrStillMoveAware` / `Deque...`：unique_ptr 中段 insert 不回归，值/指针正确。
4. `WithTagAssignUsesTrueBranch`：有 tag 赋值类型走 true 分支，值序正确。
5. `CopyOnlyMiddleInsertStillCopies`：copy-only 类型走拷贝路径。

## 5. 结论

- **A-CONTAINER-W2-002 已修复**：trait 恒真死分支修正，explicit tag 构造类型的中段 insert 在 vector/deque
  上编译+运行合法（与 std C++14 一致）；有 tag 赋值/无 tag 构造两条既有分支行为经矩阵与用例复核无回归。
- 红→绿可复现：修前 `vector.hpp:288` / `deque.hpp:255` 编译错误（trait 矩阵全 1）→ 修后编译运行 PASS
  （trait 矩阵 0/0/0/1，WithTagAssign 用例补 1）。
- 验证范围按任务要求（不跑全量 ctest）：容器 39 TU + 新回归 + ASan + clang/g++ 0 告警。
