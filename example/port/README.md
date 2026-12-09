# 真实项目移植验证（example/port）

> 目标：用两个**真实、成熟、较大规模**的开源库作为消费方，验证 `cxx14_on_cxx98`
> 的公开接口能在“**消费方继续用 C++14 编译**”的前提下替换宿主标准库设施正常工作。
> 本目录（`example/port/`）只放**移植产物**：patch、构建脚本、验证报告、日志摘要；
> 第三方源码本体不入库（见 `.gitignore`），基线由 tag/commit 固定。

## 1. 基线与 Pin

| 项目 | 版本 | commit | 语言基线 | 说明 |
|---|---|---|---|---|
| [cpp-sort](https://github.com/Morwenn/cpp-sort) | **1.17.3** | `54a0587bb87d5345a94b207479ee8e5e026d9966` | **C++14** | v2.x 起要求 C++17；1.17.x 是最后 C++14 线 |
| [moodycamel::ConcurrentQueue](https://github.com/cameron314/concurrentqueue) | **v1.0.5** | `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` | **C++11** | 单头 MPMC 无锁队列，工业界广泛使用 |
| [range-v3](https://github.com/ericniebler/range-v3) | **0.12.0** | `a81477931` | **C++14** | ranges 提案参考实现（C++20 `<ranges>` 前身），header-only |

- **基线副本（只读参考）**：主工作树 `example/cpp-sort/`、`example/concurrentqueue/`
  （已 checkout 到上表 tag/commit，gitignore 不入库）。
- **移植副本（被修改对象）**：本 worktree `_wt/example-port/example/cpp-sort/`、
  `_wt/example-port/example/concurrentqueue/`（从基线拷贝，gitignore 不入库）。
- **本库（cxx14）路径**：`<repo 根>/include`（主工作树，pin 到提交 `c7982dc` 起）。

## 2. 替换原则（重要）

**统一口径（用户确认，所有 example 移植项目一致）**：
- 只替换「**功能模块**」（type_traits、tuple/pair、functional、memory/smart_ptr、
  algorithm、container、chrono、atomic 等本库提供的设施）为本库 `cxx14::`；
- **移动语义（`std::move`/`std::forward`）与可变参数模板保持宿主 std**，不替换为
  本库的 tag 移动/宏可变参数模拟；
- 容器/`std::string`/`iostream`/迭代器 tag/`initializer_list` 等按各项目报告登记的
  边界保留宿主（类型身份/语言特性限制）。

消费方**继续用 `-std=c++14` 编译**；我们只替换“本库覆盖的 std 设施”，
**宿主 std 保留**用于本库未提供的设施。具体：

**替换（→ `cxx14::`）**
- 迭代器/算法：`iterator_traits`、`begin/end/next/prev/distance/advance`、
  `reverse_iterator/move_iterator`、`make_move_iterator`（`iterator`/`algorithm` 模块）；
- 工具：`move/forward/swap/declval`、`pair`、`get/tuple_size/tuple_element`
  （`move`/`utility`/`tuple` 模块）；
- 类型萃取：`is_base_of/true_type/false_type/enable_if/conditional/is_same/decay/
  alignment_of/make_signed/is_integral/...`（`type_traits` 模块）；
- 函数对象：`less/greater/equal_to/...`（含透明 `less<>`，`functional` 模块）；
- 内存/智能指针：`allocator/allocator_traits/unique_ptr/shared_ptr`（`memory`/`smart_ptr`）；
- 并发/原子/时间：`atomic`、`memory_order_*`、`atomic_thread_fence`、`thread`、
  `mutex`、`condition_variable`、`chrono`（`atomic`/`concurrency`/`chrono`）；
- 容器：**默认保留宿主** `std::vector/array/list/forward_list/string`（作为被测数据），
  仅在“容器语义本身就是验证目标”时按需替换（作为第二阶段，单独记录）。

**保留宿主（本库未提供，不作为移植失败）**
- `std::string/string_view/iostream/sstream/regex/filesystem/random/locale/complex/
  numeric_limits/cstdint(uint32_t 等)` 等；
- 语言设施（`auto/lambda/constexpr/变参模板`）由编译器提供，不受影响。

**明确边界（记录为 B 类差异，不算移植 bug）**
- C++11 语义：`initializer_list` 构造、`noexcept`/`constexpr` 接口契约、精确 allocator 传播；
- 项目公开 API/ABI 中若出现被替换类型（编译库场景），本验证不做 ABI 替换。

## 3. 构建与测试（基线命令，port-infra 会固化为脚本）

- **cpp-sort**（C++14，tests 需要 Catch2 3.10，CMake 自动下载）：
  ```bash
  cmake -S . -B build -DCMAKE_CXX_STANDARD=14 -DCPPSORT_BUILD_TESTING=ON
  cmake --build build -j8
  ctest --test-dir build -j8 --output-on-failure
  ```
- **ConcurrentQueue**（C++11，tests 用自带 minitest + makefile）：
  ```bash
  make -C tests/unittests run CXX="g++ -std=c++11"
  ```
  或直接用 `build/` 下统一 makefile；编译期注入本库 include：`-I<repo>/include`。

## 4. 产物与验收

- `patches/<project>/`：相对**基线**的 unified diff（`diff -ruN`），可重复应用；
- `reports/<project>.md`：替换清单（文件/设施/行数）、编译告警、测试通过率、
  失败归因（我们的 bug / 缺 API / 语言语义边界）、复现命令；
- `reports/triage-v8.3.1.md`：三份移植全部发现的**筛选结论**（吸收/不吸收 +
  理由 + 适配建议 + 复跑状态）；
- `scripts/`：`apply-port.sh`（基线→移植）、`build-<project>.sh`、`matrix.sh`；
- 验收判据（逐级）：
  1. 移植副本在 gcc15/clang22 `-std=c++14` 下**编译通过**（cpp-sort 另含 C++14 测试 TU）；
  2. 项目自身测试**可运行**；失败项逐条归因，不允许“静默跳过”；
  3. 6 平台 × 8 编译器矩阵（复用 `_matrix/run_matrix.sh` 风格）0 warning、0 未归因失败；
  4. 报告给出“本库接口/语义问题”清单（期望接近 0，问题才是本次验证的真正收获）。

## 5. 任务与 owner

- `port/cpp-sort`：替换 + 测试 + patch/report（owner: rev-consumer）
- `port/concurrentqueue`：替换 + 测试 + patch/report（owner: fix-code）
- `port/infra`：C++14 模式自证、构建脚本、patch 可重复应用、矩阵 runner（owner: rev-build）
- `port/range-v3`：range-v3 0.12.0 功能模块移植 + 测试 + patch/report（owner: port-range-v3；**独立分支 `example/range-v3` / worktree `_wt/example-range-v3`**）
- `port/review`：独立复核（owner: rev-engineering，待 1–3 完成后）
