# atomic 签名级接口探针报告（task-64）

## 1. 交付物
- `tests/unit/atomic/api_conformance_test.cpp`（新增，GLOB 自动注册，无 CMakeLists 改动）
  - 30 个 TEST / 30 个 `// CONFORMANCE-ROW: atomic:<行号>` 标记（§1 全部 A 类行 A1–A11、A13–A31；
    A12 泛型主模板 C 类由既有负向用例锁定，不需要探针）
  - 每标记块至少一个 `CXX14_CONFORMANCE_*` 宏；文件无任何条件编译；只测公开面（不测内建/后端细节）
  - 覆盖：atomic<bool> 全成员；12 个整型特化逐个 `sizeof` 实例化；store/load/exchange；
    CAS weak/strong；fetch_add/sub/and/or/xor；++/--/+=/-=/&=/\|=/\^=；operator=(T)/operator T()；
    is_lock_free + 10 个 ATOMIC_*_LOCK_FREE 宏；value_type/difference_type；atomic<T*> 全成员与指针算术
    （完整类型要求）；atomic_flag + 自由 flag 函数；自由 atomic_is_lock_free/store/load/exchange/
    compare_exchange_weak/strong；CXX14_ATOMIC_BASE<T>* 自由 fetch_*；CXX14_ATOMIC_SEQ_CST_ONLY；
    兼容设施 spinlock / CXX14_ATOMIC_LOCK_GUARD / atomic_contract::* / detail::refcount_ops /
    detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED
  - A25「bool 无 fetch/算术成员」用 C++98 SFINAE 成员检测**签名级反证**（不是注释声明）
  - A30b：`refcount_ops::add_ref_lock` 的 CAS 失败重试臂用 pthread 双线程竞争覆盖
    （模块内单线程不可确定构造；本仓库 atomic 并发测试既有 pthread 做法）

## 2. 门禁
```text
$ python3 tools/conformance_guard.py --repo . --module atomic --gate
公开接口签名级探针门禁：1 个模块 / 44 条接口契约行
  atomic         契约行= 44  探针标记= 30  探针文件=1
PASS：每个 A/B 接口契约行都有签名级编译期探针；每个 C/D 行都有负向用例
```
（C/D 行原证据列只写 `neg_*.cpp` 文件名，缺 `.cpp` 后缀导致门禁不解析；本次改为
`tests/negative/atomic/*.cpp` 全路径 + 补齐 chrono #55 负向文件，未放宽门禁规则。）

## 3. 覆盖率（当前 atomic.hpp 行号）
```text
ctest -L cxx14_module_atomic        → 17/17 PASS
ctest -L cxx14_module_smart_ptr     → 23/23 PASS（跨模块实例化 refcount_ops，仅用于覆盖采集）
coverage_report --module atomic --gate（按 _review/atomic-coverage-gaps.md 迁移例外后）
→ line 418/418 = 100%、branch 127/127 = 100%
```
- 未迁移旧例外时：line 428/444、branch 126/127；未覆盖项 = 27 条 gcov 伪影
  （16 条签名行 + 11 条内联克隆分支臂）+ 1 条 CAS 重试臂（已由 A30b 覆盖）。
- 27 条伪影的**当前源码行号**逐条登记在 `_review/atomic-coverage-gaps.md`
  （供 lead 迁移 `docs/test-contract/atomic.coverage-exceptions`；本任务未改例外文件）。
  旧行号 → 当前行号：整体分段漂移（-2 / -1 / +3），原因是基线 `577216a` 后头文件增长约 26 行。

## 4. 先红后绿（签名破坏 → 编译失败 → 还原）
- 注入：`include/cxx14/atomic/atomic.hpp` 整型基类 `fetch_add` → `fetch_add_x`。
- 红：探针 TU 编译失败（A5 成员签名、A21 自由 fetch_*、A22 指针自由 fetch 均锁定），
  见 `_review/redgreen-atomic-signature.log`。
- 绿：还原头部后编译通过（`redgreen-atomic-signature.green.log`），探针 30/30 PASS。

## 5. 新发现缺陷
**0 条库缺陷**（公开接口签名与契约一致；本任务未改动 `include/cxx14/atomic/**`）。
基础设施发现 2 条（已在本次交付内处理，非库缺陷）：
1. 契约 C/D 行证据列缺 `.cpp` 路径 → conformance_guard 无法解析（已修文档证据列）；
2. `atomic.coverage-exceptions` 行号相对当前头文件漂移（27 条锚点），已出
   `_review/atomic-coverage-gaps.md` 当前行号清单，待 lead 统一迁移。
