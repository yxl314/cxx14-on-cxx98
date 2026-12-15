# -*- coding: utf-8 -*-
"""gate.selftest：--selftest 公共断言收集器。"""

from gate.layout import EXIT_FAIL, EXIT_OK
from gate.selftest import SelfChecks


def test_expect_collects_and_converts_to_bool():
    checks = SelfChecks()
    assert checks.expect("ok", "truthy") is True
    assert checks.expect("bad", 0) is False
    assert checks.expect("explicit", True, "detail") is True
    assert checks.items == [
        ("ok", True, ""),
        ("bad", False, ""),
        ("explicit", True, "detail"),
    ]
    assert checks.failed() == [("bad", False, "")]


def test_failed_empty_when_all_pass_or_empty():
    checks = SelfChecks()
    assert checks.failed() == []
    checks.expect("a", 1)
    checks.expect("b", True)
    assert checks.failed() == []


def test_report_all_pass_without_note(capsys):
    checks = SelfChecks()
    checks.expect("a", True)
    checks.expect("b", 1)
    assert checks.report() == EXIT_OK
    out = capsys.readouterr().out
    assert "SELFTEST PASS: 2/2 用例通过" in out
    assert "（）" not in out


def test_report_empty_collection_with_note(capsys):
    checks = SelfChecks()
    assert checks.report("合成树正例") == EXIT_OK
    out = capsys.readouterr().out
    assert "SELFTEST PASS: 0/0 用例通过（合成树正例）" in out


def test_report_failures_prints_labels_and_details(capsys):
    checks = SelfChecks()
    checks.expect("pass-case", True)
    checks.expect("no-detail", False)
    checks.expect("with-detail", False, "期望通过实得失败")
    assert checks.report("失败时不打印该 note") == EXIT_FAIL
    out = capsys.readouterr().out
    assert "SELFTEST FAIL: 2/3 用例失败" in out
    assert "  - no-detail\n" in out
    assert "  - with-detail（期望通过实得失败）" in out
    assert "SELFTEST PASS" not in out
    assert "失败时不打印该 note" not in out
