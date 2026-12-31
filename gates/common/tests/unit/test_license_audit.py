"""license_audit：分类、渲染、CLI 与 selftest 回归。"""

import json
import os
import sys

from support import write_text as _write

import license_audit as la


def test_selftest_passes(capsys):
    assert la.selftest() == 0
    assert "SELFTEST PASS" in capsys.readouterr().out


def test_analyze_and_render_with_ref_tree(tmp_path):
    gcc_root = la._fixture_repo(str(tmp_path))
    rows, buckets, _boost, _wide = la.run_audit(str(tmp_path), gcc_root)
    assert buckets["A1"] == 1 and buckets["A2"] == 1
    assert buckets["A3"] == 1 and buckets["B"] == 1
    text = la.render(rows, "include/%s" % la.PROF.package, [], [])
    assert "a1.hpp" in text and "a2.hpp" in text
    assert "## A1 派生" in text and "## B 自研" in text


def test_boost_and_over_wide(tmp_path):
    gcc_root = la._fixture_repo(str(tmp_path))
    inc = os.path.join(str(tmp_path), "include", la.PROF.package, "demo")
    _write(os.path.join(inc, "a2.hpp"),
           "// Free Software Foundation\n"
           "// Boost Software License - Peter Dimov\n"
           "int custom_boost_line = 1;\n")
    rows = la.analyze(str(tmp_path), gcc_root)
    boost = la._boost_files(
        rows, os.path.join(str(tmp_path), "include", la.PROF.package))
    assert "demo/a2.hpp" in boost


def test_main_cli_and_errors(tmp_path, monkeypatch, capsys):
    gcc_root = la._fixture_repo(str(tmp_path))
    out_md = str(tmp_path / "out" / "report.md")
    out_json = str(tmp_path / "out.json")
    assert la.main(["--repo", str(tmp_path), "--gcc", gcc_root,
                    "--out", out_md, "--json", out_json]) == 0
    assert os.path.isfile(out_md)
    assert json.loads(open(out_json, encoding="utf-8").read())["buckets"][
        "A1"] == 1
    missing = str(tmp_path / "broken")
    os.makedirs(missing)
    assert la.main(["--repo", missing, "--gcc", gcc_root]) == 2
    assert "ERROR" in capsys.readouterr().out


def test_main_selftest_flag(monkeypatch, capsys):
    assert la.main(["--selftest"]) == 0
    assert "SELFTEST PASS" in capsys.readouterr().out
