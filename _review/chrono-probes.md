# chrono 签名级接口探针报告（task-64）

## 1. 交付物
- `tests/unit/chrono/api_conformance_test.cpp`（新增，GLOB 自动注册，无 CMakeLists 改动）
  - 46 个 TEST / 46 个 `// CONFORMANCE-ROW: chrono:<行号>` 标记（§1 全部 A/B 行：1–44、51、56）
  - 每标记块至少一个 `CXX14_CONFORMANCE_*` 宏；文件无任何条件编译；每个 TEST 真实调用接口
  - 覆盖：ratio 归一化/ODR 取址/SI 16 别名/四则/6 比较；duration 模板/构造/转换/count/全部成员算术/
    zero-min-max/duration_values/treat_as_floating_point/duration_cast/6 单位别名/自由算术/自由比较；
    time_point 模板/构造/转换/time_since_epoch/+= -=/min-max/time_point_cast/自由算术/比较；
    system_clock/steady_clock/high_resolution_clock + is_steady ODR + 特性宏 + 用户宏保留；
    common_type 2 元 / 3~8 元（含混合 period/rep 递归）；浮点 rep `operator%=`（B 类，仅声明面锁定）
- `tests/negative/chrono/neg_cpp17_chrono_absent.cpp`（新增，补齐 #55 D 行负向证据；
  `NEG-EXPECT` = floor/calendar/tzdb 未声明，`NEG-LINE` = `cxx14::chrono::floor` 调用）

## 2. 门禁
```text
$ python3 tools/conformance_guard.py --repo . --module chrono --gate
公开接口签名级探针门禁：1 个模块 / 56 条接口契约行
  chrono         契约行= 56  探针标记= 46  探针文件=1
PASS：每个 A/B 接口契约行都有签名级编译期探针；每个 C/D 行都有负向用例
```

## 3. 覆盖率（探针参与执行；命令与契约 §4.1 一致）
```text
ctest -L cxx14_module_chrono            → 14/14 PASS
coverage_report --module chrono --gate  → line 146/146 = 100%、branch 24/24 = 100%（3 条例外不变）
```
无结构性不可达项；`_review/chrono-coverage-gaps.md` 仅登记「无缺口」说明。

## 4. 先红后绿（签名破坏 → 编译失败 → 还原）
- 注入：`include/cxx14/chrono/chrono.hpp` `time_point::time_since_epoch()` 返回
  `duration` → `rep`（契约 #29 承诺返回 duration）。
- 红：探针 TU 编译失败（Row29 `CXX14_CONFORMANCE_MEMBER(TPI, DI, time_since_epoch, () const)`
  类型不匹配 + 头内 system_clock 体行错误），见 `_review/redgreen-chrono-signature.log`。
- 绿：`git checkout` 还原头部后同命令编译通过（`redgreen-chrono-signature.green.log`），
  探针 46/46 PASS。

## 5. 新发现缺陷
**0 条**（接口签名与 §1 承诺一致；本任务未改动 `include/cxx14/chrono/**`）。
未解决项：无。
