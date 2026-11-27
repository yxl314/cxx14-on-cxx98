# unique_ptr 深度对抗性缺陷排查报告

> 模块：`src/include/cxx14/smart_ptr/unique_ptr.hpp`（GCC 6.4 `bits/unique_ptr.h` 的
> 纯 C++98 改造版）+ 聚合头 `src/include/cxx14/smart_ptr/smart_ptr.hpp`
> 分支：`feat/bughunt-unique`（基于 pad `main 8b84f20`，不 push/不合并）
>
> **流程说明（历史）：当时 pad 与开发机本机都不编译/运行代码；现为三端。
> 所有编译、运行、测试一律在 **el6**（CentOS 6.10，无 CMake）执行，
> 用 lead 提供的 `src/tools/el6_ci.py` 代替 ctest 门禁；
> **pad 只做 git（源码与提交）。本文数据全部来自 el6（历史快照）：
> g++ 4.4.7（默认 `g++`）与 g++ 9.1.1（`/usr/local/bin/g++-9`）、
> python3.11、valgrind-3.8.1（el6 无 ASAN/UBSAN 运行库，用 valgrind 替代）。

---

## 1. 总览

| 项 | 结论 |
|---|---|
| 新发现并修复的真缺陷 | **3 个**（语义 2 个：类花式指针不可析构、移动构造删除器抛出泄漏；跨编译器告警 1 个：GCC 9.1 C++98 对 `nullptr` 标识符告警） |
| 新增回归测试 | 3 个自测 TU（`src/tests/unique_ptr_bug_*_test.cpp`，el6_ci 自动发现） |
| C++14 行为差分 | `src/tests/diff/unique_ptr_cxx14_diff.cpp`：**83 项观测，0 差异**（g++-9） |
| 消毒器/泄漏 | el6 valgrind-3.8.1：4 个 unique_ptr TU × 2 编译器 = **8/8 0 errors 0 leaks**；分配计数器在异常路径全部配平 |
| GCC 原生测试 SKIP 边界 | 挑出 **5 个**纯 C++98 可表达用例改编为回归测试 |
| 门禁（el6，等价 ctest） | `el6_ci.py`：g++ 4.4.7 **PASS（17/17 自测，0 警告，门禁全过）；GCC 9.1.1 **17/17 自测 + 门禁全过**，18 条告警全部来自跨模块 shared_ptr 侧 `detail/ext_shim_end.hpp`（见 §7 F2，非本任务文件） |
| GCC 原生测试集 | 适配副本在 el6 重放：**总计 68/68 PASS**（g++ 4.4.7 与 g++-9 均 68/68） |
| 负向测试 | el6 上 **48/48 PASS**（g++ 4.4.7 与 g++-9 均 48/48） |
| 保真度审计 / 布局 | `port_audit.py` 通过（unique_ptr 59.7% / 可保留 11 / 结构 OK）；`check_layout.py` 通过（detail 实现头 7 个） |

---

## 2. 缺陷 1：类类型花式指针（fancy pointer）完全不可用（编译期）

### 2.1 现象与最小复现

GCC 6.4 支持 `D::pointer` 为类类型（满足 NullablePointer 语义；空值判定写作
`if (__ptr != nullptr)`，C++11 下由 `nullptr → pointer` 转换完成）。C++98 改造版
把 `nullptr` 替换为 `cxx14::_Nullptr_obj` 常量对象，它只提供到**指针类型**的
转换；当 `pointer` 是类类型时 `__ptr != nullptr` 无可行 `operator!=`，
**析构函数一实例化就编译失败**，即任何“类花式指针 + unique_ptr”都不可用
（数组形态的 `reset` 同样）。

