# task-45 修复 M-utility 报告

- 分支：`hunt/utility-fix` @ 35851e9（基于 main d86bb70；分支内 merge `hunt/move` @bb5edad 的 task-35 修复）
- 依赖：FIND-UTILITY-001 的 swap 修复来自 move 模块 task-35（`has_tag_assign` + 三档 `swap_dispatch`）；本任务只在 utility 侧补 pair tag 入口与交叉回归，**未改 move.hpp**。
- 推送：按 lead 指示不 push（无凭据），由 lead 统一推送/合并。

## 修复内容
1. **FIND-UTILITY-002（P2，exchange 对 pair 不可用）→ FIXED**
   - `include/cxx14/detail/container/pair.hpp` 新增：
     - `explicit pair(const tag<pair>&)`：逐元素 tag 移动构造；元素无 tag 构造时拷贝回退；引用元素绑定同一 referent；const 元素走拷贝回退（避免 GCC 4.4 对 const T 的 has_tag_ctor 探针硬错误）。
     - `pair& operator=(const tag<pair>&)`：逐元素 tag 赋值优先、否则拷贝赋值；条件形参 SFINAE（不可赋值 pair 不参与重载）。
   - 效果：`exchange(pair&, move(pair))` 对“explicit tag 构造 + 仅拷贝赋值”元素、move-only 元素、引用元素 pair 均可用；accept_matrix #043/#044 由 REJECT→OK。
2. **FIND-UTILITY-001（P2，pair swap 对 explicit tag 构造 + 拷贝赋值元素不可用）→ FIXED（move 侧修复 + utility 交叉回归）**
   - `pair_test.cpp:SwapExplicitTagCopyAssign`：成员 swap / 自由 `cxx14::swap` 正向。
3. **契约同步** `docs/test-contract/utility.md`：#13 补 swap 三档分派边界；#25 补 pair tag 入口语义与用例；新增 FIND 修复记录；计数/测试引用校验 PASS。
4. **平台矩阵**：见下（远端结果回填）。

## 回归证据
- 本地：ctest **335/335 PASS**、run_all **14/14 PASS**、utility 10/10 全绿；utility 构建 0 warning（全量 24 warning 均为 allocator/smart_ptr 既有项，与本模块无关）。
- 本地 9 配置 utility 矩阵全 PASS：default/RelWithDebInfo、O3、-m32、clang22 O3、gcc11 O3、gcc5.4 O2、gcc4.4 O2、ASan、UBSan（后两者 0 报告）。
- accept_matrix（60 组接受性差分）：mismatch 2 ⇒ 均为**已登记边界**（#030 标量 swap 不重载 K3 B 类；#048 rel_ops 不提供 D 类）。
- 远端矩阵（快照 = 分支 HEAD 35851e9，含 move 修复）：
  | 平台/编译器 | 配置 | 结果 |
  |---|---|---|
  | ubuntu16 g++5.4 | O2 / 64 | **311/311 PASS**（0 failed） |
  | ubuntu16 g++5.4 | O2 / 32 | **311/311 PASS** |
  | centos6 g++4.4.7 | O2 / 64 | **275/275 PASS**（oracle 测试按设计 SKIP） |
  | centos6 g++4.4.7 | O2 / 32 | **275/275 PASS** |
  | win11 MSVC 19.5 | Release x64 | 330 项中 **utility 10/10 Passed**；9 项失败均为 infra/gate 既有项（module_guard/negative_tests/std_deps_guard/fake_green_guard/doc_block_guard/install_export_guard/workspace_guard_selftest/cross repro 探针），非 utility 用例 |
  | win11 MSVC 19.5 | Release Win32 | 同上：**utility 10/10 Passed**；9 项失败同一 infra/gate 集合 |
  | macos Apple clang | O3 / 64 | 环境不可用：CMake 4.5 下 configure rc=2（cfgerr=2，ssh 读日志无输出；与 atomic 任务同现象，非本修复引入） |
  | ubuntu22 gcc11 | O2 / 64 | 环境不可用：ssh banner timeout（快照传输失败） |
  - 说明：main 尚未包含 task-35 的 hunt/move@bb5edad，本分支以 merge hunt/move 完成交叉验证；lead 合并 main 后可 re-merge 复核（预期无代码差异）。
