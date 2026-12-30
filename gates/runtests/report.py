"""报告：MATRIX 行日志（沿用六机现行格式）、人读 rc 表、退出码、--json。

MATRIX 行 schema（追加到 <logs>/matrix.rt.log，一行一格）

    MATRIX cc=<alias> bits=<n> O=<opt> cfg=<rc> build=<rc> ctest=<rc> \\
           fails=<n> sec=<n> warn=<n> reg=<n>
    MATRIX-DONE tool=runtests

字段口径（与六机账本对齐；w7 的 90/5600 是行计数探测的历史脚注，不承袭）
    cfg/build  configure / build 的子进程 rc；该阶段未执行 → 字面 `SKIP`。
    ctest      该格 ctest 汇总 rc（全 PASS=0，有红=1）；build/test 未跑 →
               字面 `SKIP`；构建没成功时 → 字面 `BUILD-FAILED`（**关键**：
               绝不落进「N tests failed (Not Run)」那种假象）。
    fails      该格 **失败用例数**（账本的红项列，与 reg 分列不混用）。
    sec        该格总耗时（build 阶段 + test 阶段）。
    warn       build 日志里大小写敏感子串 `warning` 的出现次数。
    reg        该格 **注册用例数** = `ctest -N` 的 Total Tests（六机账本
               口径：c7=350、win11≈504）。带 --ctest-args 过滤时这里仍是
               **全量注册数**（账本可比性优先），本轮实跑多少看 fails 与
               --json 里的 scheduled。

MATRIX 行 schema **不含 san 位**（保持账本行格式跨工具稳定）：sanitizer
格的区分度在 combo 名/目录名的 `-san` 后缀与 state.json 的 `san` 字段。

退出码：0 = 全绿；1 = 有红项（fail-soft：红项不影响其它格继续跑完）。
"""

from __future__ import absolute_import

import io
import json
import os

from . import builder
from . import combos

MATRIX_LOG = "matrix.rt.log"
TOOL_TAG = "runtests"
SKIP = "SKIP"
BUILD_FAILED = "BUILD-FAILED"


def _tool_version():
    """取包版本号（惰性 import 避开 __init__ 的循环导入）。"""
    try:
        from . import __version__ as ver
    except ImportError:                        # pragma: no cover
        return "unknown"
    return ver


def rc_text(value):
    return SKIP if value is None else "%d" % int(value)


def matrix_line(cc, bits, opt, cfg, build, ctest, fails, sec, warn, reg):
    """一行 MATRIX 记录（纯函数，单测直接核对格式）。"""
    return ("MATRIX cc=%s bits=%d O=%d cfg=%s build=%s ctest=%s fails=%d "
            "sec=%d warn=%d reg=%d"
            % (cc, int(bits), int(opt), rc_text(cfg), rc_text(build),
               SKIP if ctest is None else ctest, int(fails),
               int(round(sec)),
               int(warn), int(reg)))


def matrix_done_line():
    return "MATRIX-DONE tool=%s" % TOOL_TAG


def ctest_token(row):
    """MATRIX 行 ctest 段的字面值：SKIP / BUILD-FAILED / rc 数字。

    判据：真跑过构建（rc_cfg 非 None）却不可信 → BUILD-FAILED；
    压根没跑测试（build-only 或 dry-run）→ SKIP；否则该格 ctest 汇总 rc。
    """
    if row.rc_cfg is not None and not row.build_ok:
        return BUILD_FAILED
    if row.rc_ctest is None:
        return SKIP
    return "%d" % int(row.rc_ctest)