```cpp
struct FancyPtr
{
  int* p;
  FancyPtr() : p(0) { }
  explicit FancyPtr(int* q) : p(q) { }
  int& operator*() const { return *p; }
  int* operator->() const { return p; }
  bool operator==(const FancyPtr& o) const { return p == o.p; }
  bool operator!=(const FancyPtr& o) const { return p != o.p; }
};
struct FancyDel { typedef FancyPtr pointer; void operator()(FancyPtr q) const { delete q.p; } };

cxx14::unique_ptr<int, FancyDel> p(FancyDel::pointer(new int(7)));  // 修复前：编译错误
```

修复前错误（`unique_ptr.hpp` 析构处）：`no match for 'operator!=' (operand types
are 'FancyPtr' and 'const cxx14::_Nullptr_obj')`。

### 2.2 根因

`~unique_ptr()`（单对象/数组各一处）与数组 `reset(_Up)` 内部用 `__ptr != nullptr`
判断空值。裸指针下 `_Nullptr_obj` 可隐式转为 `T*` 所以能编译；类类型 pointer
没有“从 _Nullptr_obj 到类类型”的转换，故失败。主模板 `reset` 与安全布尔早已
使用 `pointer()` 形式，只有这三处漏改。

### 2.3 修复（3 行空值判定）

```cpp
-	if (__ptr != nullptr)      // 析构（单对象）、析构（数组）、数组 reset 三处
+	if (__ptr != pointer())
```

对裸指针语义完全不变；对类类型 pointer 正确（`pointer()` 即该类型的空值）。
另注：`u < 0` / `u > 0` 这类“与 nullptr 做关系比较”需要 `std::less<pointer>` 能
把 nullptr 转成 pointer，类花式指针仍不支持，属**已知边界**（`u == 0`、`u != 0`
经安全布尔正常工作）。

### 2.4 回归测试

`src/tests/unique_ptr_bug_fancy_pointer_test.cpp`：类花式指针的构造/析构/
`operator*`/`operator->`/`get`/`release`/`reset`/`swap`/移动构造/移动赋值/
`==`/`!=`/`<`；element_type 非 int 的类花式指针；`D::pointer` 为裸 `char*` 的
“花式指针”类型（GCC `requirements/pointer_type[_array].cc` 适配）。修复前该 TU
直接编译失败，修复后 el6 两编译器通过。

---

## 3. 缺陷 2：移动构造/转换移动构造中“删除器抛出 → 泄漏且源已空”（运行期）

### 3.1 现象与最小复现

GCC 6.4 的移动构造/转换移动构造是 `noexcept`：`_M_t(__u.release(), ...)` ——
先 `release()` 取走指针，再用指针与删除器构造存储。C++98 没有 `noexcept`，
原实现照搬该顺序；若删除器**拷贝构造**（转换移动构造则是删除器**转换**）抛出，
源 unique_ptr 已被 release，指针既不在源里也没进目标：

```cpp
struct Res { /* 计数 new/delete */ };
struct ThrowCopyDel
{
  static int copies, throw_on;
  ThrowCopyDel() { }
  ThrowCopyDel(const ThrowCopyDel&) { if (++copies == throw_on) throw 11; }
  void operator()(Res* p) const { delete p; }
};

cxx14::unique_ptr<Res, ThrowCopyDel> a(new Res(1), ThrowCopyDel());
ThrowCopyDel::throw_on = ThrowCopyDel::copies + 1;
try { cxx14::unique_ptr<Res, ThrowCopyDel> b(cxx14::move(a)); } catch (...) { }
// 修复前：a.get()==0（源已空），new 与 delete 计数不配平（泄漏）→ 无法恢复
```

修复前实测（计数器 + valgrind）：`caught=1 a.get()=(nil) live=1 n_new=1 n_del=0`。

### 3.2 根因

初始化列表 `: _M_t(__u.get().release(), __u.get().get_deleter())` 中，删除器拷贝
发生在 `release()` 之后（或求值顺序不确定），而目标对象的构造又可能失败；
C++98 没有 `noexcept`，异常会传播而不是 terminate，于是“取出的指针”无人释放。

### 3.3 修复（四处移动构造：主模板/数组的移动构造与转换移动构造）

