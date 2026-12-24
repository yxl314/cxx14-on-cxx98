# 1.1.12 conformance 报告：container

> 状态：本机对拍通过；三机结果见 `docs/验证/1.1.12-three-machine.md`。
> 基线：1.1.11 已发布（tag `1.1.11`，发布源码 `5b1327ae`）；1.1.12 分支 `ver1112/integration`，源码 `f3d11942`，版本 `1.1.12` / `10112`。

## 0. 结论摘要

| 项 | 结论 |
|---|---|
| P0 | **0 项**（本模块 conformance case 无 std/cxx14 可观察差异） |
| case | 4 个（见下表） |
| 本机 | g++/clang++ 全部 PASS；CTest `cxx14_conformance` 通过 |
| 已知边界 | 标量 `swap` 属 utility 的 B 边界 K3，不纳入 both；容器 `swap`/比较器/适配器由模块正测覆盖。 |

## 1. 范围与基线

本模块纳入 `tests/conformance/` 的 C++98 可表达、std↔cxx14 语义应一致的面；同一 case 源文件由
`conformance_shim.hpp` 在 std oracle 与 cxx14 目标间切换，case 内无 `#if` 两套实现。
基线为 1.1.11（20/20 模块负向修订完成、473 条负向）；1.1.12 不改库源码，只新增对照测试与版本号。

## 2. case 清单

| case | 元数据 | 说明 |
|---|---|---|
| `map_set` | `mode=run; expect=accept` | std oracle vs C++98+cxx14 |
| `priority_queue` | `mode=run; expect=accept` | std oracle vs C++98+cxx14 |
| `reject_emplace_args` | `mode=compile; expect=reject` | std oracle vs C++98+cxx14 |
| `vector_basic` | `mode=run; expect=accept` | std oracle vs C++98+cxx14 |

## 3. 对拍结果

- 本机 `python3 tests/conformance/runner/run_conformance.py --repo . --compiler g++`：4/4 PASS；
- 本机 `--compiler clang++`：4/4 PASS；
- CMake/Ninja `ctest -R cxx14_conformance`：通过（50 个 case 全量 1 个 CTest 用例，约 39 s）。
- 报告：`/tmp/cxx14-1112-build/tests/conformance/report.md`（本机）；三机报告见链接。

## 4. P0 与差异

无 P0、无未登记的 std/cxx14 可观察差异。标量 `swap` 属 utility 的 B 边界 K3，不纳入 both；容器 `swap`/比较器/适配器由模块正测覆盖。

## 5. 迁移与覆盖

- 本模块新增 conformance case：4 个；
- 既有 `tests/cxx14/container/**`（C++14 oracle 详细测试）、`tests/unit/container/**`、`tests/regression/**`、`tests/negative/container/**` 保留，不删除（避免丢失更细边界/历史回归覆盖）；
- 迁移清单与保留理由见 `tests/conformance/MIGRATION.md`。

## 6. 未执行 / 说明

- 1.1.11 契约登记的 R 类释放条目未实现，不写成“std 接受/本库拒绝”的 conformance case（见 `tests/conformance/README.md` §资格与边界）；
- 本报告不重复三机/Sanitizer/覆盖率矩阵；三机严格验证与 CTest 全量见 `docs/验证/1.1.12-three-machine.md`；
- `九机验证报告.md` 保持 1.1.0 快照，仅 1.2.0 更新。

## 7. 跨模块

- `container`/`utility`/`functional`/`smart_ptr` 的共享写域由 lead 统一收口；本模块未改库源码；
- `tests/conformance/conformance_shim.hpp` 是唯一 std/cxx14 切换点，新增 case 不得在 case 内写条件编译。

## 8. 结论

container 的 4 个 conformance case 本机全部通过，P0=0；三机结果以
`docs/验证/1.1.12-three-machine.md` 为准。
