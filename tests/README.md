# tests/ —— 测试与门禁（唯一 `tests/CMakeLists.txt`）

标准模块化布局里测试只在仓库根一个目录：**一个 `tests/CMakeLists.txt` 管全部**，
不按模块再分子目录 CMakeLists。测试源码按「目录即模块映射」组织，GLOB 自动注册：
新增 `*_test.cpp` 后重新 `cmake` 即可，**不需要改任何 CMakeLists**。

## 目录约定

```text
tests/
├── CMakeLists.txt             唯一的测试描述：gtest 1.8.1 + 311 单元/集成 TU + 门禁
├── api_probe/conformance.hpp   签名级接口一致性探针宏（v8.3；CXX14_CONFORMANCE_*）
├── unit/<module>/             公开模块单元测试（-std=c++98；一个 *_test.cpp 一个 CTest 用例）
│   └── oracle/                双标准 oracle 差分资产（<name>_stdref.cpp 用 -std=c++14 编参考侧）
│                             每个模块另有 api_conformance*_test.cpp（契约行签名级探针，v8.3）
├── unit/cxx14/                伞头模块映射目录（cxx14.hpp / version.hpp 的契约测试）
├── integration/phase2/        Phase 2 集成测试（LABELS=cxx14_integration）
├── integration/composite/     复合场景 + cross/ 多 TU / 编译门禁对抗探针（infra 单列）
├── negative/<module>/         「必须编译失败」负向用例（238 例；NEG-EXPECT/NEG-LINE）
├── gcc/fail_lib_repros/       GCC 6.4 套件暴露的库缺陷最小复现（infra）
├── msvc/                      MSVC 专用 POSIX 兼容层（pthread.h / sys/time.h）
└── win32/                     Win32 线程测试资产
```

## 注册口径（由 `tests/CMakeLists.txt` 的 `cxx14_add_gtest_test()` 实现）

- 公开矩阵：`tests/unit/<module>/*_test.cpp`，模块清单与 `include/cxx14/<module>/`
  一一对应（17 模块 + 伞头 `cxx14`）；标签 `cxx14_public;cxx14_module_<module>`；
- 集成：`tests/integration/phase2/*_test.cpp`，标签 `cxx14_integration`；
- infra 单列组（`-DCXX14_ENABLE_INFRA_TESTS=ON`）：composite/cross 探针、负向用例、
  GCC 原生套件与脚本门禁，标签 `cxx14_infra`（旧语料另标 `cxx14_legacy_corpus`）；
- **oracle 双标准差分**：`unit/<module>/oracle/<name>_stdref.cpp` 与被测
  `<name>_test.cpp` 同名配对，参考侧用 `-std=c++14` 编译成静态库再链接，运行期逐项比对；
  `oracle/` 整目录自动加入被测 TU 的 include 路径（用例表 `.hpp/.inc`）；
- 编译器无 C++14 模式的平台（el6 g++4.4.7）：oracle 用例**明确 SKIP 不注册**
  （打印 SKIP 行 + 汇总，不静默降级）。

## 标签

| 标签 | 用途 |
|---|---|
| `cxx14_public` | 公开模块矩阵（`ctest -L cxx14_public`） |
| `cxx14_integration` | Phase 2 集成测试 |
| `cxx14_infra` | 负向/对抗探针/脚本门禁/GCC 原生套件（需显式开启） |
| `cxx14_module_<module>` | 单模块自查 |
| `cxx14_legacy_corpus` | 旧语料（不计覆盖率分母/契约完成度） |
| `cxx14_coverage` | 覆盖率门禁（`-DCXX14_ENABLE_COVERAGE=ON`） |
| `cxx14_win32_emulation` | MSVC 测试专用 POSIX 兼容层用例（不计入公开矩阵） |

## 接口签名级探针（v8.3，门禁 `tools/conformance_guard.py`）

行为测试抓不到「承诺的接口不存在/签名不符/模板未实例化」类缺陷（历史：
`vector::insert` 返回 void、`bind<void>` 编译失败、`inplace_merge` 双向迭代器
编译失败都在行为测试 + 100% 行覆盖下逃逸）。因此每个公开模块新增
`tests/unit/<module>/api_conformance*_test.cpp`：对契约表每个 A/B 行用
`CXX14_CONFORMANCE_*` 宏做**编译期精确签名锁定 + 真实调用**，
并用 `// CONFORMANCE-ROW: <契约名>:<行号>` 标记与契约表对账。规范见
[`../docs/test-spec.md`](../docs/test-spec.md) §5.6。

```bash
python3 tools/conformance_guard.py --repo . --gate     # 每个 A/B 契约行必须有探针
```

## 测试规范（必读）

黑盒铁律、oracle 双标准差分、负向用例正则、覆盖率口径、先红后绿、契约文件格式：
见 [`../docs/test-spec.md`](../docs/test-spec.md) 与
[`../docs/test-contract/`](../docs/test-contract/)（一模块一契约）。

常用命令：

```bash
ctest -L cxx14_public --output-on-failure        # 公开矩阵（311 项）
python3 tools/conformance_guard.py --repo . --gate  # 契约行签名级探针门禁
ctest -L cxx14_module_container                  # 单模块
ctest -L cxx14_infra --output-on-failure         # infra 门禁（需先 configure 开关）
python3 tools/run_negative_tests.py --repo .   # 负向用例
python3 tools/test_scope_matrix.py --repo . --gate --require-tests
```