改为「**先用空指针 + 拷贝/转换删除器构造存储，再搬运指针，最后置空源**」：

```cpp
unique_ptr(const cxx14::tag<unique_ptr>& __u)
: _M_t(pointer(), __u.get().get_deleter())      // ① 删除器拷贝（可能抛：源未动）
{
  cxx14::get<0>(_M_t) = __u.get().get();        // ② 只搬运指针（可能抛：源未动）
  cxx14::get<0>(__u.get()._M_t) = pointer();    // ③ 无抛出地置空源
}
```

转换移动构造同理（`__u.get().release()` 在②之后调用）。这样：
- 删除器拷贝/转换抛出 → 源对象**完全未改**（强异常安全），调用方可继续使用；
- 搬运指针抛出 → 源亦未改；
- 构造成功后正常置空源。

对 `_Ref_tuple`（引用形删除器）同样适用（引用不拷贝，等价于原语义）。此改动不
影响正常路径可观察行为（C++14 差分 83 项 0 差异），也不改变审计结构覆盖。

### 3.4 回归测试

`src/tests/unique_ptr_bug_exception_safety_test.cpp`（修复前 6 项失败；修复后
el6 两编译器 + valgrind 全过）：
- 单对象/数组移动构造删除器拷贝抛出 → 源保持原指针、`new/delete` 配平；
- 转换移动构造删除器转换抛出 → 源保持原指针；
- 移动赋值删除器赋值抛出 → 目标已接管新指针（不泄漏/不双 free）；
- `(pointer, const D&)` 构造删除器拷贝抛出 → 库不删除指针（**文档化语义**：所有权
  仍归调用方；与 GCC 的 `noexcept → terminate` 不同，这是 C++98 的已知差异）；
- `reset` 中删除器抛出 → 新指针已由 unique_ptr 持有，后续析构不泄漏/不双 free；
- `make_unique` 单对象/数组元素构造抛出 → `new` 表达式回收内存、已构造元素析构。

---

## 4. 缺陷 3：GCC 9.1 在 C++98 模式下对 `nullptr` 标识符报 `-Wc++11-compat`（跨编译器告警）

### 4.1 现象与最小复现

```cpp
// el6: g++-9 -std=c++98 -Wall -c x.cpp
const int nullptr = 0;   // warning: identifier ‘nullptr’ is a keyword in C++11 [-Wc++11-compat]
```

`unique_ptr.hpp` 的 C++98 分支定义了 `cxx14::nullptr` 常量对象（替代 C++11 关键字，
让 GCC 原文相关行可逐字保留），声明行即触发该告警；`-Wall`（库 INTERFACE 编译
选项包含）就会命中，破坏 el6 g++-9 的 0 警告门禁。

### 4.2 根因与实测

- 该诊断在 `#pragma GCC diagnostic` 处理之前由前端发出：`CXX14_DIAG_PUSH /
  IGNORE_CXX11COMPAT / POP` 对它**无效**（`-Wno-c++11-compat`、`-Wc++0x-compat`
  两种拼法、`__extension__` 均实测无效；GCC 9.1 已知行为）。
- `#pragma GCC system_header`（GCC 文档对“实现头”的推荐做法）有效：GCC 对
  system header 内产生的告警不报告。
- 因此把这一处声明**隔离到独立 detail 实现头**并标记 system header，避免把整个
  `unique_ptr.hpp` 变成 system header（那样会隐藏该头其余真实告警）。

### 4.3 修复

1. 新增 `src/include/cxx14/detail/nullptr_obj.hpp`（include guard +
   文件头注释 + `#pragma GCC system_header`），内容仅：
   `namespace cxx14 { struct _Nullptr_obj { template<typename _Tp> operator _Tp*() const { return 0; } }; const _Nullptr_obj nullptr = _Nullptr_obj(); }`
   （C++98 分支；C++11+ 头内为空）。
