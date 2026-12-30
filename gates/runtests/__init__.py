"""runtests —— 跨平台测试矩阵构建/运行驱动器（gates 子包）。

定位
    把六机验证矩阵的手工操作（多编译器 × 位数 × 优化档 的 configure/build/
    ctest，以及 MATRIX 行日志）沉淀为一条可复跑的命令。只做「构建 + 跑
    ctest + 记账」，不做任何源码/门禁判定（那是 gates 其它子目录的职责）。

模块划分
    combos     组合模型：笛卡尔积展开、combo 名规范与反解析、区间语法、
               san 位（combo 名 -san 后缀）
    toolchain  编译器别名/位数旗标/优化旗标/--san 旗标（单一来源）、
               生成器选择、构建命令（含 cmake<3.8 并行形态分流）、
               pre-hook 环境钩子
    rtproc     进程访问层（本包唯一碰子进程的模块，转 gates/common/gate.proc）
    builder    configure/build 驱动（优化旗标单一来源、san linker 同步注入、
               产物存在性预检）
    runner     ctest 驱动（case 级全局核预算并发 / 每 combo 串行带、
               san 格 sanitizer env 注入）
    state      构建目录 provenance（.rt-state.json 含 san 字段，源标识校验）
    report     MATRIX 行日志（schema 不含 san：san 信息在 combo 名与 state）、
               人读 rc 表、退出码、--json 汇总
    cli        子命令装配（build/test/run/list/clean；--san 通道通用）

兼容红线
    * 纯 stdlib，无第三方依赖。
    * **实际运行底线 = Python >= 3.5**：仓库守卫（test_lowlevel_shield）要求
      外部进程一律经 gates/common/gate/proc.py，而 gate.proc 自身用
      subprocess.run / shutil.which（py3.5+）。故本包的底线随 gate.proc，
      不再宣称 py2.7 可跑（六机面里只有 c6 是 py2.7.5，那台按既有手工面）。
    * 自有代码仍保持 py2.7 兼容写法作为退路：无 f-string、无变量注解、
      不依赖 dict 迭代序、文本读写走 io.open(encoding="utf-8")、日志按
      二进制读写。真要下沉到 py2，除进程层重写外还需给各源文件补
      `# -*- coding: utf-8 -*-` 头（本仓库既有 gate 脚本同样未带）。
"""

from __future__ import absolute_import

__version__ = "1.0.0"

from .combos import (Combo, combo_name, expand_combos, parse_combo_names,
                     parse_int_list, resolve_combos)
from .toolchain import (CC_ALIASES, Toolchain, resolve_cxx, pick_generator,
                        build_command)
from .builder import BuildResult, build_combo, cmake_args_for
from .runner import CaseResult, run_combos
from .state import read_state, write_state, source_id
from .report import MATRIX_LOG, Report, matrix_line

__all__ = [
    "__version__",
    "Combo", "combo_name", "expand_combos", "parse_combo_names",
    "parse_int_list", "resolve_combos",
    "CC_ALIASES", "Toolchain", "resolve_cxx", "pick_generator",
    "build_command",
    "BuildResult", "build_combo", "cmake_args_for",
    "CaseResult", "run_combos",
    "read_state", "write_state", "source_id",
    "MATRIX_LOG", "Report", "matrix_line",
]
