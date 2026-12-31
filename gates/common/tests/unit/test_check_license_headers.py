"""check_license_headers：合成树正反例、CLI 与 selftest 回归。"""

import json
import os
import sys

import pytest
from support import write_text as _write

import check_license_headers as clh

DERIVED = ("// Free Software Foundation\n// Runtime Library\n"
           "// SPDX-License-Identifier: GPL-3.0-or-later\n")
SELF = "// Copyright (C) 2026 yxl\n// SPDX-License-Identifier: MIT\n"


def _repo(tmp_path, files=None):
    root = str(tmp_path / "repo")
    os.makedirs(root, exist_ok=True)
    for rel, text in (files or {}).items():
        _write(os.path.join(root, rel), text)
    return root


def test_classify_variants():
    assert clh.classify(DERIVED) == ("derived", None)
    assert clh.classify(SELF) == ("self", None)
    assert clh.classify("// nothing\n") == ("bad", "SPDX、FSF+RLE 或自研版权")
    assert clh.classify("// SPDX-License-Identifier: MIT\n") == (
        "bad", "FSF+RLE 或自研版权")


def test_scan_good_and_bad(tmp_path):
    root = _repo(tmp_path, {
        "include/cxx14/a.hpp": DERIVED,
        "src/a.cpp": SELF,
        "tests/b.cpp": "// bad\n",
    })
    res = clh.scan(root)
    assert res["total"] == 3
    assert res["derived"] == 1 and res["self"] == 1
    assert res["bad"] == [
        ("tests/b.cpp", "SPDX、FSF+RLE 或自研版权")]


def test_scan_read_error(monkeypatch, tmp_path):
    root = _repo(tmp_path, {"include/cxx14/a.hpp": DERIVED})

    def boom(path, encoding=None, errors=None):
        raise OSError("denied")

    monkeypatch.setattr(clh, "open", boom, raising=False)
    # 内置 open 被 patch 后 source_files 仍用 os.walk；读取失败记 bad。
    res = clh.scan(root)
    assert res["bad"] and "读取失败" in res["bad"][0][1]


def test_selftest_passes(capsys):
    assert clh.selftest() == 0
    assert "SELFTEST PASS" in capsys.readouterr().out


def test_main_pass_json_and_violation(tmp_path, monkeypatch, capsys):
    root = _repo(tmp_path, {"include/cxx14/a.hpp": SELF})
    out_json = str(tmp_path / "out.json")
    monkeypatch.setattr(sys, "argv", [
        "check_license_headers.py", "--repo", root, "--json", out_json])
    assert clh.main() == 0
    assert json.loads(open(out_json, encoding="utf-8").read())["ok"] is True
    _write(os.path.join(root, "tests", "bad.cpp"), "// bad\n")
    monkeypatch.setattr(sys, "argv", [
        "check_license_headers.py", "--repo", root])
    assert clh.main() == 1
    assert "tests/bad.cpp" in capsys.readouterr().out


def test_main_missing_repo_and_empty_scan_exit_2(tmp_path, monkeypatch,
                                                 capsys):
    monkeypatch.setattr(sys, "argv", [
        "check_license_headers.py", "--repo", str(tmp_path / "absent")])
    assert clh.main() == 2
    assert "仓库不存在" in capsys.readouterr().out
    root = _repo(tmp_path, {})
    monkeypatch.setattr(sys, "argv", [
        "check_license_headers.py", "--repo", root])
    assert clh.main() == 2
    assert "拒绝空扫描 PASS" in capsys.readouterr().out


def test_main_selftest_flag(monkeypatch, capsys):
    monkeypatch.setattr(sys, "argv", ["check_license_headers.py", "--selftest"])
    assert clh.main() == 0
    assert "SELFTEST PASS" in capsys.readouterr().out
