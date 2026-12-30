"""report 单测：MATRIX 行 schema、SKIP/BUILD-FAILED 口径、表与 json、退出码。"""

from __future__ import absolute_import

import io
import json
import os

from conftest import make_combo, make_tc

from runtests import builder, report
from runtests.runner import CaseResult


def _row(combo=None, cfg=0, build=0, ok=True, ctest=None, fails=0, reg=0,
         sec=5, warn=2):
    combo = combo or make_combo()
    row = report.ComboRow(combo, "/b/" + combo.name)
    row.rc_cfg, row.rc_build = cfg, build
    row.build_ok = ok
    row.rc_ctest = ctest
    row.fails = fails
    row.reg = reg                      # 注册用例数（账本口径）
    row.sec = sec
    row.warn = warn
    return row


def test_matrix_line_matches_six_machine_schema():
    line = report.matrix_line("g++", 64, 2, 0, 0, 0, 1, 41, 3, 504)
    assert line == ("MATRIX cc=g++ bits=64 O=2 cfg=0 build=0 ctest=0 "
                    "fails=1 sec=41 warn=3 reg=504")


def test_matrix_line_rc_none_becomes_literal_skip():
    line = report.matrix_line("g++", 32, 0, None, None, None, 0, 0, 0, 0)
    assert "cfg=SKIP build=SKIP ctest=SKIP" in line


def test_matrix_done_line_tags_tool():
    assert report.matrix_done_line() == "MATRIX-DONE tool=runtests"


def test_matrix_line_rounds_fractional_seconds():
    # 短用例整格耗时 <1s 是常态：记账用浮点，只在渲染处四舍五入
    line = report.matrix_line("g++", 64, 2, 0, 0, 0, 0, 12.6, 0, 504)
    assert "sec=13" in line


def test_ctest_token_build_failed_not_not_run():
    # 关键红线：构建不可信时 ctest 段记 BUILD-FAILED，绝不给
    # 「N tests failed (Not Run)」的假象
    row = _row(cfg=0, build=2, ok=False)
    assert report.ctest_token(row) == report.BUILD_FAILED


def test_ctest_token_skip_when_test_not_run():
    assert report.ctest_token(_row()) == report.SKIP


def test_ctest_token_red_case_count_becomes_one():
    assert report.ctest_token(_row(ctest=1)) == "1"


def test_report_matrix_lines_cover_every_row():
    rep = report.Report()
    rep.add_row(_row(make_combo(cxx="g++", opt=2)))
    rep.add_row(_row(make_combo(cxx="clang++", opt=3)))
    lines = rep.matrix_lines()
    assert len(lines) == 2
    assert lines[1].startswith("MATRIX cc=clang++ bits=64 O=3")


def test_matrix_lines_use_short_alias_for_path_cxx():
    # wrapper 全路径不进账本 key（与 combo 名/目录名同一个别名口径）
    rep = report.Report()
    rep.add_row(_row(make_combo(cxx="/opt/wr/g++-12.exe")))
    line = rep.matrix_lines()[0]
    assert line.startswith("MATRIX cc=g++-12 bits=64")
    assert "/opt" not in line


def test_write_matrix_log_appends_and_tags_done(tmp_path):
    rep = report.Report(logs=str(tmp_path))
    rep.add_row(_row())
    path = rep.write_matrix_log()
    text = io.open(path, encoding="utf-8").read()
    assert os.path.basename(path) == report.MATRIX_LOG
    assert text.count("MATRIX cc=") == 1
    assert text.rstrip("\n").endswith("MATRIX-DONE tool=runtests")


def test_write_matrix_log_second_run_appends(tmp_path):
    for _round in range(2):
        rep = report.Report(logs=str(tmp_path))
        rep.add_row(_row())
        path = rep.write_matrix_log()
    assert io.open(path, encoding="utf-8").read().count("MATRIX cc=") == 2


