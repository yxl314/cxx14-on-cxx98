# 1.1.12 验证报告索引（std ↔ cxx14 对照）

> 状态：**本机通过；三机严格验证完成（2026-12-25，8/8 配置、3760 项次）** — 1.1.12 建立 `tests/conformance/`，覆盖 20 个模块的 50 个 case。
> 分支：`ver1112/integration`（自 1.1.11 发布后 `main` `19614b8d` 分出）；源码 `f3d11942`；版本 `1.1.12` / `10112`。
> 基线：1.1.11 已发布（tag `1.1.11`，发布源码 `5b1327ae`；20/20 模块、负向 473、三机 3754 项次）。
> 测试目录：`tests/conformance/`（`conformance_shim.hpp`、`runner/run_conformance.py`、`cases/<module>/*.cpp`、`MIGRATION.md`）。
> 计划书：`docs/1.1.12计划书.md`；三机报告：`docs/验证/1.1.12-three-machine.md`。

## 结论摘要

| 项 | 值 |
|---|---|
| conformance case | **50**（20 模块；both 48、target-only 2、reject 3） |
| 本机 g++/clang++ | **50/50 PASS**（各自） |
| CTest | `cxx14_conformance` 1/1 PASS（50 case，约 39 s） |
| P0 | **0**（本矩阵范围内） |
| 已知边界 | 1.1.11 R 类释放条目（透明算术/位运算、`thread::id` 流输出/限定比较、`set_value_at_thread_exit` 族）未实现，不纳入矩阵；留 1.1.13+ |
| 三机 | **8/8 配置、3760 项次全过**（centos6 2×350，现代 6×510；centos6 无 C++14 oracle，conformance 按设计 SKIP） |

## 20 模块矩阵

| 模块 | case 数 | both | target-only | reject | P0 | 报告 |
|---|---|---|---|---|---|---|
| algorithm | 3 | 3 | 0 | 0 | 0 | [algorithm](algorithm.md) |
| atomic | 2 | 2 | 0 | 0 | 0 | [atomic](atomic.md) |
| bitset | 2 | 2 | 0 | 0 | 0 | [bitset](bitset.md) |
| chrono | 3 | 3 | 0 | 0 | 0 | [chrono](chrono.md) |
| concurrency | 3 | 3 | 0 | 0 | 0 | [concurrency](concurrency.md) |
| container | 4 | 4 | 0 | 1 | 0 | [container](container.md) |
| cstddef | 3 | 3 | 0 | 0 | 0 | [cstddef](cstddef.md) |
| cstdint | 3 | 3 | 0 | 0 | 0 | [cstdint](cstdint.md) |
| error | 2 | 2 | 0 | 0 | 0 | [error](error.md) |
| functional | 2 | 2 | 0 | 0 | 0 | [functional](functional.md) |
| iterator | 3 | 3 | 0 | 0 | 0 | [iterator](iterator.md) |
| memory | 2 | 2 | 0 | 0 | 0 | [memory](memory.md) |
| move | 1 | 1 | 0 | 0 | 0 | [move](move.md) |
| smart_ptr | 3 | 3 | 0 | 1 | 0 | [smart_ptr](smart_ptr.md) |
| tuple | 3 | 3 | 0 | 0 | 0 | [tuple](tuple.md) |
| type_traits | 3 | 3 | 0 | 0 | 0 | [type_traits](type_traits.md) |
| typeindex | 2 | 2 | 0 | 0 | 0 | [typeindex](typeindex.md) |
| umbrella-version | 1 | 0 | 1 | 0 | 0 | [umbrella-version](umbrella-version.md) |
| utility | 4 | 4 | 0 | 1 | 0 | [utility](utility.md) |
| variadic | 1 | 0 | 1 | 0 | 0 | [variadic](variadic.md) |

## 口径

- 同一 case 源文件由 `conformance_shim.hpp` 分别以 `CONFORMANCE_STD=1`（C++14 std）与 `CONFORMANCE_STD=0`（C++98 + cxx14）编译；case 内禁止 `#if` 两套实现。
- `mode=run` 比较 rc/stdout；`mode=compile` 比较 accept/reject；reject 诊断类别只记录、不作硬失败（GCC/Clang/MSVC 措辞不同）。
- 现代机（本机/win11/macos）全量；centos6 无 C++14 oracle，不注册 conformance（记录 SKIP，不伪造 PASS）。
- 本轮不改库源码（除 `include/cxx14/version.hpp` bump）；既有 `tests/cxx14/**` 详细对拍保留，不删除。