2. `unique_ptr.hpp`：删除原有的 `_Nullptr_obj` 定义与
   `CXX14_DIAG_PUSH/IGNORE_CXX11COMPAT/POP` 三行；在
   `#include <cxx14/type_traits/type_traits.hpp>` 之前包含
   `<cxx14/detail/nullptr_obj.hpp>`；保留 `_Sp_nullptr_t/nullptr_t` typedef 与
   `_Is_null_pointer_const<_Nullptr_obj>` 特化不变。
3. 验证：el6 g++ 4.4.7 与 GCC 9.1.1 上 `unique_ptr` 侧告警从 2/编译单元降为 0；
   `nullptr` 相关既有测试（比较、`reset(nullptr)`、数组空指针构造等）不回归。

### 4.4 回归/门禁

属编译期告警修复，由 `el6_ci.py --cxx /usr/local/bin/g++-9` 的 0 警告统计直接
守卫；el6 g++-9 上本模块 0 警告（剩余 18 条来自跨模块 shared_ptr 侧，见 §7 F2）。

---

## 5. C++14 行为差分（std::unique_ptr 对照）

`src/tests/diff/unique_ptr_cxx14_diff.cpp`（C++14 编译，不参与 C++98 el6_ci）：

```bash
# el6：g++-9 -std=c++14
/usr/local/bin/g++-9 -std=c++14 -O2 -Wall -Wextra -pedantic -Werror \
    -I src/include src/tests/diff/unique_ptr_cxx14_diff.cpp -o /tmp/uptr_diff && /tmp/uptr_diff
```

同一份宏生成的场景分别跑 `std::unique_ptr` 与 `cxx14::unique_ptr`，逐项比较
可观察结果（83 项观测）：构造/析构/删除器调用计数、release/reset(nullptr)、
自移动赋值、同型与派生→基类转换移动、`unique_ptr<const T>`、数组形制（构造/
`operator[]`/delete[] 计数/移动/`int[]→const int[]` 转换）、有状态/函数指针/
引用删除器、swap（成员+ADL）、make_unique 0~3 元与数组值初始化、抛异常时分配
配平、六个比较运算符与 nullptr、hash 一致性。

结果（el6 GCC 9.1.1）：**`identical (0 diffs, 83 observations)`**。
不比较项（C++98 限制见 §8）：删除器 move/copy、完美转发、`noexcept`、安全布尔。

---

## 6. 消毒器 / 分配计数器 / 泄漏验证（el6）

| 工具 | 对象 | 结果 |
|---|---|---|
| valgrind-3.8.1 `--leak-check=full --error-exitcode=99` | `unique_ptr_test` + 3 个新回归 TU，分别用 g++ 4.4.7 与 GCC 9.1.1 构建 | **8/8：0 errors / 0 leaks** |
| 自定义 `operator new/new[]` + `delete/delete[]` 计数 | 缺陷 2 回归 TU、`make_unique` 抛异常路径 | 全部配平 |
| 缺陷 2 修复前对照 | 计数器/valgrind | 能稳定复现泄漏与“源已空”，修复后消失 |
| ASAN/UBSAN | el6 g++-9 缺运行库（`libasan`/`libubsan` 不可用） | 用 valgrind 替代（lead 约定） |

---

## 7. GCC 原生测试 SKIP 边界中可表达项（改编回归）

`unique_ptr` 在 GCC 6.4 测试集里共 21 个非 PASS（全部 SKIP），其中 5 个只是
**测试源码用了 C++11 写法**（`std::nullptr_t`、`std::hash`、`= default`、
`static_assert` 形式），语义可在 C++98 表达，已改编为
`src/tests/unique_ptr_bug_gcc_skip_adapted_test.cpp`：

| GCC 6.4 测试 | 改编内容 |
|---|---|
| `comparison/dr1401.cc` | 与 nullptr 的六个比较运算符（空/非空、单对象/数组） |
| `hash/1.cc` | `hash<unique_ptr<T>>` 与 `hash<pointer>` 一致（单对象/数组/空指针） |
| `assign/48635.cc` | 引用形删除器移动赋值走**拷贝赋值**（计数验证，数组形制同样覆盖） |
| `requirements/pointer_type.cc` | `pointer` 成员类型（含 `D::pointer = char*`）编译期检查 |
| `requirements/pointer_type_array.cc` | 数组形制同上 |

