# 第三轮 A 类修复：vector move-only reserve / shrink_to_fit 硬编译失败（A-CONTAINER-W2-001）

| 项 | 内容 |
|---|---|
| 任务 | task-186（第三轮 A 组，A 类 P2 编译期缺陷） |
| 工作树 / 分支 | `/home/wpx/桌面/tmp/cxx14/wt-r3-fix-container` / `r3/fix-container` |
| 基线 | v6 `79e493f`（tag `acceptance-20261204-6`，clean） |
| 改动 | `src/include/cxx14/container/vector.hpp`（+23/−5）；新增 `src/tests/unit/container/vector_moveonly_reserve_test.cpp`（159 行 / 3 用例） |
| 判定 | **A 类缺陷已修**：修前 repro 硬编译失败 → 修后 g++15 / clang22 **编译+运行 PASS**；容器 38/38 TU PASS；0 告警；ASan 3/3 PASS |

## 1. 缺陷与复现（红）

```cpp
#include <cxx14/cxx14.hpp>
int main() {
  cxx14::vector<cxx14::unique_ptr<int> > v;
  { cxx14::unique_ptr<int> p(new int(1)); v.push_back(cxx14::move(p)); }
  v.reserve(100);        // C++98 口径下硬编译失败
  // v.shrink_to_fit();  // 同因（内部 reserve 实例化）
}
```

`g++ -std=c++98 -Wall -Wextra -pedantic -I src/include`（修前，`/tmp/r3probe/red.log`，43 行）：
```
... required from 'cxx14::vector<_Tp,_Alloc>::_M_allocate_and_copy(...)' ...
... required from 'cxx14::vector<_Tp,_Alloc>::reserve(size_type)' ...
src/include/cxx14/container/vector.hpp:3304 ... _M_allocate_and_copy(__n, start, finish)
src/include/cxx14/container/vector.hpp:1917 ... __uninitialized_copy_a(__first, __last, __result, ...)
src/include/cxx14/detail/container/memory.hpp:253 ... allocator_traits<_Alloc>::construct(__alloc, ..., *__first)
src/include/cxx14/detail/container/allocator.hpp:769 ... new_allocator<unique_ptr<int>>::construct(pointer, const _Tp&)
→ error: unique_ptr 拷贝构造被选中（move-only 类型不可拷贝）
```
**根因**：`reserve` 扩容用 `_M_allocate_and_copy`（`__uninitialized_copy_a` 拷贝搬移），对 move-only 元素必然硬编译失败；C++14 [vector.capacity]/reserve 要求元素 **MoveInsertable**（std::vector 合法）。`shrink_to_fit` 内部经 `__vector_shrink_to_fit` 调 `reserve`，同一实例化错误（单独 shrink-only repro 亦确认红，`/tmp/r3probe/red_shrink.log`）。

## 2. 修复（根因处，单点）

`vector.hpp::reserve` 扩容路径改为 **move-aware**（复用库内既有设施，与 `_M_realloc_insert` 同语义）：

```cpp
// 修后（vector.hpp reserve 扩容分支）
pointer __tmp = _M_allocate(__n);
pointer __tmp_finish;
try {
  __tmp_finish = detail::container::__uninitialized_move_if_noexcept_a
      (this->_M_impl._M_start, this->_M_impl._M_finish, __tmp,
       _M_get_Tp_allocator());
} catch(...) {
  // helper 已销毁其成功构造的新元素；只需释放新存储；旧存储/旧元素保持原样
  _M_deallocate(__tmp, __n);
  throw;
}
detail::container::__vector_destroy(old_start, old_finish, alloc);
_M_deallocate(old_start, old_capacity);
_start = __tmp; _finish = __tmp_finish; _end_of_storage = __tmp + __n;
```

- 分派语义：`__uninitialized_move_if_noexcept_a` 逐元素 `cxx14::move_if_noexcept`——有 tag 移动构造（默认 `nothrow_move`）→ 真移动；否则 `const T&` 拷贝回退 → **copy-only 类型语义不变**；移动构造可能抛且可拷贝的类型仍走拷贝（强异常保证）。
- 异常安全：helper 的 catch 会销毁已构造的新元素后 rethrow；`reserve` 的 catch 只释放新存储，**旧 vector 保持原样**（强保证）。原 `_M_allocate_and_copy` 的 catch 逻辑等价保留。
- `shrink_to_fit`：内部 reserve 实例化随根因修复自动转绿（`__vector_shrink_to_fit` 的临时 vector `reserve(size)` 不再触发拷贝实例化；逐元素 `push_back(move_if_noexcept)` 走 tag 移动）。
- 未改动其它模块；`_M_allocate_and_copy` 的其它调用点（insert range、range 构造，均为拷贝语义合法路径）保持不变。

diff：`1 file changed, 23 insertions(+), 5 deletions(-)`（vector.hpp）。

## 3. 绿（修后证据）

| 检查 | 结果 |
|---|---|
| g++ 15.2 `-std=c++98 -Wall -Wextra -pedantic` repro 编译 | **rc=0，0 告警**（修前 rc=1，43 行错误） |
| g++ 15.2 repro 运行 | **rc=0**（reserve(100) 后 size/值正确；shrink_to_fit 后 size=1、值=1） |
| clang++ 22.1 同口径编译+运行 | **rc=0 / rc=0**，0 告警 |
| 双标准对照（std `std::vector<unique_ptr<int>>`，`-std=c++14`） | **rc=0**（std 合法基线） |
| 新增回归 `vector_moveonly_reserve_test`（gtest，3 用例） | **3/3 PASS**；ASan 版 **3/3 PASS**（`ASAN_OPTIONS=verify_asan_link_order=0`，无 leak/越界） |
| 容器模块 TU（`ctest -R unit_container`，38 个 TU，含 vector/deque/sequence/list/assoc/unordered/adapter/oracle） | **38/38 PASS**，0 失败 |
| 0 告警（容器全量构建 + 新 TU，g++/clang） | **0 warning** |

## 4. 新增回归测试（`src/tests/unit/container/vector_moveonly_reserve_test.cpp`）

1. `UniquePtrReserveAndShrink`：`vector<unique_ptr<int>>` push×3 → `reserve(100)`（size/值/容量正确）→ `shrink_to_fit()`（size=3、capacity=size、值正确）；`reserve(0)` 收缩不搬移不失效。
2. `ReserveMovesInsteadOfCopies`：可 tag 移动类型计数——reserve 搬移 **copy=0 / move=3**；shrink_to_fit 同样 **copy=0 / move=3**。
3. `CopyOnlyTypeStillCopies`：无 tag 移动入口的 copy-only 类型 reserve 仍 **copy=2**（不回归拷贝语义）。

## 5. 结论

- **A-CONTAINER-W2-001 已修复**：`vector<move-only>::reserve()` / `shrink_to_fit()` 在 C++98 口径下编译+运行合法，语义与 C++14 std 一致；copy-only 类型行为不变；异常安全保持。
- 红→绿可复现：修前 `g++ -std=c++98 ... repro.cpp` rc=1（43 行错误）；修后 rc=0 且运行 PASS。
- 验证范围按任务要求（不跑全量 ctest）：容器 38 TU + 新回归 + ASan；库其它模块未改。