class ComboRow(object):
    """一格（combo）的完整结果：构建 rc + 测试统计 + 日志路径。

    计数字段口径（与 MATRIX 行一致，别混用）：
      reg        注册用例数（ctest -N 的 Total Tests，全量）
      scheduled  本轮进入任务池的用例数（--ctest-args 过滤后 ≤ reg）
      passed     其中通过数
      fails      其中失败数
    """

    __slots__ = ("combo", "bld", "rc_cfg", "rc_build", "rc_ctest", "sec",
                 "warn", "reg", "fails", "scheduled", "passed", "logs",
                 "notes", "build_ok", "blocked")

    def __init__(self, combo, bld):
        self.combo = combo
        self.bld = bld
        self.rc_cfg = None
        self.rc_build = None
        self.rc_ctest = None
        self.sec = 0
        self.warn = 0
        self.reg = 0
        self.fails = 0
        self.scheduled = 0
        self.passed = 0
        self.logs = {}
        self.notes = []
        self.build_ok = False
        self.blocked = False

    @property
    def name(self):
        return self.combo.name

    @property
    def ok(self):
        return (self.build_ok and not self.blocked
                and self.rc_ctest in (None, 0)
                and self.fails == 0)

    def as_dict(self):
        return {
            "combo": self.name,
            "cxx": self.combo.cxx,
            "cxx_alias": combos.alias_for_spec(self.combo.cxx),
            "bits": self.combo.bits,
            "opt": self.combo.opt,
            "san": list(self.combo.san),
            "bld": self.bld,
            "rc": {"cfg": self.rc_cfg, "build": self.rc_build,
                   "ctest": self.rc_ctest},
            "sec": int(round(self.sec)),
            "sec_exact": round(float(self.sec), 2),
            "warn": self.warn,
            "reg_registered": self.reg,
            "fails": self.fails,
            "scheduled": self.scheduled,
            "passed": self.passed,
            "blocked": self.blocked,
            "logs": dict(self.logs),
            "notes": list(self.notes),
        }