其余 SKIP 属真实 C++11/语言边界（右值引用、`= delete`、`constexpr`、`noexcept`、
DejaGnu 负向断言、`std::auto_ptr`），不强行改写。

---

## 8. 已知差异 / 未修复观察项（跨模块或文档化降级）

1. **`sizeof(unique_ptr<T>)` 为 2 个指针，std 为 1 个**：`_M_t` 是
   `cxx14::tuple<pointer, deleter>`（两成员，无 EBO），libstdc++ 的 `std::tuple`
   对空删除器做 EBO。实测 `sizeof(cxx14::unique_ptr<int>)==16`、`std==8`。
   修复点应在 `src/include/cxx14/detail/tuple.hpp`（EBO 压缩对，**非本任务写权限**），
   建议 lead 交 tuple owner 或单独任务。注：`unique_ptr.hpp` 是该 tuple 的唯一使用者。
2. **`make_unique` 无完美转发**（参数按 `const _A&` 进 `variadic::construct`）：
   不能调用 `T(non_const_lvalue_ref)` 构造；右值实参按拷贝。需扩展 variadic 模块。
3. **删除器在移动/转换中按拷贝处理**（C++98 无删除器移动语义；GCC 原文
   `std::forward<deleter_type>`）。C++14 差分已刻意排除该项。
4. **无 `noexcept`**：`(pointer, const D&)` 构造删除器拷贝抛出时本库传播异常且
   不删除指针（所有权归调用方，见 §3.4）；GCC 在 C++11 下是 `noexcept → terminate`。
5. **安全布尔**允许 `bool b = u;`（GCC 的 `explicit operator bool` 不允许）。
6. **数组模板裸指针构造对整型空指针常量的扩展**：`unique_ptr<T[]>(0, del)` 被接受
   （GCC 6.4 `std::unique_ptr` 只认 `nullptr_t`/指针；`0u` 等 std 与本校都拒绝）。
   该扩展为修 GCC 测试 `unique_ptr/cons/ptr_deleter` 的 FAIL-LIB 所需（历史决策）。
7. **类花式指针与 nullptr 的关系比较**（`u < nullptr` 等）不支持，见 §2 说明。
8. **跨模块 F2（shared_ptr 侧，未修，属 shared-dev/lead 决策）：
   el6 g++-9 `-std=c++98 -Wall` 下 `src/include/cxx14/detail/ext_shim_end.hpp:25`
   对 `pop_macro` 处的匿名变参宏报 `-Wvariadic-macros`（与 §4 同一 GCC 9.1
   pragma 失效根因；该文件由 shared_ptr 侧拥有，本任务不越界修改）。
   影响：包含 shared_ptr 的 TU 每单元 2 条告警，使 g++-9 的 el6_ci 0 警告门禁
   统计为 18 条（17/17 测试与其它门禁仍全过）。
   **已实测验证修复方案**：在实验副本给该文件加 `#pragma GCC system_header` 后，
   `el6_ci --cxx /usr/local/bin/g++-9` 立即变为 **PASS（17/17，0 警告，门禁全过）
   —— 与 lead 对 `unique_ptr` 侧 prototype 的结论一致，建议交 shared-dev 按同法修。
9. **clang**：el6 无 clang++；按最新流程未再执行 clang 编译验证（本轮改动均为
   GCC/标准 C++98 语法，无 clang 专属路径）。

---

## 9. 验证数据（历史：当时全部在 el6 执行；现为三端验证）

### 9.1 `el6_ci.py`（lead 提供，ctest 等价门禁；无 CMake）

