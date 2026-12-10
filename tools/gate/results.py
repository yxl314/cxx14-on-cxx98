# -*- coding: utf-8 -*-
"""检查结果登记与报告（两种形态，供各门禁复用）。

``Results``  —— 逐项 PASS/FAIL 行 + A/B/C 分类小结（probe_std_deps 口径）；
``Checker``  —— 违规消息收集器（fake_green / install_export 口径）。

A/B/C 分类（不参与判定的只做交接标注）：
  A = 真实代码违规（必须修代码）；
  B = 工具误报/owner 边界（按规则修正工具，不加白名单）；
  C = 客观未验证（平台/交叉证据当前环境不可得）：默认登记、不计 FAIL，
      带 strict_c 时恢复为门禁失败。
"""
from __future__ import print_function

from .console import safe_print

CLASS_LABEL = {"A": "[A]", "B": "[B]", "C": "[C]"}


class Results(object):
    """逐项登记检查；summary() 打印小结并返回进程退出码。"""

    def __init__(self, width=52):
        self.rows = []
        self.width = width

    def add(self, item, detail, ok, hint="", klass=None):
        self.rows.append({"item": item, "detail": detail, "ok": bool(ok),
                          "hint": hint, "klass": klass})
        tag = CLASS_LABEL.get(klass, "")
        safe_print("%-*s %s%s%s" % (self.width, item[:self.width],
                               "PASS" if ok else "FAIL", tag,
                               "" if ok else "  <- " + hint))
        return ok

    def ok(self):
        return all(r["ok"] for r in self.rows)

    def summary(self, strict_c=False):
        bad = [r for r in self.rows if not r["ok"]]
        a = [r for r in bad if r.get("klass") == "A"]
        c = [r for r in bad if r.get("klass") == "C"]
        b = [r for r in self.rows if r.get("klass") == "B" and r["ok"]]
        hard = [r for r in bad if r.get("klass") != "C"]
        if strict_c:
            hard = bad
        safe_print("\n小结：%d 项，FAIL %d 项"
              "（A 真实违规 %d 项、C 客观未验证 %d 项%s、B 已按 owner 规则收口 %d 项）"
              % (len(self.rows), len(hard), len(a), len(c),
                 "" if not strict_c else "，--strict-c 计 FAIL", len(b)))
        safe_print("  C 类处置：%s" % (
            "计 FAIL（--strict-c）" if strict_c else "已登记明细、默认不计 FAIL"))
        if a:
            safe_print("  A 类真实违规清单：")
            for r in a:
                safe_print("    - %s：%s" % (r["item"], r["hint"]))
        if c:
            safe_print("  C 类客观未验证（%s）：" % (
                "计 FAIL" if strict_c else "登记，不计 FAIL"))
            for r in c:
                safe_print("    - %s：%s" % (r["item"], r["detail"]))
        return 0 if not hard else 1


class Checker(object):
    """违规消息收集器：check(cond, msg) 计数并登记违规；
    report() 打印统一小结并给出退出码。"""

    def __init__(self):
        self.violations = []
        self.checks = 0

    def add(self, msg):
        self.violations.append(msg)

    def check(self, cond, msg):
        self.checks += 1
        if not cond:
            self.add(msg)
        return bool(cond)

    def report(self, title, gate_mode, pass_extra="", env_error=False):
        safe_print("%s：检查 %d 项" % (title, self.checks))
        if self.violations:
            safe_print("违规 %d 项：" % len(self.violations))
            for item in self.violations:
                safe_print("  - %s" % item)
            safe_print("小结：FAIL（违规 %d）" % len(self.violations))
            if env_error:
                return 2
            return 1 if gate_mode else 0
        safe_print("SUMMARY violations=0")
        safe_print("小结：PASS（%s）" % pass_extra)
        return 0
