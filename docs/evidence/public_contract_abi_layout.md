# P102 公开契约 ABI/布局与多标准编译验证

> 证据用途：验证 P102 的 owner 聚合头公开契约（container / atomic / functional）
> 只引入 using-declaration 绑定，未改变 ABI/布局/公开语义；并覆盖
> C++98/11/14/17 × g++/clang++ 的编译、链接、运行。
>
> 不修改库/测试；不是白名单/豁免入口。任何布局差异、编译/运行失败都会让本证据
> 脚本返回非 0。

## 1. 结论

| 项目 | 结果 |
|---|---|
| 契约使用 TU（container / atomic / functional + 公开智能指针/容器） | **8/8** 编译+链接+运行 PASS |
| 多标准 × 双编译器 | **8/8**（g++/clang++ × C++98/11/14/17） |
| 关键类型 sizeof/alignof 与 P102 前对照 | **18/18 未变**（8/8 构建逐项等于 `eeacab3^`） |
| 整体 | **PASS** |

- 当前 main：`7f04bd1`
- P102 前基线：`eeacab3^` = `404eea9`（P102 提交 `eeacab3` 的父提交）
- g++：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`
- clang++：`Ubuntu clang version 22.1.2 (1ubuntu1)`
- 证据脚本输出：`SUMMARY contract_builds=8/8 layout_equal_to_pre_p102=8/8 failures=0`、
  `PUBLIC-CONTRACT-ABI: PASS`。

## 2. 方法

1. 用 `git archive eeacab3^ src/include` 导出 P102 前头树到工作树内临时目录；
   当前头树直接使用 `src/include`。临时文件只落在工作树内，子进程
   `TMPDIR` 也重定向到工作树内临时目录。
2. `contract_use.cpp` 只 include `<cxx14/cxx14.hpp>`，直接调用三组 owner 契约：
   - container：`cxx14::container::{allocator,new_allocator,__alloc_rebind,
     __alloc_traits,__alloc_rebind_traits,less,__hash_base,_Hash_impl}`；
   - atomic：`cxx14::atomic_contract::{atomic_ref_add,atomic_ref_exchange_add,
     atomic_ref_fence_acq_rel,atomic_ref_load_relaxed,
     atomic_ref_compare_exchange,CXX14_ATOMIC_FUTEX_UNSIGNED}`；
   - functional：`cxx14::functional_contract::{result_of,_Weak_has}`；
   - 同时运行 `shared_ptr/weak_ptr/unique_ptr/unordered_map/list/forward_list`。
3. `layout_probe.cpp` 打印关键类型的 `sizeof/alignof`，分别对 P102 前头树和当前
   头树编译运行，逐行比较；当前树在 4 个标准 × 2 个编译器下各测一次，全部要求
   等于 P102 前 c++98 已知值。
4. 编译命令模板：
   ```bash
   g++ -std=<c++98|c++11|c++14|c++17> -O2 -Wall -Wextra \
       -I<src/include> docs/evidence/fixtures/public_contract_abi/contract_use.cpp \
       -o <worktree-internal-bin> -pthread
   ```
   链接由同一条命令完成；运行二进制并检查 `CONTRACT_ABI_OK` 与退出码。

## 3. 契约使用小 TU 结果

| 编译器 | 标准 | 编译+链接 rc | 运行 rc | 结果 | 输出摘要 |
|---|---|---:|---:|---|---|
| g++ | C++98 | 0 | 0 | PASS | `CONTRACT_ABI_OK shared=16 weak=16 unique=8 umap=56 list=16 flist=8` |
| g++ | C++11 | 0 | 0 | PASS | 同上 |
| g++ | C++14 | 0 | 0 | PASS | 同上 |
| g++ | C++17 | 0 | 0 | PASS | 同上 |
| clang++ | C++98 | 0 | 0 | PASS | 同上 |
| clang++ | C++11 | 0 | 0 | PASS | 同上 |
| clang++ | C++14 | 0 | 0 | PASS | 同上 |
| clang++ | C++17 | 0 | 0 | PASS | 同上 |

契约运行时检查失败会打印 `CONTRACT_ABI_FAIL failures=N` 并返回 1；本次无失败。

## 4. ABI/布局对照

同一份 `layout_probe.cpp` 对 `eeacab3^` 与当前头树编译运行，逐行 diff 为空。
下表的 `P102 前` 与 `当前` 在 g++/clang++ 的 C++98 输出完全一致；当前树在
C++11/14/17 也全部保持相同值。

| 类型 | sizeof | alignof | 与 P102 前 |
|---|---:|---:|---|
| `shared_ptr<int>` | 16 | 8 | 未变 |
| `weak_ptr<int>` | 16 | 8 | 未变 |
| `unique_ptr<int>` | 8 | 8 | 未变 |
| `unique_ptr<int[]>` | 8 | 8 | 未变 |
| `unordered_map<int,int>` | 56 | 8 | 未变 |
| `list<int>` | 16 | 8 | 未变 |
| `forward_list<int>` | 8 | 8 | 未变 |
| `vector<int>` | 24 | 8 | 未变 |
| `detail::aligned_buffer<int>` | 4 | 4 | 未变 |
| `detail::aligned_buffer<double>` | 8 | 8 | 未变 |
| `detail::aligned_buffer<OverAligned>`（64 字节对齐） | 64 | 64 | 未变 |
| `move_detail::aligned_buffer<int>` | 4 | 4 | 未变 |
| `move_detail::aligned_buffer<double>` | 8 | 8 | 未变 |
| `atomic<int>` | 4 | 4 | 未变 |
| `atomic_flag` | 1 | 1 | 未变 |
| `tuple<int,long>` | 16 | 8 | 未变 |
| `function<void()>` | 32 | 8 | 未变 |
| `chrono::duration<long,ratio<1>>` | 8 | 8 | 未变 |

`aligned_buffer<OverAligned>` 同时覆盖“元素对齐 64 时缓冲区仍按 64 对齐”的
over-aligned 路径。

## 5. 多标准编译告警说明

P102 契约本身没有新增告警。`-Wall -Wextra` 下仅 3 个构建出现既有宿主/头告警
（均 rc=0，不影响编译/链接/运行）：

| 构建 | 告警 |
|---|---|
| g++ C++17 | `condition_variable.hpp:426` 使用 `std::uncaught_exception()`，宿主 C++17 标记 deprecated（既有实现） |
| clang++ C++11 | `atomic.hpp:1318` 的 `constexpr` 函数内类型定义触发 `-Wc++14-extensions`（既有实现） |
| clang++ C++17 | 同 `std::uncaught_exception()` deprecated 告警 |

C++98/C++14 构建均 0 告警。若后续统一清零告警，应作为独立实现任务处理，不能以
本证据为由放宽。

## 6. 复现

```bash
python3 docs/evidence/public_contract_abi_layout.py --repo . \
    --json docs/evidence/public_contract_abi_layout.json \
    --log docs/evidence/public_contract_abi_layout.log
# 期望 rc=0，末尾 SUMMARY contract_builds=8/8 layout_equal_to_pre_p102=8/8 failures=0
```

脚本只读库/测试；临时构建目录位于当前 worktree 内，结束自动删除；不读取
allowlist/baseline/waiver 文件。

## 7. 证据文件

| 文件 | 内容 |
|---|---|
| [`public_contract_abi_layout.py`](public_contract_abi_layout.py) | 可复现脚本（P102 前头树提取、8 个契约构建、8 个布局构建、逐项比较） |
| [`public_contract_abi_layout.log`](public_contract_abi_layout.log) | 全部命令、rc、stdout、布局逐行输出、告警、最终 PASS |
| [`public_contract_abi_layout.json`](public_contract_abi_layout.json) | 逐构建结构化结果与布局 baseline/current 数据 |
| [`fixtures/public_contract_abi/contract_use.cpp`](fixtures/public_contract_abi/contract_use.cpp) | 契约使用小 TU（编译/链接/运行） |
| [`fixtures/public_contract_abi/layout_probe.cpp`](fixtures/public_contract_abi/layout_probe.cpp) | sizeof/alignof 探针 |