def test_add_build_result_counts_warnings_from_build_log(tmp_path):
    log = tmp_path / "g++-64-O2.build.log"
    log.write_text("warning: a\nwarning: b\nWarning: c\n")
    res = builder.BuildResult(make_combo(), "/b", make_tc())
    res.rc_cfg, res.rc_build, res.artifacts_ok = 0, 0, True
    res.log_cfg = str(tmp_path / "g++-64-O2.cfg.log")
    res.log_build = str(log)
    rep = report.Report(logs=str(tmp_path))
    row = rep.add_build_result(res)
    assert row.warn == 2 and row.build_ok is True


def test_add_build_result_marks_failed_combo(tmp_path):
    res = builder.BuildResult(make_combo(), "/b", make_tc())
    res.rc_cfg, res.rc_build, res.artifacts_ok = 0, 1, False
    rep = report.Report(logs=str(tmp_path))
    row = rep.add_build_result(res)
    assert row.ok is False
    assert any("BUILD-FAILED" in note for note in row.notes)


def test_apply_test_results_folds_counts():
    combo = make_combo()
    rep = report.Report()
    row = rep.add_row(_row(combo))
    results = [CaseResult(combo.name, "t1", 0, 1, "/l/t1"),
               CaseResult(combo.name, "t2", 8, 2, "/l/t1"),
               CaseResult(combo.name, "t3", 0, 1, "/l/t1")]
    plans = {combo.name: {"registered": 493, "scheduled": 3}}
    rep.apply_test_results(results, plans)
    assert row.scheduled == 3 and row.passed == 2
    assert row.fails == 1                     # 红用例数
    assert row.reg == 493                     # 注册用例数（账本口径）
    assert row.rc_ctest == 1                  # 有红 → 该格 ctest 段=1


def test_apply_test_results_all_green_gives_zero():
    combo = make_combo()
    rep = report.Report()
    rep.add_row(_row(combo))
    rep.apply_test_results([CaseResult(combo.name, "t1", 0, 1, "/l")])
    assert rep.rows[0].rc_ctest == 0 and rep.exit_code() == 0


def test_render_table_green_marker():
    rep = report.Report()
    rep.add_row(_row(ctest=0))
    rep.rows[0].scheduled = 2
    text = rep.render_table()
    assert "RUNTESTS-DONE: ALL GREEN" in text
    assert "g++-64-O2" in text


def test_render_table_lists_red_rows_and_exit_code_one():
    rep = report.Report()
    rep.add_row(_row(make_combo(cxx="g++")))
    rep.add_row(_row(make_combo(cxx="clang++"), cfg=0, build=1, ok=False))
    text = rep.render_table()
    assert "RUNTESTS-DONE: 1 格红：clang++-64-O2" in text
    assert "BUILD-FAILED" in text
    assert rep.exit_code() == 1


def test_write_json_structure(tmp_path):
    rep = report.Report(logs=str(tmp_path))
    row = rep.add_row(_row(ctest=0))
    row.scheduled, row.passed, row.reg = 4, 4, 493
    path = str(tmp_path / "sum.json")
    rep.write_json(path)
    data = json.loads(io.open(path, encoding="utf-8").read())
    assert data["tool"] == "runtests"
    assert data["rows"][0]["combo"] == "g++-64-O2"
    assert data["rows"][0]["rc"] == {"cfg": 0, "build": 0, "ctest": 0}
    assert data["summary"]["combos"] == 1
    assert data["summary"]["scheduled"] == 4 and data["summary"]["passed"] \
        == 4
    assert data["summary"]["registered"] == 493


def test_combo_row_as_dict_exposes_log_paths(tmp_path):
    res = builder.BuildResult(make_combo(), "/b", make_tc())
    res.rc_cfg, res.rc_build, res.artifacts_ok = 0, 0, True
    res.log_cfg, res.log_build = "/l/a.cfg.log", "/l/a.build.log"
    rep = report.Report()
    row = rep.add_build_result(res)
    data = row.as_dict()
    assert data["logs"]["build"].endswith("build.log")
    assert data["opt"] == 2 and data["bits"] == 64
