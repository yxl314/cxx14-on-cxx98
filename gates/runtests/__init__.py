"""runtests —— 跨平台测试矩阵构建/运行驱动器。

职责：按编译器 × 位数 × 优化档展开矩阵，执行 cmake configure/build 与
ctest，并记录日志、state 和报告；不做源码或门禁判定（那是 gates 其他
子目录的职责）。

模块划分
    combos     组合模型：笛卡尔积展开、combo 名生成与反解析、区间语法、san 位
    toolchain  编译器解析、位数/优化/san 旗标、生成器、构建命令与 pre-hook
    rtproc     进程访问层（统一经 gates/common/gate/proc.py）
    builder    configure/build 驱动与产物预检
    runner     ctest 调度（case 级全局并发 / lane 串行带）
    state      构建目录 provenance（.rt-state.json）
    report     MATRIX 日志、人读报告、退出码与 --json
    cli        子命令装配（build/test/run/list/clean）

约束
    * 纯 stdlib，无第三方依赖。
    * Python >= 3.11；外部进程统一经 gates/common/gate/proc.py，
      文本读写显式指定 UTF-8。
"""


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
