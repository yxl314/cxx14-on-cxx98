# -*- coding: utf-8 -*-
"""gate.results：Results 逐项报告（A/B/C 分类）与 Checker 违规收集器。"""

from gate.results import CLASS_LABEL, Checker, Results


def test_class_labels_cover_abc():
    assert CLASS_LABEL == {"A": "[A]", "B": "[B]", "C": "[C]"}


# -- Results.add / ok ------------------------------------------------------

def test_add_prints_pass_and_fail_rows_with_tags_and_truncation(capsys):
    results = Results(width=20)
    assert results.add("long-item-name-that-is-truncated", "detail", True,
                       hint="hint", klass="A") is True
    assert results.add("bad", "detail", False, hint="fix it",
                       klass="C") is False
    lines = capsys.readouterr().out.splitlines()
    assert lines[0].startswith("long-item-name-that- PASS[A]")
    assert "hint" not in lines[0]
    assert lines[1].startswith("bad ")
    assert "FAIL[C]  <- fix it" in lines[1]


def test_add_without_class_has_no_tag(capsys):
    results = Results()
    results.add("item", "d", True)
    results.add("item2", "d", False, hint="oops", klass="B")
    lines = capsys.readouterr().out.splitlines()
    assert "PASS" in lines[0] and "[A]" not in lines[0]
    assert "FAIL[B]  <- oops" in lines[1]


def test_ok_requires_all_rows_to_pass(capsys):
    results = Results()
    assert results.ok() is True
    results.add("a", "d", True)
    assert results.ok() is True
    results.add("b", "d", False)
    assert results.ok() is False


# -- Results.summary -------------------------------------------------------

def test_summary_all_pass_returns_zero(capsys):
    results = Results()
    results.add("a", "d", True, klass="A")
    results.add("b", "d", True, klass="B")
    assert results.summary() == 0
    out = capsys.readouterr().out
    assert "小结：2 项，FAIL 0 项" in out
    assert "B 已按 owner 规则收口 1 项" in out
    assert "C 类处置：已登记明细、默认不计 FAIL" in out
    assert "A 类真实违规清单" not in out
    assert "C 类客观未验证" not in out


def test_summary_a_and_c_failures_default_mode(capsys):
    results = Results()
    results.add("a-bad", "da", False, hint="修代码", klass="A")
    results.add("c-unverified", "dc", False, hint="环境", klass="C")
    results.add("b-ok", "db", True, klass="B")
    assert results.summary(strict_c=False) == 1
    out = capsys.readouterr().out
    assert "A 真实违规 1 项、C 客观未验证 1 项" in out
    assert "B 已按 owner 规则收口 1 项" in out
    assert "A 类真实违规清单" in out
    assert "a-bad：修代码" in out
    assert "C 类客观未验证（登记，不计 FAIL）" in out
    assert "c-unverified：dc" in out


def test_summary_only_c_failures_pass_by_default_and_fail_strict(capsys):
    results = Results()
    results.add("c-only", "dc", False, hint="h", klass="C")
    assert results.summary(strict_c=False) == 0
    out_default = capsys.readouterr().out
    assert "C 类处置：已登记明细、默认不计 FAIL" in out_default
    assert "C 类客观未验证（登记，不计 FAIL）" in out_default
    assert "A 类真实违规清单" not in out_default

    assert results.summary(strict_c=True) == 1
    out_strict = capsys.readouterr().out
    assert "--strict-c" in out_strict
    assert "C 类处置：计 FAIL（--strict-c）" in out_strict
    assert "C 类客观未验证（计 FAIL）" in out_strict
    assert "c-only：dc" in out_strict


def test_summary_non_c_failures_return_one(capsys):
    results = Results()
    results.add("plain-bad", "d", False, hint="h")
    results.add("b-bad", "d", False, hint="hb", klass="B")
    assert results.summary() == 1
    out = capsys.readouterr().out
    assert "FAIL 2 项" in out
    assert "B 已按 owner 规则收口 0 项" in out
    assert "A 类真实违规清单" not in out
    assert "C 类客观未验证" not in out


# -- Checker ---------------------------------------------------------------

def test_checker_check_and_add_record_violations():
    checker = Checker()
    assert checker.check(True, "ok") is True
    assert checker.check(False, "bad thing") is False
    assert checker.check("nonempty", "also ok") is True
    assert checker.checks == 3
    checker.add("manual")
    assert checker.violations == ["bad thing", "manual"]


def test_checker_report_pass(capsys):
    checker = Checker()
    checker.check(True, "ok")
    assert checker.report("MyGate", gate_mode=True, pass_extra="全部符合") == 0
    out = capsys.readouterr().out
    assert "MyGate：检查 1 项" in out
    assert "SUMMARY violations=0" in out
    assert "小结：PASS（全部符合）" in out
    # 无违规时 env_error 不影响退出码
    assert checker.report("MyGate", gate_mode=True, env_error=True) == 0
    capsys.readouterr()


def test_checker_report_pass_without_extra(capsys):
    checker = Checker()
    assert checker.report("MyGate", gate_mode=False) == 0
    out = capsys.readouterr().out
    assert "MyGate：检查 0 项" in out
    assert "小结：PASS（）" in out


def test_checker_report_violations_exit_codes(capsys):
    checker = Checker()
    checker.add("v1")
    checker.add("v2")
    assert checker.report("MyGate", gate_mode=False) == 0
    out = capsys.readouterr().out
    assert "违规 2 项：" in out
    assert "  - v1" in out and "  - v2" in out
    assert "小结：FAIL（违规 2）" in out

    assert checker.report("MyGate", gate_mode=True) == 1
    capsys.readouterr()
    assert checker.report("MyGate", gate_mode=True, env_error=True) == 2
    capsys.readouterr()
    assert checker.report("MyGate", gate_mode=False, env_error=True) == 2
    capsys.readouterr()