```
el6: python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2 --skip-gcc-tests
  → 汇总：自测 17/17，警告 0，门禁 全部通过，耗时 3.9s；结论：PASS
  → 门禁：negative_tests 48/48 PASS、layout_guard PASS、port_audit PASS

el6: python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2 --skip-gcc-tests
  → 自测 17/17，门禁 全部通过（negative 48/48、layout、port_audit 全 PASS）
  → 告警 18 条，全部来自 shared_ptr 侧 detail/ext_shim_end.hpp（§8 F2，跨模块）；
    本模块（unique_ptr）侧告警 0（含缺陷 3 修复后实测）。
```

### 9.2 GCC 原生测试集（适配副本在 el6 重放）

```
g++ 4.4.7：总计 68 项：{'PASS': 68}
GCC 9.1.1：总计 68 项：{'PASS': 68}
（unique_ptr 18 / shared_ptr 43 / weak_ptr 3 / owner_less 1 / enable_shared_from_this 3）
```

### 9.3 负向 / 审计 / 布局

```
negative_tests：g++ 4.4.7 → 总计 48 项：PASS 48；GCC 9.1.1 → 48/48 PASS
port_audit：unique_ptr.h 365 实质行 / 218 逐字行 / 59.7% / 可保留 11（≤20）/ 结构 OK
           其余 3 文件不变；整项目审计通过
layout_guard：布局合规（detail 实现头 7 个，含新增 detail/nullptr_obj.hpp）
```

### 9.4 C++14 差分 / valgrind

```
g++-9 -std=c++14 差分：identical (0 diffs, 83 observations)
valgrind-3.8.1（4 个 unique_ptr TU × {g++4.4.7, GCC 9.1.1}）：8/8 = 0 errors 0 leaks
```

### 9.5 与基线 `main 8b84f20` 对照

| 指标 | 基线 | 本分支 |
|---|---|---|
| el6 g++4.4.7 el6_ci | PASS（17/17，0 警告） | **PASS（17/17，0 警告，门禁全过） |
| el6 GCC 9.1.1 | C++98 `nullptr` 声明告警 2/单元 | 本模块 **0 告警**；剩余 18 条为跨模块 F2 |
| 自测 TU 数 | 14 | 17（+3 回归） |
| GCC 原生 | 68/68 | 68/68（两编译器） |
| 负向 | 48/48 | 48/48（两编译器） |
| port_audit | 60.5% / 8 / OK | 59.7% / 11 / OK（缺陷 1 修复成本 3 行，仍达标） |
| 布局守卫 | PASS | PASS |

---

## 10. 变更文件

| 文件 | 说明 |
|---|---|
| `src/include/cxx14/smart_ptr/unique_ptr.hpp` | 缺陷 1（3 行空值判定）、缺陷 2（4 处移动构造两阶段安全搬运）、缺陷 3（nullptr 对象移出到 detail 头） |
| `src/include/cxx14/detail/nullptr_obj.hpp` | **新增**：C++98 `nullptr` 替身对象，独立 system header 隔离 g++9 告警（46 行） |
| `src/tests/unique_ptr_bug_exception_safety_test.cpp` | 新增：缺陷 2 回归（416 行） |
| `src/tests/unique_ptr_bug_fancy_pointer_test.cpp` | 新增：缺陷 1 回归（274 行） |
| `src/tests/unique_ptr_bug_gcc_skip_adapted_test.cpp` | 新增：GCC SKIP 边界改编回归（266 行） |
| `src/tests/diff/unique_ptr_cxx14_diff.cpp` | 新增：C++14 std 差分（371 行，手动运行，不参与 C++98 门禁） |
| `src/tools/el6_ci.py` | lead 提供的 el6 统一验证脚本（ctest 等价），复制入库便于复跑 |
| `docs/unique_ptr_缺陷排查.md` | 本文档 |

未改动：CMake、其它模块、README、负向用例、GCC 测试源码。
跨模块问题（EBO、完美转发、F2 ext_shim_end 告警）已记录，附实测修复方案，建议 lead 分配。