class Report(object):
    """一次 runtests 调用的结果集合（渲染 + 落盘 + 退出码）。"""

    def __init__(self, logs=None):
        self.rows = []
        self.logs = logs
        self.notes = []

    # ---- 收集 ----

    def add_row(self, row):
        self.rows.append(row)
        return row

    def add_build_result(self, res):
        """把 BuildResult 折算成 ComboRow（构建段）。"""
        row = ComboRow(res.combo, res.bld)
        row.rc_cfg = res.rc_cfg
        row.rc_build = res.rc_build
        row.sec = res.seconds
        row.build_ok = res.ok
        row.notes.extend(res.notes)
        row.logs["cfg"] = res.log_cfg
        row.logs["build"] = res.log_build
        if res.log_build:
            row.warn = builder.count_warnings(res.log_build)
            row.logs["build"] = res.log_build
        if res.log_cfg:
            row.logs["cfg"] = res.log_cfg
        # 真跑过（dry-run 的 rc 全是 None）而构建不可信 → 这格 ctest 段
        # 记 BUILD-FAILED，不给出「跑了 N 个用例全 Not Run」的假象。
        if res.rc_cfg is not None and not res.ok:
            row.notes.append("ctest 记 %s（configure/build 未成功或产物缺失）"
                             % BUILD_FAILED)
        self.add_row(row)
        return row

    def apply_test_results(self, results, plans=None):
        """把 runner 的 CaseResult 折进各 ComboRow（按 combo 名匹配）。

        plans = {combo 名: {"registered": 全量注册数, "scheduled": 本轮数}}
        （由 runner.plan_tasks 给出；缺省时按实跑结果反推）。
        """
        by_name = dict((row.name, row) for row in self.rows)
        seen = self._fold_cases(by_name, results)
        self._fold_plans(by_name, plans or {}, seen)
        self._seal_test_rc()
        return self

    def _fold_cases(self, by_name, results):
        """逐用例累加实跑数/通过/失败/耗时/日志；返回「有结果」的 combo 名。"""
        seen = set()
        for res in results:
            row = by_name.get(res.combo)
            if row is None:
                continue
            seen.add(res.combo)
            row.scheduled += 1
            if res.ok:
                row.passed += 1
            else:
                row.fails += 1
            row.sec += res.seconds
            row.logs.setdefault("ctest", res.log)
        return seen

    def _fold_plans(self, by_name, plans, seen):
        """账本列：reg= 全量注册数；plan 说这格没用例可跑时留一条备注。"""
        for name in sorted(plans):
            row = by_name.get(name)
            if row is None:
                continue
            plan = plans[name]
            row.reg = int(plan.get("registered", row.reg))
            if plan.get("scheduled") == 0 and name not in seen:
                row.notes.append("ctest 无用例可跑")

    def _seal_test_rc(self):
        """收尾两列：reg 缺账时按实跑数记账；跑过的格有红=1、全绿=0。"""
        for row in self.rows:
            if row.scheduled and not row.reg:
                row.reg = row.scheduled       # 无 plan 时按实跑数记账
            # 跑过用例的格：ctest 段 rc = 有红=1，全绿=0
            if row.scheduled:
                row.rc_ctest = 1 if row.fails else 0

    # ---- 渲染 ----

    def matrix_lines(self):
        # cc= 用短别名（与 combo 名/目录名同源），账本才可按同一 key 对账；
        # 原始 --cxx 取值（wrapper 全路径）在 state 与 --json 里留底。
        return [matrix_line(combos.alias_for_spec(row.combo.cxx),
                            row.combo.bits, row.combo.opt,
                            row.rc_cfg, row.rc_build, ctest_token(row),
                            row.fails, row.sec, row.warn, row.reg)
                for row in self.rows]

    def write_matrix_log(self, logs=None):
        """追加 MATRIX 行 + 完成行到 <logs>/matrix.rt.log。"""
        logs = logs or self.logs
        if not logs:
            return None
        if not os.path.isdir(logs):
            os.makedirs(logs)
        path = os.path.join(logs, MATRIX_LOG)
        lines = self.matrix_lines() + [matrix_done_line()]
        handle = io.open(path, "a", encoding="utf-8", newline="\n")
        try:
            for line in lines:
                handle.write(line + "\n")
        finally:
            handle.close()
        return path

    def render_table(self):
        """人读 rc 表：每 combo 一行 + 末尾总计（全绿/红项清单）。"""
        header = ("%-22s %6s %7s %12s %6s %6s %6s %8s"
                  % ("combo", "cfg", "build", "ctest", "fails", "sec",
                     "warn", "注册/实跑"))
        lines = ["", header, "-" * len(header)]
        for row in self.rows:
            lines.append("%-22s %6s %7s %12s %6d %6d %6d %8s"
                         % (row.name, rc_text(row.rc_cfg),
                            rc_text(row.rc_build), ctest_token(row),
                            row.fails, int(round(row.sec)), row.warn,
                            "%d/%d" % (row.reg, row.scheduled)))
        red = [row.name for row in self.rows if not row.ok]
        lines.append("-" * len(header))
        lines.append("格数=%d 红格=%d 实跑用例=%d（通过 %d，失败 %d）"
                     % (len(self.rows), len(red),
                        sum(r.scheduled for r in self.rows),
                        sum(r.passed for r in self.rows),
                        sum(r.fails for r in self.rows)))
        for row in self.rows:
            for note in row.notes:
                lines.append("  ! %s: %s" % (row.name, note))
        for note in self.notes:
            lines.append("  * %s" % note)
        if red:
            lines.append("RUNTESTS-DONE: %d 格红：%s" % (len(red),
                                                         ",".join(red)))
        else:
            lines.append("RUNTESTS-DONE: ALL GREEN")
        return "\n".join(lines)

    def exit_code(self):
        return 0 if all(row.ok for row in self.rows) else 1

    def write_json(self, path):
        """--json 汇总：grid 参数 × rc × 日志路径。"""
        if not path:
            return None
        payload = {
            "tool": TOOL_TAG,
            "version": _tool_version(),
            "rows": [row.as_dict() for row in self.rows],
            "summary": {
                "combos": len(self.rows),
                "red": [row.name for row in self.rows if not row.ok],
                "registered": sum(r.reg for r in self.rows),
                "scheduled": sum(r.scheduled for r in self.rows),
                "passed": sum(r.passed for r in self.rows),
                "fails": sum(r.fails for r in self.rows),
                "warnings": sum(r.warn for r in self.rows),
            },
            "notes": list(self.notes),
        }
        text = json.dumps(payload, indent=2, sort_keys=True,
                          ensure_ascii=False) + "\n"
        handle = io.open(path, "w", encoding="utf-8", newline="\n")
        try:
            handle.write(text)
        finally:
            handle.close()
        return path
